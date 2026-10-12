//! U3: the DNS tunnel's policy half (§2.6 of the port spec), extended to the
//! `DLWDNSQuery`/`DLWDNSResult`/`DLWDNSContext` machine.
//!
//! The engine's `DLWDNSTunnel` keeps five upstream pools - `systemServers`,
//! `directServers`, `assignServers`, `alterServers`, `fallbackServers` - and
//! `writeDNSQuery:type:` fans one logical query out to every eligible socket at
//! once. A host query carries two wire ids: `queryId` (odd, from a global
//! counter stepping +2) for the A or HTTPS question and `otherId = queryId+1`
//! (even) for the AAAA question; answers merge into one `DLWDNSResult` of
//! `ip4`/`ip6`/`ech`, and the query completes on the first sufficient answer -
//! AAAA early under `preferIPv6 || !supportsIPv4`, A early under
//! `!preferIPv6`, otherwise at a query timer or after outstanding responses.
//! The first timer is 2s (mDNS: 1.5s), followed by 1.5s steps; an ordinary
//! unanswered query without a fallback pool reaches its final tick at 6.5s.
//!
//! Native UDP/TCP batches enqueue the whole fan-out set before reading, with
//! AAAA first. The other transports retain a synchronous compatibility driver.
//! The same completion matrix applies: each answer merges the
//! way `dnsSocket:didReceiveData:` does - first non-`0.0.0.0`/`::` record,
//! reserved addresses filtered for non-local names, HTTPS records parsed for
//! `ipv4hint`/`ipv6hint`/`ech` - and a socket failure retries the same wire id
//! through its owned transport. A selected proxy carries bare DNS payloads
//! through the node's datagram backend and does not fall through to direct I/O.
//!
//! `DLWDNSContext` is the shared result cache keyed by `cacheKey || host`:
//! entries expire at `now + clamp(ttl)` where `saveIp:` clamps to
//! `<60->60, 300-600->300, >600->600`, a stale window (`staleTTL`) still
//! serves while a refresh runs, and an expired entry is still handed out as
//! the timeout's merge candidate.
//!
//! The self-answering path fake-IP depends on is unchanged:
//! `dummyIpRecordForName:type:` builds a record for a name the engine answers
//! locally and `writePacket:ip:ttl:domain:` writes it out.
//!
//! Transports: UDP and TCP framing, DoT over TLS, DoH (h2 + h1), DoQ/DoH3
//! (`DLWDoqSocket`), DNSCrypt (`DLWDNSCryptSocket`). A truncated UDP answer
//! retries over TCP as retained RFC 7766 recovery. It is separate from the
//! binary's canFallbackTransport selector, whose base implementation is false.

use crate::dns::{self, RData, Response};
use crate::dns_server::{DnsServer, Kind};
use crate::doh;
use crate::fakeip::FakeIp;
use crate::tls;
use std::collections::HashMap;
use std::io::{self, Read, Write};
use std::net::{IpAddr, Ipv4Addr, Ipv6Addr, SocketAddr, TcpStream, ToSocketAddrs, UdpSocket};
use std::sync::atomic::{AtomicBool, AtomicU64, AtomicU8, Ordering};
use std::sync::{Arc, Mutex, RwLock};
use std::time::{Duration, Instant};

mod cancel;
mod native;
mod native_compat;
mod native_tcp;
mod query_clock;
mod refresh;
mod relay;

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
    /// `proxy-dns-server`: queried directly for names the proxy itself will
    /// dial — `queryWithHost:` options `0x10`/`0x18` ride this pool. It never
    /// joins the type-0 race: the binary holds no `dnsSockets` entry for it.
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
        // `addDNSAddress:to:type:3` — the direct pool marks `isDirect`.
        let servers = if pool == Pool::Direct {
            servers
                .into_iter()
                .map(|mut s| {
                    s.is_direct = true;
                    s
                })
                .collect()
        } else {
            servers
        };
        self.pools.insert(pool, servers);
    }

    pub fn push(&mut self, pool: Pool, mut server: DnsServer) {
        if pool == Pool::Direct {
            server.is_direct = true;
        }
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

    /// One pool's servers, in configured order — `assignServers` and the rest
    /// are addressed individually by the dispatch.
    pub fn servers_of(&self, pool: Pool) -> Vec<&DnsServer> {
        self.pools
            .get(&pool)
            .map(|s| s.iter().collect())
            .unwrap_or_default()
    }

    pub fn is_empty(&self) -> bool {
        self.order().is_empty()
    }
}

/// `DLWDNSResult`: the merged outcome of one query — a preferred address per
/// family, the ECH blob a type-65 answer carried, and the expiry/stale window
/// the shared context keeps for it.
#[derive(Clone, Debug, Default)]
pub struct DnsResult {
    /// The chosen A answer — `setIp4:` keeps one address, not a list.
    pub ip4: Option<Ipv4Addr>,
    /// The chosen AAAA answer — `setIp6:` likewise.
    pub ip6: Option<Ipv6Addr>,
    /// The `ech` svcparam a type-65 answer carried.
    pub ech: Option<Vec<u8>>,
    /// `now`-clock second the entry stops being fresh at (`expire`).
    pub expire: u64,
    /// Seconds past `expire` the entry may still serve (`staleTTL`).
    pub stale_ttl: u64,
}

impl DnsResult {
    /// `hasAny` — either family answered.
    pub fn has_any(&self) -> bool {
        self.ip4.is_some() || self.ip6.is_some()
    }

    pub fn has_ipv4(&self) -> bool {
        self.ip4.is_some()
    }

    pub fn has_ipv6(&self) -> bool {
        self.ip6.is_some()
    }

    /// `hasBoth` — both families answered.
    pub fn has_both(&self) -> bool {
        self.ip4.is_some() && self.ip6.is_some()
    }

    /// `hasEch` — a type-65 answer carried an ECH blob.
    pub fn has_ech(&self) -> bool {
        self.ech.as_ref().is_some_and(|e| !e.is_empty())
    }

    /// `preferredIpWithIPv6:` — the asked family first, the other as fallback.
    pub fn preferred_ip(&self, prefer_ipv6: bool) -> Option<IpAddr> {
        if prefer_ipv6 {
            self.ip6
                .map(IpAddr::V6)
                .or_else(|| self.ip4.map(IpAddr::V4))
        } else {
            self.ip4
                .map(IpAddr::V4)
                .or_else(|| self.ip6.map(IpAddr::V6))
        }
    }
}

/// `DLWDNSQuery`'s flag ivars folded into what a resolve call carries: the
/// delegate-derived `supports*` bits, `preferIPv6`, `echOnly`, `mdns`, and the
/// rule-manager's `allowPrivateIp`.
#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash)]
pub struct ResolveOptions {
    /// `preferIPv6` — AAAA completes the query early and wins `preferred_ip`.
    pub prefer_ipv6: bool,
    /// `supportsIPv4` — gates the completion matrix (the A question goes out
    /// for a host query regardless, exactly like `writeTo:`).
    pub supports_ipv4: bool,
    /// `supportsIPv6` — the AAAA question goes out under `otherId`.
    pub supports_ipv6: bool,
    /// `supportsIP4P` — v4-shaped v6 answers (the binary's `rdata[0..8] ==
    /// 0x120 && rdata[8..10] == 0` mark) count as the v6 side even without
    /// `supports_ipv6`.
    pub supports_ip4p: bool,
    /// `supportsHTTPS` — the query is a single type-65 (HTTPS/SVCB) question;
    /// `ipv4hint`/`ipv6hint`/`ech` feed the result the same way.
    pub supports_https: bool,
    /// `echOnly` — a result carrying only ECH still satisfies the query.
    pub ech_only: bool,
    /// `mdns` — the 1.5s deadline instead of the 2s one.
    pub mdns: bool,
    /// Options `0x10` — the `queryWithHost:` arm that fans out to
    /// `proxyDNSServers` when no pool is named; name-hosted stream servers
    /// are skipped under it (the proxy resolves names itself).
    pub proxy: bool,
    /// Options `0x01` — the shared context is not read: the query always
    /// re-asks (the binary's `(options & 1) == 0` gate on
    /// `resultForDomain:expired:stale:`).
    pub force_renew: bool,
    /// Options `0x02` — the caller asks for v6-preferred answers: the
    /// `[Host]` IP-record arm composes `preferIPv6` as
    /// `supportsIPv6 && (options>>1) | preferIPv6`; on a normal query the
    /// bit is inert (the query's family flags come from the delegate).
    pub want_ipv6: bool,
    /// Options `0x08` — the capability-gated family bit: at query build it
    /// sets `supportsIPv6` when the probe proved v6, `supportsIP4P`
    /// otherwise; with an empty server list it joins the `0x18` proxy
    /// fan-out *keeping* `needsResolve` servers (only `0x10` skips them),
    /// and its exhausted-pool fallback is a nil list — the type-0 walk.
    pub v6_gated: bool,
    /// Options `0x04` — the `resolve:` tail names `["$direct"]` when a
    /// direct pool exists, whatever the domain's route is.
    pub direct: bool,
    /// Options `0x20` — `["$direct"]` (and `system` under
    /// `dns-direct-system`) only when the domain's routing rule is direct.
    pub rule_direct: bool,
    /// Options `0x80` — the resolve names `["system"]` outright; under
    /// `queryWithHost:` it also supplies the default `["system"]` list when
    /// none was given.
    pub force_system: bool,
    /// `allowPrivateIp` — reserved answers from plain servers are accepted for
    /// non-local names (the rule-manager flag `isAllowedPrivateIp` reads).
    pub allow_private_ip: bool,
}

impl Default for ResolveOptions {
    fn default() -> Self {
        ResolveOptions {
            prefer_ipv6: false,
            supports_ipv4: true,
            supports_ipv6: true,
            supports_ip4p: false,
            supports_https: false,
            ech_only: false,
            mdns: false,
            proxy: false,
            force_renew: false,
            want_ipv6: false,
            v6_gated: false,
            direct: false,
            rule_direct: false,
            force_system: false,
            allow_private_ip: false,
        }
    }
}

/// `+[DLWDNSTunnel sharedInstance]` — the one resolver the dial paths
/// consult too. `-[DLWRelaySocket lookupHost:port:]` sends every
/// non-literal connect host through `lookup:options:`, so hop connects
/// take the configured DNS (and the `[Host]`/`resolve:`-layer consults
/// inside it), never the system resolver.
static SHARED_DIAL: std::sync::RwLock<Option<(Instant, Arc<SharedResolver>)>> =
    std::sync::RwLock::new(None);

/// Install the shared resolver, handing back the `Arc` for the consult —
/// hop connects and rule consults share the cache and pooled sockets
/// the way the binary's singleton does.
pub fn install_shared(resolver: Resolver) -> Arc<SharedResolver> {
    let resolver = Arc::new(SharedResolver::new(resolver));
    *SHARED_DIAL.write().expect("dns shared") = Some((Instant::now(), resolver.clone()));
    resolver
}

thread_local! {
    /// A `proxy=` DNS upstream can dial a named node while transport state is
    /// owned by the outer lookup. The synchronous bootstrap uses a cached
    /// node answer or the system fallback; it must not re-enter that mutex.
    static IN_DIAL_RESOLVE: std::cell::Cell<bool> = const { std::cell::Cell::new(false) };
}

/// Cover every shared transport owner, including inbound lookups, and restore
/// the previous scope on errors or unwind. A proxy DNS socket can otherwise
/// try to resolve its own node through the mutex it is already holding.
struct DialResolveScope(bool);

impl DialResolveScope {
    fn enter() -> Self {
        Self(IN_DIAL_RESOLVE.with(|flag| flag.replace(true)))
    }
}

impl Drop for DialResolveScope {
    fn drop(&mut self) {
        IN_DIAL_RESOLVE.with(|flag| flag.set(self.0));
    }
}

/// `-[DLWRelaySocket lookupHost:port:]`'s resolve arm, dial-side: an IP
/// literal short-circuits (`addressWithHost:port:`); a name goes to the
/// shared tunnel under the plain relay socket's `options=0x0A`
/// (`want_ipv6|v6_gated` — the `dnsRelay`/`ECH` arms belong to
/// DNS-over-proxy sockets); with no tunnel installed the system resolver
/// answers, the connect a nil lookup would have left to the socket
/// anyway. Addresses come back preferred-family first — the
/// `preferredIpWithIPv6:` pick — with the other family next for
/// `connectWithAddress4:address6:`'s race.
pub fn resolve_dial(host: &str, port: u16) -> io::Result<Vec<SocketAddr>> {
    if let Ok(ip) = host.parse::<IpAddr>() {
        return Ok(vec![SocketAddr::new(ip, port)]);
    }
    let shared = SHARED_DIAL.read().expect("dns shared").clone();
    if let Some((epoch, resolver)) = shared {
        if !IN_DIAL_RESOLVE.with(|flag| flag.get()) {
            let _scope = DialResolveScope::enter();
            return dial_addrs(&resolver, || epoch.elapsed().as_secs(), host, port);
        }
        // A cached node address needs no recursive transport access. Keep it
        // ahead of the existing system-bootstrap fallback for nested misses.
        if let Some(answer) = cached_dial_addrs(&resolver, epoch.elapsed().as_secs(), host, port) {
            return answer;
        }
    }
    (host, port).to_socket_addrs().map(|it| it.collect())
}

/// `connectWithAddress4:address6:` on the UDP/QUIC socket classes
/// (`DLWQuicSocket`, `GCDAsyncUdpSocket`'s `getAddress:fromAddresses:`) —
/// unlike the TCP race they connect only ONE family, and nothing flips
/// `isIPv4Preferred`/`isIPv4PreferredOverIPv6`, so the first IPv4 is the
/// pick whenever both families resolved, else the first IPv6. The DNS
/// `preferIPv6` order from `dial_addrs` does not apply here.
pub fn resolve_udp_dial(host: &str, port: u16) -> io::Result<SocketAddr> {
    let addrs = resolve_dial(host, port)?;
    pick_udp_addr(&addrs).ok_or_else(|| {
        io::Error::new(
            io::ErrorKind::NotFound,
            format!("{host} resolved to nothing"),
        )
    })
}

/// The `getAddress:fromAddresses:` pick — first IPv4 when present, else
/// the first address (the binary's enumeration keeps the family's first
/// entry, IPv4 winning ties under the never-flipped preferred flag).
fn pick_udp_addr(addrs: &[SocketAddr]) -> Option<SocketAddr> {
    addrs
        .iter()
        .find(|a| a.is_ipv4())
        .or_else(|| addrs.first())
        .copied()
}

/// The `options=0x0A` resolve the dial consult runs — `want_ipv6|v6_gated`
/// over the tunnel's own `preferIPv6`, answered preferred-family first
/// with the other family next (`connectWithAddress4:address6:`'s pair).
fn dial_addrs(
    resolver: &SharedResolver,
    now: impl Fn() -> u64,
    host: &str,
    port: u16,
) -> io::Result<Vec<SocketAddr>> {
    let lookup = resolver
        .lookup_with(host, || dial_options(resolver), now)
        .map_err(|e| io::Error::new(io::ErrorKind::NotFound, e))?;
    result_addrs(lookup.result, lookup.prefer_ipv6, host, port)
}

fn cached_dial_addrs(
    resolver: &SharedResolver,
    now: u64,
    host: &str,
    port: u16,
) -> Option<io::Result<Vec<SocketAddr>>> {
    let opts = dial_options(resolver);
    resolver
        .context
        .fresh(host, &opts, now)
        .map(|answer| result_addrs(answer, opts.prefer_ipv6, host, port))
}

fn dial_options(resolver: &SharedResolver) -> ResolveOptions {
    let mut opts = resolver.default_options();
    opts.want_ipv6 = true;
    opts.v6_gated = true;
    opts
}

fn result_addrs(
    ans: DnsResult,
    prefer: bool,
    host: &str,
    port: u16,
) -> io::Result<Vec<SocketAddr>> {
    let (first, second) = if prefer {
        (ans.ip6.map(IpAddr::V6), ans.ip4.map(IpAddr::V4))
    } else {
        (ans.ip4.map(IpAddr::V4), ans.ip6.map(IpAddr::V6))
    };
    let out: Vec<SocketAddr> = [first, second]
        .into_iter()
        .flatten()
        .map(|ip| SocketAddr::new(ip, port))
        .collect();
    if out.is_empty() {
        return Err(io::Error::new(
            io::ErrorKind::NotFound,
            format!("{host} resolved to nothing"),
        ));
    }
    Ok(out)
}

/// The `DLWInterfaceManager` fields `probeKeyWithHost:` reads — the OS-reported
/// interface tuple a probe verdict stays valid for. A name/index change or a
/// capability flip builds a different key and forces a re-probe.
#[derive(Clone, Debug, Default)]
pub struct IfaceState {
    /// `interfaceName` — the primary outbound interface's name.
    pub name: String,
    /// `interfaceIndex`.
    pub index: u32,
    /// `supportsIPv4` — the interface claims working v4.
    pub supports_ipv4: bool,
    /// `supportsIPv6` — the interface claims working v6 (not yet proven).
    pub supports_ipv6: bool,
    /// `isIPv6Enabled` — the OS-level v6-enabled flag.
    pub ipv6_enabled: bool,
}

/// `DLWDNSIPv6Probe` — the machine that turns an interface's *claimed* v6 into
/// the tunnel's *proven* `isIPv6Enabled`: an AAAA-only `DLWDNSQuery` for
/// `IPv6PoberServer` fanned out to the system servers, then a bare
/// `socket(AF_INET6)` `connect(addr,443)` under a 5-second `SO_SNDTIMEO`.
/// The verdict caches for 30 seconds under `probeKeyWithHost:`.
pub struct Ipv6Probe {
    /// `IPv6PoberServer` — the `ipv6-pober-server` config host. `parseGeneral`
    /// substitutes `gateway.icloud.com` when the key is absent or empty, so the
    /// binary's probe is always armed; the substitution lives at the config
    /// ingestion site (`with_ipv6_probe_server`), not in this struct.
    pub host: Option<String>,
    /// `cacheKey` — the probeKey the verdict was stored under.
    cache_key: String,
    /// `cacheResult`.
    cache_result: bool,
    /// `cacheValid` — set by `finishProbeWithKey:`, cleared on `cancel`.
    cache_valid: bool,
    /// `cacheExpireTime` — `now + 30` at finish.
    cache_expire: u64,
    /// `inFlightKey` — the key an unfinished probe is answering for.
    in_flight: String,
    /// `generation` — bumped per launched probe; stale finishes drop out.
    generation: u64,
    /// `activeQuery` presence — a probe is running.
    active: bool,
    /// The `socket/connect` syscall, injectable so tests can answer the
    /// connect leg without a real dual-stack route. `None` performs the real
    /// `TcpStream::connect_timeout([addr]:443, 5s)`.
    connect_hook: Option<Box<dyn FnMut(&Ipv6Addr) -> bool + Send>>,
}

impl Ipv6Probe {
    fn new() -> Ipv6Probe {
        Ipv6Probe {
            host: None,
            cache_key: String::new(),
            cache_result: false,
            cache_valid: false,
            cache_expire: 0,
            in_flight: String::new(),
            generation: 0,
            active: false,
            connect_hook: None,
        }
    }

    /// `probeKeyWithHost:` — `"{host}|{ifaceName}|{ifIndex}|{v4}|{v6}|{enabled}"`.
    fn key_for(host: &str, iface: &IfaceState) -> String {
        format!(
            "{}|{}|{}|{}|{}|{}",
            host,
            iface.name,
            iface.index,
            iface.supports_ipv4 as u8,
            iface.supports_ipv6 as u8,
            iface.ipv6_enabled as u8
        )
    }

    /// `isCurrentProbeWithKey:generation:` — the finish path's staleness gate.
    fn is_current(&self, key: &str, generation: u64) -> bool {
        self.generation == generation && self.in_flight == key
    }

    /// `cancelActiveQuery` + `cancel` — drop the running probe and its
    /// verdict; the next probe call starts clean.
    pub fn cancel(&mut self) {
        self.active = false;
        self.in_flight.clear();
    }
}

/// `dnsSockets[key]` — the live socket per upstream. The binary keys the
/// dictionary by server `uuid`; the configured address is the stable key
/// here. A pooled socket outlives one query the way `keepAlive` sockets do;
/// a failed relay waits for the next write to reconnect; other transports
/// retain their single-redial compatibility path. `Udp` carries its lazy TCP
/// fallback on the socket, the way
/// `DLWDNSPlainSocket` lazily creates a `DLWDotSocket`.
enum Pooled {
    Udp {
        sock: UdpSocket,
        /// The lazy `writeFallbackDNSData:` transport — a TCP stream the
        /// socket keeps once a TC answer or send failure creates it.
        fallback: Option<native_tcp::TcpChannel>,
    },
    /// `DLWDotSocket` cleartext arm.
    Tcp(native_tcp::TcpChannel),
    /// `DLWDotSocket` TLS arm, and `DLWDohSocket` when the negotiated ALPN
    /// was `http/1.1` — h2 sessions are per-exchange state and stay fresh.
    Tls(tls::TlsStream),
    /// `DLWMDNSSocket` — the `mdns`/`syslib` server's socket: bound but
    /// never `connect`ed, because a multicast answer comes back from the
    /// responder's own address, not the group's.
    Mdns(UdpSocket),
    /// `DLWDoqSocket` — one QUIC connection, streams per query.
    Doq(crate::doq::Socket),
    /// `DLWDNSCryptSocket` — certificate and session keys outlive a query.
    Dnscrypt(crate::dnscrypt::Socket),
    /// `DLWDobSocket` — the `proxy=` socket: a `backendWithServer:group:`
    /// chain (the delegate's `isPreTLSBackendRequired` forces the inner
    /// TLS wrap) carries DoT-framed DNS to the resolver through the proxy.
    /// The stream the chain emits is already the TLS session, so the
    /// pooled arm speaks the same `[len][msg]` framing `Pooled::Tls` does.
    Dob(Box<dyn crate::io_util::Stream>),
    /// DLWDNSPlainSocket's selected DLWRelaySocket. Its backend handles
    /// the node's UDP/UDP-over-stream framing and keeps the association alive.
    Relay(Box<dyn crate::backend::Datagrams>),
}

/// `DLWDohSocket`'s h3-upgrade bookkeeping for one server: `live` is the
/// `alt-svc`-spawned `DLWDoqSocket` child having connected
/// (`didConnectToServer:` → `flags |= 0x80`, after which `shouldUseHTTP3`
/// prefers it), and `dead` is the `dnsSocketDidClose:` `0x100` — a failed
/// channel suppresses h3 until the channel itself is re-dialed. The sync
/// fold coalesces spawn+handshake into the next query: `live` means "the
/// `#h3` channel gets the next write".
#[derive(Default)]
struct H3Upgrade {
    live: bool,
    dead: bool,
}

/// A resolver: the pools it may ask, the shared `DLWDNSContext` result cache,
/// the wire-id counter `DLWDNSQuery` draws from, and per-upstream socket state.
pub struct Resolver {
    upstreams: Upstreams,
    /// `DLWDNSContext.cacheMap` — merged results keyed by `cacheKey || host`.
    context: Arc<ResolverContext>,
    /// `dnsSockets` — one live socket per upstream address, reused across
    /// queries and re-dialed in place on failure.
    sockets: HashMap<String, Pooled>,
    /// One lazily allocated datagram buffer for the native driver; no
    /// per-upstream receive buffers or repeated 64 KiB initialization.
    native_receive: Vec<u8>,
    /// Reused by native waits and by a relay's idle-association liveness check.
    native_poll: Vec<crate::poller::PollFd>,
    /// `dword_100801528` — the id counter stepping +2 per query; a host
    /// query's `queryId` is `counter+1` (odd) and `otherId` `counter+2` (even).
    query_counter: u16,
    /// The engine's fake-IP pool: a reserved answer on a plain server is
    /// replaced with a pool address for a non-local name —
    /// `dummyIpRecordForName:` — and that answer is marked rather than saved
    /// into the context. Without a pool the reserved record is dropped.
    fake_ip: Option<FakeIp>,
    timeout: Duration,
    /// The current owned query's stop signal. Native waits include its wake
    /// socket; legacy drivers check it at their completion boundary.
    active_cancel: Option<cancel::Cancel>,
    /// The public roots a DoT server is verified against, built only when an
    /// upstream can need it: Mozilla's bundle, which travels with the binary
    /// rather than depending on each platform's store.
    roots: Option<Arc<rustls::RootCertStore>>,
    /// `DLWInterfaceManager`'s tuple — what the probe key and the
    /// `updateIPv6Preference` tree read as the interface's claims.
    pub iface: IfaceState,
    /// `DLWDNSTunnel.supportsIPv6` — the claim a failed probe clears with
    /// `setSupportsIPv6:0`. Starts from the interface claim.
    pub tunnel_supports_ipv6: bool,
    /// `DLWDNSTunnel.isIPv6Enabled` — the probe's verdict: v6 is proven
    /// working (AAAA resolved *and* `[v6]:443` connected). A want-AAAA query
    /// is native `supportsIPv6` only while this holds; otherwise it degrades
    /// to `supportsIP4P` exactly like `queryWithHost:`.
    pub ipv6_enabled: bool,
    /// `DLWRuleManager.isDNSDirectSystem` — the `dns-direct-system` config:
    /// the `resolve:` tail names `["system"]` when no pool was chosen.
    pub dns_direct_system: bool,
    /// The `serverWithName:` registry `DLWDNSRulePolicy.lookup` consults:
    /// policy name → proxy-server host. `isProxyOverHost` reads it — a
    /// `proxy=` DNS server refuses the policy's own hostname.
    pub proxy_servers: std::collections::HashMap<String, String>,
    /// `-[DLWDNSRulePolicy server]` material — server name → the resolved
    /// `forwardAllowingMux:` hop list (`hops[0]` the exit, `hops[1..]` the
    /// forwards) a `proxy=` DNS server's `DLWDobSocket` dials through. A
    /// name absent here resolves to no server: the socket closes
    /// "proxy unavailable".
    pub proxy_paths: std::collections::HashMap<String, Arc<[crate::backend::Server]>>,
    /// `DLWDohSocket`'s h3-upgrade state keyed by `dnsServer.address()`: an
    /// `alt-svc` `h3` advertisement sets `learned` (the binary spawns the
    /// `DLWDoqSocket` child there), the child's handshake makes it `live`
    /// (`flags |= 0x80`), and a dead channel sets `dead` (`flags |= 0x100`)
    /// until the TCP channel itself is re-dialed.
    h3_upgrade: std::collections::HashMap<String, H3Upgrade>,
    /// `DLWDNSIPv6Probe` — the probe machine (cache, in-flight, generation).
    pub probe: Ipv6Probe,
    /// `allowDNSProbe` — `[General] allow-dns-probe`, default off: a freshly
    /// connected socket first carries an A query for `IPv6PoberServer`, and a
    /// socket the probe cannot ride is marked failed before it serves a real
    /// query.
    pub allow_dns_probe: bool,
    /// The shared `DLWRuleManager` fold: `resolve:options:` reads
    /// `lookupAddrressWithDomain:` off the live singleton between the cache
    /// miss and `queryWithHost:`. Held by `Arc` the way the singleton is —
    /// the packet path and the consult share the same table.
    pub rules: Option<std::sync::Arc<crate::rules::Rules>>,
}

/// Cache reads and preference snapshots must not wait for a socket exchange.
/// There is one result map: the shared facade and the transport owner both
/// retain this context, instead of copying it after every query.
struct ResolverContext {
    entries: RwLock<HashMap<String, DnsResult>>,
    /// One snapshot of delegate family flags and preference (initWithDelegate:
    /// host:0x1000a3410), readable without waiting for transport ownership.
    defaults: AtomicU8,
    low_power_mode: AtomicBool,
    wake_until: AtomicU64,
}

impl Default for ResolverContext {
    fn default() -> Self {
        Self {
            entries: RwLock::default(),
            defaults: AtomicU8::new(DEFAULT_IPV4 | DEFAULT_IPV6),
            low_power_mode: AtomicBool::new(true),
            wake_until: AtomicU64::new(0),
        }
    }
}

struct CachedLookup {
    result: DnsResult,
    refresh: bool,
}

const DEFAULT_IPV4: u8 = 1;
const DEFAULT_IPV6: u8 = 2;
const DEFAULT_PREFER_IPV6: u8 = 4;

impl ResolverContext {
    fn default_options(&self) -> ResolveOptions {
        let defaults = self.defaults.load(Ordering::Relaxed);
        ResolveOptions {
            prefer_ipv6: defaults & DEFAULT_PREFER_IPV6 != 0,
            supports_ipv4: defaults & DEFAULT_IPV4 != 0,
            supports_ipv6: defaults & DEFAULT_IPV6 != 0,
            ..ResolveOptions::default()
        }
    }

    fn fresh(&self, host: &str, opts: &ResolveOptions, now: u64) -> Option<DnsResult> {
        let host = host.trim_end_matches('.');
        // These forms precede the cache in resolve_walk. Keep their special
        // handling, and never turn force-renew into a cache hit.
        if opts.force_renew
            || host.is_empty()
            || is_local_fqdn(host)
            || decode_in_addr_arpa(host).is_some()
        {
            return None;
        }
        let key = if host.bytes().any(|b| b.is_ascii_uppercase()) {
            std::borrow::Cow::Owned(host.to_ascii_lowercase())
        } else {
            std::borrow::Cow::Borrowed(host)
        };
        let cache = self.entries.read().expect("dns cache");
        let hit = cache.get(key.as_ref())?;
        (hit.has_any() && hit.expire >= now && !(opts.supports_https && !hit.has_ech()))
            .then(|| hit.clone())
    }

    fn wake_active(&self, now: u64) -> bool {
        let until = self.wake_until.load(Ordering::Relaxed);
        self.low_power_mode.load(Ordering::Relaxed) && until != 0 && now <= until
    }

    fn cached_lookup(&self, host: &str, opts: &ResolveOptions, now: u64) -> Option<CachedLookup> {
        let host = host.trim_end_matches('.');
        if opts.force_renew
            || host.is_empty()
            || is_local_fqdn(host)
            || decode_in_addr_arpa(host).is_some()
        {
            return None;
        }
        let key = if host.bytes().any(|b| b.is_ascii_uppercase()) {
            std::borrow::Cow::Owned(host.to_ascii_lowercase())
        } else {
            std::borrow::Cow::Borrowed(host)
        };
        let wake = self.wake_active(now);
        let no_refresh = |hit: &DnsResult| {
            let stale =
                wake && hit.stale_ttl > 0 && now <= hit.expire.saturating_add(hit.stale_ttl);
            (hit.expire >= now || stale)
                && (!opts.supports_https || hit.has_ech() || (wake && hit.stale_ttl > 0))
        };
        {
            let cache = self.entries.read().expect("dns cache");
            let hit = cache.get(key.as_ref())?;
            // resolveECH:options:callbackQueue:block: (0x1000e0334)
            // accepts only a fresh nonempty ECH cache entry, even when
            // that entry has no addresses. Missing/expired ECH is queried.
            if opts.ech_only {
                return (hit.has_ech() && hit.expire >= now).then(|| CachedLookup {
                    result: hit.clone(),
                    refresh: false,
                });
            }
            if !hit.has_any() {
                return None;
            }
            if no_refresh(hit) {
                return Some(CachedLookup {
                    result: hit.clone(),
                    refresh: false,
                });
            }
        }
        let mut cache = self.entries.write().expect("dns cache");
        let hit = cache.get_mut(key.as_ref())?;
        if !hit.has_any() {
            return None;
        }
        if no_refresh(hit) {
            return Some(CachedLookup {
                result: hit.clone(),
                refresh: false,
            });
        }
        // 0x1001c336c grants a two-second reprieve while refresh is pending.
        if hit.expire < now {
            hit.expire = now.saturating_add(2);
        }
        Some(CachedLookup {
            result: hit.clone(),
            refresh: true,
        })
    }
}

/// The shared dial/consult facade. Fresh cache hits take only the short cache
/// read lock. Misses still serialize transport state (pooled sockets, query
/// IDs and retries); admitted native queries fan out and cache refresh has a
/// coalescing worker. Independent concurrent query ownership remains work.
pub struct SharedResolver {
    resolver: Arc<Mutex<Resolver>>,
    context: Arc<ResolverContext>,
    refresh: Mutex<Option<refresh::Worker>>,
}

pub struct LookupResult {
    result: DnsResult,
    prefer_ipv6: bool,
}

impl LookupResult {
    pub fn has_any(&self) -> bool {
        self.result.has_any()
    }

    pub fn preferred_ip(&self) -> Option<IpAddr> {
        self.result.preferred_ip(self.prefer_ipv6)
    }
}

impl SharedResolver {
    pub fn new(resolver: Resolver) -> Self {
        Self {
            context: Arc::clone(&resolver.context),
            resolver: Arc::new(Mutex::new(resolver)),
            refresh: Mutex::new(None),
        }
    }

    pub fn default_options(&self) -> ResolveOptions {
        self.context.default_options()
    }

    pub fn prefer_ipv6(&self) -> bool {
        self.context.defaults.load(Ordering::Relaxed) & DEFAULT_PREFER_IPV6 != 0
    }

    fn schedule_refresh(&self, host: &str, opts: ResolveOptions, now: u64) {
        let mut worker = self.refresh.lock().unwrap();
        if worker.as_ref().is_some_and(|w| w.stopped()) {
            worker.take();
        }
        if worker.is_none() {
            match refresh::Worker::start(Arc::clone(&self.resolver)) {
                Ok(started) => *worker = Some(started),
                Err(error) => {
                    eprintln!("dns refresh worker: {error}");
                    return;
                }
            }
        }
        if !worker.as_ref().unwrap().enqueue(host, opts, now) {
            eprintln!("dns refresh worker stopped before accepting {host}");
        }
    }

    pub fn dispatch_packet(
        &self,
        packet: &[u8],
        pool: &mut FakeIp,
        rules: Option<&crate::rules::Rules>,
        now: u64,
    ) -> PacketVerdict {
        let mut resolver = self.resolver.lock().expect("dns resolver");
        let _scope = DialResolveScope::enter();
        resolver.dispatch_packet(packet, pool, rules, now)
    }

    pub fn resolve(
        &self,
        host: &str,
        opts: &ResolveOptions,
        now: u64,
    ) -> Result<DnsResult, String> {
        let started = Instant::now();
        self.lookup_with(
            host,
            || *opts,
            || now.saturating_add(started.elapsed().as_secs()),
        )
        .map(|lookup| lookup.result)
    }

    pub fn lookup(&self, host: &str, clock: impl Fn() -> u64) -> Result<LookupResult, String> {
        self.lookup_with(host, || self.default_options(), clock)
    }

    pub(crate) fn lookup_with(
        &self,
        host: &str,
        options: impl Fn() -> ResolveOptions,
        clock: impl Fn() -> u64,
    ) -> Result<LookupResult, String> {
        // PacketTunnel resolve:options:callbackQueue:block: (0x1000e0fbc)
        // invokes a cached completion before starting a network refresh.
        let opts = options();
        let now = clock();
        if let Some(hit) = self.context.cached_lookup(host, &opts, now) {
            if hit.refresh {
                self.schedule_refresh(host, opts, now);
            }
            return Ok(LookupResult {
                result: hit.result,
                prefer_ipv6: opts.prefer_ipv6,
            });
        }
        let mut resolver = self
            .resolver
            .lock()
            .map_err(|_| "DNS resolver lock poisoned".to_string())?;
        let _scope = DialResolveScope::enter();
        // Waiting for another transport exchange must not age the timestamp
        // used to save this answer, or freeze a default family preference.
        let opts = options();
        let result = resolver.resolve(host, &opts, clock())?;
        Ok(LookupResult {
            result,
            prefer_ipv6: opts.prefer_ipv6,
        })
    }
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
            context: Arc::new(ResolverContext::default()),
            sockets: HashMap::new(),
            native_receive: Vec::new(),
            native_poll: Vec::new(),
            query_counter: 0,
            fake_ip: None,
            timeout: Duration::from_secs(5),
            active_cancel: None,
            roots,
            // `DLWInterfaceManager` reports a dual-stack-capable interface
            // until a caller narrows it; the probe verdict itself starts at
            // `isIPv6Enabled == 0` — unproven, exactly like the binary.
            iface: IfaceState {
                name: String::new(),
                index: 0,
                supports_ipv4: true,
                supports_ipv6: true,
                ipv6_enabled: true,
            },
            tunnel_supports_ipv6: true,
            ipv6_enabled: false,
            dns_direct_system: false,
            proxy_servers: std::collections::HashMap::new(),
            proxy_paths: std::collections::HashMap::new(),
            h3_upgrade: std::collections::HashMap::new(),
            rules: None,
            probe: Ipv6Probe::new(),
            allow_dns_probe: false,
        }
    }

    /// `ipv6-pober-server` — the host the IPv6 probe resolves to prove a
    /// working v6 route. `parseGeneral`'s arm only fires on a nonempty value,
    /// so an empty argument leaves whatever was set — the caller substitutes
    /// the `gateway.icloud.com` factory default.
    pub fn with_ipv6_probe_server(mut self, host: impl Into<String>) -> Resolver {
        let host = host.into();
        if !host.is_empty() {
            self.probe.host = Some(host);
        }
        self
    }

    /// `dns-direct-system` — `DLWRuleManager.isDNSDirectSystem`.
    pub fn with_dns_direct_system(mut self, on: bool) -> Resolver {
        self.dns_direct_system = on;
        self
    }

    /// `allow-dns-probe` — `DLWRuleManager.allowDNSProbe`.
    pub fn with_allow_dns_probe(mut self, on: bool) -> Resolver {
        self.allow_dns_probe = on;
        self
    }

    /// The `serverWithName:` registry — policy name → proxy-server host —
    /// for `isProxyOverHost`.
    /// The `[Host]`/`[General]` table `resolve:` consults — the shared
    /// `DLWRuleManager` snapshot.
    pub fn with_rules(mut self, rules: std::sync::Arc<crate::rules::Rules>) -> Resolver {
        self.context
            .low_power_mode
            .store(rules.low_power_mode, Ordering::Relaxed);
        self.rules = Some(rules);
        self
    }

    pub fn with_proxy_servers(
        mut self,
        servers: std::collections::HashMap<String, String>,
    ) -> Resolver {
        self.proxy_servers = servers
            .into_iter()
            .map(|(name, host)| (name.to_uppercase(), host))
            .collect();
        self
    }

    /// The resolved hop lists `DLWDNSRulePolicy.server` stands behind a
    /// `proxy=` policy — `Config::chain_path` output keyed by server name.
    pub fn with_proxy_paths(
        self,
        paths: std::collections::HashMap<String, Vec<crate::backend::Server>>,
    ) -> Resolver {
        self.with_shared_proxy_paths(
            paths
                .into_iter()
                .map(|(name, path)| (name, Arc::from(path)))
                .collect(),
        )
    }

    pub fn with_shared_proxy_paths(
        mut self,
        paths: std::collections::HashMap<String, Arc<[crate::backend::Server]>>,
    ) -> Resolver {
        let paths: std::collections::HashMap<_, _> = paths
            .into_iter()
            .map(|(name, path)| (name.to_uppercase(), path))
            .collect();
        for (name, path) in &paths {
            if let Some(node) = path.first() {
                self.proxy_servers
                    .entry(name.clone())
                    .or_insert_with(|| node.host.clone());
            }
        }
        self.proxy_paths = paths;
        self
    }

    /// hasNewProxy re-evaluates the selected policy, including group choices.
    /// A known but unavailable path is an error, never permission to dial direct.
    fn effective_proxy(&self, server: &DnsServer) -> Option<String> {
        if server.is_direct || server.is_mdns {
            return None;
        }
        let policy = server.proxy()?;
        if policy.is_empty() {
            return None;
        }
        // initWithPolicy: latches TAILSCALE before the group lookup.
        if policy.eq_ignore_ascii_case("TAILSCALE") {
            return Some("TAILSCALE".into());
        }
        let (name, _) = self.rules_ref().resolve_policy(policy);
        let name = name.to_uppercase();
        if name == "DIRECT" || name == "REJECT" || name.starts_with("REJECT-") {
            return None;
        }
        if name == "TAILSCALE"
            || self.proxy_paths.contains_key(&name)
            || self.proxy_servers.contains_key(&name)
        {
            Some(name)
        } else if self.proxy_paths.contains_key("PROXY") || self.proxy_servers.contains_key("PROXY")
        {
            // serverWithName:group: falls back to the selected/current node.
            Some("PROXY".into())
        } else {
            None
        }
    }

    fn proxy_path(&self, server: &DnsServer) -> io::Result<Option<Arc<[crate::backend::Server]>>> {
        let Some(name) = self.effective_proxy(server) else {
            return Ok(None);
        };
        self.proxy_paths
            .get(&name)
            .cloned()
            .map(Some)
            .ok_or_else(|| {
                io::Error::new(
                    io::ErrorKind::NotConnected,
                    format!("DNS proxy policy {name} is unavailable"),
                )
            })
    }

    fn proxy_over_host(&self, server: &DnsServer, host: &str) -> bool {
        self.effective_proxy(server).is_some_and(|name| {
            self.proxy_paths
                .get(&name)
                .and_then(|hops| hops.first())
                .map(|node| node.host.as_str())
                .or_else(|| self.proxy_servers.get(&name).map(String::as_str))
                .is_some_and(|node| node == host)
        })
    }

    fn dial_plain_via_proxy(&self, server: &DnsServer) -> io::Result<Option<Pooled>> {
        let Some(hops) = self.proxy_path(server)? else {
            return Ok(None);
        };
        let _scope = DialResolveScope::enter();
        let reg = crate::backend::Registry::builtin();
        let refs: Vec<_> = hops.iter().collect();
        let backend = reg.build_named_chain(&refs, 0).map_err(io::Error::other)?;
        let atyp = if server.host.parse::<Ipv4Addr>().is_ok() {
            1
        } else if server.host.parse::<Ipv6Addr>().is_ok() {
            4
        } else {
            3
        };
        backend
            .dial_udp(&server.host, server.port, atyp, false)
            .map(|channel| Some(Pooled::Relay(channel)))
    }

    fn dial_query_socket(&self, server: &DnsServer) -> io::Result<Pooled> {
        if server.kind == Kind::Udp && !server.is_dot() && !server.is_mdns {
            if let Some(relay) = self.dial_plain_via_proxy(server)? {
                return Ok(relay);
            }
        }
        native_compat::dial(server, self.timeout)
    }

    /// The `ResolveOptions` a caller gets when it does not name a preference —
    /// `queryWithHost:`'s caller-independent defaults carrying the tunnel's
    /// `supportsIPv4`, `supportsIPv6`, and `preferIPv6`.
    pub fn default_options(&self) -> ResolveOptions {
        self.context.default_options()
    }

    pub fn prefer_ipv6(&self) -> bool {
        self.context.defaults.load(Ordering::Relaxed) & DEFAULT_PREFER_IPV6 != 0
    }

    pub fn set_prefer_ipv6(&mut self, on: bool) {
        if on {
            self.context
                .defaults
                .fetch_or(DEFAULT_PREFER_IPV6, Ordering::Relaxed);
        } else {
            self.context
                .defaults
                .fetch_and(!DEFAULT_PREFER_IPV6, Ordering::Relaxed);
        }
    }

    fn publish_family_options(&self) {
        let families = if self.iface.supports_ipv4 {
            DEFAULT_IPV4
        } else {
            0
        } | if self.tunnel_supports_ipv6 {
            DEFAULT_IPV6
        } else {
            0
        };
        self.context
            .defaults
            .fetch_update(Ordering::Relaxed, Ordering::Relaxed, |current| {
                Some((current & DEFAULT_PREFER_IPV6) | families)
            })
            .unwrap();
    }

    pub fn with_timeout(mut self, timeout: Duration) -> Resolver {
        self.timeout = timeout;
        self
    }

    /// Hand the resolver the fake-IP pool `dummyIpRecordForName:` draws from —
    /// the entry's pool, which is the same object `dummy_answer` uses.
    pub fn with_fake_ip(mut self, pool: FakeIp) -> Resolver {
        self.fake_ip = Some(pool);
        self
    }

    /// Entries the shared context currently holds.
    pub fn cached(&self) -> usize {
        self.context.entries.read().expect("dns cache").len()
    }

    /// The id pair a host query draws: `queryId` odd, `otherId = queryId+1`
    /// even. The counter wraps at 65534 the way the atomic does.
    fn next_ids(&mut self) -> (u16, u16) {
        self.query_counter = self.query_counter.wrapping_add(2);
        if self.query_counter >= 65534 {
            self.query_counter = 2;
        }
        (
            self.query_counter | 1,
            (self.query_counter | 1).wrapping_add(1),
        )
    }

    /// The fan-out set `writeDNSQuery:type:0` ("any") walks: `dnsSockets`
    /// minus `assignServers`. The binary registers assigned *and* system
    /// servers in `assignServers`, so the open race is every configured
    /// pool except `Pool::Assign`, less the `is_system`-marked entries.
    fn eligible(&self) -> Vec<&DnsServer> {
        Pool::ORDER
            .iter()
            .filter(|p| **p != Pool::Assign)
            .flat_map(|p| self.upstreams.servers_of(*p))
            .filter(|s| !s.is_system)
            .collect()
    }

    /// `DLWRuleManager sharedInstance` — the manager the answer path reads
    /// even when the caller never installed one: absent, the zero-config
    /// singleton (defaults apply — `lowPowerMode` starts on).
    fn rules_ref(&self) -> &crate::rules::Rules {
        self.rules.as_deref().unwrap_or_else(|| {
            static DEFAULT: std::sync::OnceLock<crate::rules::Rules> = std::sync::OnceLock::new();
            DEFAULT.get_or_init(crate::rules::Rules::default)
        })
    }

    /// `markLowPowerWake` — the packet provider's `wake` marks a 60-second
    /// window; `isLowPowerWakeActive` gates `resultForDomain:`'s stale arm.
    /// A `lowPowerMode`-off ruleset never wakes.
    pub fn mark_low_power_wake(&mut self, now: u64) {
        if self.rules_ref().low_power_mode {
            self.context
                .wake_until
                .store(now.saturating_add(60), Ordering::Relaxed);
        }
    }

    pub fn low_power_wake_until(&self) -> u64 {
        self.context.wake_until.load(Ordering::Relaxed)
    }

    /// `isLowPowerWakeActive` — the wake window with the mode gate.
    fn low_power_wake_active(&self, now: u64) -> bool {
        self.context.wake_active(now)
    }

    /// `updateInterfaceWithPath:` — the `DLWNetworkPath` fold: the probe-key
    /// tuple plus the composed `supportsIPv4`/`supportsIPv6`/`isIPv6Enabled`
    /// flags `updateIPv6Preference` reads. `dns4` is the path's IPv4-resolver
    /// count; `ipv6_enable`/`allow_ipv6_only` are the rule manager's.
    #[allow(clippy::too_many_arguments)]
    pub fn update_interface(
        &mut self,
        name: String,
        index: u32,
        path_v4: bool,
        path_v6: bool,
        dns4: usize,
        ipv6_enable: bool,
        allow_ipv6_only: bool,
    ) {
        self.iface.name = name;
        self.iface.index = index;
        // `supportsIPv4` — the path's claim, except a v6-capable path with no
        // IPv4 resolver reports 0 under `ipv6-only-if-no-ipv4-dns`.
        self.iface.supports_ipv4 = path_v4 && !(dns4 == 0 && path_v6 && allow_ipv6_only);
        // `supportsIPv6` — the `ipv6` opt-in narrows the claim to the path's;
        // without it the manager claims v6 only when v4 is absent.
        self.iface.supports_ipv6 = if ipv6_enable { path_v6 } else { !path_v4 };
        // `isIPv6Enabled` — the path's own v6 flag, unchanged.
        self.iface.ipv6_enabled = path_v6;
        // The tunnel's own `supportsIPv6` claim — what `updateIPv6Preference`
        // actually reads — follows the composed interface value.
        self.tunnel_supports_ipv6 = self.iface.supports_ipv6;
        self.publish_family_options();
    }

    /// `updateIPv6Preference` — the tree the binary runs on interface/config
    /// events. Sync fold: `testIPv6Enabled`'s probe runs inline and the
    /// completion applies immediately — `enabled → setIsIPv6Enabled:1`,
    /// `!enabled → setSupportsIPv6:0`. Call it on construction and whenever
    /// the interface tuple changes; `resolve` re-fires it lazily when a
    /// want-AAAA query meets an expired probe cache.
    pub fn update_ipv6_preference(&mut self, now: u64) {
        if self.iface.supports_ipv4 || !self.ipv6_enabled {
            if self.tunnel_supports_ipv6 || self.ipv6_enabled {
                // `testIPv6Enabled` → probe → completion.
                if self.probe_ipv6(now) {
                    self.ipv6_enabled = true;
                } else {
                    self.tunnel_supports_ipv6 = false;
                }
            } else {
                self.probe.cancel();
                self.set_prefer_ipv6(false);
            }
        } else {
            // No v4 claim and v6 already proven — the v6-only path.
            self.probe.cancel();
            self.set_prefer_ipv6(true);
        }
        self.publish_family_options();
    }

    /// `probeWithSystemServers:dnsSockets:completion:` folded: cache check →
    /// AAAA-only fan-out → `connectToIPv6Address:` → `finishProbeWithKey:`.
    /// The in-flight dedup has no synchronous analogue — one probe runs at a
    /// time and its completion list is the caller itself.
    fn probe_ipv6(&mut self, now: u64) -> bool {
        let Some(host) = self.probe.host.clone().filter(|h| !h.is_empty()) else {
            return false; // empty IPv6PoberServer → completion(0)
        };
        let key = Ipv6Probe::key_for(&host, &self.iface);
        if self.probe.cache_valid && self.probe.cache_key == key && now < self.probe.cache_expire {
            return self.probe.cache_result; // "dns tunnel test ipv6 cache hit"
        }
        self.probe.cancel(); // cancelActiveQuery + drain
        self.probe.in_flight = key.clone();
        self.probe.generation += 1;
        self.probe.active = true;
        let generation = self.probe.generation;
        // `supportsIPv4=0, supportsIPv6=1` — the probe's own query trusts
        // native v6; it is what proves the flag.
        let enabled = match self.resolve_probe_aaaa(&host) {
            Some(v6) => self.probe_connect(&v6),
            None => false,
        };
        self.finish_probe(&key, generation, enabled, now);
        enabled
    }

    /// `finishProbeWithKey:generation:enabled:` — the generation+key gate,
    /// the 30-second cache stamp, and the completion drain.
    fn finish_probe(&mut self, key: &str, generation: u64, enabled: bool, now: u64) {
        if !self.probe.is_current(key, generation) {
            return;
        }
        self.probe.active = false;
        self.probe.in_flight.clear();
        self.probe.cache_key = key.to_string();
        self.probe.cache_valid = true;
        self.probe.cache_result = enabled;
        self.probe.cache_expire = now + 30;
    }

    /// The probe's AAAA leg: `query.aaaaData` written to every socket in the
    /// system set — here, the same `eligible()` plan `resolve` walks, because
    /// the probe rides the tunnel's own upstreams. First usable v6 answer
    /// wins; the plain-server reserved filter still applies.
    fn resolve_probe_aaaa(&mut self, host: &str) -> Option<Ipv6Addr> {
        let (_, other_id) = self.next_ids();
        let deadline = Instant::now() + Duration::from_secs(2);
        for server in self.eligible().into_iter().cloned().collect::<Vec<_>>() {
            if Instant::now() >= deadline {
                break;
            }
            let Ok(query) = dns::query(other_id, host, dns::TYPE_AAAA) else {
                continue;
            };
            let Ok(resp) = self.exchange_wire(&server, &query, other_id, 2, deadline) else {
                continue;
            };
            let plain = matches!(server.kind, Kind::Udp | Kind::Tcp);
            for an in &resp.answers {
                let RData::Aaaa(a) = &an.rdata else { continue };
                if a.is_unspecified() {
                    continue;
                }
                if plain && is_reserved_ip(IpAddr::V6(*a)) && !is_local_fqdn(host) {
                    continue;
                }
                return Some(*a);
            }
        }
        None
    }

    /// `connectToIPv6Address:` — `socket(AF_INET6, SOCK_STREAM)`, a 5-second
    /// `SO_SNDTIMEO` (`timeval{5,0}` at `0x10055FDD0`), `connect(addr:443)`.
    /// The hook replaces only the syscall so tests answer it deterministically.
    fn probe_connect(&mut self, addr: &Ipv6Addr) -> bool {
        if let Some(hook) = &mut self.probe.connect_hook {
            return hook(addr);
        }
        TcpStream::connect_timeout(
            &SocketAddr::new(IpAddr::V6(*addr), 443),
            Duration::from_secs(5),
        )
        .is_ok()
    }

    /// Ask for a name — `sendDNSQuery:servers:nil`, the type-0 race over
    /// every pooled socket but the assign pool. Native UDP/TCP sends AAAA
    /// before A without waiting between questions or servers. Opaque mixed
    /// plans still use the compatibility driver until their I/O is pollable.
    ///
    /// Returns the merged `DLWDNSResult`: `preferred_ip(prefer_ipv6)` picks
    /// the address a caller dials.
    pub fn resolve(
        &mut self,
        host: &str,
        opts: &ResolveOptions,
        now: u64,
    ) -> Result<DnsResult, String> {
        self.resolve_entry(host, None, None, opts, now)
    }

    fn resolve_cancellable(
        &mut self,
        host: &str,
        opts: &ResolveOptions,
        now: u64,
        cancel: &cancel::Cancel,
    ) -> Result<DnsResult, String> {
        let previous = self.active_cancel.replace(cancel.clone());
        let result = self.resolve(host, opts, now);
        self.active_cancel = previous;
        result
    }

    fn check_cancelled(&self) -> Result<(), String> {
        if self.active_cancel.as_ref().is_some_and(|c| c.stopped()) {
            Err("DNS query cancelled".into())
        } else {
            Ok(())
        }
    }

    /// `resolve:options:` — `resolve_routed` with the `[Host]` consult
    /// armed. `queryWithHost:` never re-enters it.
    fn resolve_entry(
        &mut self,
        host: &str,
        servers: Option<&[&str]>,
        cache_key: Option<&str>,
        opts: &ResolveOptions,
        now: u64,
    ) -> Result<DnsResult, String> {
        self.resolve_walk(host, servers, cache_key, opts, now, true)
    }

    /// The `resolve:`-layer `[Host]` consult — `lookupAddrressWithDomain:`
    /// after the cache read. `isIP` synthesizes the result; `isPtr` re-keys
    /// and resolves the substitute; `isServer` dispatches the asked name to
    /// the record's server list; a bare value names one upstream socket; a
    /// missing script completes empty (LABEL_19, state 7).
    fn host_record_arm(
        &mut self,
        host: &str,
        opts: &ResolveOptions,
        now: u64,
    ) -> Option<Result<DnsResult, String>> {
        let rec = self
            .rules
            .as_ref()
            .and_then(|r| r.host_record(host.trim_end_matches('.')))
            .cloned()?;
        let verdict = if rec.is_ptr() {
            let sub = rec.query_value().to_string();
            let key2 = rec.query_cache_key_for_host(host).to_string();
            if !rec.has_assigned_dns_servers() && is_local_fqdn(&sub) {
                resolve_local(&sub, dns::TYPE_A, self.prefer_ipv6(), now)
            } else {
                // `rec.servers` is nil for a domain record — the substitute
                // rides `queryWithHost:servers:`'s empty-list arm (the `0x18`
                // fan-out or the type-0 walk), keyed under
                // `queryCacheKeyForHost:`.
                self.resolve_query(&sub, &[], Some(&key2), opts, now)
            }
        } else if rec.is_ip() {
            // `ipWithType:28`/`ipWithType:1` — both families land in the
            // result; `preferredIpWithIPv6:` picks under
            // `supportsIPv6 && (options>>1) | preferIPv6`.
            Ok(DnsResult {
                ip4: rec.items.first().and_then(|s| s.parse().ok()),
                ip6: rec.items6.first().and_then(|s| s.parse().ok()),
                expire: now + 60,
                ..Default::default()
            })
        } else if rec.is_script() {
            // `DNSScriptWithName:` — no script engine is folded; a record
            // whose script cannot load completes with a nil result.
            Ok(DnsResult::default())
        } else {
            let servers: Vec<String> = rec.servers();
            if !servers.is_empty() {
                let owned: Vec<&str> = servers.iter().map(String::as_str).collect();
                self.resolve_named(host, &owned, opts, now)
            } else {
                self.resolve_named(host, &[rec.value.as_str()], opts, now)
            }
        };
        Some(verdict)
    }

    /// `queryWithHost:servers:cacheKey:options:` — the dispatch the packet
    /// and rule paths drive. The `servers` list is pool names: `"system"`
    /// writes to `systemServers`, `"$direct"` to `directServers`, `"mdns"`
    /// arms the mDNS deadline (and, as the only name, the query is mDNS),
    /// `"syslib"` asks the multicast server and the system pool, and any
    /// other name asks the socket pooled under that server address —
    /// `alterServers` collapsing to the pool key — creating a temporary
    /// assigned socket when none is pooled. Options `0x10`/`0x08` with an
    /// empty list rides `proxyDNSServers` first; a list that wrote nothing
    /// falls to `fallbackServers`.
    pub fn resolve_named(
        &mut self,
        host: &str,
        servers: &[&str],
        opts: &ResolveOptions,
        now: u64,
    ) -> Result<DnsResult, String> {
        self.resolve_routed(host, Some(servers), None, opts, now)
    }

    /// The same dispatch with the `cacheKey:` argument — a rule-supplied
    /// cache namespace; `hostKey` is `cacheKey` verbatim when present and
    /// the lowercased host otherwise.
    pub fn resolve_query(
        &mut self,
        host: &str,
        servers: &[&str],
        cache_key: Option<&str>,
        opts: &ResolveOptions,
        now: u64,
    ) -> Result<DnsResult, String> {
        self.resolve_routed(host, Some(servers), cache_key, opts, now)
    }

    /// `resolve:options:`'s tail — the pool-name selection the plain
    /// lookup drives when no rule supplied a list. `domain_direct` is the
    /// caller's `routingRuleOfDomain(host).isDomainDirect` answer; a rule
    /// layer that has none passes `false`, the default-rule outcome.
    ///
    /// `0x80` ⇒ `["system"]`; a direct pool under `0x04`, or `0x20` with a
    /// direct domain ⇒ `["$direct"]`; `dns-direct-system` ⇒ `["system"]`
    /// (`0x04` keeps it, `0x20` gates it on the domain, neither bit ⇒ nil);
    /// anything else ⇒ a nil list, which inside `queryWithHost:` is the
    /// `0x18` proxy arm or the type-0 write set — never an empty answer.
    pub fn resolve_auto(
        &mut self,
        host: &str,
        domain_direct: bool,
        opts: &ResolveOptions,
        now: u64,
    ) -> Result<DnsResult, String> {
        let name: Option<&'static str> = if opts.force_system {
            Some("system")
        } else if !self.upstreams.servers_of(Pool::Direct).is_empty()
            && (opts.direct || (opts.rule_direct && domain_direct))
        {
            Some("$direct")
        } else if self.dns_direct_system {
            // `isDNSDirectSystem` arms `system` only inside an option-bit
            // context: `0x04` unconditionally, `0x20` gated on the domain's
            // route. With neither bit set the binary's `v58` falls through
            // to nil — the count-0 dispatch, not the system pool.
            if opts.direct {
                Some("system")
            } else if opts.rule_direct {
                domain_direct.then_some("system")
            } else {
                None
            }
        } else {
            None
        };
        match name {
            Some(n) => self.resolve_entry(host, Some(&[n]), None, opts, now),
            None => self.resolve_entry(host, None, None, opts, now),
        }
    }

    /// The `servers:` walk — each name appends its targets in list order;
    /// `mdns` names are skipped off a query that is not itself mDNS. The
    /// flag marks the entries `writeDNSQuery:type:` gates on
    /// `isProxyOverHost:` — `$direct` (type 2) carries it; `system`
    /// (type 1) and the direct `writeTo:` names (assigned, mdns, syslib)
    /// write unconditionally.
    fn dispatch_named(&self, servers: &[&str], mdns: bool) -> Vec<(DnsServer, bool)> {
        let mut plan: Vec<(DnsServer, bool)> = Vec::new();
        for &name in servers {
            match name {
                "system" => plan.extend(
                    self.upstreams
                        .servers_of(Pool::System)
                        .into_iter()
                        .cloned()
                        .map(|s| (s, false)),
                ),
                "$direct" => plan.extend(
                    self.upstreams
                        .servers_of(Pool::Direct)
                        .into_iter()
                        .cloned()
                        .map(|s| (s, true)),
                ),
                "mdns" if !mdns => {} // "dns assign skip mixed mdns server"
                name => {
                    if let Ok(server) = DnsServer::parse(name) {
                        plan.push((server, false));
                    }
                    if name == "syslib" {
                        plan.extend(
                            self.upstreams
                                .servers_of(Pool::System)
                                .into_iter()
                                .cloned()
                                .map(|s| (s, false)),
                        );
                    }
                }
            }
        }
        plan
    }

    /// The shared walk behind `resolve`/`resolve_named` — the head
    /// (arpa's self-answer, local-FQDN, cache, probe re-fire) is
    /// `resolve:options:`'s; the send plan is whichever dispatch the caller
    /// named.
    fn resolve_routed(
        &mut self,
        host: &str,
        servers: Option<&[&str]>,
        cache_key: Option<&str>,
        opts: &ResolveOptions,
        now: u64,
    ) -> Result<DnsResult, String> {
        self.resolve_walk(host, servers, cache_key, opts, now, false)
    }

    fn resolve_walk(
        &mut self,
        host: &str,
        servers: Option<&[&str]>,
        cache_key: Option<&str>,
        opts: &ResolveOptions,
        now: u64,
        consult_hosts: bool,
    ) -> Result<DnsResult, String> {
        self.check_cancelled()?;
        // `sendDNSQuery:servers:` sets `mdns` only inside the count>0 arm:
        // count==1 → `firstObject isEqualToString:@"mdns"`, count>1 → 0.
        // The count==0 arm never touches the flag, so `opts.mdns` survives.
        let mdns = match servers {
            Some(list) if !list.is_empty() => list == ["mdns"],
            _ => opts.mdns,
        };
        let host = host.trim_end_matches('.');
        // Options `0x08` — the capability-gated family bit lands on the query
        // at build: `isIPv6Enabled` ⇒ `supportsIPv6`, else `supportsIP4P`
        // (dual-family sends either way; the flag names which side leads).
        let mut eff = *opts;
        if opts.v6_gated {
            if self.ipv6_enabled {
                eff.supports_ipv6 = true;
            } else {
                eff.supports_ip4p = true;
            }
        }
        let opts = &eff;
        if host.is_empty() {
            return Err("a query with no name cannot be answered".into());
        }
        // `decodeInAddrArpa` — a `*.in-addr.arpa` name is answered from itself.
        if let Some(v4) = decode_in_addr_arpa(host) {
            return Ok(DnsResult {
                ip4: Some(v4),
                expire: now + 60,
                ..Default::default()
            });
        }
        // `isLocalFQDN` routes to `resolveLocal:` — the system resolver, the
        // sync fold of `syslibResolve` (type 1 — the resolve-layer arms all
        // ask AF_INET).
        if is_local_fqdn(host) {
            return resolve_local(host, dns::TYPE_A, self.prefer_ipv6(), now);
        }
        // `hostKey` — `cacheKey` verbatim when a rule supplied one, the
        // lowercased host otherwise.
        let key = match cache_key {
            Some(k) => k.to_string(),
            None => host.to_ascii_lowercase(),
        };
        // `resultForDomain:expired:stale:` — a fresh entry answers; an expired
        // one is kept as the timeout's merge candidate and still refreshed.
        // Options `0x01` skips the read entirely. Options `0x40` on a fresh
        // hit without `ech` still refreshes — the binary serves the hit and
        // re-asks in the background; the sync fold re-asks first and serves
        // what comes back (the same cache outcome, fresh data).
        let mut prior: Option<DnsResult> = None;
        if !opts.force_renew {
            let wake_active = self.low_power_wake_active(now);
            let mut cache = self.context.entries.write().expect("dns cache");
            if let Some(hit) = cache.get_mut(&key) {
                if opts.ech_only {
                    if hit.has_ech() && hit.expire >= now {
                        return Ok(hit.clone());
                    }
                    // ECH-only uses the expiry-preserving context read;
                    // an address alone is not its cached completion.
                    prior = None;
                } else
                // The usable-family gate — `preferIPv6` asks ip6 then ip4,
                // else ip4 then ip6; an entry carrying neither (an ECH-only
                // result) reads as a miss either way.
                if hit.ip4.is_none() && hit.ip6.is_none() {
                    prior = None;
                } else if hit.expire >= now {
                    if !(opts.supports_https && !hit.has_ech()) {
                        return Ok(hit.clone());
                    }
                    prior = Some(hit.clone());
                } else if wake_active && hit.stale_ttl > 0 && now <= hit.expire + hit.stale_ttl {
                    // `expired && stale` under `isLowPowerWakeActive` — the
                    // entry still serves, with no `+2` reprieve.
                    return Ok(hit.clone());
                } else {
                    // `setExpire:now+2` — an expired entry the resolve hands
                    // out gets a 2-second reprieve so concurrent lookups
                    // coalesce on it while the refresh runs.
                    hit.expire = now + 2;
                    prior = Some(hit.clone());
                }
            }
        }
        // `lookupAddrressWithDomain:` — the `[Host]` table rides between the
        // cache miss and `queryWithHost:`. `isIP` synthesizes a result whose
        // `preferIPv6` is `supportsIPv6 && (options>>1) | preferIPv6`;
        // `isPtr` re-keys the lookup at `queryCacheKeyForHost:` and resolves
        // the substitute; `isServer` dispatches the *asked* name to the
        // record's server list; a bare value names one upstream socket; a
        // missing script completes empty (LABEL_19, state 7).

        // `lookupAddrressWithDomain:` — `resolve:`'s host-table consult sits
        // between the cache miss and `queryWithHost:`; the walk's other
        // entries leave it off.
        if consult_hosts {
            if let Some(verdict) = self.host_record_arm(host, opts, now) {
                return verdict;
            }
        }
        // `testIPv6Enabled` re-fire, folded: the binary's probe is driven by
        // interface events; here a want-AAAA query that finds the 30s verdict
        // spent runs `updateIPv6Preference` first so the gate reads a fresh
        // `isIPv6Enabled` instead of a stale one.
        if (opts.supports_ipv6 || opts.supports_ip4p)
            && self.probe.host.is_some()
            && !(self.probe.cache_valid && now < self.probe.cache_expire)
        {
            self.update_ipv6_preference(now);
        }
        let (query_id, other_id) = self.next_ids();
        // The wire forms `writeTo:` gives one server: type-65 alone when the
        // query wants HTTPS records, else AAAA under `otherId` first when
        // supported, then A under `queryId` (writeTo:0x1000d9be4).
        let forms: Vec<u16> = if opts.supports_https {
            vec![dns::TYPE_HTTPS]
        } else if opts.supports_ipv6 || opts.supports_ip4p {
            vec![dns::TYPE_AAAA, dns::TYPE_A]
        } else {
            vec![dns::TYPE_A]
        };
        let fallback_pool: Vec<(DnsServer, bool)> = self
            .upstreams
            .servers_of(Pool::Fallback)
            .into_iter()
            .cloned()
            .map(|s| (s, true))
            .collect();
        let (mut plan, mut plan_was_fallback): (Vec<(DnsServer, bool)>, bool) = match servers {
            Some(list) if !list.is_empty() => (self.dispatch_named(list, mdns), false),
            // `[v18 count] == 0` — nil and an explicitly empty array are
            // the same test in `queryWithHost:`/`sendDNSQuery:servers:`.
            // `0x80` supplies `["system"]` first; `0x18` rides the proxy
            // pool (`0x10` skips name-hosted servers); an exhausted proxy
            // fan-out writes `system` under `0x10` or re-dispatches
            // `server:@""` → nil → `sendDNSQuery:type:0`; anything else is
            // the type-0 eligible race outright. An eligible set that
            // writes nothing is the binary's `sendDNSQuery:type:3` arm —
            // the fallback pool carries it (gated the same way).
            _ => {
                let type0 = |s: &mut Self| -> Vec<(DnsServer, bool)> {
                    s.eligible()
                        .into_iter()
                        .cloned()
                        .map(|srv| (srv, true))
                        .collect()
                };
                if opts.force_system {
                    (self.dispatch_named(&["system"], mdns), false)
                } else if opts.v6_gated || opts.proxy {
                    let proxies: Vec<(DnsServer, bool)> = self
                        .upstreams
                        .servers_of(Pool::Proxy)
                        .into_iter()
                        .filter(|s| !opts.proxy || !s.needs_resolve())
                        .cloned()
                        .map(|s| (s, false))
                        .collect();
                    if !proxies.is_empty() {
                        (proxies, false)
                    } else if opts.proxy {
                        (
                            self.upstreams
                                .servers_of(Pool::System)
                                .into_iter()
                                .cloned()
                                .map(|s| (s, false))
                                .collect(),
                            false,
                        )
                    } else {
                        let any = type0(self);
                        if any.is_empty() {
                            (fallback_pool.clone(), true)
                        } else {
                            (any, false)
                        }
                    }
                } else {
                    let any = type0(self);
                    if any.is_empty() {
                        (fallback_pool.clone(), true)
                    } else {
                        (any, false)
                    }
                }
            }
        };
        if plan.is_empty() {
            if mdns {
                // The `sendDNSQuery:servers:` tail — an mDNS query that
                // wrote nothing `close`s: an empty result, never fallback.
                return Ok(DnsResult::default());
            }
            // `[""]` — a named dispatch that wrote nothing re-sends on the
            // fallback pool.
            plan = fallback_pool.clone();
            plan_was_fallback = !fallback_pool.is_empty()
                || servers.is_some_and(|list| !list.is_empty())
                || opts.force_system
                || opts.proxy;
        }
        // The send plan: every (server, qtype) pair — two phases, the named
        // plan and then the fallback pool a spent non-mDNS query
        // re-dispatches to (`sendDNSQuery:type:3`, once — `query.fallback`
        // guards it). `count` is the outstanding sends of the phase in
        // play, the way the binary's `_count` tracks the writes a
        // completion must still wait for.
        let build = |plan: &[(DnsServer, bool)]| -> Vec<(DnsServer, u16, u16)> {
            let mut sends = Vec::new();
            for (server, gated) in plan {
                // `isProxyOverHost:` — a `proxy=`-bound server never
                // resolves the proxy's own hostname.
                if *gated && self.proxy_over_host(server, host) {
                    continue;
                }
                for &qtype in &forms {
                    let id = if qtype == dns::TYPE_AAAA {
                        other_id
                    } else {
                        query_id
                    };
                    sends.push((server.clone(), qtype, id));
                }
            }
            sends
        };
        let mut phases = vec![build(&plan)];
        if !mdns && !plan_was_fallback {
            let fallback = build(&fallback_pool);
            if !fallback.is_empty() {
                phases.push(fallback);
            }
        }
        // Plans can be empty after policy gates. The native query clock
        // still owns their nil completion; clear: only drops encoded data.
        let attempted: usize = phases.iter().map(|p| p.len()).sum();
        let mut result = DnsResult::default();
        // `startWithQueue:` arms `nextRetryTime` once — 2s, 1.5s for mDNS —
        // and the fallback phase rides the same query's arm.
        let mut deadline = Instant::now() + Duration::from_millis(if mdns { 1500 } else { 2000 });
        let mut last_err = String::new();
        if self.native_fanout_supported(phases.iter().flatten().map(|(server, _, _)| server)) {
            let mut wires = HashMap::<u16, Arc<[u8]>>::new();
            for (_, qtype, id) in phases.iter().flatten() {
                if !wires.contains_key(qtype) {
                    wires.insert(*qtype, Arc::from(dns::query(*id, host, *qtype)?));
                }
            }
            let requests: Vec<Vec<_>> = phases
                .iter()
                .map(|phase| {
                    phase
                        .iter()
                        .map(|(server, qtype, _)| native::Request {
                            server,
                            qtype: *qtype,
                            wire: Arc::clone(&wires[qtype]),
                        })
                        .collect()
                })
                .collect();
            let started = Instant::now();
            let (finished, error) = self.exchange_native(
                native::Plan {
                    primary: &requests[0],
                    fallback: requests.get(1).map(Vec::as_slice).unwrap_or(&[]),
                    has_fallback: !fallback_pool.is_empty(),
                    initial_fallback: plan_was_fallback,
                    mdns,
                },
                |owner, server, qtype, answer, count| {
                    let response = dns::parse(&answer)?;
                    let merged = owner.absorb(
                        &mut result,
                        server,
                        &response,
                        qtype,
                        opts,
                        host,
                        &key,
                        now.saturating_add(started.elapsed().as_secs()),
                    );
                    let complete = (merged && query_satisfied(&result, qtype, count, opts))
                        || (count == 0
                            && (result.has_any() || (opts.ech_only && result.has_ech())));
                    Ok(native::Progress {
                        completed: complete.then_some(()),
                        has_ip: result.has_any(),
                    })
                },
            )?;
            if finished.is_some() {
                return Ok(result);
            }
            last_err = error;
        } else {
            // Unconverted transports retain their existing traversal. The
            // query-clock driver above will also own them once their I/O can
            // suspend without losing session or partial-frame state.
            'phases: for (phase_idx, mut plan_sends) in phases.into_iter().enumerate() {
                // `sendDNSQuery:type:3` sets `query.fallback`; once set, the next
                // tick ends the query instead of re-writing — fallback-phase
                // sends (and a primary plan that *is* the fallback pool) carry
                // no retry budget.
                let retries = if phase_idx == 0 && !plan_was_fallback {
                    2
                } else {
                    0
                };
                if self.native_fanout_supported(plan_sends.iter().map(|(server, _, _)| server)) {
                    // One encoded question per type, shared across upstreams.
                    // Only a server-specific ECS rewrite needs a separate wire.
                    let mut wires = HashMap::<u16, Arc<[u8]>>::new();
                    for (_, qtype, id) in &plan_sends {
                        if !wires.contains_key(qtype) {
                            wires.insert(*qtype, Arc::from(dns::query(*id, host, *qtype)?));
                        }
                    }
                    let requests: Vec<_> = plan_sends
                        .iter()
                        .map(|(server, qtype, _)| native_compat::Request {
                            server,
                            qtype: *qtype,
                            wire: Arc::clone(&wires[qtype]),
                        })
                        .collect();
                    let (finished, error) = self.exchange_native_compat(
                        &requests,
                        retries,
                        &mut deadline,
                        |owner, server, qtype, answer, count| {
                            let response = dns::parse(&answer)?;
                            let merged = owner.absorb(
                                &mut result,
                                server,
                                &response,
                                qtype,
                                opts,
                                host,
                                &key,
                                now,
                            );
                            // A final empty response still completes a previously
                            // merged family (processWithIp:0x1000a46d0).
                            Ok(((merged && query_satisfied(&result, qtype, count, opts))
                                || (count == 0
                                    && (result.has_any() || (opts.ech_only && result.has_ech()))))
                            .then_some(()))
                        },
                    )?;
                    if finished.is_some() {
                        return Ok(result);
                    }
                    last_err = error;
                    continue;
                }
                // The opaque drivers still have synchronous exchanges. Preserve
                // their existing A-first latency until their state is pollable.
                if forms.len() == 2 {
                    for sends in plan_sends.chunks_mut(2) {
                        sends.reverse();
                    }
                }
                let mut count = plan_sends.len();
                for (server, qtype, id) in plan_sends {
                    self.check_cancelled()?;
                    if Instant::now() >= deadline {
                        break 'phases;
                    }
                    let query = match dns::query(id, host, qtype) {
                        Ok(q) => q,
                        Err(e) => return Err(e),
                    };
                    match self.exchange_wire(&server, &query, id, retries, deadline) {
                        Ok(resp) => {
                            self.check_cancelled()?;
                            count = count.saturating_sub(1);
                            if self.absorb(
                                &mut result,
                                &server,
                                &resp,
                                qtype,
                                opts,
                                host,
                                &key,
                                now,
                            ) && query_satisfied(&result, qtype, count, opts)
                            {
                                return Ok(result);
                            }
                        }
                        Err(e) => {
                            self.check_cancelled()?;
                            last_err = e;
                            count = count.saturating_sub(1);
                            // `fallbackTransportForQuery:` — a UDP socket retries the
                            // same wire id over TCP; `delay` re-arms the deadline.
                            // The mDNS socket carries no fallback arm.
                            if server.kind == Kind::Udp
                                && !server.is_mdns
                                && !server.is_dot()
                                && self.effective_proxy(&server).is_none()
                            {
                                deadline = deadline.max(Instant::now() + Duration::from_secs(2));
                                if Instant::now() < deadline {
                                    if let Ok(resp) =
                                        self.exchange_stream_checked(&server, &query, id)
                                    {
                                        self.check_cancelled()?;
                                        if self.absorb(
                                            &mut result,
                                            &server,
                                            &resp,
                                            qtype,
                                            opts,
                                            host,
                                            &key,
                                            now,
                                        ) && query_satisfied(&result, qtype, count, opts)
                                        {
                                            return Ok(result);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        // `doQueryTimeout` — the deadline spent what it could: prefer a partial
        // merge, then the expired cache entry, then fail.
        self.check_cancelled()?;
        if result.preferred_ip(opts.prefer_ipv6).is_none() {
            if let Some(p) = &prior {
                if let Some(ip) = p.preferred_ip(opts.prefer_ipv6) {
                    match ip {
                        IpAddr::V4(a) => result.ip4 = Some(a),
                        IpAddr::V6(a) => result.ip6 = Some(a),
                    }
                }
            }
        }
        if result.has_any() || (opts.ech_only && result.has_ech()) || attempted == 0 {
            Ok(result)
        } else {
            Err(format!(
                "every upstream refused or the query timed out{}",
                if last_err.is_empty() {
                    String::new()
                } else {
                    format!(": {last_err}")
                }
            ))
        }
    }

    /// The packet path — `sendDNSQuery:` on a query that carries the client's
    /// original packet: the wire id is rewritten to `queryId` upstream-side
    /// and the answer's id rewritten back to `otherId` before it goes out.
    pub fn resolve_wire(&mut self, packet: &[u8], _now: u64) -> Result<Vec<u8>, String> {
        if packet.len() < 12 {
            return Err("a query of fewer than twelve bytes is not a query".into());
        }
        // type:0 — every live socket but the assigned/system-marked set, each
        // `isProxyOverHost`-gated.
        let host = question_host(packet);
        let servers: Vec<DnsServer> = self
            .eligible()
            .into_iter()
            .filter(|s| host.is_empty() || !self.proxy_over_host(s, &host))
            .cloned()
            .collect();
        self.resolve_wire_plan(packet, servers, false, false)
    }

    /// `sendDNSQuery:server:`/`sendDNSQuery:servers:` — the named-dispatch
    /// wire race. `servers` carries the `sendDNSQuery:servers:` list; an
    /// empty list is the `server:` call whose name argument `server` may
    /// still supply (nil → the type-0 race). The `mdns` flag is the binary's
    /// `setMdns:` logic: a single-element list's element decides it, else
    /// the server name does.
    fn resolve_wire_named(
        &mut self,
        packet: &[u8],
        servers: &[String],
        server: Option<&str>,
    ) -> Result<Vec<u8>, String> {
        let mdns = if servers.len() == 1 {
            servers[0] == "mdns"
        } else {
            server == Some("mdns")
        };
        let names: Vec<String> = if servers.is_empty() {
            match server {
                Some(n) => vec![n.to_string()],
                None => Vec::new(),
            }
        } else {
            servers.to_vec()
        };
        let host = question_host(packet);
        let refs: Vec<&str> = names.iter().map(String::as_str).collect();
        let plan = if refs.is_empty() && server.is_none() {
            // `sendDNSQuery:server:nil` — the type-0 write set.
            self.eligible()
                .into_iter()
                .cloned()
                .map(|s| (s, true))
                .collect()
        } else {
            self.dispatch_named(&refs, mdns)
        };
        let servers: Vec<DnsServer> = plan
            .iter()
            .filter(|(s, gated)| !*gated || host.is_empty() || !self.proxy_over_host(s, &host))
            .map(|(s, _)| s.clone())
            .collect();
        if servers.is_empty() && mdns {
            return Err("the named dispatch wrote no socket".into());
        }
        self.resolve_wire_plan(packet, servers, mdns, true)
    }

    /// The `writeTo:`/`read` race both wire entries share: the client id is
    /// replaced by `queryId`, every server in the plan is tried in order,
    /// and the first answer is written back under the original id.
    fn resolve_wire_plan(
        &mut self,
        packet: &[u8],
        servers: Vec<DnsServer>,
        mdns: bool,
        named: bool,
    ) -> Result<Vec<u8>, String> {
        let other_id = u16::from_be_bytes([packet[0], packet[1]]);
        self.query_counter = self.query_counter.wrapping_add(2);
        if self.query_counter >= 65534 {
            self.query_counter = 2;
        }
        let query_id = self.query_counter;
        let mut wire = packet.to_vec();
        wire[..2].copy_from_slice(&query_id.to_be_bytes());
        let deadline = Instant::now() + Duration::from_millis(if mdns { 1500 } else { 2000 });
        let mut last_err = String::new();
        self.check_cancelled()?;
        let host = question_host(packet);
        let fallback_pool = self.upstreams.servers_of(Pool::Fallback);
        let has_fallback = !fallback_pool.is_empty();
        let fallback: Vec<_> = fallback_pool
            .into_iter()
            .filter(|s| host.is_empty() || !self.proxy_over_host(s, &host))
            .cloned()
            .collect();
        if self.native_fanout_supported(servers.iter().chain(fallback.iter())) {
            let wire: Arc<[u8]> = wire.into();
            let qtype = dns::parse(packet)?.qtype;
            let requests: Vec<_> = servers
                .iter()
                .map(|server| native::Request {
                    server,
                    qtype,
                    wire: Arc::clone(&wire),
                })
                .collect();
            let fallback_requests: Vec<_> = fallback
                .iter()
                .map(|server| native::Request {
                    server,
                    qtype,
                    wire: Arc::clone(&wire),
                })
                .collect();
            let (answer, error) = self.exchange_native(
                native::Plan {
                    primary: &requests,
                    fallback: &fallback_requests,
                    has_fallback,
                    initial_fallback: named && requests.is_empty(),
                    mdns,
                },
                |owner, server, _, answer, _| {
                    owner
                        .finish_wire_answer(packet, server, answer, other_id)
                        .map(|answer| native::Progress {
                            completed: Some(answer),
                            has_ip: false,
                        })
                },
            )?;
            if let Some(answer) = answer {
                return Ok(answer);
            }
            last_err = error;
        } else if self.native_fanout_supported(servers.iter()) {
            // An opaque fallback transport has not joined the query driver
            // yet. Keep the existing primary fanout until that adapter can
            // suspend with its complete session state.
            let wire: Arc<[u8]> = wire.into();
            let qtype = dns::parse(packet)?.qtype;
            let requests: Vec<_> = servers
                .iter()
                .map(|server| native_compat::Request {
                    server,
                    qtype,
                    wire: Arc::clone(&wire),
                })
                .collect();
            let mut phase_deadline = deadline;
            let (answer, error) = self.exchange_native_compat(
                &requests,
                2,
                &mut phase_deadline,
                |owner, server, _, answer, _| {
                    owner
                        .finish_wire_answer(packet, server, answer, other_id)
                        .map(Some)
                },
            )?;
            if let Some(answer) = answer {
                return Ok(answer);
            }
            last_err = error;
        } else {
            for server in &servers {
                self.check_cancelled()?;
                if Instant::now() >= deadline {
                    break;
                }
                let outcome = self.exchange_wire_raw(server, &wire, query_id, 2, deadline);
                let resp = match outcome {
                    Ok(r) => Some(r),
                    Err(e) => {
                        last_err = e;
                        if server.kind == Kind::Udp
                            && !server.is_mdns
                            && !server.is_dot()
                            && self.effective_proxy(server).is_none()
                        {
                            self.exchange_stream_raw(server, &wire, query_id).ok()
                        } else {
                            None
                        }
                    }
                };
                self.check_cancelled()?;
                if let Some(answer) = resp {
                    return self.finish_wire_answer(packet, server, answer, other_id);
                }
            }
        }
        // `doQueryTimeout` — the packet query's deadline is spent: the
        // expire-ignoring `resultForDomain:type:` read keyed by the question
        // still answers (type 1 → ip4, 28 → ip6, anything else → the
        // preference order), and the record goes out at the writePacket
        // default ttl for a real address.
        if let Ok(p) = dns::parse(packet) {
            let key = p.question.to_ascii_lowercase();
            let cache = self.context.entries.read().expect("dns cache");
            if let Some(entry) = cache.get(&key) {
                let ip = match p.qtype {
                    dns::TYPE_A => entry.ip4.map(IpAddr::V4),
                    dns::TYPE_AAAA => entry.ip6.map(IpAddr::V6),
                    _ => entry.preferred_ip(self.prefer_ipv6()),
                };
                if let Some(ip) = ip {
                    return Ok(record_ip_echo(packet, &ip.to_string(), 60));
                }
            }
        }
        Err(format!(
            "every upstream refused or the query timed out: {last_err}"
        ))
    }

    fn finish_wire_answer(
        &mut self,
        packet: &[u8],
        server: &DnsServer,
        mut answer: Vec<u8>,
        other_id: u16,
    ) -> Result<Vec<u8>, String> {
        if answer.len() < 12 {
            return Err("DNS answer is shorter than its header".into());
        }
        // recordWithData:ip:ttl:queryId: replaces a reserved A from a plain
        // server with a fake address under the existing packet-path policy.
        if server.is_plain() && !self.rules_ref().allow_private_ip {
            let host = question_host(packet);
            if !is_local_fqdn(&host) && answer_has_reserved_a(&answer) && self.fake_ip.is_some() {
                let fake = self.fake_ip.as_mut().expect("pool").assign(&host);
                answer = dns::fake_answer(packet, fake, 1)?;
            }
        }
        answer[..2].copy_from_slice(&other_id.to_be_bytes());
        Ok(answer)
    }

    /// `sub_1000DE874` — the packet-path dispatcher's sync fold: the decision
    /// tree the engine runs on every claimed DNS payload before choosing a
    /// fabricated answer, a rule rejection, a host-record rewrite, or a real
    /// upstream dispatch. `packet` is the UDP payload; `pool` the fake-IP
    /// map; `rules` the shared rule manager (a nil manager folds as the
    /// default rules). Returns the wire answer to write back, or `Drop` for
    /// the reject-drop arm.
    pub fn dispatch_packet(
        &mut self,
        packet: &[u8],
        pool: &mut FakeIp,
        rules: Option<&crate::rules::Rules>,
        _now: u64,
    ) -> PacketVerdict {
        // `ns_initparse` — a payload too short to be a message is dropped
        // silently; a message whose question cannot be parsed answers
        // `writeEmptyPacket:` ("utun query error").
        if packet.len() < 12 {
            return PacketVerdict::Drop;
        }
        let parsed = match dns::parse(packet) {
            Ok(r) => r,
            Err(_) => return PacketVerdict::Answer(empty_echo(packet)),
        };
        let default_rules;
        let rules = match rules {
            Some(r) => r,
            None => {
                default_rules = crate::rules::Rules::empty();
                &default_rules
            }
        };
        let wire = packet.to_vec();
        let name = if parsed.question.is_empty() {
            ".".to_string()
        } else {
            parsed.question.to_ascii_lowercase()
        };
        let qtype = parsed.qtype;
        let supports_ipv6 = self.ipv6_enabled;

        // `containsString:"/"`, or an A/AAAA question over an invalid domain.
        let invalid =
            name.contains('/') || (matches!(qtype, 1 | 28) && !dns::is_valid_domain(&name));
        // `(type & 0xFFFE) == 0x40` — SVCB/HTTPS needs `allowDNSSvcb`, and
        // `.invalid` is refused even then; a non-SVCB `.invalid` is refused
        // outright.
        let svcb = qtype & 0xFFFE == 0x40;
        if invalid || name.ends_with(".invalid") || (svcb && !rules.allow_dns_svcb) {
            return PacketVerdict::Answer(empty_echo(&wire));
        }

        // `ipv4only.arpa` — the DNS64 synthesis marker answered verbatim.
        if name == "ipv4only.arpa" {
            return PacketVerdict::Answer(record_ip_echo(&wire, "192.0.0.171", 60));
        }

        let local = is_local_fqdn(&name);
        match qtype {
            dns::TYPE_A | dns::TYPE_AAAA => {
                return self.dispatch_a_aaaa(
                    &wire,
                    &name,
                    qtype,
                    local,
                    supports_ipv6,
                    pool,
                    rules,
                );
            }
            12 => {
                return self.dispatch_ptr(&wire, &name, rules.allow_dns_all, pool);
            }
            _ => {}
        }
        if local {
            // The local-other bitmask matrix: NS/SOA/MX/DNAME/DS/RRSIG/NSEC3
            // are refused (`0x4888000008044`), TXT/SRV go to mDNS
            // (`0x200010000`), anything else but ANY rides "system", and ANY
            // itself is refused.
            const NX: u64 = 0x4888000008044;
            const MDNS: u64 = 0x200010000;
            let bit = if qtype <= 50 { 1u64 << qtype } else { 0 };
            if bit & NX != 0 {
                return PacketVerdict::Answer(empty_echo(&wire));
            }
            let server = if bit & MDNS != 0 {
                "mdns"
            } else if qtype != 255 {
                "system"
            } else {
                return PacketVerdict::Answer(empty_echo(&wire));
            };
            return self.wire_dispatch(&wire, &[], Some(server));
        }
        // A non-local non-A/AAAA/PTR question: SVCB/HTTPS passed the gate
        // above; every other type needs `allowDNSAll`.
        if !svcb && !rules.allow_dns_all {
            return PacketVerdict::Answer(empty_echo(&wire));
        }
        self.wire_dispatch(&wire, &[], None)
    }

    /// The `v5 == 28 || v5 == 1` arm — magicDNS (no fold: no Tailscale engine
    /// is attached, so `hasAny` is always false), the `in-addr.arpa` literal
    /// answer, the pre-rule reject chain, `alwaysRealAddress` → the
    /// host-record walk, or the fake-IP answer at ttl 1.
    #[allow(clippy::too_many_arguments)]
    fn dispatch_a_aaaa(
        &mut self,
        wire: &[u8],
        name: &str,
        qtype: u16,
        local: bool,
        supports_ipv6: bool,
        pool: &mut FakeIp,
        rules: &crate::rules::Rules,
    ) -> PacketVerdict {
        // `hasSuffix:".in-addr.arpa"` — an A/AAAA question on the reverse name
        // is answered with the decoded address itself at ttl 60.
        if name.ends_with(".in-addr.arpa") {
            let ip = decode_in_addr_arpa(name)
                .map(|a| a.to_string())
                .unwrap_or_default();
            return PacketVerdict::Answer(record_ip_echo(wire, &ip, 60));
        }
        if local {
            return self.dispatch_host_record(
                wire,
                name,
                qtype,
                true,
                false,
                supports_ipv6,
                pool,
                rules,
            );
        }
        let decision = rules.pre_rule_of_domain(name);
        if decision.is_prematching() {
            if decision.is_reject_no_drop() {
                // `sub_1000461E0` — "255.255.255.255" at ttl 1.
                return PacketVerdict::Answer(record_ip_echo(wire, "255.255.255.255", 1));
            }
            if !decision.is_reject_drop() {
                return PacketVerdict::Answer(empty_echo(wire));
            }
            return PacketVerdict::Drop;
        }
        if !rules.always_real(name) {
            // `dummyIpRecordForName:type:` → `writePacket:ip:ttl: 1`.
            let ip = pool.dummy_record(name, qtype, supports_ipv6);
            return PacketVerdict::Answer(record_ip_echo(wire, &ip, 1));
        }
        // `supportsIPv6 || type != 28` — a real-IP AAAA answer on a
        // v6-less engine is refused instead.
        if !supports_ipv6 && qtype == dns::TYPE_AAAA {
            return PacketVerdict::Answer(empty_echo(wire));
        }
        self.dispatch_host_record(
            wire,
            name,
            qtype,
            false,
            decision.is_domain_direct(),
            supports_ipv6,
            pool,
            rules,
        )
    }

    /// `LABEL_68` — the `lookupAddrressWithDomain:` walk and the dispatch it
    /// falls into: a host record's literal IP (the rule-aware writer
    /// substitutes a fake at ttl 6 when the direct answer would VPN), its
    /// `isPtr` question rewrite, or its named servers; no record for a local
    /// name is `resolveLocal:`, and the remainder picks `$direct`/`system`
    /// on a domain-direct rule or rides the general dispatch.
    #[allow(clippy::too_many_arguments)]
    fn dispatch_host_record(
        &mut self,
        wire: &[u8],
        name: &str,
        qtype: u16,
        local: bool,
        domain_direct: bool,
        supports_ipv6: bool,
        pool: &mut FakeIp,
        rules: &crate::rules::Rules,
    ) -> PacketVerdict {
        let mut wire = wire.to_vec();
        let mut servers: Vec<String> = Vec::new();
        let mut replaced = false;
        match rules.host_record(name) {
            Some(rec) if rec.is_ip() => {
                return match rec.ip_with_type(qtype) {
                    Some(ip) => {
                        // `writePacket:ip:ttl:domain:direct:ruleManager:` —
                        // a `direct` arm whose `ruleOfIp:resolved:` would VPN
                        // substitutes `dummyIpRecordForName:` at ttl 6.
                        let (ip, ttl) = if domain_direct && rules.rule_of_host(ip, true).is_vpn() {
                            let q = if ip.contains(':') { 28 } else { 1 };
                            (pool.dummy_record(name, q, supports_ipv6), 6)
                        } else {
                            (ip.to_string(), 60)
                        };
                        PacketVerdict::Answer(record_ip_echo(&wire, &ip, ttl))
                    }
                    None => PacketVerdict::Answer(empty_echo(&wire)),
                };
            }
            Some(rec) if rec.is_script() => {
                // `DNSScriptWithName:` — no script engine is folded; a record
                // whose script exists resolves nowhere, and a missing one
                // falls to the general dispatch below.
            }
            Some(rec) => {
                if rec.is_ptr() {
                    // `replacePacket:withDomain:` — the question's name is
                    // rewritten and the query continues under it.
                    if let Ok(new_wire) = dns::replace_question_name(&wire, rec.query_value()) {
                        wire = new_wire;
                        replaced = true;
                    }
                }
                servers = rec.servers();
            }
            None => {
                if local {
                    // `resolveLocal:` — v6-less AAAA is refused; the rest is
                    // the system resolver's answer written back at ttl 60.
                    if !supports_ipv6 && qtype == dns::TYPE_AAAA {
                        return PacketVerdict::Answer(empty_echo(&wire));
                    }
                    return match resolve_local(&name, qtype, self.prefer_ipv6(), 0) {
                        Ok(res) => {
                            let ip = if qtype == dns::TYPE_AAAA {
                                res.ip6.map(|a| a.to_string())
                            } else {
                                res.ip4.map(|a| a.to_string())
                            };
                            match ip {
                                Some(ip) => PacketVerdict::Answer(record_ip_echo(&wire, &ip, 60)),
                                None => PacketVerdict::Answer(empty_echo(&wire)),
                            }
                        }
                        Err(_) => PacketVerdict::Answer(empty_echo(&wire)),
                    };
                }
            }
        }
        // `[v20 length] || !isDomainDirect` — a rewritten packet, assigned
        // servers, or a non-direct rule keeps the named dispatch; only a
        // domain-direct rule may reroute to `$direct`/`system`.
        let server: Option<&str> = if replaced || !servers.is_empty() || !domain_direct {
            None
        } else if !self.upstreams.servers_of(Pool::Direct).is_empty() {
            Some("$direct")
        } else if rules.dns_direct_system {
            Some("system")
        } else {
            None
        };
        self.wire_dispatch(&wire, &servers, server)
    }

    /// The qtype-12 arm — the reverse-name tree: `in-addr.arpa`/`ip6.arpa`
    /// decodes answer PTR records for fake addresses or `"local"`, DNS-SD
    /// browse prefixes answer `"local"`, reserved non-fake names and the
    /// local/service/home suffixes ride mDNS, `._dns-sd.` names ride
    /// "system", and anything unreserved needs `allowDNSAll` to dispatch.
    fn dispatch_ptr(
        &mut self,
        wire: &[u8],
        name: &str,
        allow_dns_all: bool,
        pool: &mut FakeIp,
    ) -> PacketVerdict {
        let browse = dns::is_dns_service_reverse_browse_domain(name);
        if name.ends_with(".in-addr.arpa") {
            let ip = decode_in_addr_arpa(name);
            let reserved = ip.map(|a| is_reserved_ip(IpAddr::V4(a))).unwrap_or(false);
            if reserved {
                if browse {
                    return PacketVerdict::Answer(record_domain_echo(wire, "local", 60));
                }
                let a = ip.expect("a reserved name decoded");
                if pool.is_fake_ip(IpAddr::V4(a)) {
                    return match pool.domain_of(a) {
                        Some(d) => {
                            PacketVerdict::Answer(record_domain_echo(wire, &d.to_string(), 1))
                        }
                        None => PacketVerdict::Answer(empty_echo(wire)),
                    };
                }
                return self.wire_dispatch(wire, &[], Some("mdns"));
            }
        } else if name.ends_with(".ip6.arpa") {
            let ip = dns::decode_ip6_arpa(name);
            let reserved = ip.map(|a| is_reserved_ip(IpAddr::V6(a))).unwrap_or(false);
            if reserved {
                if browse {
                    return PacketVerdict::Answer(record_domain_echo(wire, "local", 60));
                }
                // `fd00:1234:ffff::10` is the tunnel's own v6 address — its
                // PTR answers "local"; any other reserved v6 rides mDNS.
                let a = ip.expect("a reserved name decoded");
                if a != Ipv6Addr::new(0xfd00, 0x1234, 0xffff, 0, 0, 0, 0, 0x10) {
                    return self.wire_dispatch(wire, &[], Some("mdns"));
                }
                return PacketVerdict::Answer(record_domain_echo(wire, "local", 60));
            }
        } else {
            if !name.ends_with(".service.arpa")
                && !name.ends_with(".home.arpa")
                && !name.ends_with(".local")
            {
                let server = name.contains("._dns-sd.").then_some("system");
                return self.wire_dispatch(wire, &[], server);
            }
            return self.wire_dispatch(wire, &[], Some("mdns"));
        }
        // A decoded but unreserved reverse name — `allowDNSAll` lets it ride
        // the general dispatch; otherwise it is refused.
        if allow_dns_all {
            self.wire_dispatch(wire, &[], None)
        } else {
            PacketVerdict::Answer(empty_echo(wire))
        }
    }

    /// `LABEL_159` — the `DLWDNSQuery` send: `servers:` when the host record
    /// named upstreams, `server:` for the pool name the tree picked, or the
    /// type-0 race when neither exists. A successful upstream answer is the
    /// packet's reply verbatim (`writePacket:answer:`); a failed dispatch is
    /// refused like an unparsed question.
    fn wire_dispatch(
        &mut self,
        wire: &[u8],
        servers: &[String],
        server: Option<&str>,
    ) -> PacketVerdict {
        match self.resolve_wire_named(wire, servers, server) {
            Ok(resp) => PacketVerdict::Answer(resp),
            Err(_) => PacketVerdict::Answer(empty_echo(wire)),
        }
    }

    /// `dnsSocket:didReceiveData:`'s answer walk for one wire response: the
    /// first record of the asked type that is not the unspecified address —
    /// `0.0.0.0`/`::` never answer — with the plain-server reserved-IP filter
    /// (`isAllowedPrivateIp && !isLocalFQDN`) and the `supportsIPv6`/IP4P
    /// gates applied. Returns whether the merge produced a family.
    fn absorb(
        &mut self,
        result: &mut DnsResult,
        server: &DnsServer,
        resp: &Response,
        qtype: u16,
        opts: &ResolveOptions,
        host: &str,
        key: &str,
        now: u64,
    ) -> bool {
        let plain = matches!(server.kind, Kind::Udp | Kind::Tcp);
        match qtype {
            dns::TYPE_A => {
                let Some((a, ttl)) = resp
                    .answers
                    .iter()
                    .filter_map(|an| match &an.rdata {
                        RData::A(a) if !a.is_unspecified() => Some((*a, an.ttl)),
                        _ => None,
                    })
                    .next()
                else {
                    return false;
                };
                // The resolve side of `isAllowedPrivateIp` — a reserved
                // answer on a plain server for a non-local name merges only
                // while `ruleOfFinal.isVpn` doesn't name the host; a
                // vpn-bound host's reserved answer is dropped as state 2.
                if plain
                    && !opts.allow_private_ip
                    && !self.rules_ref().allow_private_ip
                    && is_reserved_ip(IpAddr::V4(a))
                    && !is_local_fqdn(host)
                    && self.rules_ref().rule_of_final().is_vpn()
                {
                    return false;
                }
                result.ip4 = Some(a);
                self.save_ip(key, IpAddr::V4(a), ttl, now);
                true
            }
            dns::TYPE_AAAA => {
                let Some((a, ttl)) = resp
                    .answers
                    .iter()
                    .filter_map(|an| match &an.rdata {
                        RData::Aaaa(a) if !a.is_unspecified() => Some((*a, an.ttl)),
                        _ => None,
                    })
                    .next()
                else {
                    return false;
                };
                // `queryWithHost:` — opt-0x08 picks `supportsIPv6` only while
                // `isIPv6Enabled` (the probe verdict) holds; otherwise the
                // query is `supportsIP4P` and only a v4-shaped v6 answer
                // counts. `supportsIP4P` itself only puts the question on the
                // wire; acceptance is the shape. A genuine v6 answer for a
                // v6-less query is discarded as a state-8 skip — the binary's
                // `v34 != 28 || supportsIPv6` outer gate, ahead of reserved.
                let v6_native = opts.supports_ipv6 && !opts.supports_ip4p && self.ipv6_enabled;
                if !v6_native && !is_ip4p_shaped(&a) {
                    return false;
                }
                // The reserved arm is not type-gated on the resolve side: a
                // vpn-bound host's reserved v6 drops the same as a v4 one.
                if plain
                    && !opts.allow_private_ip
                    && !self.rules_ref().allow_private_ip
                    && is_reserved_ip(IpAddr::V6(a))
                    && !is_local_fqdn(host)
                    && self.rules_ref().rule_of_final().is_vpn()
                {
                    return false;
                }
                result.ip6 = Some(a);
                self.save_ip(key, IpAddr::V6(a), ttl, now);
                true
            }
            dns::TYPE_HTTPS => {
                let mut merged = false;
                for an in &resp.answers {
                    let RData::Other(rdata) = &an.rdata else {
                        continue;
                    };
                    if an.rtype != dns::TYPE_HTTPS {
                        continue;
                    }
                    if let Some(rec) = parse_svcb(rdata) {
                        if result.ip4.is_none() {
                            result.ip4 = rec.ipv4_hints.first().copied();
                        }
                        if result.ip6.is_none() {
                            result.ip6 = rec.ipv6_hints.first().copied();
                        }
                        if result.ech.is_none() && !rec.ech.is_empty() {
                            result.ech = Some(rec.ech.clone());
                        }
                        result.expire = now + clamp_ttl(an.ttl);
                        merged = true;
                    }
                }
                if merged {
                    self.save_dns_result(key, result, now);
                }
                merged
            }
            _ => false,
        }
    }

    /// `saveIp:domain:type:ttl:` — merge one address into the context entry;
    /// the entry's expire moves to `now + clamp(ttl)` and its staleTTL comes
    /// from the low-power rule (0 when unset).
    fn save_ip(&mut self, key: &str, ip: IpAddr, ttl: u32, now: u64) {
        // `lowPowerDNSStaleTTLForDomain:` — the entry's stale window comes
        // from the rule manager, not the answer.
        let stale_ttl = self.rules_ref().low_power_dns_stale_ttl(key);
        let mut cache = self.context.entries.write().expect("dns cache");
        let entry = cache.entry(key.to_string()).or_default();
        match ip {
            IpAddr::V4(a) => entry.ip4 = Some(a),
            IpAddr::V6(a) => entry.ip6 = Some(a),
        }
        entry.expire = now + clamp_ttl(ttl);
        entry.stale_ttl = stale_ttl;
    }

    /// `saveDNSResult:forDomain:` — an HTTPS answer merges field-wise into the
    /// cached entry: only fields the new result carries overwrite.
    fn save_dns_result(&mut self, key: &str, result: &DnsResult, _now: u64) {
        // `staleTTL > 0 ? staleTTL : lowPowerDNSStaleTTLForDomain:` — an
        // answer that already carries a window keeps it.
        let stale_ttl = if result.stale_ttl > 0 {
            result.stale_ttl
        } else {
            self.rules_ref().low_power_dns_stale_ttl(key)
        };
        let mut cache = self.context.entries.write().expect("dns cache");
        match cache.get_mut(key) {
            Some(entry) => {
                if result.ech.is_some() {
                    entry.ech = result.ech.clone();
                }
                if result.ip4.is_some() {
                    entry.ip4 = result.ip4;
                }
                if result.ip6.is_some() {
                    entry.ip6 = result.ip6;
                }
                entry.expire = result.expire;
                entry.stale_ttl = stale_ttl;
            }
            None => {
                cache.insert(key.to_string(), result.clone());
            }
        }
    }

    /// `writeTo:` → one wire send through the server's own transport with the
    /// answer's id checked against the question's — `createSocketWithServer:`'s
    /// transport choice plus the truncated-UDP→TCP retry. The raw answer goes
    /// back so the packet path can rewrite its id without a re-parse.
    fn exchange_wire_raw(
        &mut self,
        server: &DnsServer,
        query: &[u8],
        id: u16,
        retries: u32,
        deadline: Instant,
    ) -> Result<Vec<u8>, String> {
        let answer = if server.is_doh() && !server.is_doh3() {
            self.exchange_doh_upgradable(server, query, retries, deadline)
        } else {
            // `createSocketWithServer:` — every other transport lands on its
            // pooled socket: isTCP/isDoT → DotSocket, isDoH3/isDoQ →
            // DoqSocket, isDNSCrypt → DNSCryptSocket, else → PlainSocket.
            self.exchange_pooled(server, query, retries, deadline)
        }
        .map_err(|e| e.to_string())?;
        if answer.len() < 12 {
            return Err("DNS reply is shorter than its header".into());
        }
        // A response that does not carry the question's id is not an answer to
        // this question — taking it is how a forged reply gets into the cache.
        let got = u16::from_be_bytes([answer[0], answer[1]]);
        if got != id {
            return Err(format!(
                "the reply carried id {got} and the query carried {id}"
            ));
        }
        // TC is bit 0x02 of the first flags byte — `0x0200` in the header
        // word, which is `answer[2]` on the wire.
        let truncated = answer.len() > 3 && answer[2] & 0x02 != 0;
        if truncated
            && server.kind == Kind::Udp
            && !server.is_dot()
            && !server.is_mdns
            && self.effective_proxy(server).is_none()
        {
            return self.exchange_stream_raw(server, query, id);
        }
        Ok(answer)
    }

    /// The parsed form of `exchange_wire_raw` — what the merge walks.
    fn exchange_wire(
        &mut self,
        server: &DnsServer,
        query: &[u8],
        id: u16,
        retries: u32,
        deadline: Instant,
    ) -> Result<Response, String> {
        dns::parse(&self.exchange_wire_raw(server, query, id, retries, deadline)?)
    }

    /// `writeFallbackDNSData:` — the framed TCP re-send of a wire id with the
    /// same id check the first send got. For a UDP server the stream is the
    /// plain socket's lazily created fallback transport.
    fn exchange_stream_raw(
        &mut self,
        server: &DnsServer,
        query: &[u8],
        id: u16,
    ) -> Result<Vec<u8>, String> {
        if server.is_mdns {
            // `DLWMDNSSocket` carries no `writeFallbackDNSData:` arm.
            return Err("an mdns socket has no fallback stream".into());
        }
        if server.kind == Kind::Udp && !server.is_dot() && self.effective_proxy(server).is_some() {
            return Err("a proxied DNS datagram has no direct TCP fallback".into());
        }
        let answer = if server.kind == Kind::Udp && !server.is_dot() {
            self.exchange_udp_fallback(server, query)
        } else {
            // `supportsRetry` is 0 for the stream classes — the deadline
            // reaches `run_pooled` only through the plain socket's arm.
            self.exchange_pooled(server, query, 0, Instant::now())
        }
        .map_err(|e| e.to_string())?;
        if answer.len() < 12 {
            return Err("DNS fallback reply is shorter than its header".into());
        }
        let got = u16::from_be_bytes([answer[0], answer[1]]);
        if got != id {
            return Err(format!(
                "the TCP retry carried id {got} and the query carried {id}"
            ));
        }
        Ok(answer)
    }

    /// The parsed form of `exchange_stream_raw`.
    fn exchange_stream_checked(
        &mut self,
        server: &DnsServer,
        query: &[u8],
        id: u16,
    ) -> Result<Response, String> {
        dns::parse(&self.exchange_stream_raw(server, query, id)?)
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

    /// `createSocketWithServer:keepAlive:` — dial the socket class the server
    /// claims, for `dnsSockets[key]` to hold. Every pooled server is the
    /// keep-alive kind here (configured pools); ad-hoc dispatch is the
    /// fallback transport the UDP entry carries.
    fn dial_pooled(&mut self, server: &DnsServer) -> io::Result<Pooled> {
        if server.is_dnscrypt() {
            return crate::dnscrypt::Socket::connect(server, self.timeout)
                .map(Pooled::Dnscrypt)
                .map_err(io::Error::from);
        }
        if server.kind == Kind::Udp && !server.is_dot() && !server.is_mdns {
            if let Some(relay) = self.dial_plain_via_proxy(server)? {
                return Ok(relay);
            }
        }
        // `-[DLWDotSocket connectWithServer:]` → `-[DLWDobSocket
        // lookupHost:port:]` — `hasNewProxy` elects the proxy arm: `proxy=`
        // present, the server isn't the direct pool's (`!isDirect`), and
        // `policy.isVpn` — the resolved policy server exists (or the name
        // is TAILSCALE). Any other `proxy=` answer falls through to the
        // direct dial the else arm makes — `resolvePtrWithDomain:` then
        // `connectToAddress:`.
        if server.proxy().is_some() && !server.is_direct && (server.is_dot() || server.is_tcp()) {
            if let Some(pooled) = self.dial_via_proxy(server)? {
                return Ok(pooled);
            }
        }
        let addr = self.socket_addr(server).map_err(io::Error::other)?;
        if server.is_mdns {
            let sock = UdpSocket::bind("0.0.0.0:0")?;
            crate::poller::udp_no_connreset(&sock);
            sock.set_read_timeout(Some(self.timeout))?;
            sock.set_write_timeout(Some(self.timeout))?;
            return Ok(Pooled::Mdns(sock));
        }
        if server.is_doh3() || server.is_doq() {
            return crate::doq::Socket::connect(server, addr, self.roots.clone(), self.timeout)
                .map(Pooled::Doq);
        }
        // `connectWithServer:`'s probeH3 arm — `h3=true` on an https/h2 URL,
        // with neither kill bit, leaves the socket h3-only: the transport is
        // the `DLWDoqSocket` child from the first connect and no TCP exists.
        if server.is_doh()
            && server.probe_h3()
            && !server.no_h2()
            && !server.no_h3()
            && self.effective_proxy(server).is_none()
        {
            return crate::doq::Socket::connect(server, addr, self.roots.clone(), self.timeout)
                .map(Pooled::Doq);
        }
        if server.is_dot() {
            let sock = dial_tcp(addr, self.timeout)?;
            let roots = self
                .roots
                .clone()
                .unwrap_or_else(|| Arc::new(crate::tls::public_roots()));
            let tls = tls::connect_with(
                sock,
                server.peer(),
                roots,
                &[b"dot".to_vec()],
                server.skip_cert_verify(),
                server.pin_sha256(),
                None,
            )?;
            return Ok(Pooled::Tls(tls));
        }
        if server.is_tcp() {
            return dial_tcp(addr, self.timeout)
                .and_then(native_tcp::TcpChannel::from_stream)
                .map(Pooled::Tcp);
        }
        udp_dial(addr, self.timeout).map(|sock| Pooled::Udp {
            sock,
            fallback: None,
        })
    }

    /// `-[DLWDobSocket lookupProxyHost:port:]` — `dnsServer.policy.server`
    /// resolves the `proxy=` name through the rule manager's group chase
    /// (absent → "proxy unavailable" and the socket closes); the resolved
    /// server builds via `backendWithServer:group:delegate:`, where this
    /// socket's `isPreTLSBackendRequired` adds `initWithPreTLSWrapBackend:`
    /// and the node's `needsTLSWrapBackend && supportsPluginMux` stacks
    /// `initWithNextTLSWrapBackend:` on top. `backendConnectWithHost:
    /// onPort:isConnect:` then carries the resolver's host:port — `dial`
    /// with the exit-first hop list lands the physical connect on the
    /// entry node the way `socket.connectToHost:backend.finalHost` does.
    /// `-[DLWDobSocket lookupProxyHost:port:]` — `None` answers `isVpn=0`:
    /// `serverWithName:` resolves the policy name to nothing (the built-in
    /// `DIRECT`/`REJECT`/`REJECT-*` names return nil there too), so the
    /// caller falls through to `lookupHost:`'s direct dial. `Some` is the
    /// full `backendWithServer:group:delegate:` build with this socket's
    /// unconditional `isPreTLSBackendRequired` wrap on top.
    fn dial_via_proxy(&mut self, server: &DnsServer) -> io::Result<Option<Pooled>> {
        let Some(hops) = self.proxy_path(server)? else {
            return Ok(None);
        };
        let _scope = DialResolveScope::enter();
        let hops = hops.as_ref();
        let reg = crate::backend::Registry::builtin();
        let refs: Vec<&crate::backend::Server> = hops.iter().collect();
        // `backendWithServer:delegate:depth:` — the recursive hop build.
        let mut backend = reg.build_named_chain(&refs, 0).map_err(io::Error::other)?;
        // `isPreTLSBackendRequired` — `-[DLWDotSocket]` answers `!isTCP`,
        // so only a `tls://` (isDoT) server wraps: TLS terminates at the
        // resolver. A `tcp://` server rides the same DobSocket chain in
        // cleartext — no wrap. The delegate's `backendPreTlsSettings` are
        // the DNS server's own (`peer` → SNI/verify name,
        // `skip-cert-verify`, ALPN `dot`), the dict
        // `-[DLWDotSocket backendPreTlsSettings]` hands `startTLS:`.
        if server.is_dot() {
            backend = reg.build_pre_tls_with(
                backend,
                crate::backend::TlsBackend::tls_wrap_with(
                    server.peer(),
                    vec![b"dot".to_vec()],
                    server.skip_cert_verify(),
                ),
            );
        }
        // The standalone funnel's nextTLS arm — a plugin-mux tls-wrap node
        // lifts TLS above the whole (preTLS) backend.
        if let Some(first) = hops.first() {
            if first.needs_tls_wrap() && first.supports_plugin_mux() {
                backend = reg.build_next_tls(backend, first);
            }
        }
        // `socket.connectToAddress:` — `resolvePtrWithDomain:` rewrites the
        // *resolver* name before the chain dials it.
        let host = self
            .rules
            .as_ref()
            .and_then(|r| r.resolve_ptr(&server.host))
            .unwrap_or(&server.host)
            .to_string();
        backend
            .dial(&format!("{host}:{}", server.port))
            .map(|s| Some(Pooled::Dob(s)))
    }

    /// `dnsSocket:didConnectToServer:` — a fresh socket's first act under
    /// `allowDNSProbe` is an A query for `IPv6PoberServer`, written
    /// unconditionally (`type:1`); a socket the probe cannot ride is marked
    /// failed before a real query goes out on it.
    fn dial_checked(&mut self, server: &DnsServer) -> io::Result<Pooled> {
        let mut pooled = self.dial_pooled(server)?;
        if self.allow_dns_probe {
            if let Some(host) = self.probe.host.clone() {
                if let Ok(q) = dns::query_a(self.next_ids().0, &host) {
                    let timeout = self.timeout;
                    // `type:1` — the probe write is unconditional and is not
                    // on the query's retry clock, so a dead probe answer
                    // fails the socket without re-sends.
                    run_pooled(
                        &mut pooled,
                        server,
                        &q,
                        timeout,
                        0,
                        Instant::now() + timeout,
                    )
                    .map_err(|e| {
                        io::Error::new(e.kind(), format!("the connect probe failed: {e}"))
                    })?;
                }
            }
        }
        Ok(pooled)
    }

    /// One exchange on the pooled socket — `writeTo:` on a socket the tunnel
    /// already holds. A failed relay waits for the next query to connect again
    /// (`upgradeRelay` → waiting → `writeData:`). Other transports retain their
    /// existing single-redial compatibility behavior.
    fn exchange_pooled(
        &mut self,
        server: &DnsServer,
        query: &[u8],
        retries: u32,
        deadline: Instant,
    ) -> io::Result<Vec<u8>> {
        let key = server.address().to_string();
        if self.sockets.get(&key).is_some_and(Pooled::is_relay) {
            let mut pooled = self.sockets.remove(&key).unwrap();
            if self.idle_relay_usable(&mut pooled) {
                self.sockets.insert(key.clone(), pooled);
            }
        }
        if !self.sockets.contains_key(&key) {
            let pooled = self.dial_checked(server)?;
            self.sockets.insert(key.clone(), pooled);
        }
        let timeout = self.timeout;
        let relay = self.sockets.get(&key).is_some_and(Pooled::is_relay);
        match run_pooled(
            self.sockets.get_mut(&key).expect("pooled"),
            server,
            query,
            timeout,
            retries,
            deadline,
        ) {
            Ok(answer) => Ok(answer),
            // `send error`/`recv error` kill the socket; a bare timeout is
            // the binary's EAGAIN arm — a resume, not a kill — so a silent
            // server keeps its socket and does not get a re-dial's send.
            Err(e) if e.kind() == io::ErrorKind::TimedOut => Err(e),
            Err(e) if e.kind() == io::ErrorKind::WouldBlock => Err(e),
            Err(e) if relay => {
                // A replacement relay connects only when a later write arrives.
                // A successful UDP send is never replayed by the close handler.
                self.sockets.remove(&key);
                Err(e)
            }
            Err(_) => {
                // `canFallbackTransportForQueryId:` is a `DLWDohSocket`
                // override — the `DLWDNSBaseSocket` original returns 0, so a
                // bare `h3://`/`doq://` `DLWDoqSocket` failure takes the
                // plain evict-and-redial path. The h3→h2 re-write exists
                // only on an https socket's *upgrade* channel, which
                // `exchange_doh_upgradable` owns.
                self.sockets.remove(&key);
                let mut pooled = self.dial_checked(server)?;
                // The re-dial is a fresh socket, not a retry tick — the same
                // deadline still bounds it.
                let again = run_pooled(&mut pooled, server, query, timeout, 0, deadline);
                if again.is_ok() {
                    self.sockets.insert(key, pooled);
                }
                again
            }
        }
    }

    /// The plain socket's lazy fallback transport — `writeFallbackDNSData:`'s
    /// TCP stream, kept on the UDP socket once created. A dead stream is
    /// redialed once, the `upgrade` fold.
    fn exchange_udp_fallback(&mut self, server: &DnsServer, query: &[u8]) -> io::Result<Vec<u8>> {
        if self.effective_proxy(server).is_some() || server.is_dot() || server.is_mdns {
            return Err(io::Error::new(
                io::ErrorKind::Unsupported,
                "DNS transport cannot fall back to direct TCP",
            ));
        }
        // The TCP upgrade re-sends through `writeDNSData:` — the ECS arm
        // belongs to this write too.
        let ecs;
        let query = match server.ecs_apply(query) {
            Some(rewritten) => {
                ecs = rewritten;
                &ecs[..]
            }
            None => query,
        };
        let key = server.address().to_string();
        if !matches!(self.sockets.get(&key), Some(Pooled::Udp { .. })) {
            let pooled = self.dial_checked(server)?;
            self.sockets.insert(key.clone(), pooled);
        }
        let addr = self.socket_addr(server).map_err(io::Error::other)?;
        let timeout = self.timeout;
        let Pooled::Udp { fallback, .. } = self.sockets.get_mut(&key).expect("udp entry") else {
            unreachable!()
        };
        if fallback.is_none() {
            *fallback = Some(native_tcp::TcpChannel::from_stream(dial_tcp(
                addr, timeout,
            )?)?);
        }
        match fallback
            .as_mut()
            .expect("fallback")
            .exchange(query, Instant::now() + timeout)
        {
            Ok(answer) => Ok(answer),
            Err(_) => {
                *fallback = Some(native_tcp::TcpChannel::from_stream(dial_tcp(
                    addr, timeout,
                )?)?);
                fallback
                    .as_mut()
                    .expect("fallback")
                    .exchange(query, Instant::now() + timeout)
            }
        }
    }

    /// `DLWDohSocket`'s connect-block dispatch: `noH2` leaves only h1,
    /// `noH3`/`isInProxyPass` drops the h3 candidate, else `probeH3`
    /// (`h3=true`) drops h1/h2 — an h3-only socket whose failure has no h2
    /// fallback (`canFallbackTransportForQueryId:` needs `(flags & 0x24) ==
    /// 4`). On the h1/h2 path an `alt-svc` `h3` answer arms the upgrade —
    /// the next write rides the `#h3` channel (`H3Address`) — and that
    /// channel's failure is `dnsSocketDidClose:`: the pending query
    /// re-writes on the h2 channel and h3 is marked dead.
    fn exchange_doh_upgradable(
        &mut self,
        server: &DnsServer,
        query: &[u8],
        retries: u32,
        deadline: Instant,
    ) -> io::Result<Vec<u8>> {
        let h3_off = server.no_h2() || server.no_h3() || self.effective_proxy(server).is_some();
        if server.probe_h3() && !h3_off {
            return self.exchange_pooled(server, query, retries, deadline);
        }
        if !h3_off
            && self
                .h3_upgrade
                .get(server.address())
                .is_some_and(|s| s.live && !s.dead)
        {
            match self.exchange_doh3(server, query, deadline) {
                Ok(answer) => return Ok(answer),
                Err(e) => {
                    // `dnsSocketDidClose:` sets `0x100` on a channel loss; a
                    // bare query timeout leaves the channel live. The failed
                    // query then re-writes over the parent's TCP channel
                    // (`writeFallbackDNSData:` → `writeTCPData:`) only while
                    // `allowsH3Fallback` holds — `h3-fallback=false` makes
                    // the h3 failure the query's failure.
                    if !matches!(
                        e.kind(),
                        io::ErrorKind::TimedOut | io::ErrorKind::WouldBlock
                    ) {
                        self.h3_upgrade
                            .entry(server.address().to_string())
                            .or_default()
                            .dead = true;
                    }
                    return if server.h3_fallback() {
                        self.exchange_doh(server, query)
                    } else {
                        Err(e)
                    };
                }
            }
        }
        self.exchange_doh(server, query)
    }

    /// The alt-svc upgrade channel: `H3Address` (`address` + `#h3`) keys the
    /// pooled `DLWDoqSocket` so it lives beside — not under — the h1/h2
    /// socket it was learned on.
    fn exchange_doh3(
        &mut self,
        server: &DnsServer,
        query: &[u8],
        deadline: Instant,
    ) -> io::Result<Vec<u8>> {
        let key = format!("{}#h3", server.address());
        if !self.sockets.contains_key(&key) {
            let addr = self.socket_addr(server).map_err(io::Error::other)?;
            let pooled =
                crate::doq::Socket::connect(server, addr, self.roots.clone(), self.timeout)
                    .map(Pooled::Doq)?;
            self.sockets.insert(key.clone(), pooled);
        }
        let timeout = self.timeout;
        let out = run_pooled(
            self.sockets.get_mut(&key).expect("pooled"),
            server,
            query,
            timeout,
            0,
            deadline,
        );
        // A query timeout is the EAGAIN arm — the channel stays; only a
        // socket-level failure evicts it (`dnsSocketDidClose:`).
        if matches!(&out, Err(e) if !matches!(e.kind(), io::ErrorKind::TimedOut | io::ErrorKind::WouldBlock))
        {
            self.sockets.remove(&key);
        }
        out
    }

    /// `DLWDohSocket`: TLS to the DoH peer with ALPN `["h2", "http/1.1"]`.
    /// An `http/1.1` socket is pooled and its POST repeats per query; an h2
    /// session is per-exchange state, so its socket stays fresh (the binary
    /// holds the session on the socket — the sync fold keeps the transport
    /// contract without the h2 session object).
    fn exchange_doh(&mut self, server: &DnsServer, query: &[u8]) -> io::Result<Vec<u8>> {
        self.exchange_doh_keyed(server, query, &server.address().to_string())
    }

    fn exchange_doh_keyed(
        &mut self,
        server: &DnsServer,
        query: &[u8],
        key: &str,
    ) -> io::Result<Vec<u8>> {
        // `writeDNSData:type:`/`writeFallbackDNSData:type:` both apply the
        // pinned subnet before the query leaves on the TLS channel.
        let ecs;
        let query = match server.ecs_apply(query) {
            Some(rewritten) => {
                ecs = rewritten;
                &ecs[..]
            }
            None => query,
        };
        if let Some(Pooled::Tls(tls)) = self.sockets.get_mut(key) {
            match doh::exchange(tls, false, server, query) {
                Ok(answer) => {
                    self.note_h3_advertised(server, &answer);
                    return Ok(answer.body);
                }
                Err(_) => {
                    self.sockets.remove(key);
                }
            }
        }
        let addr = self.socket_addr(server).map_err(io::Error::other)?;
        let sock = dial_tcp(addr, self.timeout)?;
        let roots = self
            .roots
            .clone()
            .unwrap_or_else(|| Arc::new(crate::tls::public_roots()));
        // `flags & 4` clear (`noH2`) sends no ALPN list — the peer's default
        // is HTTP/1.1, which is what the socket then runs.
        let alpn: &[Vec<u8>] = if server.no_h2() {
            &[]
        } else {
            &[b"h2".to_vec(), b"http/1.1".to_vec()]
        };
        let mut tls = tls::connect_with(
            sock,
            server.peer(),
            roots,
            alpn,
            server.skip_cert_verify(),
            server.pin_sha256(),
            None,
        )?;
        let h2 = tls.alpn().as_deref() == Some(b"h2");
        let answer = doh::exchange(&mut tls, h2, server, query)?;
        if !h2 {
            self.sockets.insert(key.to_string(), Pooled::Tls(tls));
        }
        self.note_h3_advertised(server, &answer);
        Ok(answer.body)
    }

    /// `on_header`'s `alt-svc` arm: `(flags & 8) && quic == nil` — the socket
    /// spawns the `DLWDoqSocket` child and `connectWithServer:`s it on the
    /// same server, so a later write can ride h3. The kill bits (`noH2`,
    /// `noH3`, `isInProxyPass`) and the `0x100` dead flag keep it from
    /// arming.
    fn note_h3_advertised(&mut self, server: &DnsServer, answer: &doh::Answer) {
        if !answer.h3_advertised
            || server.no_h2()
            || server.no_h3()
            || self.effective_proxy(server).is_some()
        {
            return;
        }
        let st = self
            .h3_upgrade
            .entry(server.address().to_string())
            .or_default();
        if !st.dead {
            st.live = true;
        }
    }
}

/// `parseDotBuffer:`'s shape for a single answer: the two-byte length, then
/// that many bytes. Reads are exact - a short read is a truncated stream, not a
/// shorter message.
fn read_frame<R: Read + ?Sized>(r: &mut R) -> io::Result<Vec<u8>> {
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

/// `saveIp:domain:type:ttl:`'s clamp: under a minute is kept a minute, three
/// hundred to six hundred is folded to three hundred, and nothing is held
/// longer than ten minutes.
fn clamp_ttl(ttl: u32) -> u64 {
    let t = ttl as u64;
    if t < 60 {
        60
    } else if t < 300 {
        t
    } else if t <= 600 {
        300
    } else {
        600
    }
}

/// `isLocalFQDN` — the names the local resolver owns: a bare label, or the
/// `local`/`localhost` suffixes the predicate enumerates.
fn is_local_fqdn(host: &str) -> bool {
    let h = host.trim_end_matches('.');
    !h.contains('.') || h.ends_with(".local") || h.ends_with(".localhost")
}

/// `decodeInAddrArpa` — scans backward over the four labels immediately
/// before `.in-addr.arpa`, accumulating decimal digits into octet slots;
/// leading labels are ignored, missing slots stay zero, and non-digit bytes
/// wrap into the slot the way the binary's byte arithmetic does.
fn decode_in_addr_arpa(host: &str) -> Option<Ipv4Addr> {
    let h = host.strip_suffix(".in-addr.arpa")?;
    let mut octets = [0u8; 4];
    let mut slot = 0usize;
    let mut mul: i64 = 1;
    for &c in h.as_bytes().iter().rev() {
        if c == b'.' {
            slot += 1;
            if slot == 4 {
                break;
            }
            mul = 1;
        } else {
            octets[slot] = octets[slot].wrapping_add(((c as i64 - 48) * mul) as u8);
            mul *= 10;
        }
    }
    Some(Ipv4Addr::from(octets))
}

/// The packet path's outcome — `writePacket:` variants produce an answer to
/// write back; the reject-drop arm consumes the packet silently.
pub enum PacketVerdict {
    /// `writePacket:answer:`/`writePacket:ip:ttl:`/`writeEmptyPacket:` —
    /// response bytes for the client.
    Answer(Vec<u8>),
    /// `isRejectDrop` — nothing is written.
    Drop,
}

/// The packet path's question-name read — `parseRecord:record:section:`'s
/// name field (`v110`) run through `lowercaseString`. An unparsable packet
/// yields the empty string.
fn question_host(packet: &[u8]) -> String {
    dns::parse(packet)
        .map(|r| r.question.to_ascii_lowercase())
        .unwrap_or_default()
}

/// `writeEmptyPacket:` — the NXDOMAIN echo; a payload too short to patch is
/// answered with nothing at all.
fn empty_echo(packet: &[u8]) -> Vec<u8> {
    dns::nxdomain_echo(packet).unwrap_or_default()
}

/// `writePacket:ip:ttl:` — the fabricated address answer; a construction
/// failure falls to the NXDOMAIN echo rather than silence.
fn record_ip_echo(packet: &[u8], ip: &str, ttl: u32) -> Vec<u8> {
    dns::record_ip(packet, ip, ttl).unwrap_or_else(|_| empty_echo(packet))
}

/// `recordWithData:domain:ttl:queryId:` + `writePacket:answer:` — the PTR
/// answer; same failure fold as the address record.
fn record_domain_echo(packet: &[u8], domain: &str, ttl: u32) -> Vec<u8> {
    dns::record_domain(packet, domain, ttl).unwrap_or_else(|_| empty_echo(packet))
}

/// `resolveLocal:` + `syslibResolve:` — a dot-less name gains `.local`,
/// `getaddrinfo` answers with `ai_family` gated by the question's type
/// (1 → AF_INET, 28 → AF_INET6), and only the *head* address is the result:
/// `v9`/`v10` are mutually exclusive, so under `preferIPv6` a v4-shaped head
/// resolves to nothing (`v13 = v9 ? preferIPv6 : 1; v14 = v13 ? v10 : v9`).
fn resolve_local(host: &str, qtype: u16, prefer_ipv6: bool, now: u64) -> Result<DnsResult, String> {
    let host = if host.contains('.') {
        host.to_string()
    } else {
        format!("{host}.local")
    };
    let addrs: Vec<SocketAddr> = (host.as_str(), 0)
        .to_socket_addrs()
        .map_err(|e| format!("the local resolver had no answer for {host}: {e}"))?
        .collect();
    // `ai_family` — the question's family narrows the list before the head
    // is taken.
    let head = match qtype {
        dns::TYPE_A => addrs.iter().find(|a| a.is_ipv4()),
        dns::TYPE_AAAA => addrs.iter().find(|a| a.is_ipv6()),
        _ => addrs.first(),
    };
    let (v4, v6) = match head.map(|a| a.ip()) {
        Some(IpAddr::V4(a)) => (Some(a), None),
        Some(IpAddr::V6(a)) => (None, Some(a)),
        None => (None, None),
    };
    let pick = if v4.is_some() && !prefer_ipv6 {
        v4.map(IpAddr::V4)
    } else {
        v6.map(IpAddr::V6)
    };
    match pick {
        Some(IpAddr::V4(a)) => Ok(DnsResult {
            ip4: Some(a),
            expire: now + 60,
            ..Default::default()
        }),
        Some(IpAddr::V6(a)) => Ok(DnsResult {
            ip6: Some(a),
            expire: now + 60,
            ..Default::default()
        }),
        _ => Err(format!("the local resolver had no answer for {host}")),
    }
}

/// The binary's IP4P shape mark on a v6 answer: the Teredo/v4-carried form
/// `2001:0000::/80` — `rdata[0..2] == 0x2001` and the next eight bytes zero.
fn is_ip4p_shaped(a: &Ipv6Addr) -> bool {
    let o = a.octets();
    o[0] == 0x20 && o[1] == 0x01 && o[2..10].iter().all(|b| *b == 0)
}

/// `isReservedIP:` — the reserved ranges `isAllowedPrivateIp` consults before
/// a private answer is accepted for a non-local name.
/// The per-record scan in `dnsSocket:didReceiveData:fromServer:` — the
/// packet-facing arm fires on the first A record whose rdata is reserved
/// (`v65 = (v34 == 1) && rdata`; AAAA records are not packet-substituted).
fn answer_has_reserved_a(answer: &[u8]) -> bool {
    dns::parse(answer)
        .map(|resp| {
            resp.answers
                .iter()
                .any(|an| matches!(&an.rdata, RData::A(a) if is_reserved_ip(IpAddr::V4(*a))))
        })
        .unwrap_or(false)
}

fn is_reserved_ip(ip: IpAddr) -> bool {
    match ip {
        IpAddr::V4(a) => {
            let o = a.octets();
            match o[0] {
                0 | 10 | 127 | 255 => true,
                224..=254 => true,        // 224/4 multicast and 240/4 reserved
                100 => o[1] & 0xC0 == 64, // 100.64/10
                169 => o[1] == 254,       // 169.254/16
                172 => o[1] & 0xF0 == 16, // 172.16/12
                192 => match o[1] {
                    0 => o[2] == 0 || o[2] == 2, // 192.0.0/24, 192.0.2/24
                    168 => true,                 // 192.168/16
                    _ => false,
                },
                198 => (o[1] & 0xFE) == 18 || (o[1] == 51 && o[2] == 100), // 198.18/15, 198.51.100/24
                203 => o[1] == 0 && o[2] == 113,                           // 203.0.113/24
                _ => false,
            }
        }
        IpAddr::V6(a) => {
            if a.is_unspecified() || a.is_loopback() || a.is_multicast() {
                return true;
            }
            let s = a.segments();
            s[0] & 0xFFC0 == 0xFE80          // fe80::/10 link-local
                || s[0] & 0xFE00 == 0xFC00   // fc00::/7 unique-local
                || (s[0] == 0x2001 && s[1] == 0x0DB8) // 2001:db8::/32 documentation
                || a
                    .to_ipv4_mapped()
                    .is_some_and(|v4| is_reserved_ip(IpAddr::V4(v4)))
        }
    }
}

/// `DLWDNSHTTPSRecord` — the fields of a type-65 (SVCB/HTTPS) rdata the result
/// merge consumes: target, ALPN, port, address hints and the ECH blob.
#[derive(Clone, Debug, Default)]
struct SvcbRecord {
    priority: u16,
    target: String,
    alpn: Vec<String>,
    no_default_alpn: bool,
    port: Option<u16>,
    ipv4_hints: Vec<Ipv4Addr>,
    ipv6_hints: Vec<Ipv6Addr>,
    ech: Vec<u8>,
}

/// `responseWithRData:length:` — the SVCB wire form: priority, an
/// uncompressed target name, then strictly-ordered `key/len/value` params.
/// A malformed parameter value discards the record; an out-of-order key just
/// stops the walk and keeps what was already parsed, which is what the
/// binary's break-not-return does.
fn parse_svcb(r: &[u8]) -> Option<SvcbRecord> {
    if r.len() < 3 {
        return None;
    }
    let priority = u16::from_be_bytes([r[0], r[1]]);
    let mut pos = 2usize;
    let mut target = String::new();
    loop {
        let l = *r.get(pos)? as usize;
        pos += 1;
        if l == 0 {
            break;
        }
        if l & 0xC0 != 0 || pos + l > r.len() {
            return None;
        }
        if !target.is_empty() {
            target.push('.');
        }
        target.push_str(&String::from_utf8_lossy(&r[pos..pos + l]));
        pos += l;
    }
    let mut rec = SvcbRecord {
        priority,
        target,
        ..Default::default()
    };
    let mut last_key = 0u16;
    let mut first = true;
    while pos < r.len() {
        if pos + 4 > r.len() {
            return None;
        }
        let key = u16::from_be_bytes([r[pos], r[pos + 1]]);
        let len = u16::from_be_bytes([r[pos + 2], r[pos + 3]]) as usize;
        pos += 4;
        if pos + len > r.len() {
            return None;
        }
        let v = &r[pos..pos + len];
        pos += len;
        if !first && key <= last_key {
            break;
        }
        first = false;
        last_key = key;
        match key {
            1 => {
                let mut i = 0usize;
                while i < v.len() {
                    let l = v[i] as usize;
                    i += 1;
                    if i + l > v.len() {
                        return None;
                    }
                    rec.alpn
                        .push(String::from_utf8_lossy(&v[i..i + l]).into_owned());
                    i += l;
                }
            }
            2 => rec.no_default_alpn = true,
            3 => {
                if v.len() != 2 {
                    return None;
                }
                rec.port = Some(u16::from_be_bytes([v[0], v[1]]));
            }
            4 => {
                if v.len() % 4 != 0 {
                    return None;
                }
                rec.ipv4_hints = v
                    .chunks_exact(4)
                    .map(|c| Ipv4Addr::new(c[0], c[1], c[2], c[3]))
                    .collect();
            }
            5 => rec.ech = v.to_vec(),
            6 => {
                if v.len() % 16 != 0 {
                    return None;
                }
                rec.ipv6_hints = v
                    .chunks_exact(16)
                    .map(|c| {
                        let mut o = [0u8; 16];
                        o.copy_from_slice(c);
                        Ipv6Addr::from(o)
                    })
                    .collect();
            }
            _ => {}
        }
    }
    Some(rec)
}

/// The completion matrix `dnsSocket:didReceiveData:` applies after a merge:
/// `count` is sends still outstanding; an AAAA merge finishes early under
/// `preferIPv6 || !supportsIPv4`, an A merge under `!preferIPv6`, and an
/// HTTPS merge is treated by whichever family its hints filled — with the
/// `echOnly && hasEch` gate applying to every type.
fn query_satisfied(result: &DnsResult, qtype: u16, count: usize, opts: &ResolveOptions) -> bool {
    if count == 0 {
        return true;
    }
    if opts.ech_only && result.has_ech() {
        return true;
    }
    match qtype {
        dns::TYPE_AAAA => opts.prefer_ipv6 || !opts.supports_ipv4,
        dns::TYPE_A => !opts.prefer_ipv6,
        dns::TYPE_HTTPS => {
            if opts.prefer_ipv6 && result.has_ipv6() {
                true
            } else if !opts.prefer_ipv6 && result.has_ipv4() {
                true
            } else {
                false
            }
        }
        _ => false,
    }
}

/// One UDP exchange: send the query, and read until the reply for it arrives.
/// `DLWUdpSocket` setup: bound wildcard for the peer's family, timeouts, and
/// `connect` so a reply from anyone else is dropped by the kernel rather
/// than parsed — an off-path forgery has to guess the port as well as the
/// query id, and the port is what connecting fixes.
fn udp_dial(server: SocketAddr, timeout: Duration) -> io::Result<UdpSocket> {
    let bind: SocketAddr = if server.is_ipv4() {
        "0.0.0.0:0".parse().expect("v4 bind")
    } else {
        "[::]:0".parse().expect("v6 bind")
    };
    let sock = UdpSocket::bind(bind)?;
    sock.set_read_timeout(Some(timeout))?;
    sock.set_write_timeout(Some(timeout))?;
    sock.connect(server)
        .map_err(|_| io::Error::other("connect error"))?;
    // Windows turns an ICMP port-unreachable from an earlier send into a
    // WSAECONNRESET on the next recv — a transient that reads as a fatal
    // "recv error". lwIP UDP has no such state, and the binary's socket is
    // one too; opt out so unreachable replies stay a timeout, not a kill.
    crate::poller::udp_no_connreset(&sock);
    Ok(sock)
}

/// One datagram out, the matching one back — `send error => %@:%hu, %s` /
/// `recv error => %s` are `DLWUdpSocket`'s kill literals (timeouts stay a
/// bare timeout — the binary's EAGAIN arm is a resume, not a kill). A reply
/// whose id is not this query's is stray, not fatal.
///
/// `DNSQueryDidQuery:number:` — a query holding no answer at a retry tick
/// re-writes `aData`/`aaaaData` to every socket whose `supportsRetry` holds
/// (the plain UDP socket, as long as the id has not gone TCP-fallback; the
/// stream classes and mDNS never re-send). The retry clock fires at 1.5s
/// intervals, so each wait below is capped at the tick and the same wire
/// bytes — hence the same query id — go out again while `retries` remain
/// and the query `deadline` has not passed.
const RETRY_TICK: Duration = Duration::from_millis(1500);

fn udp_exchange(
    sock: &UdpSocket,
    query: &[u8],
    timeout: Duration,
    retries: u32,
    deadline: Instant,
) -> io::Result<Vec<u8>> {
    let peer = sock
        .peer_addr()
        .unwrap_or_else(|_| "0.0.0.0:0".parse().expect("placeholder"));
    let mut buf = vec![0u8; 4096];
    let mut retries = retries;
    loop {
        sock.send(query).map_err(|e| {
            io::Error::other(format!("send error => {}:{}, {e}", peer.ip(), peer.port()))
        })?;
        loop {
            let left = deadline.saturating_duration_since(std::time::Instant::now());
            if left.is_zero() {
                return Err(io::Error::new(io::ErrorKind::TimedOut, "recv timed out"));
            }
            sock.set_read_timeout(Some(left.min(RETRY_TICK).min(timeout)))
                .ok();
            let n = match sock.recv(&mut buf) {
                Ok(n) => n,
                Err(e)
                    if e.kind() == io::ErrorKind::TimedOut
                        || e.kind() == io::ErrorKind::WouldBlock =>
                {
                    break;
                }
                Err(e) => return Err(io::Error::other(format!("recv error => {e}"))),
            };
            if n >= 2 && buf[..2] == query[..2] {
                return Ok(buf[..n].to_vec());
            }
            // Not this query's answer. Keep waiting rather than failing: a
            // stray reply is not a broken upstream.
        }
        // The tick expired with nothing usable — `writeTo:"again"`.
        if retries == 0
            || deadline
                .saturating_duration_since(std::time::Instant::now())
                .is_zero()
        {
            return Err(io::Error::new(io::ErrorKind::TimedOut, "recv timed out"));
        }
        retries -= 1;
    }
}

/// `DLWMDNSSocket`: the question goes to the multicast group on 5353 and the
/// answer comes back from whoever answered — an unconnected socket, because
/// the reply's source is the responder's own address, not the group's.
/// The same id check `udp_exchange` runs applies.
fn mdns_exchange(
    sock: &UdpSocket,
    server: &DnsServer,
    query: &[u8],
    timeout: Duration,
) -> io::Result<Vec<u8>> {
    let group = format!("{}:{}", server.host, server.port)
        .parse::<SocketAddr>()
        .map_err(io::Error::other)?;
    sock.send_to(query, group).map_err(io::Error::other)?;
    let mut buf = vec![0u8; 4096];
    let deadline = std::time::Instant::now() + timeout;
    loop {
        let (n, _from) = match sock.recv_from(&mut buf) {
            Ok(r) => r,
            Err(e) => return Err(e),
        };
        if n >= 2 && buf[..2] == query[..2] {
            return Ok(buf[..n].to_vec());
        }
        if std::time::Instant::now() >= deadline {
            return Err(io::Error::new(io::ErrorKind::TimedOut, "recv timed out"));
        }
    }
}

/// `DLWDotSocket`'s cleartext dial: connect under the timeout, then the same
/// timeout on both directions of the stream.
fn dial_tcp(addr: SocketAddr, timeout: Duration) -> io::Result<TcpStream> {
    let sock = TcpStream::connect_timeout(&addr, timeout)?;
    // `connect_timeout` drives the deadline on a nonblocking socket and on
    // Windows the mode is not reliably restored — a socket left nonblocking
    // reports WouldBlock on the first read instead of waiting for data.
    sock.set_nonblocking(false)?;
    sock.set_read_timeout(Some(timeout))?;
    sock.set_write_timeout(Some(timeout))?;
    Ok(sock)
}

/// `writeSocketData:`/`parseDotBuffer:` over a live stream: `u16be` length,
/// then the message, and the same frame read back.
fn framed_exchange<S: Read + Write + ?Sized>(s: &mut S, query: &[u8]) -> io::Result<Vec<u8>> {
    let mut framed = Vec::with_capacity(query.len() + 2);
    framed.extend_from_slice(&(query.len() as u16).to_be_bytes());
    framed.extend_from_slice(query);
    s.write_all(&framed)?;
    s.flush()?;
    read_frame(s)
}

/// `writeTo:` on a pooled socket — the variant's own exchange shape: a
/// datagram for the plain socket, a framed message for Dot/TCP and the
/// lazy UDP fallback, an HTTP/1.1 POST for a pooled DoH socket, a QUIC
/// stream for DoqSocket, and the session exchange for DNSCrypt.
fn run_pooled(
    p: &mut Pooled,
    server: &DnsServer,
    query: &[u8],
    timeout: Duration,
    retries: u32,
    deadline: Instant,
) -> io::Result<Vec<u8>> {
    // `writeDNSData:type:` — every socket write applies the server's pinned
    // EDNS client-subnet first; `supportsType:` is the gate.
    let ecs;
    let query = match server.ecs_apply(query) {
        Some(rewritten) => {
            ecs = rewritten;
            &ecs[..]
        }
        None => query,
    };
    match p {
        // Retry ticks 1 and 3 reach the plain socket; a TCP fallback elected
        // for the id removes the re-send (`supportsRetry` → relay != 0).
        Pooled::Udp { sock, .. } => udp_exchange(sock, query, timeout, retries, deadline),
        Pooled::Tcp(sock) => sock.exchange(query, deadline.min(Instant::now() + timeout)),
        Pooled::Tls(tls) if server.is_doh() => {
            doh::exchange(tls, false, server, query).map(|a| a.body)
        }
        Pooled::Tls(tls) => framed_exchange(tls, query),
        Pooled::Mdns(sock) => mdns_exchange(sock, server, query, timeout),
        Pooled::Doq(sock) => sock.query(query, timeout),
        Pooled::Dnscrypt(sock) => sock.query(query).map_err(io::Error::from),
        // `writeSocketData:` → `backendWriteData:` emits TLS records of the
        // DoT-framed query; the stream answers in kind.
        Pooled::Dob(s) => framed_exchange(&mut *s, query),
        Pooled::Relay(channel) => relay::exchange(&mut **channel, query, deadline),
    }
}

/// `dummyIpRecordForName:type:` + `writePacket:ip:ttl:` — hand the queried
/// name a fake address and answer with it, asking nobody. An AAAA question
/// gets the pseudo v6 form when the tunnel supports IPv6 and the ordinary
/// `::ffff:` mapped text when it does not; either way `record_ip` writes it
/// back as the asked family.
///
/// The address comes from the pool, so asking twice for the same name answers
/// with the same address - which is what makes the reverse lookup on the way
/// back work.
pub fn dummy_answer(
    pool: &mut FakeIp,
    query: &[u8],
    ttl: u32,
    supports_ipv6: bool,
) -> Result<(Vec<u8>, String), String> {
    if query.len() < 12 {
        return Err("a query of fewer than twelve bytes is not a query".into());
    }
    let (name, next) = dns::decode_name(query, 12)?;
    if name.is_empty() {
        return Err("a query with no name cannot be answered from the pool".into());
    }
    let qtype = u16::from_be_bytes([query[next], query[next + 1]]);
    let ip = pool.dummy_record(&name, qtype, supports_ipv6);
    Ok((dns::record_ip(query, &ip, ttl)?, ip))
}

/// The reverse direction: what a fake destination stands for, which is how a
/// connection that arrives at a fake address is turned back into a name.
pub fn name_for(pool: &FakeIp, addr: IpAddr) -> Option<String> {
    match addr {
        IpAddr::V4(v4) => pool.domain_of(v4).map(|s| s.to_string()),
        IpAddr::V6(_) => None,
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::rules::Rules;
    use std::net::Ipv4Addr;
    use std::thread;

    /// A stub upstream that answers `serves` A queries and then closes.
    /// AAAA receives NODATA without consuming an A fixture response.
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
        crate::poller::udp_no_connreset(&sock);
        sock.set_read_timeout(Some(crate::testscale::dur_secs(2)))
            .unwrap();
        let at = sock.local_addr().expect("addr");
        let handle = thread::spawn(move || {
            let mut buf = [0u8; 1024];
            let mut served = 0;
            while served < serves {
                let Ok((n, from)) = sock.recv_from(&mut buf) else {
                    return;
                };
                let query = &buf[..n];
                if query[n - 4..n - 2] == dns::TYPE_AAAA.to_be_bytes() {
                    let mut nodata = query.to_vec();
                    nodata[2..4].copy_from_slice(&0x8180u16.to_be_bytes());
                    let _ = sock.send_to(&nodata, from);
                    continue;
                }
                served += 1;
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
            sock.set_read_timeout(Some(crate::testscale::dur_secs(2)))
                .unwrap();
            let query = loop {
                let Ok(mut query) = read_frame(&mut sock) else {
                    return;
                };
                let n = query.len();
                if n >= 4 && query[n - 4..n - 2] == dns::TYPE_AAAA.to_be_bytes() {
                    query[2..4].copy_from_slice(&0x8180u16.to_be_bytes());
                    let mut nodata = (query.len() as u16).to_be_bytes().to_vec();
                    nodata.extend_from_slice(&query);
                    if sock.write_all(&nodata).is_err() {
                        return;
                    }
                } else {
                    break query;
                }
            };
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

    /// The A response carries TC; AAAA receives NODATA. The A retry must
    /// go elsewhere, independent of whether the resolver also asks AAAA.
    fn truncated_stub(serves: usize) -> (SocketAddr, thread::JoinHandle<()>) {
        let sock = UdpSocket::bind("127.0.0.1:0").expect("bind stub");
        crate::poller::udp_no_connreset(&sock);
        sock.set_read_timeout(Some(crate::testscale::dur_secs(2)))
            .unwrap();
        let at = sock.local_addr().expect("addr");
        let handle = thread::spawn(move || {
            let mut buf = [0u8; 1024];
            let mut served = 0;
            while served < serves {
                let Ok((n, from)) = sock.recv_from(&mut buf) else {
                    return;
                };
                let query = &buf[..n];
                let aaaa = query[n - 4..n - 2] == dns::TYPE_AAAA.to_be_bytes();
                if !aaaa {
                    served += 1;
                }
                let mut reply = Vec::new();
                reply.extend_from_slice(&query[..2]);
                reply.extend_from_slice(&(if aaaa { 0x8180u16 } else { 0x8380 }).to_be_bytes());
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
        let (at, handle) = stub(1, 0, [93, 184, 216, 5], 60);
        let mut r = resolver(at);
        let response = r
            .resolve("example.test", &ResolveOptions::default(), 0)
            .expect("resolve");
        assert_eq!(response.ip4, Some(Ipv4Addr::new(93, 184, 216, 5)));
        assert_eq!(r.cached(), 1);
        handle.join().expect("stub");
    }

    /// A name asked for twice inside its TTL is answered from the cache: the stub is
    /// gone after the first query, so a second lookup could only fail.
    #[test]
    fn a_second_question_inside_the_ttl_is_answered_without_asking() {
        let (at, handle) = stub(1, 0, [93, 184, 216, 6], 60);
        let mut r = resolver(at);
        let first = r
            .resolve("cached.test", &ResolveOptions::default(), 0)
            .expect("first");
        handle.join().expect("stub");

        let again = r
            .resolve("cached.test", &ResolveOptions::default(), 59)
            .expect("from the cache");
        assert_eq!(again.ip4, first.ip4);

        // The same resolver cannot reach anything else, which is what proves the
        // second answer did not come off the network.
        assert!(r
            .resolve("other.test", &ResolveOptions::default(), 59)
            .is_err());
    }

    /// `saveIp:`'s clamp keeps a sub-minute TTL for a minute, and past the
    /// expiry the stale entry is still what a failed refresh serves — the
    /// `resultForDomain`/`doQueryTimeout` merge, not a hard error.
    #[test]
    fn a_cached_answer_is_clamped_then_served_stale() {
        let (at, handle) = stub(1, 0, [93, 184, 216, 7], 30);
        let mut r = resolver(at);
        let first = r
            .resolve("brief.test", &ResolveOptions::default(), 0)
            .expect("first");
        handle.join().expect("stub");

        // TTL 30 clamps to 60: still cached at 59 where the unclamped TTL
        // would already be gone.
        let at_59 = r
            .resolve("brief.test", &ResolveOptions::default(), 59)
            .expect("inside the clamp");
        assert_eq!(at_59.ip4, first.ip4);

        // Past it the refresh fails (the stub is gone) and the expired entry
        // is still the answer — the timeout's merge candidate.
        let stale = r
            .resolve("brief.test", &ResolveOptions::default(), 61)
            .expect("stale merge");
        assert_eq!(stale.ip4, first.ip4);
    }

    /// A reply whose id is not the query's is not an answer, and it must not reach the
    /// cache: that is the whole job of the id.
    #[test]
    fn a_reply_with_the_wrong_id_is_not_accepted() {
        let (at, handle) = stub(1, 1234, [93, 184, 216, 8], 60);
        let mut r = resolver(at);
        assert!(
            r.resolve("forged.test", &ResolveOptions::default(), 0)
                .is_err(),
            "a wrong-id reply is never the answer"
        );
        assert_eq!(r.cached(), 0, "nothing was cached from it");
        handle.join().expect("stub");
    }

    /// The pools are a fallback chain: a query goes to the first server that answers,
    /// so a name still resolves when only a later pool has anything in it.
    #[test]
    fn a_later_pool_is_used_when_the_earlier_ones_are_empty() {
        let (at, handle) = stub(1, 0, [93, 184, 216, 9], 60);
        let mut ups = Upstreams::new();
        ups.push(Pool::Fallback, DnsServer::udp(at));
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(200));
        let response = r
            .resolve("fallback.test", &ResolveOptions::default(), 0)
            .expect("resolve");
        assert_eq!(response.ip4, Some(Ipv4Addr::new(93, 184, 216, 9)));
        handle.join().expect("stub");
    }

    /// clear: drops encoded queries, not callbacks. With no upstream the
    /// query clock reaches a nil completion, represented by an empty result.
    #[test]
    fn having_no_upstream_at_all_completes_empty() {
        let mut r = Resolver::new(Upstreams::new());
        let hit = r
            .resolve("nowhere.test", &ResolveOptions::default(), 0)
            .expect("empty completion");
        assert!(hit.preferred_ip(false).is_none(), "got: {hit:?}");
    }

    /// The path fake-IP depends on: the engine answers a name itself, the pool gives
    /// out the address, and the same name gets the same address twice - which is what
    /// makes the reverse lookup work when a connection arrives.
    #[test]
    fn a_fake_answer_assigns_an_address_that_can_be_read_back() {
        let mut pool = FakeIp::default_range().expect("default");
        let query = dns::query_a(0x4242, "ads.example").expect("query");

        let (bytes, addr) = dummy_answer(&mut pool, &query, 60, false).expect("answer");
        let parsed = dns::parse(&bytes).expect("parse");
        let v4: Ipv4Addr = addr.parse().expect("the A answer is a v4 string");
        assert_eq!(parsed.id, 0x4242, "the query's id came back");
        assert_eq!(parsed.question, "ads.example");
        assert_eq!(parsed.addresses(), vec![v4]);
        assert!(pool.contains(v4), "the answer's address is from the pool");

        // The reverse direction, which is what a connection on a fake address needs.
        assert_eq!(
            name_for(&pool, IpAddr::V4(v4)).as_deref(),
            Some("ads.example")
        );

        // Idempotent: the same name does not consume a second address.
        let (again, addr2) = dummy_answer(&mut pool, &query, 60, false).expect("answer");
        assert_eq!(addr, addr2);
        assert_eq!(
            parsed.addresses(),
            dns::parse(&again).expect("parse").addresses()
        );
        assert_eq!(pool.live(), 1);
    }

    /// `dummyIpRecordForName:type:` — an AAAA question takes the pseudo v6
    /// form under `supportsIPv6` and the ordinary `::ffff:` mapped text
    /// without it; `record_ip` writes either as an AAAA record.
    #[test]
    fn an_aaaa_question_gets_the_typed_fake_record() {
        let mut pool = FakeIp::default_range().expect("default");
        let query = dns::query_aaaa(0x7777, "ads.example").expect("query");

        let (bytes, ip) = dummy_answer(&mut pool, &query, 1, true).expect("answer");
        assert!(ip.starts_with("::ffff:0:"), "the pseudo form: {ip}");
        let parsed = dns::parse(&bytes).expect("parse");
        let v6 = parsed.addresses_v6();
        assert_eq!(v6.len(), 1, "one AAAA answer");
        assert!(
            pool.is_fake_ip(IpAddr::V6(v6[0])),
            "the pseudo form is recognised back: {v6:?}"
        );

        let (bytes, ip) = dummy_answer(&mut pool, &query, 1, false).expect("answer");
        assert!(ip.starts_with("::ffff:"), "the mapped text: {ip}");
        assert!(!ip.starts_with("::ffff:0:"), "not the pseudo form: {ip}");
        let parsed = dns::parse(&bytes).expect("parse");
        let v6 = parsed.addresses_v6();
        assert_eq!(v6.len(), 1);
        assert!(
            pool.is_fake_ip(IpAddr::V6(v6[0])),
            "the mapped form is recognised back: {v6:?}"
        );
    }

    #[test]
    fn a_query_with_nothing_to_answer_is_refused() {
        let mut pool = FakeIp::default_range().expect("default");
        assert!(
            dummy_answer(&mut pool, &[0u8; 4], 60, false).is_err(),
            "no header"
        );
        let root = dns::query_a(1, ".").expect("query");
        assert!(
            dummy_answer(&mut pool, &root, 60, false).is_err(),
            "the root has no name"
        );
        assert_eq!(pool.live(), 0, "and nothing was allocated trying");
    }

    /// A `tcp://` upstream: the same framing `tls://` carries, without the TLS.
    #[test]
    fn a_tcp_server_answers_over_the_framed_stream() {
        let (at, handle) = tcp_stub([93, 184, 216, 20], 60);
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::parse(&format!("tcp://127.0.0.1:{}", at.port())).expect("server"),
        );
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(2000));
        let response = r
            .resolve("tcp.test", &ResolveOptions::default(), 0)
            .expect("resolve");
        assert_eq!(response.ip4, Some(Ipv4Addr::new(93, 184, 216, 20)));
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
            reply.extend_from_slice(&[93, 184, 216, 21]);
            let mut frame = (reply.len() as u16).to_be_bytes().to_vec();
            frame.extend_from_slice(&reply);
            let _ = sock.write_all(&frame);
        });
        let mut ups = Upstreams::new();
        ups.push(Pool::System, DnsServer::udp(udp_at));
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(2000));
        let response = r
            .resolve("wide.test", &ResolveOptions::default(), 0)
            .expect("resolve over TCP");
        assert_eq!(response.ip4, Some(Ipv4Addr::new(93, 184, 216, 21)));
        udp_handle.join().expect("udp stub");
        tcp_handle.join().expect("tcp stub");
    }

    /// A `tls://` upstream against a plain listener fails the TLS handshake rather
    /// than falling back to cleartext — the transport is the server's own claim.
    #[test]
    fn a_dot_server_does_not_speak_cleartext() {
        let (at, handle) = tcp_stub([93, 184, 216, 22], 60);
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::parse(&format!("tls://127.0.0.1:{}", at.port())).expect("server"),
        );
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(2000));
        assert!(
            r.resolve("dot.test", &ResolveOptions::default(), 0)
                .is_err(),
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

        let response = r
            .resolve(&name, &ResolveOptions::default(), 0)
            .expect("resolve");
        assert_eq!(response.ip4, Some(want), "the Go node's answer");

        // A second ask inside the TTL is served from the cache: the node's log shows
        // one answered query rather than two.
        let again = r
            .resolve(&name, &ResolveOptions::default(), 1)
            .expect("from the cache");
        assert_eq!(again.ip4, Some(want));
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

        let response = r
            .resolve(&name, &ResolveOptions::default(), 0)
            .expect("resolve");
        assert_eq!(response.ip4, Some(want), "the Go node's answer");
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

        let response = r
            .resolve(&name, &ResolveOptions::default(), 0)
            .expect("resolve");
        assert_eq!(response.ip4, Some(want), "the Go node's answer");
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
            r.resolve("dot.test", &ResolveOptions::default(), 0)
                .is_err(),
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
            .resolve("doh.test", &ResolveOptions::default(), 0)
            .expect("resolve through the Go DoH node");
        assert_eq!(
            response.ip4,
            Some(Ipv4Addr::new(203, 0, 113, 9)),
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
        let response = r
            .resolve("doq.test", &ResolveOptions::default(), 0)
            .expect("resolve");
        assert_eq!(response.ip4, Some(Ipv4Addr::new(198, 18, 0, 99)));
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
        let response = r
            .resolve("doh3.test", &ResolveOptions::default(), 0)
            .expect("resolve");
        assert_eq!(response.ip4, Some(Ipv4Addr::new(198, 18, 0, 99)));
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
        let response = r
            .resolve("doh3.test", &ResolveOptions::default(), 0)
            .expect("resolve");
        assert_eq!(response.ip4, Some(Ipv4Addr::new(198, 18, 0, 99)));
    }

    // ---- A66: `DLWDohSocket` h3 upgrade — `alt-svc` learn, h3→h2 write ----

    /// A TLS DoH responder on TCP `127.0.0.1:port` — the `DLWDohSocket`'s
    /// h1/h2 channel. `http/1.1` ALPN forces the POST path; answers carry
    /// `198.18.0.77` so they cannot be confused with the QUIC peer's
    /// `198.18.0.99`. With `advertise` the first response carries
    /// `Alt-Svc: h3=":port"` — the `on_header` arm that spawns the quic
    /// child. Returns (connections, requests, last negotiated ALPN).
    fn spawn_doh_tcp(
        port: u16,
        advertise: bool,
    ) -> (
        std::thread::JoinHandle<()>,
        std::sync::Arc<std::sync::atomic::AtomicUsize>,
        std::sync::Arc<std::sync::atomic::AtomicUsize>,
        std::sync::Arc<std::sync::Mutex<Option<Vec<u8>>>>,
    ) {
        use rustls::pki_types::{CertificateDer, PrivateKeyDer};
        let mut cfg = rustls::ServerConfig::builder()
            .with_no_client_auth()
            .with_single_cert(
                vec![
                    CertificateDer::from(crate::doq::tests::pem_der(crate::doq::tests::LEAF_PEM)),
                    CertificateDer::from(crate::doq::tests::pem_der(crate::doq::tests::CA_PEM)),
                ],
                PrivateKeyDer::try_from(crate::doq::tests::pem_der(crate::doq::tests::KEY_PEM))
                    .expect("key"),
            )
            .expect("tls cfg");
        cfg.alpn_protocols = vec![b"http/1.1".to_vec()];
        let listener = std::net::TcpListener::bind(("127.0.0.1", port)).expect("tcp bind");
        let conns = std::sync::Arc::new(std::sync::atomic::AtomicUsize::new(0));
        let reqs = std::sync::Arc::new(std::sync::atomic::AtomicUsize::new(0));
        let alpn = std::sync::Arc::new(std::sync::Mutex::new(None::<Vec<u8>>));
        let (c2, r2, a2) = (conns.clone(), reqs.clone(), alpn.clone());
        let join = std::thread::spawn(move || {
            // The channel is persistent — sequential requests per conn and
            // sequential conns both serve until the test lets go.
            while let Ok((mut sock, _)) = listener.accept() {
                c2.fetch_add(1, std::sync::atomic::Ordering::SeqCst);
                sock.set_read_timeout(Some(crate::testscale::dur_secs(8 as u64)))
                    .ok();
                let Ok(mut conn) = rustls::ServerConnection::new(Arc::new(cfg.clone())) else {
                    break;
                };
                let mut wire = Vec::new();
                let mut buf = [0u8; 8192];
                'serve: loop {
                    // Drive the state machine; on this blocking socket the
                    // call waits for the peer's next flight and a timeout,
                    // reset, or close ends the conn.
                    match conn.complete_io(&mut sock) {
                        Err(_) => break 'serve,
                        // A no-progress return while the conn still wants to
                        // read is EOF — on a live conn the read inside would
                        // have blocked.
                        Ok((0, 0)) if wire.is_empty() && conn.wants_read() => break 'serve,
                        Ok(_) => {}
                    }
                    *a2.lock().unwrap() = conn.alpn_protocol().map(|p| p.to_vec());
                    loop {
                        match conn.reader().read(&mut buf) {
                            Ok(0) | Err(_) => break,
                            Ok(n) => wire.extend_from_slice(&buf[..n]),
                        }
                    }
                    // `close_notify` ends reading; an empty buffer is then
                    // a clean close.
                    if !conn.wants_read() && wire.is_empty() {
                        break 'serve;
                    }
                    // One request: headers to the blank line, then the body
                    // by content-length.
                    let Some(p) = wire.windows(4).position(|w| w == b"\r\n\r\n") else {
                        continue 'serve;
                    };
                    let head = String::from_utf8_lossy(&wire[..p]).into_owned();
                    let clen = head
                        .split("\r\n")
                        .skip(1)
                        .filter_map(|l| l.split_once(':'))
                        .find(|(k, _)| k.trim().eq_ignore_ascii_case("content-length"))
                        .and_then(|(_, v)| v.trim().parse::<usize>().ok())
                        .unwrap_or(0);
                    if wire.len() < p + 4 + clen {
                        continue 'serve;
                    }
                    let body_end = p + 4 + clen;
                    let Ok(answer) = crate::dns::fake_answer(
                        &wire[p + 4..body_end],
                        Ipv4Addr::new(198, 18, 0, 77),
                        60,
                    ) else {
                        break 'serve;
                    };
                    // `on_header`'s `alt-svc` arm: the first answer
                    // advertises `h3` on the same port — the quic child the
                    // socket spawns dials the same host:port over UDP.
                    let nth = r2.fetch_add(1, std::sync::atomic::Ordering::SeqCst);
                    let extra = if advertise && nth == 0 {
                        format!("Alt-Svc: h3=\":{port}\"\r\n")
                    } else {
                        String::new()
                    };
                    let head = format!(
                        "HTTP/1.1 200 OK\r\nContent-Type: application/dns-message\r\n{extra}Content-Length: {}\r\n\r\n",
                        answer.len()
                    );
                    let mut w = conn.writer();
                    if w.write_all(head.as_bytes()).is_err() || w.write_all(&answer).is_err() {
                        break 'serve;
                    }
                    drop(w);
                    wire.drain(..body_end);
                    match conn.complete_io(&mut sock) {
                        Err(_) => break 'serve,
                        // A no-progress return while the conn still wants to
                        // read is EOF — on a live conn the read inside would
                        // have blocked.
                        Ok((0, 0)) if wire.is_empty() && conn.wants_read() => break 'serve,
                        Ok(_) => {}
                    }
                }
            }
        });
        (join, conns, reqs, alpn)
    }

    /// `alt-svc: h3=…` on the h1/h2 answer spawns the `DLWDoqSocket` child —
    /// its handshake sets `flags |= 0x80` and `shouldUseHTTP3` routes the
    /// next write over QUIC to the same host:port (`H3Address` is the
    /// channel marker, not a learned address).
    #[test]
    fn an_alt_svc_answer_upgrades_the_next_query_to_h3() {
        let (port, rx) = crate::doq::tests::spawn_peer(vec![b"h3".to_vec()], 5);
        let (_join, conns, reqs, alpn) = spawn_doh_tcp(port, true);
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::parse(&format!(
                "https://127.0.0.1:{port}/dns-query#skip-cert-verify=true"
            ))
            .expect("doh upstream"),
        );
        let mut r = Resolver::new(ups).with_timeout(Duration::from_secs(10));
        let opts = a_only();
        let learn = r.resolve("learn.test", &opts, 0).expect("learn");
        assert_eq!(learn.ip4, Some(Ipv4Addr::new(198, 18, 0, 77)));
        assert_eq!(
            alpn.lock().unwrap().as_deref(),
            Some(b"http/1.1".as_slice()),
            "the default client offers its ALPN list"
        );
        let ride = r.resolve("ride.test", &opts, 0).expect("ride");
        assert_eq!(
            ride.ip4,
            Some(Ipv4Addr::new(198, 18, 0, 99)),
            "the second query rode the h3 channel"
        );
        assert_eq!(reqs.load(std::sync::atomic::Ordering::SeqCst), 1);
        assert_eq!(conns.load(std::sync::atomic::Ordering::SeqCst), 1);
        // The peer's control/QPACK streams report first — drain to HEADERS.
        let deadline = Instant::now() + crate::testscale::dur_secs(4 as u64);
        loop {
            match rx.recv_timeout(crate::testscale::dur_ms(100 as u64)) {
                Ok(crate::doq::tests::SrvMsg::Headers(..)) => break,
                Ok(_) => {}
                _ => panic!("the h3 channel got no HEADERS"),
            }
            assert!(Instant::now() < deadline, "the h3 channel got no HEADERS");
        }
    }

    /// `dnsSocketDidClose:` on the quic child → `notifyHTTP3QueryFailed:` →
    /// the tunnel's `fallbackTransportForQuery:` — while `allowsH3Fallback`
    /// holds (the default), the pending query re-writes over the parent's
    /// TCP channel (`writeFallbackDNSData:` → `writeTCPData:`), and the
    /// `0x100` dead flag keeps later writes on TCP.
    #[test]
    fn a_failed_h3_upgrade_falls_back_to_the_tcp_channel() {
        let (port, _rx) = crate::doq::tests::spawn_peer(vec![b"h3".to_vec()], 9);
        let (_join, conns, reqs, _alpn) = spawn_doh_tcp(port, true);
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::parse(&format!(
                "https://127.0.0.1:{port}/dns-query#skip-cert-verify=true"
            ))
            .expect("doh upstream"),
        );
        let mut r = Resolver::new(ups).with_timeout(Duration::from_secs(10));
        let opts = a_only();
        let learn = r.resolve("learn.test", &opts, 0).expect("learn");
        assert_eq!(learn.ip4, Some(Ipv4Addr::new(198, 18, 0, 77)));
        let ride = r
            .resolve("ride.test", &opts, 0)
            .expect("the h2 channel re-write answers");
        assert_eq!(ride.ip4, Some(Ipv4Addr::new(198, 18, 0, 77)));
        assert_eq!(reqs.load(std::sync::atomic::Ordering::SeqCst), 2);
        // `flags |= 0x100` — the dead channel routes the next query straight
        // to TCP without touching QUIC again.
        let next = r
            .resolve("next.test", &opts, 0)
            .expect("still served on the h2 channel");
        assert_eq!(next.ip4, Some(Ipv4Addr::new(198, 18, 0, 77)));
        assert_eq!(reqs.load(std::sync::atomic::Ordering::SeqCst), 3);
        assert_eq!(conns.load(std::sync::atomic::Ordering::SeqCst), 1);
    }

    /// `h3-fallback=false` — `allowsH3Fallback` fails, the pending query
    /// dies with the h3 channel, and the parent never writes it over TCP.
    /// The `0x100` dead flag still applies, so the next query rides TCP.
    #[test]
    fn a_failed_h3_upgrade_without_fallback_never_rewrites() {
        let (port, _rx) = crate::doq::tests::spawn_peer(vec![b"h3".to_vec()], 9);
        let (_join, _conns, reqs, _alpn) = spawn_doh_tcp(port, true);
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::parse(&format!(
                "https://127.0.0.1:{port}/dns-query#skip-cert-verify=true&h3-fallback=false"
            ))
            .expect("doh upstream"),
        );
        let mut r = Resolver::new(ups).with_timeout(Duration::from_secs(10));
        let opts = a_only();
        let learn = r.resolve("learn.test", &opts, 0).expect("learn");
        assert_eq!(learn.ip4, Some(Ipv4Addr::new(198, 18, 0, 77)));
        let ride = r.resolve("ride.test", &opts, 0);
        assert!(
            ride.map(|r| r.ip4.is_none()).unwrap_or(true),
            "a dead h3 query without fallback cannot produce an address"
        );
        assert_eq!(
            reqs.load(std::sync::atomic::Ordering::SeqCst),
            1,
            "the dead query was never re-written over TCP"
        );
        let next = r
            .resolve("next.test", &opts, 0)
            .expect("the dead h3 channel yields the TCP channel");
        assert_eq!(next.ip4, Some(Ipv4Addr::new(198, 18, 0, 77)));
        assert_eq!(reqs.load(std::sync::atomic::Ordering::SeqCst), 2);
    }

    /// `h3=true` (`probeH3`) on an https URL keeps only `0x08` — the socket
    /// is its `DLWDoqSocket` child from connect and TCP is never dialed.
    #[test]
    fn h3_true_probes_quic_without_a_tcp_channel() {
        let (port, _rx) = crate::doq::tests::spawn_peer(vec![b"h3".to_vec()], 5);
        let (_join, conns, _reqs, _alpn) = spawn_doh_tcp(port, false);
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::parse(&format!(
                "https://127.0.0.1:{port}/dns-query#skip-cert-verify=true&h3=true"
            ))
            .expect("probe upstream"),
        );
        let mut r = Resolver::new(ups).with_timeout(Duration::from_secs(10));
        let response = r.resolve("doh3.test", &a_only(), 0).expect("resolve");
        assert_eq!(response.ip4, Some(Ipv4Addr::new(198, 18, 0, 99)));
        assert_eq!(
            conns.load(std::sync::atomic::Ordering::SeqCst),
            0,
            "probeH3 never opens TCP"
        );
    }

    /// A dead `probeH3` socket fails `(flags & 0x24) == 4` — there is no h2
    /// channel to write a fallback on no matter what `h3-fallback` says.
    #[test]
    fn a_dead_probe_h3_never_touches_tcp() {
        let (port, _rx) = crate::doq::tests::spawn_peer(vec![b"h3".to_vec()], 9);
        let (_join, conns, _reqs, _alpn) = spawn_doh_tcp(port, false);
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::parse(&format!(
                "https://127.0.0.1:{port}/dns-query#skip-cert-verify=true&h3=true"
            ))
            .expect("probe upstream"),
        );
        let mut r = Resolver::new(ups).with_timeout(Duration::from_secs(10));
        let result = r.resolve("doh3.test", &a_only(), 0);
        assert!(
            result.map(|r| r.ip4.is_none()).unwrap_or(true),
            "a dead probe produces no address"
        );
        assert_eq!(conns.load(std::sync::atomic::Ordering::SeqCst), 0);
    }

    /// `h3://` is a bare `DLWDoqSocket` — `canFallbackTransportForQueryId:`
    /// is the `DLWDNSBaseSocket` `return 0`, so a dead h3 query has no h2
    /// re-write even with `h3-fallback` on.
    #[test]
    fn a_bare_doh3_failure_never_falls_back() {
        let (port, _rx) = crate::doq::tests::spawn_peer(vec![b"h3".to_vec()], 9);
        let (_join, conns, _reqs, _alpn) = spawn_doh_tcp(port, false);
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::parse(&format!(
                "h3://127.0.0.1:{port}/dns-query#skip-cert-verify=true"
            ))
            .expect("doh3 upstream"),
        );
        let mut r = Resolver::new(ups).with_timeout(Duration::from_secs(10));
        let result = r.resolve("doh3.test", &a_only(), 0);
        assert!(
            result.map(|r| r.ip4.is_none()).unwrap_or(true),
            "a bare h3 socket has no TCP channel at all"
        );
        assert_eq!(conns.load(std::sync::atomic::Ordering::SeqCst), 0);
    }

    /// `noH2` clears `0x04|0x08`: the TLS ClientHello carries no ALPN list
    /// (`flags & 4` gates it), the peer's default is HTTP/1.1, and a later
    /// `alt-svc` can never arm the h3 channel.
    #[test]
    fn no_h2_sends_no_alpn_and_never_upgrades() {
        let (port, _rx) = crate::doq::tests::spawn_peer(vec![b"h3".to_vec()], 5);
        let (_join, _conns, reqs, alpn) = spawn_doh_tcp(port, true);
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::parse(&format!(
                "https://127.0.0.1:{port}/dns-query#skip-cert-verify=true&no-h2=true"
            ))
            .expect("no-h2 upstream"),
        );
        let mut r = Resolver::new(ups).with_timeout(Duration::from_secs(10));
        let learn = r.resolve("learn.test", &a_only(), 0).expect("learn");
        assert_eq!(learn.ip4, Some(Ipv4Addr::new(198, 18, 0, 77)));
        assert!(alpn.lock().unwrap().is_none(), "no-h2 offers no ALPN list");
        let ride = r.resolve("ride.test", &a_only(), 0).expect("still TCP");
        assert_eq!(ride.ip4, Some(Ipv4Addr::new(198, 18, 0, 77)));
        assert_eq!(reqs.load(std::sync::atomic::Ordering::SeqCst), 2);
    }

    // ---- A47: the DLWDNSQuery fan-out machine ----

    const V6_PUBLIC: [u8; 16] = [
        0x20, 0x01, 0x48, 0x60, 0x48, 0x60, 0, 0, 0, 0, 0, 0, 0, 0, 0x88, 0x88,
    ];

    /// The SVCB rdata `responseWithRData:length:` decodes: priority, a root
    /// target, then alpn/port/ipv4hint/ech/ipv6hint in key order.
    fn svcb_rdata(v4: [u8; 4], v6: [u8; 16]) -> Vec<u8> {
        let mut r = Vec::new();
        r.extend_from_slice(&1u16.to_be_bytes()); // priority
        r.push(0u8); // target: the root name
        let alpn: &[u8] = &[2, b'h', b'3', 2, b'h', b'2'];
        r.extend_from_slice(&1u16.to_be_bytes());
        r.extend_from_slice(&(alpn.len() as u16).to_be_bytes());
        r.extend_from_slice(alpn);
        r.extend_from_slice(&3u16.to_be_bytes()); // port
        r.extend_from_slice(&2u16.to_be_bytes());
        r.extend_from_slice(&8530u16.to_be_bytes());
        r.extend_from_slice(&4u16.to_be_bytes()); // ipv4hint
        r.extend_from_slice(&4u16.to_be_bytes());
        r.extend_from_slice(&v4);
        r.extend_from_slice(&5u16.to_be_bytes()); // ech
        r.extend_from_slice(&3u16.to_be_bytes());
        r.extend_from_slice(b"ech");
        r.extend_from_slice(&6u16.to_be_bytes()); // ipv6hint
        r.extend_from_slice(&16u16.to_be_bytes());
        r.extend_from_slice(&v6);
        r
    }

    /// A stub answering A with `v4`, AAAA with `v6`, and type-65 with an SVCB
    /// answer — recording every (id, qtype) it was asked. The socket's read
    /// timeout keeps the join bounded once `serves` queries are done.
    fn family_stub(
        serves: usize,
        v4: [u8; 4],
        v6: [u8; 16],
    ) -> (
        SocketAddr,
        std::sync::Arc<std::sync::Mutex<Vec<(u16, u16)>>>,
        thread::JoinHandle<()>,
    ) {
        family_stub_ordered(serves, v4, v6, false)
    }

    fn family_stub_ordered(
        serves: usize,
        v4: [u8; 4],
        v6: [u8; 16],
        answer_a_first: bool,
    ) -> (
        SocketAddr,
        Arc<Mutex<Vec<(u16, u16)>>>,
        thread::JoinHandle<()>,
    ) {
        let sock = UdpSocket::bind("127.0.0.1:0").expect("bind stub");
        crate::poller::udp_no_connreset(&sock);
        let at = sock.local_addr().expect("addr");
        sock.set_read_timeout(Some(crate::testscale::dur_ms(400 as u64)))
            .expect("read timeout");
        let seen = std::sync::Arc::new(std::sync::Mutex::new(Vec::new()));
        let seen2 = std::sync::Arc::clone(&seen);
        let handle = thread::spawn(move || {
            let mut buf = [0u8; 1024];
            let mut deferred_aaaa = None;
            for _ in 0..serves {
                let Ok((n, from)) = sock.recv_from(&mut buf) else {
                    return;
                };
                let query = &buf[..n];
                let qtype = u16::from_be_bytes([query[n - 4], query[n - 3]]);
                let id = u16::from_be_bytes([query[0], query[1]]);
                seen2.lock().expect("seen").push((id, qtype));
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
                match qtype {
                    dns::TYPE_A => {
                        reply.extend_from_slice(&4u16.to_be_bytes());
                        reply.extend_from_slice(&v4);
                    }
                    dns::TYPE_AAAA => {
                        reply.extend_from_slice(&16u16.to_be_bytes());
                        reply.extend_from_slice(&v6);
                    }
                    dns::TYPE_HTTPS => {
                        let rdata = svcb_rdata(v4, v6);
                        reply.extend_from_slice(&(rdata.len() as u16).to_be_bytes());
                        reply.extend_from_slice(&rdata);
                    }
                    _ => reply.extend_from_slice(&0u16.to_be_bytes()),
                }
                if answer_a_first && qtype == dns::TYPE_AAAA {
                    deferred_aaaa = Some((reply, from));
                } else {
                    let _ = sock.send_to(&reply, from);
                    if let Some((answer, peer)) = deferred_aaaa.take() {
                        let _ = sock.send_to(&answer, peer);
                    }
                }
            }
        });
        (at, seen, handle)
    }

    /// `writeTo:` sends the A question under the odd `queryId` and the AAAA
    /// question under `otherId = queryId+1`. Even though AAAA is sent first,
    /// an A response arriving first must wait and merge under v6 preference.
    #[test]
    fn the_two_families_fan_out_and_merge_under_a_v6_preference() {
        let (at, seen, handle) = family_stub_ordered(2, [93, 184, 216, 30], V6_PUBLIC, true);
        let mut r = resolver(at);
        // A proven probe verdict — `isIPv6Enabled:1` — so opt-AAAA maps to
        // `supportsIPv6` rather than `supportsIP4P`.
        r.ipv6_enabled = true;
        let result = r
            .resolve(
                "both.test",
                &ResolveOptions {
                    prefer_ipv6: true,
                    ..Default::default()
                },
                0,
            )
            .expect("resolve");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 30)));
        assert_eq!(result.ip6, Some(Ipv6Addr::from(V6_PUBLIC)));
        assert!(result.has_both());
        let asked = seen.lock().expect("seen").clone();
        assert_eq!(asked.len(), 2, "both questions went out: {asked:?}");
        let (aaaa_id, aaaa_qt) = asked[0];
        let (a_id, a_qt) = asked[1];
        assert_eq!(a_qt, dns::TYPE_A);
        assert_eq!(aaaa_qt, dns::TYPE_AAAA);
        assert_eq!(a_id & 1, 1, "the A wire id is the odd queryId");
        assert_eq!(aaaa_id, a_id.wrapping_add(1), "the AAAA id is queryId+1");
        handle.join().expect("stub");
    }

    /// Under `!preferIPv6` the A response completes, after both questions
    /// have gone out in the binary's AAAA-then-A order.
    #[test]
    fn an_a_answer_finishes_after_both_questions_are_sent() {
        let (at, seen, handle) = family_stub(2, [93, 184, 216, 31], V6_PUBLIC);
        let mut r = resolver(at);
        let result = r
            .resolve("v4only.test", &ResolveOptions::default(), 0)
            .expect("resolve");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 31)));
        assert!(result.ip6.is_none());
        assert_eq!(
            seen.lock().expect("seen").len(),
            2,
            "both questions must go out before completion"
        );
        handle.join().expect("stub");
    }

    /// `supportsHTTPS`: the query is a single type-65 question and the hints
    /// merge into the result exactly like A/AAAA answers — plus the ECH blob.
    #[test]
    fn an_https_question_returns_hints_and_ech() {
        let (at, seen, handle) = family_stub(1, [93, 184, 216, 32], V6_PUBLIC);
        let mut r = resolver(at);
        let result = r
            .resolve(
                "svc.test",
                &ResolveOptions {
                    supports_https: true,
                    ech_only: true,
                    ..Default::default()
                },
                0,
            )
            .expect("resolve");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 32)));
        assert_eq!(result.ip6, Some(Ipv6Addr::from(V6_PUBLIC)));
        assert_eq!(result.ech.as_deref(), Some(b"ech".as_slice()));
        let asked = seen.lock().expect("seen").clone();
        assert_eq!(asked, vec![(asked[0].0, dns::TYPE_HTTPS)]);
        handle.join().expect("stub");

        // The merged entry is in the shared context — a later A query for the
        // same name is answered from it without asking again.
        let again = r
            .resolve("svc.test", &ResolveOptions::default(), 30)
            .expect("from the context");
        assert_eq!(again.ip4, result.ip4);
        assert_eq!(again.ip6, result.ip6);
    }

    /// `responseWithRData:length:` — the full param set decodes field-wise.
    #[test]
    fn the_svcb_parser_decodes_the_full_param_set() {
        let rec = parse_svcb(&svcb_rdata([93, 184, 216, 33], V6_PUBLIC)).expect("svcb");
        assert_eq!(rec.priority, 1);
        assert_eq!(rec.target, "");
        assert_eq!(rec.alpn, vec!["h3".to_string(), "h2".to_string()]);
        assert_eq!(rec.port, Some(8530));
        assert_eq!(rec.ipv4_hints, vec![Ipv4Addr::new(93, 184, 216, 33)]);
        assert_eq!(rec.ipv6_hints, vec![Ipv6Addr::from(V6_PUBLIC)]);
        assert_eq!(rec.ech, b"ech");
        assert!(!rec.no_default_alpn);
    }

    /// An out-of-order key stops the param walk but keeps what parsed — the
    /// binary's break-not-return.
    #[test]
    fn the_svcb_parser_stops_on_an_out_of_order_key() {
        let mut r = Vec::new();
        r.extend_from_slice(&1u16.to_be_bytes());
        r.push(0u8);
        // key 4 (ipv4hint) then key 1 (alpn): the walk keeps only the hint.
        r.extend_from_slice(&4u16.to_be_bytes());
        r.extend_from_slice(&4u16.to_be_bytes());
        r.extend_from_slice(&[93, 184, 216, 34]);
        r.extend_from_slice(&1u16.to_be_bytes());
        r.extend_from_slice(&3u16.to_be_bytes());
        r.extend_from_slice(&[2, b'h', b'3']);
        let rec = parse_svcb(&r).expect("svcb");
        assert_eq!(rec.ipv4_hints, vec![Ipv4Addr::new(93, 184, 216, 34)]);
        assert!(rec.alpn.is_empty(), "the out-of-order key was not read");
    }

    /// A malformed value — a port of the wrong length — discards the record.
    #[test]
    fn the_svcb_parser_drops_a_malformed_value() {
        let mut r = Vec::new();
        r.extend_from_slice(&1u16.to_be_bytes());
        r.push(0u8);
        r.extend_from_slice(&3u16.to_be_bytes());
        r.extend_from_slice(&3u16.to_be_bytes()); // port must be exactly 2
        r.extend_from_slice(&[1, 2, 3]);
        assert!(parse_svcb(&r).is_none());
        // And an rdata too short to hold a priority.
        assert!(parse_svcb(&[0, 1]).is_none());
    }

    /// `saveIp:`'s TTL clamp: <60→60, 60–299 kept, 300–600→300, >600→600.
    #[test]
    fn the_ttl_clamp_is_the_binarys_table() {
        assert_eq!(clamp_ttl(0), 60);
        assert_eq!(clamp_ttl(30), 60);
        assert_eq!(clamp_ttl(60), 60);
        assert_eq!(clamp_ttl(250), 250);
        assert_eq!(clamp_ttl(300), 300);
        assert_eq!(clamp_ttl(400), 300);
        assert_eq!(clamp_ttl(600), 300);
        assert_eq!(clamp_ttl(601), 600);
        assert_eq!(clamp_ttl(86400), 600);
    }

    /// `isLocalFQDN` — the names the local resolver owns.
    #[test]
    fn the_local_fqdn_predicate_covers_the_binarys_cases() {
        assert!(is_local_fqdn("printer"));
        assert!(is_local_fqdn("nas.local"));
        assert!(is_local_fqdn("nas.local."));
        assert!(is_local_fqdn("home.localhost"));
        assert!(!is_local_fqdn("example.test"));
        assert!(!is_local_fqdn("example.com"));
    }

    /// `decodeInAddrArpa` answers the name itself — no upstream needed.
    #[test]
    fn an_in_addr_arpa_name_is_its_own_answer() {
        let mut r = Resolver::new(Upstreams::new());
        let result = r
            .resolve("4.3.2.1.in-addr.arpa", &ResolveOptions::default(), 0)
            .expect("arpa");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(1, 2, 3, 4)));
    }

    /// `resolveLocal:` — a local FQDN is answered by the system resolver,
    /// not by the upstreams. A *dotted* local name goes to `getaddrinfo`
    /// verbatim — `x.localhost` keeps its dot and simply fails, which the
    /// empty-upstream resolver surfaces as the lookup's own error.
    #[test]
    fn a_local_name_goes_to_the_system_resolver() {
        let mut r = Resolver::new(Upstreams::new());
        assert!(r
            .resolve("x.localhost", &ResolveOptions::default(), 0)
            .is_err());
        assert_eq!(
            resolve_local("localhost.", dns::TYPE_A, false, 0)
                .expect("localhost. resolves everywhere")
                .ip4,
            Some(Ipv4Addr::new(127, 0, 0, 1))
        );
    }

    /// `syslibResolve:` — `ai_family` follows the question's type: an A
    /// question takes the v4 head, a AAAA question a v6 head, and a
    /// family-mismatched list answers nothing.
    #[test]
    fn the_syslib_family_follows_the_question_type() {
        assert_eq!(
            resolve_local("127.0.0.1", dns::TYPE_A, false, 0)
                .expect("v4 head")
                .ip4,
            Some(Ipv4Addr::new(127, 0, 0, 1))
        );
        // `::ffff:127.0.0.1` carries dots — `resolveLocal:`'s `contains
        // "."` check leaves it alone, and the numeric literal answers
        // without DNS on any platform.
        assert_eq!(
            resolve_local("::ffff:127.0.0.1", dns::TYPE_AAAA, false, 0)
                .expect("v6 head")
                .ip6,
            Some("::ffff:127.0.0.1".parse::<Ipv6Addr>().expect("mapped"))
        );
        assert!(resolve_local("127.0.0.1", dns::TYPE_AAAA, false, 0).is_err());
    }

    /// The binary's `v13 = v9 ? preferIPv6 : 1` quirk: under `preferIPv6` a
    /// v4-shaped syslib answer resolves to nothing — a local name the OS
    /// only knows as v4 fails rather than returning the v4.
    #[test]
    fn a_v4_only_local_answer_is_nil_under_prefer_ipv6() {
        assert!(resolve_local("127.0.0.1", dns::TYPE_A, false, 0).is_ok());
        assert!(resolve_local("127.0.0.1", dns::TYPE_A, true, 0).is_err());
    }

    /// `resolveLocal:` appends `.local` to a dot-less name before asking the
    /// system resolver — `localhost` becomes `localhost.local`, which the
    /// resolver does not know (the failure proves the append ran).
    #[test]
    fn a_dot_less_local_name_gains_the_local_suffix() {
        assert!(resolve_local("localhost", dns::TYPE_A, false, 0).is_err());
        assert!(resolve_local("localhost.", dns::TYPE_A, false, 0).is_ok());
    }

    /// `isReservedIP:` — the table `isAllowedPrivateIp` consults.
    #[test]
    fn the_reserved_ip_table_matches_the_binarys() {
        for (s, want) in [
            ("0.1.2.3", true),
            ("10.9.9.9", true),
            ("100.63.0.1", false),
            ("100.64.0.1", true),
            ("100.127.255.255", true),
            ("100.128.0.1", false),
            ("127.0.0.1", true),
            ("169.254.1.1", true),
            ("172.15.0.1", false),
            ("172.16.0.1", true),
            ("172.31.255.255", true),
            ("172.32.0.1", false),
            ("192.0.0.1", true),
            ("192.0.1.1", false),
            ("192.0.2.1", true),
            ("192.168.0.1", true),
            ("198.17.255.255", false),
            ("198.18.0.1", true),
            ("198.19.255.255", true),
            ("198.20.0.1", false),
            ("198.51.100.1", true),
            ("198.51.101.1", false),
            ("203.0.113.1", true),
            ("203.0.114.1", false),
            ("224.0.0.1", true),
            ("240.0.0.1", true),
            ("255.255.255.255", true),
            ("8.8.8.8", false),
            ("93.184.216.34", false),
        ] {
            let ip: Ipv4Addr = s.parse().expect("addr");
            assert_eq!(is_reserved_ip(IpAddr::V4(ip)), want, "{s}");
        }
        // v6: the special registries plus the mapped-v4 arm.
        assert!(is_reserved_ip("::1".parse().unwrap()));
        assert!(is_reserved_ip("::".parse().unwrap()));
        assert!(is_reserved_ip("fe80::1".parse().unwrap()));
        assert!(is_reserved_ip("fd00::1".parse().unwrap()));
        assert!(is_reserved_ip("ff02::1".parse().unwrap()));
        assert!(is_reserved_ip("2001:db8::1".parse().unwrap()));
        assert!(is_reserved_ip("::ffff:10.0.0.1".parse().unwrap()));
        assert!(!is_reserved_ip("2606:4700:4700::1111".parse().unwrap()));
    }

    /// `isAllowedPrivateIp` reads `DLWRuleManager.allowPrivateIp`, and
    /// `private-ip-answer` defaults ON — the reserved filter is off unless
    /// the config disables it, so a reserved answer merges and caches like
    /// any other.
    #[test]
    fn a_reserved_answer_merges_while_the_rules_allow_private() {
        let (at, handle) = stub(1, 0, [10, 0, 0, 8], 60);
        let mut r = resolver(at);
        let result = r
            .resolve("secret.test", &ResolveOptions::default(), 0)
            .expect("the default rules take private answers");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(10, 0, 0, 8)));
        assert_eq!(r.cached(), 1, "and it was saved normally");
        handle.join().expect("stub");
    }

    /// `private-ip-answer=false` opens the reserved arm on the resolve side —
    /// but the `ruleOfFinal.isVpn` gate still keeps a direct-bound name's
    /// real answer (state 4: saved and merged, never the pool).
    #[test]
    fn a_reserved_answer_on_a_direct_final_still_merges() {
        let (at, handle) = stub(1, 0, [10, 0, 0, 8], 60);
        let mut r = resolver(at).with_rules(Arc::new(
            crate::rules::load("[General]\nprivate-ip-answer=false\n[Rule]\nFINAL,DIRECT")
                .expect("rules"),
        ));
        let result = r
            .resolve("secret.test", &ResolveOptions::default(), 0)
            .expect("a direct final keeps the real answer");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(10, 0, 0, 8)));
        assert_eq!(r.cached(), 1, "the reserved ip was saved, not faked");
        handle.join().expect("stub");
    }

    /// With the arm open and FINAL=PROXY the vpn-bound host's reserved answer
    /// is dropped as state 2 — nothing merges, nothing caches.
    #[test]
    fn a_reserved_answer_on_a_vpn_final_is_dropped() {
        let (at, handle) = stub(1, 0, [10, 0, 0, 8], 60);
        let mut r = resolver(at).with_rules(Arc::new(
            crate::rules::load("[General]\nprivate-ip-answer=false\n[Rule]\nFINAL,PROXY")
                .expect("rules"),
        ));
        assert!(
            r.resolve("secret.test", &ResolveOptions::default(), 0)
                .is_err(),
            "the vpn-bound reserved answer was dropped"
        );
        assert_eq!(r.cached(), 0);
        handle.join().expect("stub");
    }

    /// The packet side of the same arm — `recordWithData:ip:ttl:queryId:`
    /// writes a pool address at ttl 1 in place of the reserved record, and
    /// the pool maps the fake address back to the asked name.
    #[test]
    fn a_reserved_wire_answer_becomes_a_dummy_record() {
        let (at, seen, handle) = family_stub(1, [10, 0, 0, 8], V6_PUBLIC);
        let _ = seen;
        let mut r = resolver(at)
            .with_rules(Arc::new(
                crate::rules::load("[General]\nprivate-ip-answer=false").expect("rules"),
            ))
            .with_fake_ip(FakeIp::default_range().expect("pool"));
        let query = dns::query(0xBEEF, "secret.test", dns::TYPE_A).expect("query");
        let answer = r.resolve_wire(&query, 0).expect("answer");
        let parsed = dns::parse(&answer).expect("parse");
        let fake = *parsed.addresses().first().expect("an address");
        assert_ne!(fake, Ipv4Addr::new(10, 0, 0, 8), "not the reserved answer");
        assert_eq!(
            parsed
                .answers
                .iter()
                .find(|an| matches!(an.rdata, RData::A(_)))
                .map(|an| an.ttl),
            Some(1),
            "the dummy record carries ttl 1"
        );
        assert_eq!(
            name_for(r.fake_ip.as_ref().expect("pool"), IpAddr::V4(fake)).as_deref(),
            Some("secret.test"),
            "the pool reads the name back"
        );
        handle.join().expect("stub");
    }

    /// With `private-ip-answer` at its default the same wire answer passes
    /// through untouched.
    #[test]
    fn a_reserved_wire_answer_passes_when_the_rules_allow_private() {
        let (at, handle) = stub(1, 0, [10, 0, 0, 8], 60);
        let mut r = resolver(at).with_fake_ip(FakeIp::default_range().expect("pool"));
        let query = dns::query(0xBEEF, "secret.test", dns::TYPE_A).expect("query");
        let answer = r.resolve_wire(&query, 0).expect("answer");
        let parsed = dns::parse(&answer).expect("parse");
        assert_eq!(parsed.addresses(), vec![Ipv4Addr::new(10, 0, 0, 8)]);
        handle.join().expect("stub");
    }

    /// The IP4P arm: `supportsIP4P` lets a v4-carried v6 answer merge while a
    /// genuine v6 answer is a state-8 skip for a v6-less query.
    #[test]
    fn the_ip4p_gate_accepts_only_v4_shaped_v6_answers() {
        // Teredo-shaped: 2001:0000::/80 carrying v4 in the tail.
        let shaped: [u8; 16] = [0x20, 0x01, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6];
        assert!(is_ip4p_shaped(&Ipv6Addr::from(shaped)));
        assert!(!is_ip4p_shaped(&Ipv6Addr::from(V6_PUBLIC)));

        // preferIPv6 keeps the query open past the A answer so the AAAA
        // response is what the gate decides on.
        let opts = ResolveOptions {
            prefer_ipv6: true,
            supports_ipv6: false,
            supports_ip4p: true,
            ..Default::default()
        };
        // A genuine v6 answer does not merge for a v6-less query.
        let (at, seen, handle) = family_stub(2, [93, 184, 216, 40], V6_PUBLIC);
        let mut r = resolver(at);
        let result = r.resolve("genuine.test", &opts, 0).expect("resolve");
        assert!(result.ip6.is_none(), "a real v6 was a state-8 skip");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 40)));
        assert_eq!(seen.lock().expect("seen").len(), 2, "both questions sent");
        handle.join().expect("stub");

        // A v4-shaped one does.
        let (at, _seen, handle) = family_stub(2, [93, 184, 216, 41], shaped);
        let mut r = resolver(at);
        let result = r.resolve("carried.test", &opts, 0).expect("resolve");
        assert_eq!(result.ip6, Some(Ipv6Addr::from(shaped)));
        handle.join().expect("stub");
    }

    /// The completion matrix `didReceiveData:` applies after a merge.
    #[test]
    fn the_completion_matrix_is_the_binarys() {
        let base = ResolveOptions::default();
        let mut r = DnsResult {
            ip4: Some(Ipv4Addr::new(1, 1, 1, 1)),
            ..Default::default()
        };
        // count==0 always finishes.
        assert!(query_satisfied(&r, dns::TYPE_AAAA, 0, &base));
        // An A merge finishes early only under !preferIPv6.
        assert!(query_satisfied(&r, dns::TYPE_A, 2, &base));
        let prefer = ResolveOptions {
            prefer_ipv6: true,
            ..Default::default()
        };
        assert!(!query_satisfied(&r, dns::TYPE_A, 2, &prefer));
        // An AAAA merge finishes under preferIPv6 or !supportsIPv4.
        r.ip6 = Some(Ipv6Addr::from(V6_PUBLIC));
        assert!(query_satisfied(&r, dns::TYPE_AAAA, 2, &prefer));
        let no_v4 = ResolveOptions {
            supports_ipv4: false,
            ..Default::default()
        };
        assert!(query_satisfied(&r, dns::TYPE_AAAA, 2, &no_v4));
        assert!(!query_satisfied(&r, dns::TYPE_AAAA, 2, &base));
        // HTTPS merges by whichever family its hints filled.
        assert!(query_satisfied(&r, dns::TYPE_HTTPS, 2, &prefer));
        let only_v4 = DnsResult {
            ip4: Some(Ipv4Addr::new(1, 1, 1, 1)),
            ..Default::default()
        };
        assert!(query_satisfied(&only_v4, dns::TYPE_HTTPS, 2, &base));
        assert!(!query_satisfied(&only_v4, dns::TYPE_HTTPS, 2, &prefer));
        // echOnly completes on ECH alone.
        let ech_only = ResolveOptions {
            prefer_ipv6: true,
            ech_only: true,
            ..Default::default()
        };
        let ech = DnsResult {
            ech: Some(b"e".to_vec()),
            ..Default::default()
        };
        assert!(query_satisfied(&ech, dns::TYPE_HTTPS, 2, &ech_only));
        assert!(!query_satisfied(&ech, dns::TYPE_HTTPS, 2, &prefer));
    }

    /// `sendDNSQuery:` on a client packet — the upstream sees the rewritten
    /// `queryId` and the answer goes back carrying the client's own id.
    #[test]
    fn the_packet_path_rewrites_the_id_out_and_back() {
        let (at, seen, handle) = family_stub(1, [93, 184, 216, 50], V6_PUBLIC);
        let mut r = resolver(at);
        let query = dns::query(0xBEEF, "wire.test", dns::TYPE_A).expect("query");
        let answer = r.resolve_wire(&query, 0).expect("answer");
        assert_eq!(
            u16::from_be_bytes([answer[0], answer[1]]),
            0xBEEF,
            "the client's own id came back"
        );
        let asked = seen.lock().expect("seen").clone();
        assert_eq!(asked.len(), 1);
        assert_ne!(asked[0].0, 0xBEEF, "the wire id was rewritten upstream");
        let parsed = dns::parse(&answer).expect("parse");
        assert_eq!(parsed.addresses(), vec![Ipv4Addr::new(93, 184, 216, 50)]);
        handle.join().expect("stub");
    }

    /// The query-rate leg — `cargo test ... -- --ignored perf` runs it: the
    /// fan-out machine's cost per fresh name (one upstream round-trip) and
    /// per cached name (the shared context's hit path).
    #[test]
    #[ignore]
    fn perf_resolve_rate() {
        let sock = UdpSocket::bind("127.0.0.1:0").expect("bind stub");
        crate::poller::udp_no_connreset(&sock);
        let at = sock.local_addr().expect("addr");
        sock.set_read_timeout(Some(crate::testscale::dur_ms(500 as u64)))
            .expect("read timeout");
        let handle = thread::spawn(move || {
            let mut buf = [0u8; 1024];
            while let Ok((n, from)) = sock.recv_from(&mut buf) {
                let query = &buf[..n];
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
                reply.extend_from_slice(&[93, 184, 216, 60]);
                let _ = sock.send_to(&reply, from);
            }
        });
        let mut ups = Upstreams::new();
        ups.push(Pool::System, DnsServer::udp(at));
        let mut r = Resolver::new(ups).with_timeout(Duration::from_secs(2));

        let total = 500usize;
        // Fresh names — each costs one upstream round-trip through the whole
        // machine (id draw, wire build, exchange, merge, context save).
        let start = Instant::now();
        for i in 0..total {
            r.resolve(&format!("perf{i}.test"), &ResolveOptions::default(), 0)
                .expect("resolve");
        }
        let fresh = start.elapsed();
        // Cached names — the context's hit path, no wire work at all.
        let start = Instant::now();
        for i in 0..total {
            r.resolve(&format!("perf{i}.test"), &ResolveOptions::default(), 30)
                .expect("cached");
        }
        let cached = start.elapsed();
        eprintln!(
            "resolver perf: {total} fresh in {fresh:.2?} — {:.0} q/s ({:.3}ms avg); \
             {total} cached in {cached:.2?} — {:.0} q/s ({:.4}ms avg)",
            total as f64 / fresh.as_secs_f64(),
            fresh.as_secs_f64() * 1000.0 / total as f64,
            total as f64 / cached.as_secs_f64(),
            cached.as_secs_f64() * 1000.0 / total as f64
        );
        drop(r);
        handle.join().expect("stub");
    }

    /// A58 — `updateInterfaceWithPath:` composes the support flags the way
    /// `-[DLWInterfaceManager supportsIPv4]`/`supportsIPv6`/`isIPv6Enabled` do:
    /// `isIPv6Enabled` mirrors the path claim; `supportsIPv4` keeps the path
    /// claim while IPv4 resolvers exist; `supportsIPv6` follows the `ipv6`
    /// opt-in when set, else `!supportsIPv4`.
    #[test]
    fn update_interface_composes_the_path_flags() {
        let mut r = resolver(SocketAddr::from((Ipv4Addr::new(127, 0, 0, 1), 1)));
        // v4+v6 path, IPv4 resolvers present, no opt-ins — the default face.
        r.update_interface("en0".into(), 7, true, true, 1, false, false);
        assert!(r.iface.supports_ipv4);
        // No `ipv6` opt-in → supportsIPv6 = !path.supportsIPv4 = 0.
        assert!(!r.iface.supports_ipv6);
        assert!(r.iface.ipv6_enabled); // isIPv6Enabled mirrors the path claim
        assert_eq!(r.iface.name, "en0");
        assert_eq!(r.iface.index, 7);
        assert!(!r.tunnel_supports_ipv6);
    }

    #[test]
    fn update_interface_ipv6_optin_narrows_to_the_path_claim() {
        let mut r = resolver(SocketAddr::from((Ipv4Addr::new(127, 0, 0, 1), 1)));
        // `ipv6` on + a v4-only path → supportsIPv6=0 even though v4 is up.
        r.update_interface("en0".into(), 7, true, false, 1, true, false);
        assert!(r.iface.supports_ipv4);
        assert!(!r.iface.supports_ipv6);
        assert!(!r.iface.ipv6_enabled);
        assert!(!r.tunnel_supports_ipv6);
        // Same opt-in on a v6-capable path → the claim rides through.
        r.update_interface("en0".into(), 7, true, true, 1, true, false);
        assert!(r.iface.supports_ipv6);
    }

    #[test]
    fn update_interface_v6_only_without_ipv4_resolvers() {
        let mut r = resolver(SocketAddr::from((Ipv4Addr::new(127, 0, 0, 1), 1)));
        // `ipv6-only-if-no-ipv4-dns` + a v6 path with zero IPv4 resolvers →
        // supportsIPv4=0 (the allowIPv6Only arm).
        r.update_interface("en0".into(), 7, true, true, 0, true, true);
        assert!(!r.iface.supports_ipv4);
        assert!(r.iface.supports_ipv6);
        // Without the flag the path's v4 claim stands despite dns4==0.
        r.update_interface("en0".into(), 7, true, true, 0, true, false);
        assert!(r.iface.supports_ipv4);
    }

    #[test]
    fn update_interface_rekeys_the_probe_cache() {
        let mut r = resolver(SocketAddr::from((Ipv4Addr::new(127, 0, 0, 1), 1)));
        r = r.with_ipv6_probe_server("probe.test");
        // A seeded verdict under interface A must miss after the interface
        // tuple changes — `probeKeyWithHost:` carries it.
        // The `ipv6` opt-in keeps supportsIPv6 (and the probe path) live.
        r.update_interface("en0".into(), 7, true, true, 1, true, false);
        let key_a = Ipv6Probe::key_for("probe.test", &r.iface);
        r.probe.cache_key = key_a.clone();
        r.probe.cache_valid = true;
        r.probe.cache_result = true;
        r.probe.cache_expire = 30;
        r.update_interface("en1".into(), 9, true, true, 1, true, false);
        let key_b = Ipv6Probe::key_for("probe.test", &r.iface);
        assert_ne!(key_a, key_b);
        // The probe now misses the seeded cache and runs its AAAA leg — the
        // stub answers nothing v6, so the verdict clears to disabled.
        r.update_ipv6_preference(0);
        assert!(!r.ipv6_enabled);
        assert_eq!(r.probe.cache_key, key_b);
    }

    /// A59 — `resolve:options:`'s `lookupAddrressWithDomain:` arm: a `[Host]`
    /// IP record synthesizes the result without touching an upstream.
    #[test]
    fn a_host_ip_record_answers_the_resolve_layer() {
        let rules = crate::rules::load("[Host]\nrec.test = 10.0.0.7\nv6.test = 2001:db8::1")
            .expect("rules");
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::udp(SocketAddr::from((Ipv4Addr::new(127, 0, 0, 1), 1))),
        );
        let mut r = Resolver::new(ups)
            .with_timeout(Duration::from_millis(500))
            .with_rules(std::sync::Arc::new(rules));
        let result = r
            .resolve("rec.test", &ResolveOptions::default(), 0)
            .expect("host record");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(10, 0, 0, 7)));
        let result = r
            .resolve("v6.test", &ResolveOptions::default(), 0)
            .expect("v6 host record");
        assert_eq!(result.ip6, Some("2001:db8::1".parse().expect("v6")));
    }

    /// `isPtr` — the substitute domain resolves under
    /// `queryCacheKeyForHost:`'s key (the substitute itself when no servers
    /// are assigned).
    #[test]
    fn a_host_ptr_record_resolves_the_substitute_under_its_own_key() {
        // One datagram: the A leg satisfies the query before AAAA goes out.
        let (at, handle) = stub(1, 0, [93, 184, 216, 70], 60);
        let rules = crate::rules::load("[Host]\nptr.test = real.test").expect("rules");
        let mut ups = Upstreams::new();
        ups.push(Pool::System, DnsServer::udp(at));
        let mut r = Resolver::new(ups)
            .with_timeout(Duration::from_millis(200))
            .with_rules(std::sync::Arc::new(rules));
        // `servers` is nil on a domain record — the substitute rides the
        // caller's option bits; `0x80` names `["system"]`.
        let opts = ResolveOptions {
            force_system: true,
            ..Default::default()
        };
        let result = r.resolve("ptr.test", &opts, 0).expect("ptr resolve");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 70)));
        // The cache entry lives under `real.test` — asking for it directly is
        // a hit that needs no second upstream send.
        let result = r.resolve("real.test", &opts, 0).expect("cache key");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 70)));
        handle.join().expect("stub");
    }

    /// `isServer` — the *asked* name dispatches to the record's server list.
    #[test]
    fn a_host_server_record_dispatches_the_asked_name() {
        let (at, handle) = stub(1, 0, [93, 184, 216, 71], 60);
        let rules = crate::rules::load(&format!(
            "[Host]\nsrv.test = server:127.0.0.1:{}",
            at.port()
        ))
        .expect("rules");
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::udp(SocketAddr::from((Ipv4Addr::new(127, 0, 0, 1), 1))),
        );
        let mut r = Resolver::new(ups)
            .with_timeout(Duration::from_millis(200))
            .with_rules(std::sync::Arc::new(rules));
        let result = r
            .resolve("srv.test", &ResolveOptions::default(), 0)
            .expect("server record");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 71)));
        handle.join().expect("stub");
    }

    /// A `script:` record with no script engine completes empty — the
    /// LABEL_19 nil-result fold.
    #[test]
    fn a_host_script_record_completes_empty() {
        let rules = crate::rules::load("[Host]\nscr.test = script:missing").expect("rules");
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::udp(SocketAddr::from((Ipv4Addr::new(127, 0, 0, 1), 1))),
        );
        let mut r = Resolver::new(ups)
            .with_timeout(Duration::from_millis(500))
            .with_rules(std::sync::Arc::new(rules));
        let result = r
            .resolve("scr.test", &ResolveOptions::default(), 0)
            .expect("script completes");
        assert!(!result.has_any());
    }

    /// Options `0x08` joins the `0x18` proxy fan-out — a literal proxy
    /// socket serves without `0x10`.
    #[test]
    fn v6_gated_rides_the_proxy_fanout() {
        let (proxy_at, proxy_h) = stub(1, 0, [93, 184, 216, 72], 60);
        let mut ups = Upstreams::new();
        ups.push(Pool::Proxy, DnsServer::udp(proxy_at));
        ups.push(
            Pool::System,
            DnsServer::udp(SocketAddr::from((Ipv4Addr::new(127, 0, 0, 1), 1))),
        );
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(200));
        let opts = ResolveOptions {
            v6_gated: true,
            ..Default::default()
        };
        let result = r
            .resolve_named("named.test", &[], &opts, 0)
            .expect("fanout");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 72)));
        proxy_h.join().expect("proxy stub");
    }

    /// `0x08`-only keeps `needsResolve` proxies — the sole candidate is
    /// *attempted* (its dial fails, an `Err` out) rather than skipped into
    /// the empty-plan `Ok` fold. And its exhausted fallback is the type-0
    /// walk, never `systemServers`.
    #[test]
    fn v6_gated_keeps_needs_resolve_and_falls_back_type0() {
        // needsResolve-only proxy: `0x08` attempts it → Err; `0x10` would
        // have skipped to `system`. The system socket is watched inline —
        // the type-0 fallback must leave it untouched.
        let sys_sock = UdpSocket::bind("127.0.0.1:0").expect("sys sock");
        sys_sock
            .set_read_timeout(Some(crate::testscale::dur_ms(400 as u64)))
            .expect("timeout");
        let sys_at = sys_sock.local_addr().expect("addr");
        let sys_h = thread::spawn(move || {
            let mut buf = [0u8; 64];
            sys_sock.recv_from(&mut buf).is_ok()
        });
        let mut ups = Upstreams::new();
        ups.push(
            Pool::Proxy,
            DnsServer::parse("https://dns.invalid/dns-query").expect("doh"),
        );
        ups.push(Pool::System, DnsServer::udp(sys_at));
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(200));
        let opts = ResolveOptions {
            v6_gated: true,
            ..Default::default()
        };
        assert!(
            r.resolve_named("named.test", &[], &opts, 0).is_err(),
            "0x08 attempted the needsResolve proxy — it is not skipped"
        );
        drop(r);
        assert!(
            !sys_h.join().expect("watch thread"),
            "the type-0 fallback never writes to systemServers"
        );
    }

    /// An expired cache hit earns the `setExpire:now+2` reprieve.
    #[test]
    fn an_expired_cache_hit_is_reprieved_two_seconds() {
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::udp(SocketAddr::from((Ipv4Addr::new(127, 0, 0, 1), 1))),
        );
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(120));
        r.context.entries.write().unwrap().insert(
            "old.test".into(),
            DnsResult {
                ip4: Some(Ipv4Addr::new(10, 1, 2, 3)),
                expire: 10,
                ..Default::default()
            },
        );
        // The resolve re-asks (upstream dead) — the reprieve is observable on
        // the stored entry either way the fold ends.
        let _ = r.resolve("old.test", &ResolveOptions::default(), 30);
        assert_eq!(r.context.entries.read().unwrap()["old.test"].expire, 32);
    }

    /// `probeKeyWithHost:` — the key is the probe host plus the interface
    /// tuple, so an interface change alone forces a re-probe.
    #[test]
    fn the_probe_key_is_the_interface_tuple() {
        let iface = IfaceState {
            name: "en0".into(),
            index: 7,
            supports_ipv4: true,
            supports_ipv6: true,
            ipv6_enabled: false,
        };
        assert_eq!(
            Ipv6Probe::key_for("v6probe.test", &iface),
            "v6probe.test|en0|7|1|1|0"
        );
    }

    /// No `IPv6PoberServer` — `completion(0)` — clears the tunnel's
    /// `supportsIPv6` claim and never sets `isIPv6Enabled`.
    #[test]
    fn a_probe_with_no_server_answers_disabled_and_clears_the_claim() {
        let mut r = resolver("9.9.9.9:53".parse().expect("addr"));
        r.update_ipv6_preference(0);
        assert!(!r.ipv6_enabled);
        assert!(!r.tunnel_supports_ipv6);
        assert!(!r.prefer_ipv6());
    }

    /// The happy path: the probe's query is AAAA-only, the v6 answer goes to
    /// the connect leg, and a connectable address sets `isIPv6Enabled` — the
    /// verdict caches for 30s so a second update makes no wire work.
    #[test]
    fn a_successful_probe_sets_ipv6_enabled_and_caches() {
        let (at, seen, handle) = family_stub(2, [93, 184, 216, 60], V6_PUBLIC);
        let mut r = resolver(at).with_ipv6_probe_server("v6probe.test");
        let connects = std::sync::Arc::new(std::sync::Mutex::new(Vec::new()));
        let seen_connects = std::sync::Arc::clone(&connects);
        r.probe.connect_hook = Some(Box::new(move |a: &Ipv6Addr| {
            seen_connects.lock().expect("connects").push(*a);
            true
        }));
        r.update_ipv6_preference(0);
        assert!(r.ipv6_enabled);
        assert!(r.tunnel_supports_ipv6);
        // The probe asked exactly one question — AAAA for the probe host.
        let asked = seen.lock().expect("seen").clone();
        assert_eq!(asked, vec![(asked[0].0, dns::TYPE_AAAA)]);
        // The resolved v6 is what the connect leg dialed.
        assert_eq!(
            connects.lock().expect("connects").as_slice(),
            &[Ipv6Addr::from(V6_PUBLIC)]
        );
        // A second update inside the 30s cache is a cache hit — no wire work.
        r.update_ipv6_preference(10);
        assert_eq!(seen.lock().expect("seen").len(), 1);
        handle.join().expect("stub");
    }

    /// An unconnectable answer finishes the probe disabled: `isIPv6Enabled`
    /// stays clear, `supportsIPv6` is cleared, and the negative verdict
    /// caches too — a repeat inside 30s is a hit.
    #[test]
    fn a_failed_connect_clears_the_claim_and_caches_negative() {
        let (at, seen, handle) = family_stub(1, [93, 184, 216, 61], V6_PUBLIC);
        let mut r = resolver(at).with_ipv6_probe_server("v6probe.test");
        r.probe.connect_hook = Some(Box::new(|_: &Ipv6Addr| false));
        r.update_ipv6_preference(0);
        assert!(!r.ipv6_enabled);
        assert!(!r.tunnel_supports_ipv6);
        assert!(r.probe.cache_valid);
        // Re-arming the claim inside the 30s window re-clears it from the
        // cached negative verdict — still no new wire query.
        r.tunnel_supports_ipv6 = true;
        r.update_ipv6_preference(10);
        assert!(!r.tunnel_supports_ipv6);
        assert_eq!(seen.lock().expect("seen").len(), 1);
        handle.join().expect("stub");
    }

    /// `finishProbe` stamps `now + 30`: inside the window the cache answers,
    /// past it the probe re-runs its AAAA leg.
    #[test]
    fn the_probe_cache_lives_thirty_seconds() {
        let (at, seen, handle) = family_stub(2, [93, 184, 216, 62], V6_PUBLIC);
        let mut r = resolver(at).with_ipv6_probe_server("v6probe.test");
        r.probe.connect_hook = Some(Box::new(|_: &Ipv6Addr| true));
        r.update_ipv6_preference(0);
        assert_eq!(seen.lock().expect("seen").len(), 1);
        r.update_ipv6_preference(29); // still inside — cache hit
        assert_eq!(seen.lock().expect("seen").len(), 1);
        r.update_ipv6_preference(31); // expired — the AAAA leg runs again
        assert_eq!(seen.lock().expect("seen").len(), 2);
        handle.join().expect("stub");
    }

    /// An interface tuple change builds a different probe key — the cache
    /// cannot answer for it even inside its 30s.
    #[test]
    fn an_iface_change_rekeys_the_probe() {
        let (at, seen, handle) = family_stub(2, [93, 184, 216, 63], V6_PUBLIC);
        let mut r = resolver(at).with_ipv6_probe_server("v6probe.test");
        r.probe.connect_hook = Some(Box::new(|_: &Ipv6Addr| true));
        r.update_ipv6_preference(0);
        assert_eq!(seen.lock().expect("seen").len(), 1);
        r.iface.name = "en1".into();
        r.update_ipv6_preference(1);
        assert_eq!(seen.lock().expect("seen").len(), 2, "new key, new probe");
        handle.join().expect("stub");
    }

    /// `updateIPv6Preference`'s else branch: no v4 claim and v6 already
    /// proven — the v6-only path — prefers v6 without touching the probe.
    #[test]
    fn the_v6_only_path_prefers_ipv6_without_probing() {
        let mut r =
            resolver("9.9.9.9:53".parse().expect("addr")).with_ipv6_probe_server("v6probe.test");
        r.iface.supports_ipv4 = false;
        r.ipv6_enabled = true;
        r.update_ipv6_preference(0);
        assert!(r.prefer_ipv6());
    }

    /// `supportsIPv4 || !isIPv6Enabled` with neither claim nor verdict —
    /// the probe cancels and `preferIPv6` clears.
    #[test]
    fn the_no_v6_claim_path_cancels_and_clears_preference() {
        let mut r = resolver("9.9.9.9:53".parse().expect("addr"));
        r.tunnel_supports_ipv6 = false;
        r.ipv6_enabled = false;
        r.set_prefer_ipv6(true); // a stale preference the update must drop
        r.probe.in_flight = "key".into();
        r.probe.active = true;
        r.update_ipv6_preference(0);
        assert!(!r.prefer_ipv6());
        assert!(r.probe.in_flight.is_empty());
        assert!(!r.probe.active);
    }

    /// `queryWithHost:`'s opt-0x08 fork, resolved: with `isIPv6Enabled` clear
    /// the same answers that pass `supportsIPv6` fail the IP4P gate.
    #[test]
    fn an_unproven_want_aaaa_query_takes_the_ip4p_gate() {
        let (at, _seen, handle) = family_stub(4, [93, 184, 216, 64], V6_PUBLIC);
        let mut r = resolver(at); // no probe server → verdict stays unproven
        let opts = ResolveOptions {
            prefer_ipv6: true,
            ..Default::default()
        };
        let first = r.resolve("unproven.test", &opts, 0).expect("resolve");
        assert!(first.ip6.is_none(), "real v6 dropped by the IP4P gate");
        assert_eq!(first.ip4, Some(Ipv4Addr::new(93, 184, 216, 64)));
        // A proven verdict flips the same query to native `supportsIPv6`.
        r.ipv6_enabled = true;
        let proven = r.resolve("proven.test", &opts, 0).expect("resolve");
        assert_eq!(proven.ip6, Some(Ipv6Addr::from(V6_PUBLIC)));
        assert!(
            proven.ip4.is_none(),
            "preferred AAAA finishes before the later A response"
        );
        handle.join().expect("stub");
    }

    /// The lazy re-fire: a want-AAAA resolve on an unprobed resolver runs the
    /// probe first — the stub sees the probe's AAAA before the query's own.
    #[test]
    fn a_want_aaaa_resolve_fires_the_probe_first() {
        let (at, seen, handle) = family_stub(3, [93, 184, 216, 65], V6_PUBLIC);
        let mut r = resolver(at).with_ipv6_probe_server("v6probe.test");
        r.probe.connect_hook = Some(Box::new(|_: &Ipv6Addr| true));
        let result = r
            .resolve(
                "lazy.test",
                &ResolveOptions {
                    prefer_ipv6: true,
                    ..Default::default()
                },
                0,
            )
            .expect("resolve");
        assert!(r.ipv6_enabled);
        assert_eq!(result.ip6, Some(Ipv6Addr::from(V6_PUBLIC)));
        // Preferred AAAA can complete before the fixture has recorded the
        // already-sent A question. Join the bounded receiver before reading
        // its final observation; the wire-count assertion remains exact.
        handle.join().expect("stub");
        let asked = seen.lock().expect("seen").clone();
        assert_eq!(asked.len(), 3);
        assert_eq!(asked[0].1, dns::TYPE_AAAA, "the probe's AAAA went first");
    }

    /// `cancel` drops the in-flight probe — `isCurrent` fails against it.
    #[test]
    fn a_cancelled_probe_is_no_longer_current() {
        let mut p = Ipv6Probe::new();
        p.in_flight = "key".into();
        p.generation = 3;
        p.active = true;
        assert!(p.is_current("key", 3));
        p.cancel();
        assert!(!p.is_current("key", 3));
        // A bumped generation also fails the gate — stale finishes drop out.
        p.in_flight = "key".into();
        assert!(!p.is_current("key", 2));
    }

    /// `default_options` carries the tunnel's derived `preferIPv6`.
    #[test]
    fn default_options_carry_the_derived_preference() {
        let mut r = resolver("9.9.9.9:53".parse().expect("addr"));
        assert!(!r.default_options().prefer_ipv6);
        r.set_prefer_ipv6(true);
        assert!(r.default_options().prefer_ipv6);
    }

    /// `lookupHost:port:`'s literal arm — an IP string never reaches the
    /// resolver, shared or not (`resolve_dial` consults nothing).
    #[test]
    fn resolve_dial_short_circuits_literals() {
        let v4 = resolve_dial("203.0.113.9", 853).expect("v4 literal");
        assert_eq!(v4, vec![SocketAddr::from(([203, 0, 113, 9], 853))]);
        let v6 = resolve_dial("::1", 443).expect("v6 literal");
        assert_eq!(v6, vec![SocketAddr::from(([0, 0, 0, 0, 0, 0, 0, 1], 443))]);
    }

    /// `getAddress:fromAddresses:` — a dual answer picks the first IPv4
    /// even when the resolver ordered IPv6 first; IPv6-only answers take
    /// the IPv6. The UDP/QUIC socket classes never race the alternate.
    #[test]
    fn pick_udp_addr_prefers_ipv4() {
        let v6 = SocketAddr::from(([0x2606, 0x4700, 0, 0, 0, 0, 0, 0x1111], 443));
        let v4 = SocketAddr::from(([203, 0, 113, 9], 443));
        assert_eq!(pick_udp_addr(&[v6, v4]), Some(v4));
        assert_eq!(pick_udp_addr(&[v4, v6]), Some(v4));
        assert_eq!(pick_udp_addr(&[v6]), Some(v6));
        assert_eq!(pick_udp_addr(&[]), None);
    }

    /// `dial_addrs` is the `options=0x0A` consult — the tunnel's `[Host]`
    /// table answers a name with no upstream at all, and an unmapped name
    /// reports an empty answer instead of fabricating one.
    #[test]
    fn dial_addrs_resolve_through_the_tunnel_table() {
        let rules = crate::rules::load(
            "use-local-host-item-for-proxy = true\n[Host]\n\
             pinned.test = 203.0.113.9\nFINAL,DIRECT",
        )
        .expect("rules");
        let r = SharedResolver::new(
            Resolver::new(Upstreams::new()).with_rules(std::sync::Arc::new(rules)),
        );
        let addrs = dial_addrs(&r, || 0, "pinned.test", 443).expect("resolve");
        assert_eq!(addrs, vec![SocketAddr::from(([203, 0, 113, 9], 443))]);
        assert!(dial_addrs(&r, || 0, "unmapped.test", 443).is_err());
    }

    #[test]
    fn dial_scope_restores_nested_and_unwound_ownership() {
        assert!(!IN_DIAL_RESOLVE.with(|flag| flag.get()));
        {
            let _outer = DialResolveScope::enter();
            assert!(IN_DIAL_RESOLVE.with(|flag| flag.get()));
            {
                let _nested = DialResolveScope::enter();
            }
            assert!(IN_DIAL_RESOLVE.with(|flag| flag.get()));
        }
        assert!(!IN_DIAL_RESOLVE.with(|flag| flag.get()));
        let result = std::panic::catch_unwind(|| {
            let _scope = DialResolveScope::enter();
            panic!("intentional dial-scope unwind probe");
        });
        assert!(result.is_err());
        assert!(!IN_DIAL_RESOLVE.with(|flag| flag.get()));
    }

    #[test]
    fn shared_transport_ownership_marks_and_restores_dial_scope() {
        let shared = SharedResolver::new(Resolver::new(Upstreams::new()));
        let calls = std::cell::Cell::new(0);
        let answer = shared
            .lookup("uncached.test", || {
                if calls.get() == 1 {
                    assert!(IN_DIAL_RESOLVE.with(|flag| flag.get()));
                }
                calls.set(calls.get() + 1);
                0
            })
            .unwrap();
        assert!(!answer.has_any());
        assert_eq!(calls.get(), 2);
        assert!(!IN_DIAL_RESOLVE.with(|flag| flag.get()));
        assert!(shared.lookup("", || 0).is_err());
        assert!(!IN_DIAL_RESOLVE.with(|flag| flag.get()));
    }

    #[test]
    fn a_nested_node_dial_can_use_the_configured_cache_without_transport() {
        let mut resolver = Resolver::new(Upstreams::new());
        resolver.save_ip("node.test", "93.184.216.7".parse().unwrap(), 300, 0);
        resolver.save_ip("node.test", "2001:db8::7".parse().unwrap(), 300, 0);
        let shared = SharedResolver::new(resolver);
        let mut owner = shared.resolver.lock().unwrap();
        let _scope = DialResolveScope::enter();
        owner.set_prefer_ipv6(true);
        let addresses = cached_dial_addrs(&shared, 1, "node.test", 443)
            .unwrap()
            .unwrap();
        assert_eq!(
            addresses,
            vec![
                SocketAddr::new("2001:db8::7".parse().unwrap(), 443),
                SocketAddr::new("93.184.216.7".parse().unwrap(), 443),
            ]
        );
        assert!(cached_dial_addrs(&shared, 1, "uncached.test", 443).is_none());
    }

    #[test]
    fn shared_fresh_cache_is_not_blocked_by_the_transport_owner() {
        let mut resolver = Resolver::new(Upstreams::new());
        resolver.save_ip("warm.test", "93.184.216.7".parse().unwrap(), 300, 0);
        let shared = Arc::new(SharedResolver::new(resolver));
        // A slow exchange holds transport state, as the local process probe
        // does with its delayed UDP response. Cached reads must still finish.
        let transport = shared.resolver.lock().unwrap();
        let reader = Arc::clone(&shared);
        let (tx, rx) = std::sync::mpsc::channel();
        let worker = std::thread::spawn(move || {
            let _ = tx.send(reader.resolve("warm.test", &a_only(), 1));
        });
        let result = rx.recv_timeout(crate::testscale::dur_ms(250));
        // Release and join even when the regression returns: never leave a
        // failed assertion with a worker parked on the test's own mutex.
        drop(transport);
        worker.join().unwrap();
        assert_eq!(
            result
                .expect("cache hit waited for transport ownership")
                .unwrap()
                .ip4,
            Some(Ipv4Addr::new(93, 184, 216, 7))
        );
    }

    #[test]
    fn shared_lookup_resamples_time_and_preference_after_transport_wait() {
        use std::sync::atomic::{AtomicU64, AtomicUsize};
        let rules = crate::rules::load(
            "use-local-host-item-for-proxy = true\n[Host]\ndelayed.test = 93.184.216.7\nFINAL,DIRECT",
        ).unwrap();
        let shared = Arc::new(SharedResolver::new(
            Resolver::new(Upstreams::new()).with_rules(Arc::new(rules)),
        ));
        let time = Arc::new(AtomicU64::new(1));
        let calls = Arc::new(AtomicUsize::new(0));
        let mut owner = shared.resolver.lock().unwrap();
        let reader = Arc::clone(&shared);
        let read_time = Arc::clone(&time);
        let read_calls = Arc::clone(&calls);
        let (tx, rx) = std::sync::mpsc::channel();
        let worker = std::thread::spawn(move || {
            reader.lookup("delayed.test", || {
                let now = read_time.load(Ordering::Relaxed);
                if read_calls.fetch_add(1, Ordering::Relaxed) == 0 {
                    let _ = tx.send(now);
                }
                now
            })
        });
        let first = rx.recv_timeout(crate::testscale::dur_secs(1));
        time.store(100, Ordering::Relaxed);
        owner.set_prefer_ipv6(true);
        drop(owner);
        let answer = worker.join().unwrap().unwrap();
        assert_eq!(first.unwrap(), 1);
        assert_eq!(
            answer.result.expire, 160,
            "TTL must start at execution time"
        );
        assert!(answer.prefer_ipv6, "queued lookup froze the old preference");
        assert!(calls.load(Ordering::Relaxed) >= 2);
    }

    #[test]
    fn shared_cache_preserves_refresh_and_special_name_gates() {
        let mut resolver = Resolver::new(Upstreams::new());
        resolver.save_ip("warm.test", "93.184.216.7".parse().unwrap(), 300, 0);
        resolver.save_ip(
            "7.216.184.93.in-addr.arpa",
            "1.1.1.1".parse().unwrap(),
            300,
            0,
        );
        resolver.context.entries.write().unwrap().insert(
            "ech-only.test".into(),
            DnsResult {
                ech: Some(vec![1, 2, 3]),
                expire: 300,
                ..Default::default()
            },
        );
        let shared = SharedResolver::new(resolver);
        assert_eq!(
            shared.resolve("WARM.TEST.", &a_only(), 1).unwrap().ip4,
            Some(Ipv4Addr::new(93, 184, 216, 7))
        );
        let mut renew = a_only();
        renew.force_renew = true;
        assert!(!shared.resolve("warm.test", &renew, 1).unwrap().has_any());
        let mut needs_ech = a_only();
        needs_ech.supports_https = true;
        assert!(shared
            .resolve("warm.test", &needs_ech, 1)
            .unwrap()
            .has_any());
        assert!(shared
            .resolve("ech-only.test", &a_only(), 1)
            .unwrap()
            .ech
            .is_none());
        assert_eq!(
            shared
                .resolve("7.216.184.93.in-addr.arpa", &a_only(), 1)
                .unwrap()
                .ip4,
            Some(Ipv4Addr::new(93, 184, 216, 7)),
            "the reverse-name answer precedes the cached entry"
        );
        assert!(shared
            .resolve("warm.test", &a_only(), 300)
            .unwrap()
            .has_any());
        assert!(shared
            .resolve("warm.test", &a_only(), 301)
            .unwrap()
            .has_any());
        let mut owner = shared.resolver.lock().unwrap();
        owner.set_prefer_ipv6(true);
        assert!(shared.default_options().prefer_ipv6);
        owner.set_prefer_ipv6(false);
        assert!(!shared.default_options().prefer_ipv6);
    }

    fn held_refresh_peer(
        https: bool,
    ) -> (
        SocketAddr,
        std::sync::mpsc::Receiver<()>,
        std::sync::mpsc::Sender<()>,
        thread::JoinHandle<()>,
    ) {
        let socket = UdpSocket::bind("127.0.0.1:0").unwrap();
        let address = socket.local_addr().unwrap();
        socket
            .set_read_timeout(Some(crate::testscale::dur_secs(3)))
            .unwrap();
        let (seen_tx, seen_rx) = std::sync::mpsc::channel();
        let (release_tx, release_rx) = std::sync::mpsc::channel();
        let worker = thread::spawn(move || {
            let mut wire = [0u8; 2048];
            let (n, peer) = socket.recv_from(&mut wire).unwrap();
            let question = &wire[..n];
            let parsed = dns::parse(question).unwrap();
            assert_eq!(
                parsed.qtype,
                if https { dns::TYPE_HTTPS } else { dns::TYPE_A }
            );
            seen_tx.send(()).unwrap();
            release_rx
                .recv_timeout(crate::testscale::dur_secs(3))
                .unwrap();
            let answer = if https {
                let mut body = vec![0, 1, 0]; // priority 1, root target
                body.extend_from_slice(&[0, 4, 0, 4, 93, 184, 216, 8]);
                body.extend_from_slice(&[0, 5, 0, 3, 1, 2, 3]);
                let mut answer = question.to_vec();
                answer[2..4].copy_from_slice(&0x8180u16.to_be_bytes());
                answer[6..8].copy_from_slice(&1u16.to_be_bytes());
                answer.extend_from_slice(&[0xc0, 0x0c]);
                answer.extend_from_slice(&dns::TYPE_HTTPS.to_be_bytes());
                answer.extend_from_slice(&dns::CLASS_IN.to_be_bytes());
                answer.extend_from_slice(&120u32.to_be_bytes());
                answer.extend_from_slice(&(body.len() as u16).to_be_bytes());
                answer.extend_from_slice(&body);
                answer
            } else {
                dns::record_ip(question, "93.184.216.8", 120).unwrap()
            };
            socket.send_to(&answer, peer).unwrap();
        });
        (address, seen_rx, release_tx, worker)
    }

    #[test]
    fn expired_cache_returns_before_refresh_and_stop_discards_queued_work() {
        let (address, seen, release, peer) = held_refresh_peer(false);
        let mut upstreams = Upstreams::new();
        upstreams.push(Pool::Fallback, DnsServer::udp(address));
        let mut resolver = Resolver::new(upstreams);
        resolver.save_ip("refresh.test", "93.184.216.7".parse().unwrap(), 60, 0);
        let shared = Arc::new(SharedResolver::new(resolver));
        let reader = Arc::clone(&shared);
        let (tx, rx) = std::sync::mpsc::channel();
        let caller = thread::spawn(move || {
            let _ = tx.send(reader.resolve("refresh.test", &a_only(), 61));
        });
        let early = rx.recv_timeout(crate::testscale::dur_ms(100));
        let started = seen.recv_timeout(crate::testscale::dur_secs(1));
        if started.is_ok() {
            let mut refresh = shared.refresh.lock().unwrap();
            if let Some(worker) = refresh.as_mut() {
                let mut other_route = a_only();
                other_route.force_system = true;
                assert!(worker.enqueue("refresh.test", other_route, 61));
                assert!(worker.enqueue("refresh.test", other_route, 61));
                assert_eq!(
                    worker.pending_count(),
                    2,
                    "different route was coalesced away"
                );
                worker.stop();
                assert!(
                    worker.wait_idle(crate::testscale::dur_ms(100)),
                    "stop waited for the withheld refresh reply"
                );
            }
        }
        let _ = release.send(());
        caller.join().unwrap();
        peer.join().unwrap();
        assert!(started.is_ok(), "refresh was not dispatched");
        assert_eq!(
            early
                .expect("expired cache waited for the network")
                .unwrap()
                .ip4,
            Some(Ipv4Addr::new(93, 184, 216, 7))
        );
        let refresh = shared.refresh.lock().unwrap();
        let worker = refresh.as_ref().expect("refresh worker");
        assert!(worker.wait_idle(crate::testscale::dur_secs(2)));
        assert_eq!(
            worker.counters(),
            (1, 1),
            "only the cancelled active job may complete"
        );
        drop(refresh);
        assert_eq!(
            shared.resolve("refresh.test", &a_only(), 62).unwrap().ip4,
            Some(Ipv4Addr::new(93, 184, 216, 7))
        );
    }

    #[test]
    fn fresh_address_without_ech_returns_while_one_https_refresh_is_pending() {
        let (address, seen, release, peer) = held_refresh_peer(true);
        let mut upstreams = Upstreams::new();
        upstreams.push(Pool::Fallback, DnsServer::udp(address));
        let mut resolver = Resolver::new(upstreams);
        resolver.save_ip("ech-refresh.test", "93.184.216.7".parse().unwrap(), 300, 0);
        // Zero is the unset wake marker, even at the relative clock's
        // origin. A stale-capable domain must still refresh missing ECH.
        resolver
            .context
            .entries
            .write()
            .unwrap()
            .get_mut("ech-refresh.test")
            .unwrap()
            .stale_ttl = 1800;
        let shared = Arc::new(SharedResolver::new(resolver));
        let opts = ResolveOptions {
            supports_https: true,
            ..a_only()
        };
        let reader = Arc::clone(&shared);
        let (tx, rx) = std::sync::mpsc::channel();
        let caller = thread::spawn(move || {
            let _ = tx.send(reader.resolve("ech-refresh.test", &opts, 0));
        });
        let early = rx.recv_timeout(crate::testscale::dur_ms(100));
        let started = seen.recv_timeout(crate::testscale::dur_secs(1));
        let mut repeated = Vec::new();
        if early.is_ok() {
            for _ in 0..8 {
                repeated.push(shared.resolve("ech-refresh.test", &opts, 1));
            }
        }
        let _ = release.send(());
        caller.join().unwrap();
        peer.join().unwrap();
        assert!(started.is_ok());
        assert_eq!(
            early
                .expect("ECH refresh delayed the cached address")
                .unwrap()
                .ip4,
            Some(Ipv4Addr::new(93, 184, 216, 7))
        );
        assert!(repeated
            .into_iter()
            .all(|r| r.unwrap().ip4 == Some(Ipv4Addr::new(93, 184, 216, 7))));
        let refresh = shared.refresh.lock().unwrap();
        let worker = refresh.as_ref().unwrap();
        assert!(worker.wait_idle(crate::testscale::dur_secs(2)));
        assert_eq!(worker.counters(), (1, 0));
        drop(refresh);
        let updated = shared.resolve("ech-refresh.test", &opts, 2).unwrap();
        assert_eq!(updated.ip4, Some(Ipv4Addr::new(93, 184, 216, 8)));
        assert_eq!(updated.ech, Some(vec![1, 2, 3]));
    }

    #[test]
    fn ech_only_waits_for_new_ech_instead_of_returning_an_old_address() {
        let (address, seen, release, peer) = held_refresh_peer(true);
        let mut upstreams = Upstreams::new();
        upstreams.push(Pool::Fallback, DnsServer::udp(address));
        let mut resolver = Resolver::new(upstreams);
        resolver.save_ip("ech-required.test", "93.184.216.7".parse().unwrap(), 300, 0);
        let shared = Arc::new(SharedResolver::new(resolver));
        let reader = Arc::clone(&shared);
        let opts = ResolveOptions {
            supports_https: true,
            ech_only: true,
            ..a_only()
        };
        let (tx, rx) = std::sync::mpsc::channel();
        let caller = thread::spawn(move || {
            let _ = tx.send(reader.resolve("ech-required.test", &opts, 1));
        });
        let started = seen.recv_timeout(crate::testscale::dur_secs(1));
        let early = rx.recv_timeout(crate::testscale::dur_ms(100));
        let premature = early.is_ok();
        let _ = release.send(());
        let answer = match early {
            Ok(answer) => answer,
            Err(_) => rx.recv_timeout(crate::testscale::dur_secs(2)).unwrap(),
        };
        caller.join().unwrap();
        peer.join().unwrap();
        assert!(started.is_ok());
        assert!(!premature, "ECH-only completed from an address without ECH");
        assert_eq!(answer.unwrap().ech, Some(vec![1, 2, 3]));
        assert!(
            shared.refresh.lock().unwrap().is_none(),
            "ECH-only is a foreground lookup"
        );
    }

    #[test]
    fn ech_only_accepts_a_fresh_blob_without_addresses_and_preserves_expiry() {
        let resolver = Resolver::new(Upstreams::new());
        resolver.context.entries.write().unwrap().insert(
            "ech-only.test".into(),
            DnsResult {
                ech: Some(vec![9, 8, 7]),
                expire: 60,
                ..Default::default()
            },
        );
        let shared = SharedResolver::new(resolver);
        let mut opts = ResolveOptions {
            supports_https: true,
            ech_only: true,
            ..a_only()
        };
        assert_eq!(
            shared.resolve("ech-only.test", &opts, 60).unwrap().ech,
            Some(vec![9, 8, 7])
        );
        assert!(shared
            .resolve("ech-only.test", &opts, 61)
            .unwrap()
            .ech
            .is_none());
        assert_eq!(
            shared.context.entries.read().unwrap()["ech-only.test"].expire,
            60
        );
        opts.force_renew = true;
        assert!(shared
            .resolve("ech-only.test", &opts, 1)
            .unwrap()
            .ech
            .is_none());
        assert!(shared.refresh.lock().unwrap().is_none());
    }

    #[test]
    fn low_power_stale_and_exact_expiry_hits_do_not_spawn_refresh_work() {
        let mut resolver = Resolver::new(Upstreams::new());
        resolver.save_ip("quiet.test", "93.184.216.7".parse().unwrap(), 60, 0);
        resolver
            .context
            .entries
            .write()
            .unwrap()
            .get_mut("quiet.test")
            .unwrap()
            .stale_ttl = 1800;
        resolver.mark_low_power_wake(60);
        let shared = SharedResolver::new(resolver);
        let opts = ResolveOptions {
            supports_https: true,
            ..a_only()
        };
        assert!(shared.resolve("quiet.test", &opts, 60).unwrap().has_any());
        assert!(shared.resolve("quiet.test", &opts, 61).unwrap().has_any());
        assert!(shared.refresh.lock().unwrap().is_none());
        assert_eq!(
            shared.context.entries.read().unwrap()["quiet.test"].expire,
            60
        );
    }

    // ---- A49: the dnsSockets pool ----

    /// A counting accept-loop TCP stub: every connection answers framed
    /// queries until it has served `close_after`, then the connection is
    /// closed and the listener keeps accepting — the shape a `keepAlive`
    /// socket sees across a reconnect. `bind` pins the listener's address
    /// so a test can share a port with a UDP stub.
    fn tcp_pool_stub(
        bind: &str,
        addr: [u8; 4],
        ttl: u32,
        close_after: usize,
    ) -> (
        SocketAddr,
        Arc<std::sync::atomic::AtomicUsize>,
        Arc<std::sync::atomic::AtomicUsize>,
        thread::JoinHandle<()>,
    ) {
        let listener = std::net::TcpListener::bind(bind).expect("bind");
        let at = listener.local_addr().expect("addr");
        let conns = Arc::new(std::sync::atomic::AtomicUsize::new(0));
        let queries = Arc::new(std::sync::atomic::AtomicUsize::new(0));
        let (conns_in, queries_in) = (conns.clone(), queries.clone());
        let handle = thread::spawn(move || {
            while let Ok((mut sock, _)) = listener.accept() {
                conns_in.fetch_add(1, std::sync::atomic::Ordering::SeqCst);
                let queries = queries_in.clone();
                thread::spawn(move || {
                    let mut len = [0u8; 2];
                    let mut served = 0usize;
                    while served < close_after && sock.read_exact(&mut len).is_ok() {
                        let mut query = vec![0u8; u16::from_be_bytes(len) as usize];
                        if sock.read_exact(&mut query).is_err() {
                            return;
                        }
                        queries.fetch_add(1, std::sync::atomic::Ordering::SeqCst);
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
                        if sock.write_all(&frame).is_err() {
                            return;
                        }
                        served += 1;
                    }
                });
            }
        });
        (at, conns, queries, handle)
    }

    /// An accept-loop stub that takes the framed query and never answers —
    /// the dead-socket case `dnsSocketDidClose:` walks.
    fn tcp_silent_stub() -> (
        SocketAddr,
        Arc<std::sync::atomic::AtomicUsize>,
        thread::JoinHandle<()>,
    ) {
        let listener = std::net::TcpListener::bind("127.0.0.1:0").expect("bind");
        let at = listener.local_addr().expect("addr");
        let conns = Arc::new(std::sync::atomic::AtomicUsize::new(0));
        let conns_in = conns.clone();
        let handle = thread::spawn(move || {
            while let Ok((mut sock, _)) = listener.accept() {
                conns_in.fetch_add(1, std::sync::atomic::Ordering::SeqCst);
                thread::spawn(move || {
                    let mut buf = [0u8; 1024];
                    while let Ok(n) = sock.read(&mut buf) {
                        if n == 0 {
                            return;
                        }
                    }
                });
            }
        });
        (at, conns, handle)
    }

    /// `dnsSockets[key]` outlives a query: a second lookup rides the same
    /// accepted connection instead of dialing again.
    #[test]
    fn a_pooled_tcp_socket_serves_the_next_query() {
        let (at, conns, queries, _h) =
            tcp_pool_stub("127.0.0.1:0", [93, 184, 216, 7], 60, usize::MAX);
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::parse(&format!("tcp://{at}")).expect("server"),
        );
        let mut r = Resolver::new(ups).with_timeout(Duration::from_secs(2));
        let opts = a_only();
        r.resolve("one.test", &opts, 0).expect("first resolve");
        r.resolve("two.test", &opts, 0).expect("second resolve");
        assert_eq!(conns.load(std::sync::atomic::Ordering::SeqCst), 1);
        assert_eq!(queries.load(std::sync::atomic::Ordering::SeqCst), 2);
    }

    /// `dnsSocketDidClose:` on a `keepAlive` socket: a dead pooled stream is
    /// evicted and redialed in place (`upgrade`), so the second query lands
    /// on a fresh connection without the caller seeing the failure.
    #[test]
    fn a_dead_pooled_socket_is_replaced_once() {
        let (at, conns, queries, _h) = tcp_pool_stub("127.0.0.1:0", [93, 184, 216, 8], 60, 1);
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::parse(&format!("tcp://{at}")).expect("server"),
        );
        let mut r = Resolver::new(ups).with_timeout(Duration::from_secs(2));
        let opts = a_only();
        r.resolve("one.test", &opts, 0).expect("first resolve");
        // The stub closed the connection after its one answer; the pool
        // must notice on the next exchange, not hand back a corpse.
        let response = r.resolve("two.test", &opts, 0).expect("second resolve");
        assert_eq!(response.ip4, Some(Ipv4Addr::new(93, 184, 216, 8)));
        assert_eq!(conns.load(std::sync::atomic::Ordering::SeqCst), 2);
        assert_eq!(queries.load(std::sync::atomic::Ordering::SeqCst), 2);
    }

    /// `upgrade`'s failure arm: when the redial also fails the socket is not
    /// reinserted — a broken transport must not poison `dnsSockets` for the
    /// queries that come after.
    #[test]
    fn a_timed_out_stream_stays_in_the_pool() {
        let (at, conns, _h) = tcp_silent_stub();
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::parse(&format!("tcp://{at}")).expect("server"),
        );
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(500));
        let opts = ResolveOptions::default();
        r.resolve("one.test", &opts, 0)
            .expect_err("a silent upstream cannot answer");
        // A timed-out read is the binary's EAGAIN arm — a resume, not a
        // kill: the live connection stays pooled, both wire forms rode it,
        // and the next query reuses it rather than redialing.
        assert_eq!(conns.load(std::sync::atomic::Ordering::SeqCst), 1);
        assert!(!r.sockets.is_empty());
        r.resolve("two.test", &opts, 0).expect_err("still silent");
        assert_eq!(conns.load(std::sync::atomic::Ordering::SeqCst), 1);
        assert!(!r.sockets.is_empty());
    }

    /// `DLWDNSPlainSocket`'s lazy `DLWDotSocket`: the fallback stream the
    /// first truncated answer creates stays on the UDP socket, so the next
    /// truncated query rides it instead of connecting again.
    #[test]
    fn the_udp_fallback_stream_is_kept_on_the_socket() {
        let (udp_at, _udp_h) = truncated_stub(2);
        // TCP shares the port: the fallback transport dials the same
        // upstream address the datagram went to.
        let (_tcp_at, conns, queries, _tcp_h) = tcp_pool_stub(
            &format!("127.0.0.1:{}", udp_at.port()),
            [93, 184, 216, 9],
            60,
            usize::MAX,
        );
        let mut ups = Upstreams::new();
        ups.push(Pool::System, DnsServer::udp(udp_at));
        let mut r = Resolver::new(ups).with_timeout(Duration::from_secs(2));
        let opts = a_only();
        r.resolve("one.test", &opts, 0).expect("first resolve");
        r.resolve("two.test", &opts, 0).expect("second resolve");
        assert_eq!(conns.load(std::sync::atomic::Ordering::SeqCst), 1);
        assert_eq!(queries.load(std::sync::atomic::Ordering::SeqCst), 2);
        let key = udp_at.to_string();
        assert!(matches!(
            r.sockets.get(&key),
            Some(Pooled::Udp {
                fallback: Some(_),
                ..
            })
        ));
    }
    /// `parseAddress:`'s tail — the literal `mdns` and `syslib` hosts rewrite
    /// to the multicast group, whatever else the grammar read.
    #[test]
    fn mdns_and_syslib_hosts_parse_to_the_multicast_group() {
        for name in ["mdns", "syslib"] {
            let server = DnsServer::parse(name).expect("parse");
            assert_eq!(server.host, "224.0.0.251", "{name}");
            assert_eq!(server.port, 5353, "{name}");
            assert!(server.is_mdns, "{name}");
            assert!(server.is_ipv4, "{name}");
            assert!(!server.needs_resolve(), "{name} is a literal");
        }
    }

    /// `sendDNSQuery:servers:` — a `system` name writes to the system pool
    /// and nothing else.
    #[test]
    fn a_system_name_dispatches_to_the_system_pool() {
        let (sys_at, sys_h) = stub(1, 0, [93, 184, 216, 51], 60);
        let (fb_at, _fb_h) = stub(1, 0, [93, 184, 216, 52], 60);
        let mut ups = Upstreams::new();
        ups.push(Pool::System, DnsServer::udp(sys_at));
        ups.push(Pool::Fallback, DnsServer::udp(fb_at));
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(200));
        let result = r
            .resolve_named("named.test", &["system"], &ResolveOptions::default(), 0)
            .expect("resolve");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 51)));
        sys_h.join().expect("system stub");
    }

    /// `$direct` writes to the direct pool.
    #[test]
    fn a_direct_name_dispatches_to_the_direct_pool() {
        let (dir_at, dir_h) = stub(1, 0, [93, 184, 216, 53], 60);
        let mut ups = Upstreams::new();
        ups.push(Pool::System, DnsServer::udp("127.0.0.1:1".parse().unwrap()));
        ups.push(Pool::Direct, DnsServer::udp(dir_at));
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(200));
        let result = r
            .resolve_named("named.test", &["$direct"], &ResolveOptions::default(), 0)
            .expect("resolve");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 53)));
        dir_h.join().expect("direct stub");
    }

    /// A server address the pool does not hold is a temporary assigned
    /// socket — `alterServers` resolving to an address literal.
    #[test]
    fn a_named_address_builds_a_temporary_socket() {
        let (at, handle) = stub(1, 0, [93, 184, 216, 54], 60);
        let mut r = resolver("127.0.0.1:1".parse().unwrap());
        let name = format!("{}", at);
        let result = r
            .resolve_named(
                "named.test",
                &[name.as_str()],
                &ResolveOptions::default(),
                0,
            )
            .expect("resolve");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 54)));
        handle.join().expect("stub");
    }

    /// `syslib` asks the multicast server *and* the system pool; the
    /// multicast leg expires fast and the system answer carries.
    #[test]
    fn a_syslib_name_asks_multicast_and_system() {
        let (sys_at, sys_h) = stub(1, 0, [93, 184, 216, 55], 60);
        let mut ups = Upstreams::new();
        ups.push(Pool::System, DnsServer::udp(sys_at));
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(500));
        let result = r
            .resolve_named("named.test", &["syslib"], &ResolveOptions::default(), 0)
            .expect("resolve");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 55)));
        sys_h.join().expect("system stub");
    }

    /// Options `0x10` on an empty list rides the proxy pool — a name-hosted
    /// proxy server is skipped under it, and the system pool carries what
    /// is left.
    #[test]
    fn the_proxy_arm_skips_needs_resolve_and_falls_to_system() {
        let (proxy_at, proxy_h) = stub(1, 0, [93, 184, 216, 56], 60);
        let (sys_at, sys_h) = stub(1, 0, [93, 184, 216, 57], 60);
        // Literal proxy server answers when it is the only candidate.
        let mut ups = Upstreams::new();
        ups.push(Pool::Proxy, DnsServer::udp(proxy_at));
        ups.push(Pool::System, DnsServer::udp(sys_at));
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(200));
        let opts = ResolveOptions {
            proxy: true,
            supports_ipv6: false,
            ..Default::default()
        };
        let result = r
            .resolve_named("named.test", &[], &opts, 0)
            .expect("resolve");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 56)));
        proxy_h.join().expect("proxy stub");

        // A name-hosted proxy server is skipped under `0x10`, so the system
        // pool takes the query instead.
        let mut ups = Upstreams::new();
        ups.push(
            Pool::Proxy,
            DnsServer::parse("https://dns.example/dns-query").expect("doh"),
        );
        ups.push(Pool::System, DnsServer::udp(sys_at));
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(200));
        let result = r
            .resolve_named("named2.test", &[], &opts, 0)
            .expect("resolve");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 57)));
        sys_h.join().expect("system stub");
    }

    /// A named dispatch whose every send failed re-dispatches to the
    /// fallback pool — `sendDNSQuery:type:3`, exactly once.
    #[test]
    fn a_failed_named_dispatch_falls_back_once() {
        let (fb_at, fb_h) = stub(2, 0, [93, 184, 216, 58], 60);
        let mut ups = Upstreams::new();
        ups.push(Pool::Fallback, DnsServer::udp(fb_at));
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(500));
        let dead = "127.0.0.1:1".to_string();
        let result = r
            .resolve_named(
                "named.test",
                &[dead.as_str()],
                &ResolveOptions::default(),
                0,
            )
            .expect("resolve");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 58)));
        // Once — the query's `fallback` flag guards a second re-dispatch.
        let again = r
            .resolve_named(
                "named2.test",
                &[dead.as_str()],
                &ResolveOptions::default(),
                0,
            )
            .expect("resolve");
        assert_eq!(again.ip4, Some(Ipv4Addr::new(93, 184, 216, 58)));
        fb_h.join().expect("fallback stub");
    }

    /// An mDNS query never rides the fallback pool — its tail is `close`,
    /// which the fold reports as the send error, not a fallback answer.
    #[test]
    fn an_mdns_query_never_falls_back() {
        let (fb_at, _fb_h) = stub(1, 0, [93, 184, 216, 59], 60);
        let mut ups = Upstreams::new();
        ups.push(Pool::Fallback, DnsServer::udp(fb_at));
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(500));
        let err = r
            .resolve_named("named.test", &["mdns"], &ResolveOptions::default(), 0)
            .expect_err("mdns has no fallback");
        assert!(!err.is_empty());
    }

    /// An mDNS query whose named dispatch wrote nothing `close`s — an
    /// empty result, not an error and not a fallback ride.
    #[test]
    fn an_mdns_query_that_wrote_nothing_closes() {
        let mut r = resolver("127.0.0.1:1".parse().unwrap());
        let opts = ResolveOptions {
            mdns: true,
            ..Default::default()
        };
        // `":53"` fails `is_valid`, so the dispatch is empty.
        let result = r
            .resolve_named("named.test", &[":53"], &opts, 0)
            .expect("a close is not an error");
        assert!(!result.has_any());
    }

    /// The mDNS socket is unconnected — the multicast group's reply arrives
    /// from the responder's own address. A stub bound to the group answers
    /// from a unicast socket, the way a real responder does.
    #[test]
    fn an_mdns_answer_comes_from_the_responders_address() {
        let group: Ipv4Addr = Ipv4Addr::new(224, 0, 0, 251);
        let sock = match UdpSocket::bind("0.0.0.0:5353") {
            Ok(s) => s,
            Err(_) => return, // a real mDNS service already holds the port
        };
        sock.join_multicast_v4(&group, &Ipv4Addr::UNSPECIFIED)
            .expect("join group");
        sock.set_read_timeout(Some(crate::testscale::dur_secs(3 as u64)))
            .expect("read timeout");
        let handle = thread::spawn(move || {
            let mut buf = [0u8; 1024];
            let Ok((n, from)) = sock.recv_from(&mut buf) else {
                return;
            };
            let query = &buf[..n];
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
            reply.extend_from_slice(&[93, 184, 216, 60]);
            // The reply leaves from a *unicast* socket — the group never
            // sends; a responder does.
            let unicast = UdpSocket::bind("0.0.0.0:0").expect("unicast");
            let _ = unicast.send_to(&reply, from);
        });
        let mut r =
            resolver("127.0.0.1:1".parse().unwrap()).with_timeout(Duration::from_millis(800));
        let result = r.resolve_named("named.local", &["mdns"], &ResolveOptions::default(), 0);
        // Whether the group looped back on this box is platform weather;
        // the contract leg is that a reply did or the query timed out.
        if let Ok(result) = result {
            assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 60)));
        }
        handle.join().expect("stub");
    }
    /// Options `0x01` — a cached answer is not read; the query re-asks.
    #[test]
    fn force_renew_skips_the_cache_read() {
        let (at, handle) = stub(2, 0, [93, 184, 216, 61], 60);
        let mut r = resolver(at);
        let opts = ResolveOptions::default();
        r.resolve("named.test", &opts, 0).expect("first resolve");
        let renew = ResolveOptions {
            force_renew: true,
            ..Default::default()
        };
        let result = r.resolve("named.test", &renew, 1).expect("renewed");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 61)));
        handle.join().expect("stub answered twice");
    }

    /// A fresh cache hit without `ech` under `0x40` still refreshes — the
    /// binary serves the hit and re-asks in the background; the fold
    /// re-asks and serves what comes back.
    #[test]
    fn an_https_query_refreshes_a_hit_without_ech() {
        let (at, seen, handle) = family_stub(2, [93, 184, 216, 62], V6_PUBLIC);
        let mut r = resolver(at);
        r.resolve("named.test", &a_only(), 0)
            .expect("seed the cache");
        let https = ResolveOptions {
            supports_https: true,
            ..Default::default()
        };
        let result = r.resolve("named.test", &https, 1).expect("refresh");
        assert!(result.has_ech(), "the refresh brought the ech");
        assert_eq!(seen.lock().expect("seen").len(), 2, "re-asked");
        handle.join().expect("stub");
    }

    /// `cacheKey` — a rule-supplied namespace: the same host under two keys
    /// is two entries; two hosts under one key share an entry.
    #[test]
    fn the_cache_key_namespaces_the_entry() {
        let (at, handle) = stub(2, 0, [93, 184, 216, 63], 60);
        let mut r = resolver(at);
        let opts = ResolveOptions::default();
        r.resolve_query("named.test", &["system"], Some("key-a"), &opts, 0)
            .expect("first");
        // A different key on the same host re-asks.
        r.resolve_query("named.test", &["system"], Some("key-b"), &opts, 0)
            .expect("second key");
        // The same key on a different host is the same entry — served
        // without another send.
        let result = r
            .resolve_query("other.test", &["system"], Some("key-a"), &opts, 0)
            .expect("shared key");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 63)));
        handle.join().expect("stub answered exactly twice");
    }

    /// `resolve:`'s tail — `0x80` names `system` outright.
    #[test]
    fn force_system_names_the_system_pool() {
        let (sys_at, sys_h) = stub(1, 0, [93, 184, 216, 64], 60);
        let mut ups = Upstreams::new();
        ups.push(Pool::System, DnsServer::udp(sys_at));
        ups.push(Pool::Direct, DnsServer::udp("127.0.0.1:1".parse().unwrap()));
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(500));
        let opts = ResolveOptions {
            force_system: true,
            ..Default::default()
        };
        let result = r
            .resolve_auto("named.test", false, &opts, 0)
            .expect("resolve");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 64)));
        sys_h.join().expect("system stub");
    }

    /// `0x04` with a direct pool names `$direct` whatever the domain's
    /// route is; `0x20` names it only for a direct domain.
    #[test]
    fn the_direct_bits_name_the_direct_pool() {
        let (dir_at, dir_h) = stub(3, 0, [93, 184, 216, 65], 60);
        let mut ups = Upstreams::new();
        ups.push(Pool::Direct, DnsServer::udp(dir_at));
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(500));
        let direct = ResolveOptions {
            direct: true,
            ..Default::default()
        };
        let result = r
            .resolve_auto("named.test", false, &direct, 0)
            .expect("0x04 resolves over the direct pool");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 65)));
        let ruled = ResolveOptions {
            rule_direct: true,
            ..Default::default()
        };
        let result = r
            .resolve_auto("two.test", true, &ruled, 0)
            .expect("0x20 with a direct domain");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 65)));
        // A proxied domain under 0x20 names nothing — `v58` is nil — but
        // `sendDNSQuery:servers:` treats a nil list as `sendDNSQuery:type:0`:
        // the type-0 write set, which races every eligible socket. The
        // direct member answers here like any other.
        let result = r
            .resolve_auto("three.test", false, &ruled, 0)
            .expect("type-0 race");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 65)));
        dir_h.join().expect("direct stub");
    }

    /// `dns-direct-system` — `0x04` names `system` outright, `0x20` names
    /// it only for a direct domain, and with neither bit the binary's `v58`
    /// is nil: the query rides the type-0 write set (`sendDNSQuery:type:0`),
    /// where `is_system` servers are skipped — never the `system` pool.
    #[test]
    fn dns_direct_system_arms_system_only_inside_option_bits() {
        let (sys_at, sys_h) = stub(1, 0, [93, 184, 216, 66], 60);
        let (fb_at, fb_h) = stub(2, 0, [93, 184, 216, 67], 60);
        let mut ups = Upstreams::new();
        let mut sys = DnsServer::udp(sys_at);
        sys.is_system = true;
        ups.push(Pool::System, sys);
        ups.push(Pool::Fallback, DnsServer::udp(fb_at));
        let mut r = Resolver::new(ups)
            .with_dns_direct_system(true)
            .with_timeout(Duration::from_millis(500));
        // Neither bit — nil → type-0: the fallback member answers; the
        // system stub is never written (it expects two queries that only
        // arrive when `system` is actually named — under `0x20` below).
        let result = r
            .resolve_auto("named.test", false, &ResolveOptions::default(), 0)
            .expect("type-0 race");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 67)));
        let ruled = ResolveOptions {
            rule_direct: true,
            ..Default::default()
        };
        // `0x20` + a proxied domain — nil again → type-0 → fallback.
        let result = r
            .resolve_auto("three.test", false, &ruled, 0)
            .expect("type-0 race under 0x20");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 67)));
        // `0x20` + a direct domain names `system` — the only dispatch that
        // reaches the system stub.
        let result = r
            .resolve_auto("two.test", true, &ruled, 0)
            .expect("0x20 with a direct domain");
        assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 66)));
        sys_h.join().expect("system stub");
        fb_h.join().expect("fallback stub");
    }

    // ---- A53 — isProxyOverHost / isDirect / the type-0 system skip ----

    /// `isProxyOverHost:` — a `proxy=`-bound server refuses to resolve the
    /// proxy's own hostname on the gated writes; any other name rides it.
    #[test]
    fn a_proxy_bound_server_never_resolves_the_proxys_host() {
        let observed = UdpSocket::bind("127.0.0.1:0").unwrap();
        let at = observed.local_addr().unwrap();
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::parse(&format!("{at}#proxy=node")).expect("parse"),
        );
        let mut r = Resolver::new(ups)
            .with_timeout(Duration::from_millis(500))
            .with_proxy_servers(HashMap::from([(
                "node".to_string(),
                "node.test".to_string(),
            )]));
        // The gated write skips the only server — an empty result, no error.
        let res = r
            .resolve("node.test", &ResolveOptions::default(), 1)
            .expect("empty ok");
        assert!(!res.has_any(), "the self-resolution is refused");
        // This fixture declares a node identity but has no dialable path.
        // Another name must not silently reach the resolver directly.
        assert!(r
            .resolve("other.test", &ResolveOptions::default(), 1)
            .is_err());
        observed.set_nonblocking(true).unwrap();
        assert!(
            matches!(observed.recv_from(&mut [0u8; 2048]), Err(e) if e.kind() == io::ErrorKind::WouldBlock)
        );
    }

    /// `addDNSAddress:to:type:3` marks the direct pool `isDirect`, and a
    /// direct-marked server has `hasNewProxy == 0` — a `proxy=` fragment on
    /// it never gates even though `$direct` writes carry the gate.
    #[test]
    fn the_direct_pool_marks_is_direct_and_ignores_the_proxy_gate() {
        let (at, handle) = stub(1, 0, [93, 184, 216, 71], 60);
        let mut ups = Upstreams::new();
        ups.push(
            Pool::Direct,
            DnsServer::parse(&format!("{at}#proxy=node")).expect("parse"),
        );
        assert!(
            ups.servers_of(Pool::Direct)[0].is_direct,
            "the direct pool marks isDirect"
        );
        let mut r = Resolver::new(ups)
            .with_timeout(Duration::from_millis(500))
            .with_proxy_servers(HashMap::from([(
                "node".to_string(),
                "node.test".to_string(),
            )]));
        let res = r
            .resolve_query(
                "node.test",
                &["$direct"],
                None,
                &ResolveOptions::default(),
                1,
            )
            .expect("resolved");
        assert_eq!(res.ip4, Some(Ipv4Addr::new(93, 184, 216, 71)));
        handle.join().expect("stub");
    }

    /// `writeDNSQuery:type:0` skips `assignServers` — which
    /// `createSystemSockets` fills with the system uuids — so an
    /// OS-resolver-marked server is invisible to the open race and the
    /// query re-dispatches to the fallback pool instead.
    #[test]
    fn the_open_race_skips_system_marked_servers() {
        let (sys_at, _sys_h) = stub(1, 0, [93, 184, 216, 72], 60); // never written
        let (fb_at, fb_h) = stub(1, 0, [93, 184, 216, 73], 60);
        let mut ups = Upstreams::new();
        let mut sys = DnsServer::udp(sys_at);
        sys.is_system = true;
        ups.push(Pool::System, sys);
        ups.push(Pool::Fallback, DnsServer::udp(fb_at));
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(500));
        let res = r
            .resolve("a.test", &ResolveOptions::default(), 1)
            .expect("resolved by fallback");
        assert_eq!(res.ip4, Some(Ipv4Addr::new(93, 184, 216, 73)));
        fb_h.join().expect("fallback stub");
    }

    /// An unresolvable `proxy=` policy is `isVpn == 0` — no gate.
    #[test]
    fn an_unresolvable_proxy_policy_does_not_gate() {
        let (at, handle) = stub(1, 0, [93, 184, 216, 74], 60);
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::parse(&format!("{at}#proxy=ghost")).expect("parse"),
        );
        // No `with_proxy_servers` — `ghost` resolves to nothing.
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(500));
        let res = r
            .resolve("ghost.test", &ResolveOptions::default(), 1)
            .expect("resolved");
        assert_eq!(res.ip4, Some(Ipv4Addr::new(93, 184, 216, 74)));
        handle.join().expect("stub");
    }

    /// The `sendDNSQuery:type:3` re-dispatch is gated too — the fallback
    /// server bound to the name being resolved writes nothing even though
    /// it would have answered, and the all-gated query completes empty.
    #[test]
    fn the_fallback_redispatch_carries_the_proxy_gate() {
        // Both stubs would answer a write; the gate must reach both phases.
        let (sys_at, _sys_h) = stub(1, 0, [93, 184, 216, 76], 60);
        let (fb_at, _fb_h) = stub(1, 0, [93, 184, 216, 75], 60);
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::parse(&format!("{sys_at}#proxy=node")).expect("parse"),
        );
        ups.push(
            Pool::Fallback,
            DnsServer::parse(&format!("{fb_at}#proxy=node")).expect("parse"),
        );
        let mut r = Resolver::new(ups)
            .with_timeout(Duration::from_millis(500))
            .with_proxy_servers(HashMap::from([(
                "node".to_string(),
                "self.test".to_string(),
            )]));
        let res = r
            .resolve("self.test", &ResolveOptions::default(), 1)
            .expect("empty ok");
        assert!(!res.has_any(), "the gated fallback server wrote nothing");
    }

    // ---- A56: `sub_1000DE874` — the packet-path dispatcher ----

    /// A dispatcher-harness resolver: one System-pool UDP upstream at `at`,
    /// a fake-IP pool, and optional rules.
    fn dispatch(
        r: &mut Resolver,
        packet: &[u8],
        rules: Option<&crate::rules::Rules>,
    ) -> (PacketVerdict, FakeIp) {
        let mut pool = FakeIp::default_range().expect("pool");
        let v = r.dispatch_packet(packet, &mut pool, rules, 0);
        (v, pool)
    }

    /// The wire answer's decoded form, for assertions that care about the
    /// record rather than the bytes.
    fn answer_ip(v: &PacketVerdict) -> Option<(u8, Option<Ipv4Addr>)> {
        match v {
            PacketVerdict::Answer(bytes) => {
                let r = dns::parse(bytes).expect("answer parses");
                let ip = r
                    .answers
                    .iter()
                    .filter_map(|a| match a.rdata {
                        RData::A(v4) => Some(v4),
                        _ => None,
                    })
                    .next();
                Some((r.rcode, ip))
            }
            PacketVerdict::Drop => None,
        }
    }

    /// A payload too short to parse is consumed silently — `ns_initparse`
    /// failing writes nothing at all.
    #[test]
    fn an_unparsable_payload_is_dropped() {
        let mut r = resolver(std::net::SocketAddr::from((Ipv4Addr::LOCALHOST, 1)));
        let (v, _) = dispatch(&mut r, &[0u8; 4], None);
        assert!(matches!(v, PacketVerdict::Drop));
    }

    /// A header whose question does not decode is the "utun query error" arm
    /// — `writeEmptyPacket:`'s NXDOMAIN echo.
    #[test]
    fn an_unparsable_question_is_refused() {
        let mut r = resolver(std::net::SocketAddr::from((Ipv4Addr::LOCALHOST, 1)));
        let mut packet = dns::query_a(7, "ok.test").unwrap();
        packet.truncate(14); // the question's name is cut mid-label
        let (v, _) = dispatch(&mut r, &packet, None);
        // `writeEmptyPacket:` echoes the raw payload verbatim with the flags
        // patched to 0x8183 — the echo itself does not parse.
        let bytes = match v {
            PacketVerdict::Answer(b) => b,
            _ => panic!("answered"),
        };
        assert_eq!(bytes.len(), packet.len());
        assert_eq!(&bytes[..2], &packet[..2]);
        assert_eq!(bytes[2..4], [0x81, 0x83]);
        assert_eq!(&bytes[4..], &packet[4..]);
    }

    /// `containsString:"/"` and an invalid A-domain both end at
    /// `writeEmptyPacket:`.
    #[test]
    fn malformed_names_are_refused() {
        let mut r = resolver(std::net::SocketAddr::from((Ipv4Addr::LOCALHOST, 1)));
        let (v, _) = dispatch(&mut r, &dns::query(7, "a/b.test", 1).unwrap(), None);
        assert_eq!(answer_ip(&v).expect("answered").0, 3);
        let (v, _) = dispatch(&mut r, &dns::query(7, "-bad.test", 1).unwrap(), None);
        assert_eq!(answer_ip(&v).expect("answered").0, 3);
        let (v, _) = dispatch(&mut r, &dns::query(7, "gone.invalid", 1).unwrap(), None);
        assert_eq!(answer_ip(&v).expect("answered").0, 3);
    }

    /// `(type & 0xFFFE) == 0x40` — SVCB/HTTPS is refused unless
    /// `allow-dns-svcb`, and even then `.invalid` is refused.
    #[test]
    fn the_svcb_gate() {
        let mut r = resolver(std::net::SocketAddr::from((Ipv4Addr::LOCALHOST, 1)));
        let q = dns::query(9, "svc.test", 64).unwrap();
        // Default rules: allow-dns-svcb absent => false => NXDOMAIN.
        let rules = crate::rules::load("").expect("rules");
        let (v, _) = dispatch(&mut r, &q, Some(&rules));
        assert_eq!(answer_ip(&v).expect("answered").0, 3);
        // allow-dns-svcb lets it dispatch; with no reachable upstream the
        // dispatch failure itself is refused.
        let rules = crate::rules::load("[General]\nallow-dns-svcb = true").expect("rules");
        let (v, _) = dispatch(&mut r, &q, Some(&rules));
        assert_eq!(answer_ip(&v).expect("answered").0, 3);
        let (v, _) = dispatch(
            &mut r,
            &dns::query(9, "svc.invalid", 64).unwrap(),
            Some(&rules),
        );
        assert_eq!(answer_ip(&v).expect("answered").0, 3);
    }

    /// `ipv4only.arpa` is answered with the literal DNS64 marker at ttl 60.
    #[test]
    fn ipv4only_arpa_answers_the_marker() {
        let mut r = resolver(std::net::SocketAddr::from((Ipv4Addr::LOCALHOST, 1)));
        let (v, _) = dispatch(&mut r, &dns::query_a(3, "ipv4only.arpa").unwrap(), None);
        let (rcode, ip) = answer_ip(&v).expect("answered");
        assert_eq!(rcode, 0);
        assert_eq!(ip, Some(Ipv4Addr::new(192, 0, 0, 171)));
    }

    /// An A question on `*.in-addr.arpa` answers with the decoded address at
    /// ttl 60 — the arm inside the A/AAAA tree.
    #[test]
    fn an_in_addr_name_answers_with_itself() {
        let mut r = resolver(std::net::SocketAddr::from((Ipv4Addr::LOCALHOST, 1)));
        let (v, _) = dispatch(
            &mut r,
            &dns::query_a(4, "4.3.2.1.in-addr.arpa").unwrap(),
            None,
        );
        let (rcode, ip) = answer_ip(&v).expect("answered");
        assert_eq!(rcode, 0);
        assert_eq!(ip, Some(Ipv4Addr::new(1, 2, 3, 4)));
    }

    /// A non-local A question under default rules takes the
    /// `dummyIpRecordForName:` arm — the pool's address at ttl 1, and the
    /// reverse lookup names it back.
    #[test]
    fn a_plain_a_question_gets_a_fake_address() {
        let mut r = resolver(std::net::SocketAddr::from((Ipv4Addr::LOCALHOST, 1)));
        let (v, pool) = dispatch(&mut r, &dns::query_a(5, "foo.test").unwrap(), None);
        let (rcode, ip) = answer_ip(&v).expect("answered");
        assert_eq!(rcode, 0);
        let ip = ip.expect("an address");
        assert!(pool.contains(ip));
        assert_eq!(pool.domain_of(ip), Some("foo.test"));
        let resp = match v {
            PacketVerdict::Answer(b) => dns::parse(&b).unwrap(),
            _ => panic!("answered"),
        };
        assert_eq!(resp.answers[0].ttl, 1);
    }

    /// The same for AAAA — the pseudo-v6 record form under a v6-capable
    /// engine, the `::ffff:` mapped form under a v6-less one.
    #[test]
    fn a_plain_aaaa_question_gets_a_fake_v6() {
        let mut r = resolver(std::net::SocketAddr::from((Ipv4Addr::LOCALHOST, 1)));
        r.ipv6_enabled = true;
        let (v, pool) = dispatch(&mut r, &dns::query_aaaa(5, "v6.test").unwrap(), None);
        let bytes = match v {
            PacketVerdict::Answer(b) => b,
            _ => panic!("answered"),
        };
        let resp = dns::parse(&bytes).unwrap();
        let v6 = resp
            .answers
            .iter()
            .filter_map(|a| match a.rdata {
                RData::Aaaa(a) => Some(a),
                _ => None,
            })
            .next()
            .expect("a AAAA answer");
        assert!(pool.is_fake_ip(IpAddr::V6(v6)));

        let mut r2 = resolver(std::net::SocketAddr::from((Ipv4Addr::LOCALHOST, 1)));
        let (v2, _) = dispatch(&mut r2, &dns::query_aaaa(6, "v6b.test").unwrap(), None);
        let bytes2 = match v2 {
            PacketVerdict::Answer(b) => b,
            _ => panic!("answered"),
        };
        let resp2 = dns::parse(&bytes2).unwrap();
        let mapped = resp2
            .answers
            .iter()
            .filter_map(|a| match a.rdata {
                RData::Aaaa(a) => Some(a),
                _ => None,
            })
            .next()
            .expect("a AAAA answer");
        let o = mapped.octets();
        assert_eq!(&o[..12], &[0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff]);
    }

    /// `alwaysRealAddressWithDomain:` — a listed name dispatches upstream
    /// instead of taking the fake arm; a v6-less engine refuses the AAAA.
    #[test]
    fn always_real_ip_dispatches_upstream() {
        let (at, handle) = stub(1, 0, [93, 184, 216, 9], 60);
        let mut r = resolver(at);
        let rules = crate::rules::load("[General]\nalways-real-ip = real.test").expect("rules");
        let (v, pool) = dispatch(&mut r, &dns::query_a(8, "real.test").unwrap(), Some(&rules));
        let (rcode, ip) = answer_ip(&v).expect("answered");
        assert_eq!(rcode, 0);
        assert_eq!(ip, Some(Ipv4Addr::new(93, 184, 216, 9)));
        assert!(!pool.contains(ip.unwrap()));
        handle.join().expect("stub");

        // The same name under a v6-less engine refuses the AAAA question.
        let mut r2 = resolver(std::net::SocketAddr::from((Ipv4Addr::LOCALHOST, 1)));
        let (v, _) = dispatch(
            &mut r2,
            &dns::query_aaaa(8, "real.test").unwrap(),
            Some(&rules),
        );
        assert_eq!(answer_ip(&v).expect("answered").0, 3);
    }

    /// A matched REJECT-NODROP rule answers "255.255.255.255" at ttl 1;
    /// REJECT-DROP consumes the packet; a REJECT-200 echo is refused.
    #[test]
    fn matched_reject_rules_end_the_packet() {
        let rules = crate::rules::load(
            "DOMAIN,nodrop.test,REJECT-NO-DROP\nDOMAIN,drop.test,REJECT-DROP\nDOMAIN,http.test,REJECT-200",
        )
        .expect("rules");
        let mut r = resolver(std::net::SocketAddr::from((Ipv4Addr::LOCALHOST, 1)));
        let (v, _) = dispatch(
            &mut r,
            &dns::query_a(1, "nodrop.test").unwrap(),
            Some(&rules),
        );
        let (rcode, ip) = answer_ip(&v).expect("answered");
        assert_eq!(rcode, 0);
        assert_eq!(ip, Some(Ipv4Addr::new(255, 255, 255, 255)));

        let mut r = resolver(std::net::SocketAddr::from((Ipv4Addr::LOCALHOST, 1)));
        let (v, _) = dispatch(&mut r, &dns::query_a(1, "drop.test").unwrap(), Some(&rules));
        assert!(matches!(v, PacketVerdict::Drop));

        let mut r = resolver(std::net::SocketAddr::from((Ipv4Addr::LOCALHOST, 1)));
        let (v, _) = dispatch(&mut r, &dns::query_a(1, "http.test").unwrap(), Some(&rules));
        assert_eq!(answer_ip(&v).expect("answered").0, 3);
    }

    /// `[Host]` IP records answer verbatim at ttl 60, and a record with no
    /// address of the asked family is refused.
    #[test]
    fn host_ip_records_answer_directly() {
        // Non-local names reach the host-record walk only under
        // `alwaysReal` — the fake arm answers them otherwise.
        let rules = crate::rules::load(
            "[General]\nalways-real-ip = pinned.test, v6only.test\n[Host]\npinned.test = 10.9.8.7\nv6only.test = 2001:db8::7",
        )
        .expect("rules");
        let mut r = resolver(std::net::SocketAddr::from((Ipv4Addr::LOCALHOST, 1)));
        let (v, _) = dispatch(
            &mut r,
            &dns::query_a(1, "pinned.test").unwrap(),
            Some(&rules),
        );
        let (rcode, ip) = answer_ip(&v).expect("answered");
        assert_eq!(rcode, 0);
        assert_eq!(ip, Some(Ipv4Addr::new(10, 9, 8, 7)));

        let mut r = resolver(std::net::SocketAddr::from((Ipv4Addr::LOCALHOST, 1)));
        let (v, _) = dispatch(
            &mut r,
            &dns::query_a(1, "v6only.test").unwrap(),
            Some(&rules),
        );
        assert_eq!(answer_ip(&v).expect("answered").0, 3);
    }

    /// A host record whose direct answer would VPN is substituted with a
    /// pool address at ttl 6 — `writePacket:ip:ttl:domain:direct:`.
    #[test]
    fn a_vpn_host_answer_is_substituted() {
        // `always-real-ip` opens the host-record walk; the domain rule makes
        // `direct` true, and the literal answer's `ruleOfIp` is VPN — so the
        // writer substitutes a pool address at ttl 6.
        let rules = crate::rules::load(
            "[General]\nalways-real-ip = proxied.test\n[Host]\nproxied.test = 93.184.216.8\n[Rule]\nDOMAIN-SUFFIX,proxied.test,DIRECT\nIP-CIDR,93.184.216.8/32,PROXY",
        )
        .expect("rules");
        let mut r = resolver(std::net::SocketAddr::from((Ipv4Addr::LOCALHOST, 1)));
        let (v, pool) = dispatch(
            &mut r,
            &dns::query_a(1, "proxied.test").unwrap(),
            Some(&rules),
        );
        let bytes = match v {
            PacketVerdict::Answer(b) => b,
            _ => panic!("answered"),
        };
        let resp = dns::parse(&bytes).unwrap();
        let ip = resp.addresses().first().copied().expect("an A answer");
        assert!(pool.contains(ip));
        assert_eq!(resp.answers[0].ttl, 6);
        assert_eq!(pool.domain_of(ip), Some("proxied.test"));
    }

    /// `isPtr` — the question is rewritten and dispatched under the record's
    /// target name.
    #[test]
    fn a_ptr_record_rewrites_and_dispatches() {
        let (at, handle) = stub(1, 0, [93, 184, 216, 11], 60);
        let mut r = resolver(at);
        let rules = crate::rules::load(
            "[General]\nalways-real-ip = alias.test\n[Host]\nalias.test = real.test",
        )
        .expect("rules");
        let (v, _) = dispatch(
            &mut r,
            &dns::query_a(1, "alias.test").unwrap(),
            Some(&rules),
        );
        let (rcode, ip) = answer_ip(&v).expect("answered");
        assert_eq!(rcode, 0);
        assert_eq!(ip, Some(Ipv4Addr::new(93, 184, 216, 11)));
        handle.join().expect("stub");
    }

    /// `server:` records dispatch to the named upstream — the `sendDNSQuery:servers:` arm.
    #[test]
    fn a_server_record_dispatches_to_named_upstreams() {
        let (at, handle) = stub(1, 0, [93, 184, 216, 12], 60);
        // The record names the stub by its address.
        let rules = crate::rules::load(&format!(
            "[General]\nalways-real-ip = named.test\n[Host]\nnamed.test = server:{at}"
        ))
        .expect("rules");
        let mut r = resolver(std::net::SocketAddr::from((Ipv4Addr::LOCALHOST, 1)));
        let (v, _) = dispatch(
            &mut r,
            &dns::query_a(1, "named.test").unwrap(),
            Some(&rules),
        );
        let (rcode, ip) = answer_ip(&v).expect("answered");
        assert_eq!(rcode, 0);
        assert_eq!(ip, Some(Ipv4Addr::new(93, 184, 216, 12)));
        handle.join().expect("stub");
    }

    /// The local-other matrix: SOA (6) and ANY (255) are refused.
    #[test]
    fn local_other_qtypes_follow_the_bitmask() {
        let mut r = resolver(std::net::SocketAddr::from((Ipv4Addr::LOCALHOST, 1)));
        let (v, _) = dispatch(&mut r, &dns::query(2, "printer", 6).unwrap(), None);
        assert_eq!(answer_ip(&v).expect("answered").0, 3);
        let (v, _) = dispatch(&mut r, &dns::query(2, "printer", 255).unwrap(), None);
        assert_eq!(answer_ip(&v).expect("answered").0, 3);
    }

    /// `allowDNSAll` gates non-local non-A/AAAA/PTR questions.
    #[test]
    fn allow_dns_all_gates_other_qtypes() {
        let rules = crate::rules::load("[General]\nallow-dns-all = false").expect("rules");
        let mut r = resolver(std::net::SocketAddr::from((Ipv4Addr::LOCALHOST, 1)));
        let (v, _) = dispatch(
            &mut r,
            &dns::query(2, "txt.test", 16).unwrap(),
            Some(&rules),
        );
        assert_eq!(answer_ip(&v).expect("answered").0, 3);
    }

    /// PTR on a fake address answers with the mapped domain at ttl 1; an
    /// unmapped in-range address is refused.
    #[test]
    fn ptr_on_a_fake_address_names_the_domain() {
        let mut r = resolver(std::net::SocketAddr::from((Ipv4Addr::LOCALHOST, 1)));
        let mut pool = FakeIp::default_range().expect("pool");
        let fake = pool.assign("mapped.test");
        let rev = format!(
            "{}.{}.{}.{}.in-addr.arpa",
            fake.octets()[3],
            fake.octets()[2],
            fake.octets()[1],
            fake.octets()[0]
        );
        let packet = dns::query(2, &rev, 12).unwrap();
        let v = r.dispatch_packet(&packet, &mut pool, None, 0);
        let bytes = match v {
            PacketVerdict::Answer(b) => b,
            _ => panic!("answered"),
        };
        let resp = dns::parse(&bytes).unwrap();
        assert_eq!(resp.answers.len(), 1);
        assert_eq!(resp.answers[0].rtype, 12);
        assert_eq!(resp.answers[0].ttl, 1);

        // The same range but an unmapped slot — in-range but no name.
        let gap = Ipv4Addr::from(u32::from(fake) + 1);
        if !pool.contains(gap) {
            // pick a slot inside the pool that is still free
        }
        let unmapped = Ipv4Addr::from(u32::from(pool.base()) + pool.live() as u32 + 7);
        let rev2 = format!(
            "{}.{}.{}.{}.in-addr.arpa",
            unmapped.octets()[3],
            unmapped.octets()[2],
            unmapped.octets()[1],
            unmapped.octets()[0]
        );
        let v = r.dispatch_packet(&dns::query(3, &rev2, 12).unwrap(), &mut pool, None, 0);
        assert_eq!(answer_ip(&v).expect("answered").0, 3);
    }

    /// A DNS-SD browse name over a reserved reverse answers `"local"` at
    /// ttl 60.
    #[test]
    fn dns_sd_browse_names_answer_local() {
        let mut r = resolver(std::net::SocketAddr::from((Ipv4Addr::LOCALHOST, 1)));
        let packet = dns::query(2, "b._dns-sd._udp.0.0.0.10.in-addr.arpa", 12).unwrap();
        let (v, _) = dispatch(&mut r, &packet, None);
        let bytes = match v {
            PacketVerdict::Answer(b) => b,
            _ => panic!("answered"),
        };
        let resp = dns::parse(&bytes).unwrap();
        assert_eq!(resp.answers[0].rtype, 12);
        assert_eq!(resp.answers[0].ttl, 60);
    }

    /// A domain-direct rule with a direct pool sends the packet there —
    /// `sendDNSQuery:server:` with `"$direct"`.
    #[test]
    fn a_direct_rule_picks_the_direct_pool() {
        let (at, handle) = stub(1, 0, [93, 184, 216, 14], 60);
        let rules = crate::rules::load("DOMAIN-SUFFIX,direct.test,DIRECT").expect("rules");
        let mut ups = Upstreams::new();
        ups.push(Pool::Direct, DnsServer::udp(at));
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(200));
        // always-real-ip so the host-record walk runs and the direct chain
        // can pick $direct.
        let rules2 = crate::rules::load(
            "[General]\nalways-real-ip = direct.test\n[Rule]\nDOMAIN-SUFFIX,direct.test,DIRECT",
        )
        .expect("rules");
        let _ = rules;
        let (v, _) = dispatch(
            &mut r,
            &dns::query_a(1, "direct.test").unwrap(),
            Some(&rules2),
        );
        let (rcode, ip) = answer_ip(&v).expect("answered");
        assert_eq!(rcode, 0);
        assert_eq!(ip, Some(Ipv4Addr::new(93, 184, 216, 14)));
        handle.join().expect("stub");
    }

    // ---- A57: `dnsSocket:didConnectToServer:` — the `allowDNSProbe` connect probe ----

    /// A UDP stub that records the question name of every query it serves.
    fn named_stub(
        serves: usize,
        seen: std::sync::Arc<std::sync::Mutex<Vec<String>>>,
    ) -> (SocketAddr, thread::JoinHandle<()>) {
        let sock = UdpSocket::bind("127.0.0.1:0").expect("bind stub");
        crate::poller::udp_no_connreset(&sock);
        let at = sock.local_addr().expect("addr");
        let handle = thread::spawn(move || {
            let mut buf = [0u8; 1024];
            for _ in 0..serves {
                let Ok((n, from)) = sock.recv_from(&mut buf) else {
                    return;
                };
                let query = &buf[..n];
                if let Ok((name, _)) = dns::decode_name(query, 12) {
                    seen.lock().expect("seen").push(name);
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
                reply.extend_from_slice(&[93, 184, 216, 30]);
                let _ = sock.send_to(&reply, from);
            }
        });
        (at, handle)
    }

    /// `dnsSocket:didConnectToServer:` — under `allowDNSProbe` a fresh socket's
    /// first write is the A query for `IPv6PoberServer`; the real query rides
    /// it only after the probe answers.
    #[test]
    fn a_fresh_socket_first_carries_the_connect_probe() {
        let seen = std::sync::Arc::new(std::sync::Mutex::new(Vec::new()));
        let (at, handle) = named_stub(2, seen.clone());
        let mut ups = Upstreams::new();
        ups.push(Pool::System, DnsServer::udp(at));
        let mut r = Resolver::new(ups)
            .with_timeout(Duration::from_millis(2000))
            .with_ipv6_probe_server("probe.test")
            .with_allow_dns_probe(true);
        // A live verdict cache keeps `updateIPv6Preference`'s lazy leg out
        // of the count — the sends here are only the connect probe's.
        r.probe.cache_valid = true;
        r.probe.cache_expire = 30;
        let res = r
            .resolve("real.test", &ResolveOptions::default(), 0)
            .expect("resolve");
        assert_eq!(res.ip4, Some(Ipv4Addr::new(93, 184, 216, 30)));
        handle.join().expect("stub");
        assert_eq!(
            seen.lock().expect("seen").as_slice(),
            &["probe.test".to_string(), "real.test".to_string()]
        );
    }

    /// A pooled socket probes once — the second query rides the same socket
    /// without paying the probe again (`didConnectToServer:` fires on
    /// connect, not per query).
    #[test]
    fn the_probe_fires_once_per_socket_not_per_query() {
        let seen = std::sync::Arc::new(std::sync::Mutex::new(Vec::new()));
        let (at, handle) = named_stub(3, seen.clone());
        let mut ups = Upstreams::new();
        ups.push(Pool::System, DnsServer::udp(at));
        let mut r = Resolver::new(ups)
            .with_timeout(Duration::from_millis(2000))
            .with_ipv6_probe_server("probe.test")
            .with_allow_dns_probe(true);
        r.probe.cache_valid = true;
        r.probe.cache_expire = 30;
        for host in ["one.test", "two.test"] {
            r.resolve(host, &ResolveOptions::default(), 0)
                .expect("resolve");
        }
        handle.join().expect("stub");
        assert_eq!(
            seen.lock().expect("seen").as_slice(),
            &[
                "probe.test".to_string(),
                "one.test".to_string(),
                "two.test".to_string()
            ]
        );
    }

    /// `setFailed:` — a socket the probe cannot ride is marked failed; with
    /// nothing left to write through, the query resolves nowhere.
    #[test]
    fn a_socket_the_probe_cannot_ride_is_marked_failed() {
        // Bound but never answering — the probe's wait runs out and the
        // socket never serves the real query.
        let sock = UdpSocket::bind("127.0.0.1:0").expect("bind stub");
        crate::poller::udp_no_connreset(&sock);
        let at = sock.local_addr().expect("addr");
        let mut ups = Upstreams::new();
        ups.push(Pool::System, DnsServer::udp(at));
        let mut r = Resolver::new(ups)
            .with_timeout(Duration::from_millis(300))
            .with_ipv6_probe_server("probe.test")
            .with_allow_dns_probe(true);
        assert!(r
            .resolve("real.test", &ResolveOptions::default(), 0)
            .is_err());
    }

    /// The flag defaults off — a `ipv6-pober-server` alone does not probe:
    /// the single answer serves the real query, which a probe would have
    /// consumed first.
    #[test]
    fn the_connect_probe_is_off_by_default() {
        let seen = std::sync::Arc::new(std::sync::Mutex::new(Vec::new()));
        let (at, handle) = named_stub(1, seen.clone());
        let mut ups = Upstreams::new();
        ups.push(Pool::System, DnsServer::udp(at));
        let mut r = Resolver::new(ups)
            .with_timeout(Duration::from_millis(2000))
            .with_ipv6_probe_server("probe.test");
        r.probe.cache_valid = true;
        r.probe.cache_expire = 30;
        r.resolve("real.test", &a_only(), 0).expect("resolve");
        handle.join().expect("stub");
        assert_eq!(
            seen.lock().expect("seen").as_slice(),
            &["real.test".to_string()]
        );
    }
    /// `DNSQueryDidQuery:number:` — a stub that captures the raw datagrams a
    /// query puts on the wire: `answer_at` (1-based) is the send that gets a
    /// reply; 0 means the server stays silent. The socket's own read timeout
    /// closes the capture after the sends stop.
    fn capture_stub(
        answer_at: usize,
        answer_ip: [u8; 4],
        seen: std::sync::Arc<std::sync::Mutex<Vec<Vec<u8>>>>,
    ) -> (SocketAddr, thread::JoinHandle<()>) {
        let sock = UdpSocket::bind("127.0.0.1:0").expect("bind stub");
        crate::poller::udp_no_connreset(&sock);
        let at = sock.local_addr().expect("addr");
        let handle = thread::spawn(move || {
            sock.set_read_timeout(Some(crate::testscale::dur_ms(1200 as u64)))
                .ok();
            let mut buf = [0u8; 1024];
            loop {
                let Ok((n, from)) = sock.recv_from(&mut buf) else {
                    return;
                };
                let query = buf[..n].to_vec();
                seen.lock().expect("seen").push(query.clone());
                if seen.lock().expect("seen").len() != answer_at {
                    continue;
                }
                let mut reply = Vec::new();
                reply.extend_from_slice(&query[..2]);
                reply.extend_from_slice(&0x8180u16.to_be_bytes());
                reply.extend_from_slice(&1u16.to_be_bytes());
                reply.extend_from_slice(&1u16.to_be_bytes());
                reply.extend_from_slice(&[0u8; 4]);
                // Echo the question only — a query carrying an OPT RR must
                // not leak it into the reply's question section.
                let qend = dns::decode_name(&query, 12)
                    .map(|(_, e)| e + 4)
                    .unwrap_or(query.len());
                reply.extend_from_slice(&query[12..qend.min(query.len())]);
                reply.extend_from_slice(&[0xC0, 0x0C]);
                reply.extend_from_slice(&dns::TYPE_A.to_be_bytes());
                reply.extend_from_slice(&dns::CLASS_IN.to_be_bytes());
                reply.extend_from_slice(&60u32.to_be_bytes());
                reply.extend_from_slice(&4u16.to_be_bytes());
                reply.extend_from_slice(&answer_ip);
                let _ = sock.send_to(&reply, from);
            }
        });
        (at, handle)
    }

    /// A-only options — one question on the wire keeps the send count
    /// readable (the default pair would interleave AAAA's sends).
    fn a_only() -> ResolveOptions {
        ResolveOptions {
            supports_ipv6: false,
            supports_ip4p: false,
            ..ResolveOptions::default()
        }
    }

    /// `DNSQueryDidQuery:number:` — a UDP send that drew no answer is
    /// re-written at the retry tick, carrying the same wire bytes (same
    /// query id), and the reply to a resend completes the query.
    #[test]
    fn an_unanswered_udp_send_goes_out_again_on_the_retry_tick() {
        let seen = std::sync::Arc::new(std::sync::Mutex::new(Vec::new()));
        let (at, handle) = capture_stub(2, [93, 184, 216, 7], seen.clone());
        let mut r = resolver(at);
        let response = r
            .resolve("retry.test", &a_only(), 0)
            .expect("the resend answers");
        assert_eq!(response.ip4, Some(Ipv4Addr::new(93, 184, 216, 7)));
        handle.join().expect("stub");
        let seen = seen.lock().expect("seen");
        assert_eq!(seen.len(), 2);
        assert_eq!(
            seen[0], seen[1],
            "the resend carries the original query bytes — same wire id"
        );
    }

    /// The retry budget is the binary's three sends — the write plus the
    /// ticks at `number` 1 and 3 — so a silent server sees exactly three
    /// identical datagrams before the query fails.
    #[test]
    fn a_silent_server_gets_the_write_plus_two_retry_ticks() {
        let seen = std::sync::Arc::new(std::sync::Mutex::new(Vec::new()));
        let (at, handle) = capture_stub(0, [0, 0, 0, 0], seen.clone());
        let mut r = resolver(at);
        assert!(r.resolve("silent.test", &a_only(), 0).is_err());
        handle.join().expect("stub");
        let seen = seen.lock().expect("seen");
        assert_eq!(seen.len(), 3);
        assert!(seen.iter().all(|d| *d == seen[0]));
    }

    /// `sendDNSQuery:type:3` sets `query.fallback` — and `fallback &&
    /// number > 1` ends the query at the next tick, so a fallback-phase
    /// send is never re-written: the silent fallback server sees one
    /// datagram, not three.
    #[test]
    fn the_fallback_phase_carries_no_retry() {
        let dead = std::sync::Arc::new(std::sync::Mutex::new(Vec::new()));
        let seen_fb = std::sync::Arc::new(std::sync::Mutex::new(Vec::new()));
        let (dead_at, dead_h) = capture_stub(0, [0, 0, 0, 0], dead);
        let (fb_at, fb_h) = capture_stub(0, [0, 0, 0, 0], seen_fb.clone());
        let mut ups = Upstreams::new();
        ups.push(Pool::System, DnsServer::udp(dead_at));
        ups.push(Pool::Fallback, DnsServer::udp(fb_at));
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(200));
        // A named dispatch keeps the fallback pool out of phase 0, so every
        // datagram it sees belongs to the spent-plan re-dispatch.
        assert!(r
            .resolve_query("fallback.test", &["system"], None, &a_only(), 0)
            .is_err());
        dead_h.join().expect("dead");
        fb_h.join().expect("fallback");
        assert_eq!(seen_fb.lock().expect("seen").len(), 1);
    }

    /// `writeDNSData:type:` — the ECS arm of every send: a server fragment
    /// pinning `ecs=` leaves a query whose wire tail is the appended OPT RR
    /// (name root, class 1232, the option carrying the subnet), ARCOUNT
    /// stepped, and the answer still resolves.
    #[test]
    fn an_ecs_server_sends_the_pinned_subnet_on_the_wire() {
        let seen = std::sync::Arc::new(std::sync::Mutex::new(Vec::new()));
        let (at, handle) = capture_stub(1, [93, 184, 216, 7], seen.clone());
        let mut ups = Upstreams::new();
        ups.push(
            Pool::System,
            DnsServer::parse(&format!("udp://{}#ecs=9.8.7.0/24", at)).expect("ecs upstream"),
        );
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(500));
        let response = r
            .resolve("ecs.test", &a_only(), 0)
            .expect("the stub answers");
        assert_eq!(response.ip4, Some(Ipv4Addr::new(93, 184, 216, 7)));
        handle.join().expect("stub");
        let seen = seen.lock().expect("seen");
        let query = &seen[0];
        assert_eq!(&query[10..12], &[0, 1], "ARCOUNT bumped for the OPT RR");
        assert_eq!(
            &query[query.len() - 22..],
            &[
                0x00, 0x00, 0x29, 0x04, 0xd0, 0, 0, 0, 0, 0x00, 0x0b, 0x00, 0x08, 0x00, 0x07, 0x00,
                0x01, 24, 0x00, 9, 8, 7,
            ],
            "the wire tail is the OPT RR carrying 9.8.7.0/24"
        );
    }
    /// `lowPowerDNSStaleTTLForDomain:` — class-2 push domains earn 21600s,
    /// class-1 system rules 1800s, everything else nothing; the whole map
    /// goes dark when `system-service-low-power = false`.
    #[test]
    fn the_low_power_stale_window_follows_the_trie_class() {
        let rules = Rules::default();
        assert_eq!(rules.low_power_dns_stale_ttl("x.push.apple.com"), 21600);
        assert_eq!(
            rules.low_power_dns_stale_ttl("x.push-apple.com.akadns.net"),
            21600
        );
        assert_eq!(rules.low_power_dns_stale_ttl("time.apple.com"), 1800);
        assert_eq!(rules.low_power_dns_stale_ttl("deep.time.apple.com"), 1800);
        assert_eq!(rules.low_power_dns_stale_ttl("other.test"), 0);

        let mut off = Rules::default();
        off.low_power_mode = false;
        assert_eq!(off.low_power_dns_stale_ttl("x.push.apple.com"), 0);
    }

    /// `saveIp:domain:type:ttl:` — the cached entry's stale window comes
    /// from the rule manager's low-power trie, stamped at save time.
    #[test]
    fn a_saved_answer_carries_the_low_power_stale_window() {
        let (at, handle) = stub(1, 0, [93, 184, 216, 8], 60);
        let mut ups = Upstreams::new();
        ups.push(Pool::System, DnsServer::udp(at));
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(200));
        r.resolve("x.push.apple.com", &a_only(), 0)
            .expect("resolve");
        handle.join().expect("stub");
        let hit = r
            .context
            .entries
            .read()
            .unwrap()
            .get("x.push.apple.com")
            .cloned()
            .expect("cached");
        assert_eq!(hit.stale_ttl, 21600);
    }

    /// `resultForDomain:expired:stale:` under `isLowPowerWakeActive` — an
    /// expired entry inside its stale window still serves, with no reprieve
    /// and no upstream consult. Outside that window the held peer must be
    /// queried, and the two-second reprieve is visible before its answer.
    #[test]
    fn a_stale_entry_serves_while_the_wake_window_is_open() {
        let (address, seen, release, peer) = held_refresh_peer(false);
        let mut r = resolver(address);
        r.context.entries.write().unwrap().insert(
            "stale.test".to_string(),
            DnsResult {
                ip4: Some(Ipv4Addr::new(9, 9, 9, 9)),
                expire: 50,
                stale_ttl: 1800,
                ..Default::default()
            },
        );
        // The wake window serves the old answer without consulting the peer
        // or changing expiry. A later timeout merge is a different path.
        r.mark_low_power_wake(105);
        let hit = r
            .resolve("stale.test", &a_only(), 106)
            .expect("stale serve");
        assert_eq!(hit.ip4, Some(Ipv4Addr::new(9, 9, 9, 9)));
        assert_eq!(
            r.context
                .entries
                .read()
                .unwrap()
                .get("stale.test")
                .expect("entry")
                .expire,
            50
        );
        if seen.try_recv().is_ok() {
            let _ = release.send(());
            let _ = peer.join();
            panic!("active wake window queried the upstream");
        }
        let context = Arc::clone(&r.context);
        let caller = thread::spawn(move || {
            let answer = r.resolve("stale.test", &a_only(), 166);
            (r, answer)
        });
        let started = seen.recv_timeout(crate::testscale::dur_secs(2));
        let expire = context.entries.read().unwrap()["stale.test"].expire;
        let _ = release.send(());
        let (_resolver, answer) = caller.join().unwrap();
        peer.join().unwrap();
        assert!(started.is_ok(), "closed wake window skipped refresh");
        assert_eq!(
            expire, 168,
            "expired entry was not reprieved while awaiting refresh"
        );
        assert_eq!(answer.unwrap().ip4, Some(Ipv4Addr::new(93, 184, 216, 8)));
    }

    /// The wake mark is gated on `lowPowerMode` — with
    /// `system-service-low-power = false` the expired entry is refreshed,
    /// even when markLowPowerWake was called.
    #[test]
    fn the_wake_mark_is_off_when_low_power_mode_is_off() {
        let mut rules = Rules::default();
        rules.low_power_mode = false;
        let (address, seen, release, peer) = held_refresh_peer(false);
        let mut r = resolver(address).with_rules(std::sync::Arc::new(rules));
        r.context.entries.write().unwrap().insert(
            "stale.test".to_string(),
            DnsResult {
                ip4: Some(Ipv4Addr::new(9, 9, 9, 9)),
                expire: 50,
                stale_ttl: 1800,
                ..Default::default()
            },
        );
        r.mark_low_power_wake(100);
        assert_eq!(r.low_power_wake_until(), 0);
        let context = Arc::clone(&r.context);
        let caller = thread::spawn(move || r.resolve("stale.test", &a_only(), 100));
        let started = seen.recv_timeout(crate::testscale::dur_secs(2));
        let expire = context.entries.read().unwrap()["stale.test"].expire;
        let _ = release.send(());
        let answer = caller.join().unwrap();
        peer.join().unwrap();
        assert!(
            started.is_ok(),
            "disabled low-power mode served stale without refresh"
        );
        assert_eq!(expire, 102);
        assert_eq!(answer.unwrap().ip4, Some(Ipv4Addr::new(93, 184, 216, 8)));
    }

    /// The usable-family gate — an entry carrying no address at all (an
    /// ECH-only result) reads as a miss even while fresh.
    #[test]
    fn a_cache_entry_with_no_address_reads_as_a_miss() {
        let (at, handle) = stub(1, 0, [93, 184, 216, 9], 60);
        let mut ups = Upstreams::new();
        ups.push(Pool::System, DnsServer::udp(at));
        let mut r = Resolver::new(ups).with_timeout(Duration::from_millis(200));
        r.context.entries.write().unwrap().insert(
            "echonly.test".to_string(),
            DnsResult {
                ech: Some(vec![1, 2, 3]),
                expire: 9999,
                ..Default::default()
            },
        );
        // Fresh + ech-bearing yet address-less — the resolve re-asks and the
        // stub's answer lands.
        let out = r.resolve("echonly.test", &a_only(), 0).expect("re-asked");
        assert_eq!(out.ip4, Some(Ipv4Addr::new(93, 184, 216, 9)));
        handle.join().expect("stub");
    }

    /// `doQueryTimeout` — an unanswered packet query still answers the
    /// client: the expire-ignoring `resultForDomain:type:` read keyed by
    /// the question serves a long-dead entry, with the family picked by
    /// the question's own type (A → ip4 even under preferIPv6).
    #[test]
    fn a_timed_out_packet_query_serves_the_context_entry() {
        let seen = std::sync::Arc::new(std::sync::Mutex::new(Vec::new()));
        let (at, handle) = capture_stub(0, [0, 0, 0, 0], seen.clone());
        let mut r = resolver(at);
        r.context.entries.write().unwrap().insert(
            "stale.test".to_string(),
            DnsResult {
                ip4: Some(Ipv4Addr::new(9, 9, 9, 9)),
                ip6: Some("2606:2800:220:1:248:1893:25c8:1946".parse().expect("v6")),
                expire: 50,
                ..Default::default()
            },
        );
        let query = dns::query(0xBEEF, "stale.test", dns::TYPE_A).expect("query");
        let answer = r.resolve_wire(&query, 0).expect("the timeout serve");
        let parsed = dns::parse(&answer).expect("parse");
        // qtype A picks ip4 only — the v6 half is not offered.
        assert_eq!(parsed.addresses(), vec![Ipv4Addr::new(9, 9, 9, 9)]);
        handle.join().expect("stub");
    }

    /// With no current node, an unknown policy and DIRECT both produce
    /// hasNewProxy=0, so this DoT socket uses the direct TLS transport.
    #[test]
    fn an_unresolvable_proxy_policy_dials_direct() {
        use rustls::pki_types::{CertificateDer, PrivateKeyDer};
        let dot_l = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let dot_port = dot_l.local_addr().unwrap().port();
        // Build the fixture before starting either handshake; this tests the
        // chosen route, not scheduler latency during certificate setup.
        let cfg = rustls::ServerConfig::builder()
            .with_no_client_auth()
            .with_single_cert(
                vec![
                    CertificateDer::from(crate::doq::tests::pem_der(crate::doq::tests::LEAF_PEM)),
                    CertificateDer::from(crate::doq::tests::pem_der(crate::doq::tests::CA_PEM)),
                ],
                PrivateKeyDer::try_from(crate::doq::tests::pem_der(crate::doq::tests::KEY_PEM))
                    .expect("key"),
            )
            .expect("tls cfg");
        let cfg = Arc::new(cfg);
        // One accept per policy iteration — each is a direct DoT dial.
        let responder = std::thread::spawn(move || {
            dot_l.set_nonblocking(true).unwrap();
            for _ in 0..2 {
                crate::poller::poll_one(
                    crate::poller::socket(&dot_l),
                    crate::poller::POLLIN,
                    crate::testscale::dur_secs(2).as_millis() as i32,
                )
                .unwrap();
                let (sock, _) = dot_l.accept().unwrap();
                sock.set_nonblocking(false).unwrap();
                sock.set_read_timeout(Some(crate::testscale::dur_secs(2)))
                    .unwrap();
                sock.set_write_timeout(Some(crate::testscale::dur_secs(2)))
                    .unwrap();
                let conn = rustls::ServerConnection::new(Arc::clone(&cfg)).unwrap();
                let mut tls = rustls::StreamOwned::new(conn, sock);
                while tls.conn.is_handshaking() {
                    tls.conn.complete_io(&mut tls.sock).unwrap();
                }
                let mut len = [0u8; 2];
                tls.read_exact(&mut len).unwrap();
                let mut q = vec![0u8; u16::from_be_bytes(len) as usize];
                tls.read_exact(&mut q).unwrap();
                tls.write_all(&len).unwrap();
                tls.write_all(&q).unwrap();
                tls.flush().unwrap();
            }
        });
        // `hasNewProxy=0` for both: `missing` resolves to no server, and
        // `DIRECT` answers nil at `serverWithName:` — each is a direct DoT.
        for policy in ["missing", "DIRECT"] {
            let server = DnsServer::parse(&format!(
                "tls://127.0.0.1:{dot_port}#proxy={policy}&skip-cert-verify"
            ))
            .expect("dns server");
            let mut r = resolver("127.0.0.1:1".parse().unwrap())
                .with_timeout(crate::testscale::dur_secs(2));
            let mut pooled = r
                .dial_pooled(&server)
                .unwrap_or_else(|e| panic!("proxy={policy}: {e}"));
            match &mut pooled {
                Pooled::Tls(tls) => {
                    let query = dns::query(3, "plain.test", dns::TYPE_A).expect("q");
                    assert_eq!(framed_exchange(tls, &query).expect("exchange"), query);
                }
                _ => panic!("proxy={policy}: expected the plain TLS socket"),
            }
            drop(pooled);
        }
        responder.join().unwrap();
    }

    /// `lookupProxyHost:port:` — `proxy=` on a *direct-pool* server is
    /// gated out by `!isDirect` — the direct dial runs regardless of the
    /// policy's resolution.
    #[test]
    fn a_direct_pool_server_ignores_its_proxy_key() {
        let mut server = DnsServer::parse("tls://127.0.0.1:853#proxy=hop").expect("dns server");
        server.is_direct = true;
        let mut r = resolver("127.0.0.1:1".parse().unwrap()).with_proxy_paths(
            std::collections::HashMap::from([(
                "hop".to_string(),
                vec![crate::backend::Server {
                    kind: "direct".into(),
                    ..crate::backend::Server::default()
                }],
            )]),
        );
        // `hasNewProxy=0` → the plain socket path: a refused connect on
        // 127.0.0.1:853, never a `Pooled::Dob` build.
        match r.dial_pooled(&server) {
            Ok(Pooled::Tls(_)) | Ok(Pooled::Tcp(_)) | Err(_) => {}
            Ok(_) => panic!("a direct-pool server never elects Dob"),
        }
    }

    /// With no selected/current proxy server, hasNewProxy is false and a
    /// plain DNS socket stays direct. A valid policy is tested via relay.
    #[test]
    fn an_unknown_udp_proxy_without_a_current_node_keeps_the_plain_socket() {
        let server = DnsServer::parse("127.0.0.1:5053#proxy=x").expect("dns server");
        assert_eq!(server.proxy(), Some("x"));
        let mut r = resolver("127.0.0.1:1".parse().unwrap());
        match r.dial_pooled(&server).expect("dial") {
            Pooled::Udp { .. } => {}
            _ => panic!("a plain UDP server keeps its datagram socket"),
        }
    }

    /// `lookupProxyHost:port:` end-to-end — the `proxy=` policy's chain
    /// CONNECTs the resolver through the forward, the delegate-forced
    /// preTLS wrap terminates TLS at the resolver with ALPN `dot`, and the
    /// DoT `[len][msg]` framing rides inside.
    #[test]
    fn a_proxy_bound_socket_carries_dot_through_the_chain() {
        use rustls::pki_types::{CertificateDer, PrivateKeyDer};

        // The resolver: a TLS endpoint that echoes the framed DNS message.
        let dot_l = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let dot_port = dot_l.local_addr().unwrap().port();
        let responder = std::thread::spawn(move || {
            let cfg = rustls::ServerConfig::builder()
                .with_no_client_auth()
                .with_single_cert(
                    vec![
                        CertificateDer::from(crate::doq::tests::pem_der(
                            crate::doq::tests::LEAF_PEM,
                        )),
                        CertificateDer::from(crate::doq::tests::pem_der(crate::doq::tests::CA_PEM)),
                    ],
                    PrivateKeyDer::try_from(crate::doq::tests::pem_der(crate::doq::tests::KEY_PEM))
                        .expect("key"),
                )
                .expect("tls cfg");
            let (sock, _) = dot_l.accept().unwrap();
            sock.set_read_timeout(Some(crate::testscale::dur_secs(30)))
                .unwrap();
            let conn = rustls::ServerConnection::new(Arc::new(cfg)).unwrap();
            let mut tls = rustls::StreamOwned::new(conn, sock);
            while tls.conn.is_handshaking() {
                tls.conn.complete_io(&mut tls.sock).unwrap();
            }
            // [len][query] in, the same frame echoed back.  Then read to
            // EOF: exiting on the echo would drop the socket with the
            // client's close_notify (and any tail bytes) still unread,
            // which Windows reports to the client as a TCP RST —
            // framed_exchange then sees a spurious ConnectionReset.
            let mut len = [0u8; 2];
            tls.read_exact(&mut len).unwrap();
            let mut q = vec![0u8; u16::from_be_bytes(len) as usize];
            tls.read_exact(&mut q).unwrap();
            tls.write_all(&len).unwrap();
            tls.write_all(&q).unwrap();
            tls.flush().unwrap();
            // The socket only has to outlive the client's exchange tail —
            // a short drain bound keeps teardown quick if the far end
            // never FINs (pooled client sockets are reused, not closed).
            tls.sock
                .set_read_timeout(Some(crate::testscale::dur_ms(500 as u64)))
                .unwrap();
            let mut sink = [0u8; 512];
            while tls.read(&mut sink).map(|n| n > 0).unwrap_or(false) {}
        });
        let (relay_port, reached) = crate::backend::chain_tests::socks5_relay();

        let node = crate::backend::Server {
            kind: "Socks5".into(),
            host: "127.0.0.1".into(),
            port: relay_port,
            ..crate::backend::Server::default()
        };
        let server = DnsServer::parse(&format!(
            "tls://127.0.0.1:{dot_port}#proxy=hop&skip-cert-verify"
        ))
        .expect("dns server");
        let mut r = resolver("127.0.0.1:1".parse().unwrap()).with_proxy_paths(
            std::collections::HashMap::from([("hop".to_string(), vec![node])]),
        );
        let mut pooled = r.dial_pooled(&server).expect("dial through the chain");
        let query = dns::query(7, "dob.test", dns::TYPE_A).expect("query");
        let deadline = Instant::now() + crate::testscale::dur_secs(5 as u64);
        let out = run_pooled(&mut pooled, &server, &query, r.timeout, 0, deadline)
            .expect("the framed exchange");
        assert_eq!(out, query, "the DoT frame round-trips the chain");
        drop(pooled);
        responder.join().unwrap();
        // The forward CONNECT'd the *resolver's* address — the DobSocket
        // dial contract — not the proxy's.
        let (host, port) = reached.join().unwrap();
        assert_eq!((host.as_str(), port), ("127.0.0.1", dot_port));
    }

    /// `-[DLWDotSocket isPreTLSBackendRequired]` is `!isTCP` — a `tcp://`
    /// server still elects the DobSocket chain (isDoT∨isTCP selects the
    /// class) but rides it in *cleartext*: no TLS wrap on the leg.
    #[test]
    fn a_proxy_bound_tcp_server_speaks_cleartext_frames() {
        // The resolver: a cleartext endpoint echoing the [len][msg] frame.
        // A TLS wrap would leave a ClientHello here instead.
        let tcp_l = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let tcp_port = tcp_l.local_addr().unwrap().port();
        let responder = std::thread::spawn(move || {
            let (mut sock, _) = tcp_l.accept().unwrap();
            let mut len = [0u8; 2];
            sock.read_exact(&mut len).unwrap();
            let mut q = vec![0u8; u16::from_be_bytes(len) as usize];
            sock.read_exact(&mut q).unwrap();
            sock.write_all(&len).unwrap();
            sock.write_all(&q).unwrap();
            sock.flush().unwrap();
        });
        let (relay_port, reached) = crate::backend::chain_tests::socks5_relay();
        let node = crate::backend::Server {
            kind: "Socks5".into(),
            host: "127.0.0.1".into(),
            port: relay_port,
            ..crate::backend::Server::default()
        };
        let server =
            DnsServer::parse(&format!("tcp://127.0.0.1:{tcp_port}#proxy=hop")).expect("dns server");
        assert!(server.is_tcp() && !server.is_dot());
        let mut r = resolver("127.0.0.1:1".parse().unwrap()).with_proxy_paths(
            std::collections::HashMap::from([("hop".to_string(), vec![node])]),
        );
        let mut pooled = r.dial_pooled(&server).expect("dial through the chain");
        let query = dns::query(11, "cleartext.test", dns::TYPE_A).expect("query");
        let deadline = Instant::now() + crate::testscale::dur_secs(5 as u64);
        let out = run_pooled(&mut pooled, &server, &query, r.timeout, 0, deadline)
            .expect("the framed exchange");
        assert_eq!(out, query, "the cleartext TCP frame round-trips");
        drop(pooled);
        responder.join().unwrap();
        let (host, port) = reached.join().unwrap();
        assert_eq!((host.as_str(), port), ("127.0.0.1", tcp_port));
    }

    /// `initWithPolicy:`'s built-in `DIRECT` resolves to the direct server
    /// — the DobSocket still wraps it (`isPreTLSBackendRequired` is not
    /// conditional), so the wire is the plain DoT `Pooled::Dob` speaks.
    #[test]
    fn a_proxy_direct_policy_is_the_plain_dot_wire() {
        use rustls::pki_types::{CertificateDer, PrivateKeyDer};

        let dot_l = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let dot_port = dot_l.local_addr().unwrap().port();
        let responder = std::thread::spawn(move || {
            let cfg = rustls::ServerConfig::builder()
                .with_no_client_auth()
                .with_single_cert(
                    vec![
                        CertificateDer::from(crate::doq::tests::pem_der(
                            crate::doq::tests::LEAF_PEM,
                        )),
                        CertificateDer::from(crate::doq::tests::pem_der(crate::doq::tests::CA_PEM)),
                    ],
                    PrivateKeyDer::try_from(crate::doq::tests::pem_der(crate::doq::tests::KEY_PEM))
                        .expect("key"),
                )
                .expect("tls cfg");
            let (sock, _) = dot_l.accept().unwrap();
            let conn = rustls::ServerConnection::new(Arc::new(cfg)).unwrap();
            let mut tls = rustls::StreamOwned::new(conn, sock);
            while tls.conn.is_handshaking() {
                tls.conn.complete_io(&mut tls.sock).unwrap();
            }
            let mut len = [0u8; 2];
            tls.read_exact(&mut len).unwrap();
            let mut q = vec![0u8; u16::from_be_bytes(len) as usize];
            tls.read_exact(&mut q).unwrap();
            tls.write_all(&len).unwrap();
            tls.write_all(&q).unwrap();
            tls.flush().unwrap();
        });
        let server = DnsServer::parse(&format!(
            "tls://127.0.0.1:{dot_port}#proxy=DIRECT&skip-cert-verify"
        ))
        .expect("dns server");
        let mut r = resolver("127.0.0.1:1".parse().unwrap());
        let mut pooled = r.dial_pooled(&server).expect("the direct proxy dial");
        let query = dns::query(9, "direct.test", dns::TYPE_A).expect("query");
        let deadline = Instant::now() + crate::testscale::dur_secs(5 as u64);
        let out = run_pooled(&mut pooled, &server, &query, r.timeout, 0, deadline)
            .expect("the framed exchange");
        assert_eq!(out, query);
        drop(pooled);
        responder.join().unwrap();
    }
}
