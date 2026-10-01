//! U4: the rule engine — an independent clone of `DLWRuleManager`'s decision
//! semantics, derived from PacketTunnel decompilation.
//!
//! ## What the original stores
//!
//! A rule is a packed `u64` (`DLWRuleResult value`, decoded from the predicate
//! methods at `0x1001bdda0..0x1001be448`):
//!
//! ```text
//!   bits  0-3   type tag        2 domain · {5,6,9} ip family · 7 final ·
//!                               0xA/0xB url family · 13 routing
//!   bit      4  vpn flag        "route through a proxy"; also widens byte1's
//!                               action field to 6 bits and shrinks the resolve
//!                               field to 2
//!   bit      5  reject
//!   bit      6  direct
//!   byte1 lo    action subtype  1 redirect · 2 header · 6 reject-drop ·
//!                               7 reject-no-drop   (4 bits, 6 when vpn)
//!   byte1 hi    resolve subtype 2 = "no-resolve" marked rule; a decision
//!                               composed through the IP path is stamped 2
//!                               (4 bits, 2 when vpn)
//!   bits 16-31  order           lower wins; FINAL is synthesised at 0xFFFF
//!   bits 32-63  flags           bit32+bit4 -> routingType 1, bit34 -> hold,
//!                               bit33 prematching (mask 0x200000020)
//! ```
//!
//! `DLWRuleResult flags` is an override byte layered on the value: bit7 turns
//! it on, bits 4/5 then shadow the value's direct/reject bits (set by
//! `maybeVpnWithHost:` once a policy name resolves to a server — 0x10 means
//! "no server, go direct", 0x20 means "no server, reject", 0x40 means bound).
//! Bit1 marks a domain-path lookup, bit2 forces `needsResolve`, bit8 marks a
//! resolved host, bit10 marks QUIC-blocked, 0x240 marks Tailscale.
//!
//! ## How a decision is made (`routingRuleOfDomain:ip:port:` 0x100090554)
//!
//! 1. `routingType` 1 or 2 short-circuits everything: the manager returns its
//!    `routingResult` — value 29 (0x1D, routing+vpn) for type 1, 77 (0x4D,
//!    routing+direct) for type 2 (`setupRoutingResult` 0x100088678).
//! 2. An IP argument goes through `ruleOfHost:resolved:NO`; a domain argument
//!    through `ruleOfDomain:`. When both exist the *lower order* wins.
//! 3. `ruleOfHost:resolved:` (`0x10008fe2c`) for a literal: per-family CIDR
//!    longest-prefix tries (`ipv4set`/`ipv6set`, `sub_10014E07C`), then ASN
//!    (`asns` dict over an MMDB — adopted only when its order is lower than
//!    the current best), then GeoIP (`geoips` dict — only when nothing has
//!    matched yet). A stored rule whose resolve-subtype is 2 is skipped for a
//!    `resolved` input, and an empty host or a `resolved` input under a
//!    resolve-subtype-2 FINAL returns FINAL immediately.
//! 4. `ruleOfDomain:` (`0x1000908a8`): `.local`/`.local.` is a built-in
//!    direct answer (value 66, query "local"); otherwise the compiled domain
//!    trie's longest-suffix match, else `finalValue`. Then the *first*
//!    wildcard pattern that glob-matches (`sub_100090B50`: `*`/`?`,
//!    case-insensitive) overrides iff its order is strictly lower — and the
//!    scan stops there either way.
//! 5. `ruleOfDstPort:last:` (`0x100091a48`): a `dst-ports` interval entry
//!    overrides the current decision iff the decision is not a routing result
//!    and its order is >= the port rule's.
//! 6. `finalValue` (`setupTrieRule` 0x100087918): the trie's `*FINAL` entry —
//!    or 71 (0x47, final+direct) when absent — re-packed with order 0xFFFF.
//!    With no rules at all and `routingType` unset it also derives the type:
//!    vpn+bit32 -> 1 (proxy-all), bit34 -> leave 0, otherwise -> 2
//!    (direct-all). `finalValue` vpn with byte1-hi 1 sets
//!    `dnsDirectFallbackProxy`.
//!
//! ## What is deliberately not here
//!
//! The storage formats (compiled `.dastrie`, the SQLite `rule(name,key,value)`
//! blob cache, `ipcidr` table) are interchangeable inputs to the same
//! structures; this implementation compiles the textual `[Rule]` syntax
//! instead. ASN/GeoIP need an MMDB the original carries separately — the maps
//! are kept so the tiers exist, and stay inert without a database. URL-rewrite,
//! user-agent, script and logical (`AND`/`OR`/`NOT`) tiers are HTTP-layer
//! rules the tunnel does not feed yet, so they are documented rather than
//! simulated.

use std::collections::HashMap;
use std::net::{IpAddr, Ipv4Addr, Ipv6Addr};
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::Mutex;

/// `[DLWRuleManager shared]` — the manager is a process singleton, so the
/// `[General] skip-http-host-port` switch is ambient state the WS backends
/// read at handshake time rather than a per-server field. `parseGeneral`
/// writes it on every load; absent stays true (`v20 = 1` when the dict
/// lookup returns nil).
static SKIP_HTTP_HOST_PORT: AtomicBool = AtomicBool::new(true);

/// The live `[General] skip-http-host-port` value.
pub fn skip_http_host_port() -> bool {
    SKIP_HTTP_HOST_PORT.load(Ordering::Relaxed)
}

// -- packed value ------------------------------------------------------------

/// `reject` bit of a packed rule value.
const V_REJECT: u64 = 0x20;
/// The `prematching` flag — bit 33 of the packed value. `isPreMatching`
/// (`value & 0x200000020 == 0x200000020`) reads it together with the reject
/// bit, so a *matched* REJECT is what the packet path refuses on; the FINAL
/// default and the built-in `.local` answer are stamped without it.
const V_PREMATCH: u64 = 0x2_0000_0000;
/// `direct` bit.
const V_DIRECT: u64 = 0x40;
/// `vpn` (proxy) bit; also selects byte1 field widths.
const V_VPN: u64 = 0x10;
/// Type tag: domain rules, including the built-in `.local` answer.
const TYPE_DOMAIN: u64 = 2;
/// `USER-AGENT` — the header tier's glob table (type 4 in `ruleTypeString`).
const TYPE_UA: u64 = 4;
/// Type nibbles from the binary's name table (`off_10071DA68`): 5=GEOIP,
/// 6=IP-CIDR (both families), 9=IP-ASN — the set `isIpRule`'s `0x260` mask
/// reads as {5,6,9}.
const TYPE_GEOIP: u64 = 5;
const TYPE_CIDR: u64 = 6;
const TYPE_IP_ASN: u64 = 9;
/// Type tag the original hangs on dst-port overrides — an IP-family rule.
const TYPE_DST_PORT: u64 = 9;
/// Type tag: the FINAL rule.
const TYPE_FINAL: u64 = 7;
/// Type tag: a routing-mode result (`ruleType == 13` exempts it from dst-port
/// overrides).
const TYPE_ROUTING: u64 = 13;
/// `routingResult` for routingType 1 (proxy-all): routing type + vpn.
const ROUTING_PROXY: u64 = 29;
/// `routingResult` for routingType 2 (direct-all): routing type + direct.
const ROUTING_DIRECT: u64 = 77;
/// The `.local` built-in: direct domain rule (66 = 0x42).
const LOCAL_VALUE: u64 = V_DIRECT | TYPE_DOMAIN;
/// A missing `*FINAL` is FINAL,DIRECT (71 = 0x47).
const DEFAULT_FINAL: u64 = V_DIRECT | TYPE_FINAL;
/// Order field: bits 16-31. FINAL sorts after every real rule via `+0xFFFF0000`.
const ORDER_SHIFT: u32 = 16;
/// `setupTrieRule` derives routingType 1 from a final value carrying vpn+bit32.
const ROUTE_PROXY_MASK: u64 = 0x400000010;
/// ... and leaves the type untouched when bit34 is set instead.
const ROUTE_HOLD_MASK: u64 = 0x400000000;

/// `flags` bit: the override byte is live (`maybeVpnWithHost:` sets it once a
/// name resolved — bits 4/5 then shadow the value's direct/reject).
const F_OVERRIDE: u32 = 0x80;
/// `flags` bit: the result came from the domain path.
const F_DOMAIN: u32 = 0x2;
/// `flags` bit: force `needsResolve` (set by user-agent rules upstream).
const F_NEEDS_RESOLVE: u32 = 0x4;
/// `flags` bits recording what `maybeVpnWithHost:` settled: no server -> direct.
const F_NO_SERVER_DIRECT: u32 = 0x10;
/// `flags` bit: the bound name began with `REJECT` and no server claimed it.
const F_NO_SERVER_REJECT: u32 = 0x20;
/// `flags` bit: a server was bound to this decision.
const F_SERVER_BOUND: u32 = 0x40;
/// `flags` bit: the host was already resolved when the rule matched.
const F_RESOLVED: u32 = 0x100;
/// `flags` bit: QUIC is blocked for this decision.
const F_QUIC_BLOCKED: u32 = 0x400;
/// `flags` bits: Tailscale route (0x40 set with 0x200).
const F_TAILSCALE: u32 = 0x240;

/// The resolve subtype: a rule marked `no-resolve`, and the stamp an IP-path
/// decision carries.
const RESOLVE_MARKED: u64 = 2;

/// Order, the field every precedence test compares: bits 16-31, lower wins.
fn order_of(value: u64) -> u16 {
    (value >> ORDER_SHIFT) as u16
}

/// Byte1's action subtype — 1 redirect, 2 header, 6 reject-drop,
/// 7 reject-no-drop — read through the width the vpn bit selects.
fn action_subtype(value: u64) -> u64 {
    let byte1 = (value >> 8) & 0xFF;
    if value & V_VPN != 0 {
        byte1 & 63
    } else {
        byte1 & 15
    }
}

/// Byte1's resolve subtype — 2 marks a `no-resolve` rule and stamps IP-path
/// decisions.
fn resolve_subtype(value: u64) -> u64 {
    let byte1 = (value >> 8) & 0xFF;
    if value & V_VPN != 0 {
        byte1 >> 6
    } else {
        byte1 >> 4
    }
}

/// Re-flag byte1 the way `ruleOfHost:resolved:` composes its result: keep the
/// action subtype, force the resolve field to `marked` (the IP-path stamp).
fn stamp_ip_path(value: u64) -> u64 {
    let byte1 = if value & V_VPN != 0 {
        ((value >> 8) | 0x80) & 0xBF
    } else {
        (((value >> 8) & 0xF) | 0x20) & 0xBF
    };
    (value & !0xFF00) | (byte1 << 8)
}

/// Re-flag byte1 the way the empty/resolved FINAL path does: the same stamp.
fn stamp_final(value: u64) -> u64 {
    let byte1 = if value & V_VPN != 0 {
        ((value >> 8) & 0x3F) | 0x80
    } else {
        ((value >> 8) & 0xF) | 0x20
    };
    (value & !0xFF00) | (byte1 << 8)
}

// -- decision ----------------------------------------------------------------

/// A routing decision: the packed value plus the metadata the original hangs
/// on `DLWRuleResult` (`query` = the key that matched, `cidr` = the dst-port
/// that overrode, `flags` = the override byte).
#[derive(Clone, Debug)]
pub struct Decision {
    pub value: u64,
    pub flags: u32,
    /// The pattern/key that produced the value, for logging and cache keys.
    pub query: Option<String>,
    /// The dst-port that overrode the decision (`ruleOfDstPort:last:`).
    pub cidr: u16,
    /// The policy name a `vpn` decision resolved to, when the rule named one.
    pub name: Option<String>,
    /// The rewritten URL a url-rewrite match produced (`setUrl:`).
    pub url: Option<String>,
    /// The chained result (`setResult:`) — a HEADER rewrite carries the
    /// host/UA decision it wraps.
    pub result: Option<Box<Decision>>,
    /// The server `maybeVpnWithHost:` bound into the result
    /// (`_server` ivar) — the node this flow's backend is built from.
    pub server: Option<crate::backend::Server>,
    /// `serverWithName:group:`'s out-param — the last group the bind
    /// chased through (`DLWServerResult.group`); the pair `PolicyFeedback`
    /// carries for `fallback`/`success` events.
    pub group: Option<String>,
}

impl Decision {
    fn new(value: u64) -> Decision {
        Decision {
            value,
            flags: 0,
            query: None,
            cidr: 0,
            name: None,
            url: None,
            result: None,
            server: None,
            group: None,
        }
    }

    /// `ruleType`: the low nibble.
    pub fn rule_type(&self) -> u8 {
        (self.value & 0xF) as u8
    }

    /// The decision's precedence: lower beat everything with a higher one.
    pub fn order(&self) -> u16 {
        order_of(self.value)
    }

    /// `isIpRule`: CIDR/ASN/GeoIP/dst-port provenance — tags {5,6,9}.
    pub fn is_ip_rule(&self) -> bool {
        (0x260u16 >> self.rule_type()) & 1 == 1
    }

    /// `isRoutingRule`: a routing-mode answer, exempt from dst-port override.
    pub fn is_routing_rule(&self) -> bool {
        self.rule_type() == TYPE_ROUTING as u8
    }

    /// `isUrlRule`: the url family — types 0xA/0xB share the `0xE` mask.
    /// `asyncMatchRuleWithResult:` skips the logical layer for one.
    pub fn is_url_rule(&self) -> bool {
        self.value & 0xE == 0xA
    }

    /// `isFinalRule`: the FINAL tag regardless of subtype.
    pub fn is_final_rule(&self) -> bool {
        self.rule_type() == TYPE_FINAL as u8
    }

    /// `isFinal`: a real final answer — FINAL tag and not resolve-marked.
    pub fn is_final(&self) -> bool {
        self.is_final_rule() && resolve_subtype(self.value) != RESOLVE_MARKED
    }

    /// `needsResolve`: forced by flag, or a FINAL answer that is not
    /// resolve-marked — the caller should resolve the name and re-query.
    pub fn needs_resolve(&self) -> bool {
        self.flags & F_NEEDS_RESOLVE != 0
            || (self.is_final_rule() && resolve_subtype(self.value) != RESOLVE_MARKED)
    }

    /// `isDirect` — a chained result answers first, then the flags
    /// override shadows the value's bit when live.
    pub fn is_direct(&self) -> bool {
        if let Some(r) = &self.result {
            return r.is_direct();
        }
        if self.flags & F_OVERRIDE != 0 {
            (self.flags >> 4) & 1 == 1
        } else {
            self.value & V_DIRECT != 0
        }
    }

    /// `isReject` — same override layering as `isDirect`.
    pub fn is_reject(&self) -> bool {
        if let Some(r) = &self.result {
            return r.is_reject();
        }
        if self.flags & F_OVERRIDE != 0 {
            (self.flags >> 5) & 1 == 1
        } else {
            self.value & V_REJECT != 0
        }
    }

    /// `isTailscale` — the chained result's answer first, then the name,
    /// flag 0x200, and value bit 34: the binary tests all four.
    pub fn is_tailscale(&self) -> bool {
        if let Some(r) = &self.result {
            return r.is_tailscale();
        }
        self.name.as_deref() == Some("TAILSCALE")
            || self.flags & 0x200 != 0
            || (self.value >> 34) & 1 != 0
    }

    /// `isVpn`: route through a proxy — a chained result answers first,
    /// then the bit or the override's settled form.
    pub fn is_vpn(&self) -> bool {
        if let Some(r) = &self.result {
            return r.is_vpn();
        }
        if self.flags & F_OVERRIDE != 0 {
            self.flags & F_SERVER_BOUND != 0
        } else {
            self.value & V_VPN != 0
        }
    }

    /// The deepest chained result — `maybeVpnWithHost:` settles and reads
    /// names on the chain's tail, not the wrapper.
    pub fn effective(&self) -> &Decision {
        let mut d = self;
        while let Some(r) = &d.result {
            d = r;
        }
        d
    }

    /// `maybeVpnWithHost:`'s gate — a chained result answers for the
    /// chain; otherwise a vpn decision that has not settled yet
    /// (`flags & 0x80 == 0 && isVpn`).
    pub fn vpn_pending(&self) -> bool {
        if let Some(r) = &self.result {
            return r.vpn_pending();
        }
        self.flags & F_OVERRIDE == 0 && self.is_vpn()
    }

    /// `isRejectDrop`: reject whose action subtype is 6.
    pub fn is_reject_drop(&self) -> bool {
        if self.flags & F_NO_SERVER_REJECT != 0 {
            self.name.as_deref() == Some("REJECT-DROP")
        } else {
            action_subtype(self.value) == 6 && self.value & V_REJECT != 0
        }
    }

    /// `isRejectNoDrop`: reject whose action subtype is 7.
    pub fn is_reject_no_drop(&self) -> bool {
        if self.flags & F_NO_SERVER_REJECT != 0 {
            self.name.as_deref() == Some("REJECT-NO-DROP")
        } else {
            action_subtype(self.value) == 7 && self.value & V_REJECT != 0
        }
    }

    /// `isQUICBlocked`: the flag first, then a chained result's answer.
    pub fn is_quic_blocked(&self) -> bool {
        self.flags & F_QUIC_BLOCKED != 0
            || self
                .result
                .as_deref()
                .map_or(false, |r| r.is_quic_blocked())
    }

    /// `isRedirect`: a url-family value whose byte1-high field is 1 — the
    /// 302/307 policies pack it that way.
    pub fn is_redirect(&self) -> bool {
        self.value & 0xE == 0xA && resolve_subtype(self.value) == 1
    }

    /// `isHeader`: a url-family value whose byte1-high field is 2.
    pub fn is_header(&self) -> bool {
        self.value & 0xE == 0xA && resolve_subtype(self.value) == 2
    }

    /// `isDomainDirect`: a non-final direct rule — the shape that lets a name
    /// bypass resolution.
    pub fn is_domain_direct(&self) -> bool {
        !self.is_final_rule() && self.value & V_DIRECT != 0
    }

    /// `isPreMatching`: bits 5 and 33 both set (mask `0x200000020`).
    pub fn is_prematching(&self) -> bool {
        self.value & 0x200000020 == 0x200000020
    }

    /// `isResolved`: the host had already been resolved when this matched.
    pub fn is_resolved(&self) -> bool {
        self.flags & F_RESOLVED != 0
    }

    /// `markResolved`.
    pub fn mark_resolved(&mut self) {
        self.flags |= F_RESOLVED;
    }

    /// `isUdpRejectWithQUIC:` — a non-QUIC packet answers plain `isReject`.
    /// QUIC consults `quicBlockingPolicy`: `all` (2) rejects every QUIC flow,
    /// `always-allow` (3) and direct answers never reject, a vpn answer
    /// rejects only under `all-proxy` (1), and anything else falls back to
    /// `isReject`.
    pub fn is_udp_reject_with_quic(&self, quic: bool, quic_blocking_policy: u8) -> bool {
        if !quic {
            return self.is_reject();
        }
        if quic_blocking_policy == 2 {
            return true;
        }
        if quic_blocking_policy == 3 || self.is_direct() {
            return false;
        }
        if self.is_vpn() {
            return quic_blocking_policy == 1;
        }
        self.is_reject()
    }

    /// The `flags |= 0x400` the forward path stamps when a QUIC-matched
    /// packet is rejected by policy rather than by an actual reject rule.
    pub fn mark_quic_blocked(&mut self) {
        self.flags |= F_QUIC_BLOCKED;
    }

    /// `asyncMatchPolicyWithResult:` — an explicit `X-Surge-Policy` header
    /// skips the whole rule consult and builds a bare `value=16` result
    /// naming the uppercased policy; `maybeVpnWithHost:` then chases it
    /// like any named answer.
    pub fn policy_named(policy: &str) -> Decision {
        let mut d = Decision::new(V_VPN);
        d.name = Some(policy.to_uppercase());
        d
    }
}

// -- tables ------------------------------------------------------------------

/// Longest-suffix domain trie: one node per label, stored reversed
/// (`www.example.com` walks com -> example -> www). A terminal keeps the
/// packed value and the key it was stored under, which is what `lookup:range:`
/// hands back as the query.
#[derive(Default)]
struct SuffixTrie {
    children: HashMap<Box<str>, SuffixTrie>,
    /// (value, stored key, policy name, suffix_ok). DOMAIN entries match the
    /// exact name only; DOMAIN-SUFFIX entries also match deeper names — the
    /// distinction the compiled trie encodes in its entry flags.
    terminal: Option<(u64, String, Option<String>, bool)>,
}

impl SuffixTrie {
    fn insert(&mut self, key: &str, value: u64, name: Option<String>, suffix_ok: bool) {
        let mut node = self;
        for label in key.trim_end_matches('.').split('.').rev() {
            node = node.children.entry(label.into()).or_default();
        }
        node.terminal = Some((value, key.to_string(), name, suffix_ok));
    }

    /// Longest matching entry: exact rules count only at full depth, suffix
    /// rules at any depth.
    fn lookup(&self, name: &str) -> Option<(u64, String, Option<String>)> {
        let mut node = self;
        let mut best = match &node.terminal {
            Some((v, k, n, true)) => Some((v, k, n)),
            _ => None,
        };
        let mut labels = name.trim_end_matches('.').split('.').rev().peekable();
        while let Some(label) = labels.next() {
            match node.children.get(label) {
                Some(next) => {
                    node = next;
                    let last = labels.peek().is_none();
                    if let Some((v, k, n, suffix)) = &node.terminal {
                        if *suffix || last {
                            best = Some((v, k, n));
                        }
                    }
                }
                None => break,
            }
        }
        best.map(|(v, k, n)| (*v, k.clone(), n.clone()))
    }
}

/// The `DLWDomainTrie.searchDomain` fold for a plain string list: a name hits
/// when it equals an entry or ends with `.`+entry, and `*.`-prefixed entries
/// additionally match strictly deeper names (`*.a.com` takes `x.a.com`, not
/// `a.com` — a bare `a.com` entry still takes both).
fn suffix_hit(list: &[String], host: &str) -> bool {
    let host = host.trim_end_matches('.');
    list.iter().any(|e| {
        let e = e.as_str();
        if let Some(rest) = e.strip_prefix("*.") {
            host.ends_with(rest)
                && host.len() > rest.len()
                && host.as_bytes()[host.len() - rest.len() - 1] == b'.'
        } else {
            host == e || host.ends_with(&format!(".{e}"))
        }
    })
}

/// The value-carrying form of `suffix_hit` for `lowPowerSystemDomainTrie` —
/// same `*.`-deep / plain-apex matching, returning the stored class.
fn suffix_value(list: &[(String, u8)], host: &str) -> Option<u8> {
    let host = host.trim_end_matches('.');
    list.iter().find_map(|(e, v)| {
        let e = e.as_str();
        let hit = if let Some(rest) = e.strip_prefix("*.") {
            host.ends_with(rest)
                && host.len() > rest.len()
                && host.as_bytes()[host.len() - rest.len() - 1] == b'.'
        } else {
            host == e || host.ends_with(&format!(".{e}"))
        };
        hit.then_some(*v)
    })
}

/// `parseGeneral`'s seeded trie — the two class-2 push domains ahead of the
/// `lowPowerSystemRules` class-1 list, in the binary's insertion order.
fn seeded_low_power_domains() -> Vec<(String, u8)> {
    let mut v = vec![
        ("*.push.apple.com".to_string(), 2u8),
        ("*.push-apple.com.akadns.net".to_string(), 2u8),
    ];
    for d in [
        "api.smoot.apple.com",
        "configuration.apple.com",
        "xp.apple.com",
        "smp-device-content.apple.com",
        "guzzoni.apple.com",
        "captive.apple.com",
        "*.ess.apple.com",
        "gateway.icloud.com",
        "gateway.icloud.com.cn",
        "*.mail.icloud.com",
        "*.mail.icloud.com.cn",
        "bag.itunes.apple.com",
        "*.itunes.apple.com",
        "*.ls.apple.com",
        "ocsp2.apple.com",
        "time.apple.com",
        "gdmf.apple.com",
        "iphone-ld.apple.com",
        "swallow.apple.com",
        "weatherkit.apple.com",
        "mesu.apple.com",
    ] {
        v.push((d.to_string(), 1u8));
    }
    v
}

/// A longest-prefix table: lengths index buckets of (masked-addr, value, name)
/// so a lookup tries 32 (or 128) masks at most regardless of rule count.
struct LongestPrefix<A> {
    by_len: HashMap<u8, Vec<(A, u64, Option<String>)>>,
    max_len: u8,
}

impl<A: Copy + Eq + std::hash::Hash> LongestPrefix<A> {
    fn new(max_len: u8) -> Self {
        LongestPrefix {
            by_len: HashMap::new(),
            max_len,
        }
    }

    fn insert(&mut self, net: A, len: u8, value: u64, name: Option<String>) {
        if len > self.max_len {
            return;
        }
        self.by_len.entry(len).or_default().push((net, value, name));
    }

    /// Deepest match wins; equal-depth duplicates keep the earlier order.
    /// Returns (value, name, prefix-len) — the len is what the original puts
    /// on the result as `cidr`.
    fn lookup(&self, addr: A, mask: impl Fn(A, u8) -> A) -> Option<(u64, Option<String>, u8)> {
        for len in (0..=self.max_len).rev() {
            if let Some(entries) = self.by_len.get(&len) {
                let key = mask(addr, len);
                let mut best: Option<&(A, u64, Option<String>)> = None;
                for e in entries {
                    if e.0 == key && best.map_or(true, |b| order_of(e.1) < order_of(b.1)) {
                        best = Some(e);
                    }
                }
                if let Some((_, v, n)) = best {
                    return Some((*v, n.clone(), len));
                }
            }
        }
        None
    }
}

fn mask4(addr: u32, len: u8) -> u32 {
    if len == 0 {
        0
    } else {
        addr & (u32::MAX << (32 - len))
    }
}

fn mask6(addr: u128, len: u8) -> u128 {
    if len == 0 {
        0
    } else {
        addr & (u128::MAX << (128 - len))
    }
}

/// `lookupAsnWithBytes:length:` — the record's `autonomous_system_number`,
/// or 0-equivalent (None) when the address maps to nothing.
fn lookup_asn(db: &Mmdb, ip: IpAddr) -> Option<u32> {
    db.lookup(ip)
        .ok()?
        .decode_path::<u32>(&[maxminddb::PathElement::Key("autonomous_system_number")])
        .ok()?
}

/// `lookupWithBytes:length:` — the record's `country.iso_code`, or the
/// original's "--" when the address maps to nothing (or the lookup errors).
fn lookup_country(db: &Mmdb, ip: IpAddr) -> String {
    db.lookup(ip)
        .ok()
        .and_then(|r| {
            r.decode_path::<String>(&[
                maxminddb::PathElement::Key("country"),
                maxminddb::PathElement::Key("iso_code"),
            ])
            .ok()
            .flatten()
        })
        .unwrap_or_else(|| "--".into())
}

/// `sub_100090B50`: the wildcard glob — `*` spans any run (consecutive `*`
/// collapse), `?` one character, all case-insensitive, transcribed from the
/// decompiled control flow: after a star the text is scanned to the next
/// literal, and a mismatch inside a literal block rescans from the last
/// checkpoint instead of failing (single-star backtracking).
fn glob_match(pat: &[u8], text: &[u8]) -> bool {
    fn up(c: u8) -> u8 {
        c.to_ascii_uppercase()
    }
    // An empty text matches only a pattern that is all stars — the original's
    // `*i == 0` exit scans the pattern's tail for anything but `*`.
    if text.is_empty() {
        return pat.iter().all(|&c| c == b'*');
    }
    if pat.is_empty() {
        return false;
    }
    let (mut p, mut t) = (0usize, 0usize);
    // The literal/`?` block before the first star: a mismatch fails outright,
    // running out of text succeeds only if the rest of the pattern is stars.
    loop {
        if p == pat.len() {
            return false;
        }
        if pat[p] == b'*' {
            break;
        }
        if pat[p] != b'?' && up(pat[p]) != up(text[t]) {
            return false;
        }
        p += 1;
        t += 1;
        if t == text.len() {
            return pat[p..].iter().all(|&c| c == b'*');
        }
    }
    // Star machinery. (cp, ct) is the checkpoint pair the original keeps in
    // v18/v19: where the pattern resumes after a star, and where the text
    // resumes on a backtrack.
    loop {
        while p < pat.len() && pat[p] == b'*' {
            p += 1;
        }
        if p == pat.len() {
            return true;
        }
        if pat[p] != b'?' {
            // Scan the text forward to the anchor literal.
            while up(pat[p]) != up(text[t]) {
                t += 1;
                if t == text.len() {
                    return false;
                }
            }
        }
        let (mut cp, mut ct) = (p, t);
        // The inner literal block, with backtracking: a mismatch rewinds the
        // pattern to the checkpoint (past any '?' run, which also consumes
        // checkpoint text) and rescans the text from one past it.
        loop {
            while p < pat.len() && pat[p] != b'*' {
                if pat[p] != b'?' && (t >= text.len() || up(pat[p]) != up(text[t])) {
                    if t >= text.len() {
                        return false;
                    }
                    while cp < pat.len() && pat[cp] == b'?' {
                        cp += 1;
                        ct += 1;
                    }
                    if cp == pat.len() {
                        return false;
                    }
                    // Scan for the checkpoint literal from ct+1.
                    ct += 1;
                    loop {
                        if ct == text.len() {
                            return false;
                        }
                        if up(pat[cp]) == up(text[ct]) {
                            break;
                        }
                        ct += 1;
                    }
                    p = cp;
                    t = ct;
                }
                if t >= text.len() {
                    return false;
                }
                p += 1;
                t += 1;
            }
            if p == pat.len() {
                return t == text.len();
            }
            // pat[p] == '*': collapse and continue the scan.
            while p < pat.len() && pat[p] == b'*' {
                p += 1;
            }
            if p == pat.len() {
                return true;
            }
            if t == text.len() {
                return false;
            }
            if pat[p] == b'?' {
                // A '?' anchor after a star consumes exactly one text char.
                cp = p;
                ct = t;
                p += 1;
                t += 1;
                continue;
            }
            while up(pat[p]) != up(text[t]) {
                t += 1;
                if t == text.len() {
                    return false;
                }
            }
            cp = p;
            ct = t;
        }
    }
}

/// `dst-ports`: ranges and single ports in file order; the first entry
/// containing the port wins (an interval map keeps insertion order).
#[derive(Default)]
struct PortMap {
    ranges: Vec<(u16, u16, u64, Option<String>)>,
}

impl PortMap {
    fn add(&mut self, min: u16, max: u16, value: u64, name: Option<String>) {
        self.ranges.push((min, max, value, name));
    }

    fn value_of_port(&self, port: u16) -> Option<(u64, Option<String>)> {
        self.ranges
            .iter()
            .find(|(lo, hi, _, _)| *lo <= port && port <= *hi)
            .map(|(_, _, v, n)| (*v, n.clone()))
    }
}

/// `DLWRegexRule` — one `urlrewrite` line. The original compiles the pattern
/// twice (PCRE, then NSRegularExpression when PCRE rejects it); the `regex`
/// crate is the single engine here, so a pattern only it can't express is
/// dropped with an error at load.
struct RegexRule {
    /// The pattern text — `ruleOfUrl:` keeps it as the result's `regex` name.
    pattern: String,
    /// The uppercased policy — "302", "307", "HEADER", or a routing policy.
    policy: String,
    /// The substitution template; "_" deletes the match, "-" (or empty) marks
    /// a url-regex rule and deletes too.
    replacement: String,
    re: regex::Regex,
    /// `isRewrite`: policy ∈ {302, 307, HEADER} — the rule rewrites the URL.
    is_rewrite: bool,
    /// `isUrlRegex`: a non-rewrite rule with "-" replacement — type 0xA.
    is_url_regex: bool,
}

impl RegexRule {
    /// `initWithPattern:policy:` + `setReplacement:` — compile, classify,
    /// normalize an empty rewrite replacement to "_".
    fn compile(pattern: &str, policy: &str, replacement: &str) -> Result<RegexRule, String> {
        let re = regex::Regex::new(pattern)
            .map_err(|e| format!("url rewrite pattern {pattern:?}: {e}"))?;
        let is_rewrite = matches!(policy, "302" | "307" | "HEADER");
        let replacement = if is_rewrite && replacement.is_empty() {
            "_".to_string()
        } else {
            replacement.to_string()
        };
        let is_url_regex = !is_rewrite && replacement == "-";
        Ok(RegexRule {
            pattern: pattern.to_string(),
            policy: policy.to_string(),
            replacement,
            re,
            is_rewrite,
            is_url_regex,
        })
    }

    /// `replaceMatchesWithString:macthed:` — returns `(matched, url)`.
    /// For a non-rewrite rule a match sets `*macthed` and returns nil —
    /// `Some(None)` here; the input lands on `rule.url`, not the result.
    /// For a rewrite (302/307/HEADER) the `$d`-substitution loop's output
    /// is the url — possibly empty for a `_`/`-` replacement.
    fn replace_matches(&self, input: &str) -> Option<Option<String>> {
        if input.is_empty() {
            return None;
        }
        if !self.is_rewrite {
            return self.re.is_match(input).then_some(None);
        }
        let mut out = String::new();
        let mut cursor = 0usize;
        let mut last_end = 0usize;
        for caps in self.re.captures_iter(input) {
            let m = caps.get(0).expect("group 0");
            // The original appends input[cursor..match_start] — the gap.
            out.push_str(&input[cursor..m.start()]);
            cursor = m.end();
            last_end = m.end();
            if self.replacement != "_" && self.replacement != "-" {
                // `$d` splices capture group d (d < group count); a lone or
                // terminal "$" is literal; a missing group appends nothing.
                let rep = self.replacement.as_bytes();
                let mut i = 0;
                while i < rep.len() {
                    if rep[i] == b'$' && i + 1 < rep.len() && rep[i + 1].is_ascii_digit() {
                        let d = (rep[i + 1] - b'0') as usize;
                        if let Some(g) = caps.get(d) {
                            out.push_str(g.as_str());
                        }
                        i += 2;
                    } else {
                        // A non-`$` byte, or `$` with no digit after it.
                        out.push(rep[i] as char);
                        i += 1;
                    }
                }
            }
            // "_" / "-" / empty: the match is deleted.
        }
        if last_end == 0 {
            return None;
        }
        out.push_str(&input[cursor..]);
        Some(Some(out))
    }
}

// -- http rewrite rules ------------------------------------------------------
//
// `DLWHTTPRewriteManager` — fed by the `header-rewrites` / `body-rewrites` /
// `map-locals` store keys (`-[DLWRuleManager parseHTTPRewrites]`), which the
// config surface writes as the `[Header Rewrite]` / `[Body Rewrite]` /
// `[Map Local]` sections. Rules keyed by pattern merge across sections
// (`_ruleMap`); a lookup collects EVERY rule whose pattern matches the url
// (`-[DLWHTTPRewriteManager lookupWithUrlString:]` → `match:` is
// `rangeOfFirstMatchInString`, i.e. unanchored).

/// `DLWHTTPRewriteAction` — `type` 1 request / 2 response / 3 request-jq /
/// 4 response-jq; `actionType` 0 header, 1 body, 2 mock.
#[derive(Clone)]
pub enum RewriteAction {
    /// `DLWHeaderRewriteAction`. `behavior`: 1 `header-add`, 2 `header-del`,
    /// 3 `header-replace`, 4 `header-replace-regex`.
    Header {
        response: bool,
        behavior: u8,
        /// The name token; `header-del` splits it on `|` into `names`.
        name: String,
        value: String,
        replace: Option<regex::Regex>,
    },
    /// `DLWBodyRewriteAction` — `replaces` is the pattern string's
    /// alternating `regex template` token pairs (each regex caseless, a
    /// bad one dropped); `executeWithString:` runs them in order through
    /// `stringByReplacingMatchesInString:withTemplate:`.
    Body {
        response: bool,
        replaces: Vec<(regex::Regex, String)>,
    },
    /// `DLWBodyRewriteAction` type 3/4 — the pattern tail is a jq program;
    /// `executeWithString:` feeds the buffered body through
    /// `DLWJQManager processJSONString:` (JSON in, first output out — a
    /// string unquoted, anything else compact-serialized; any failure
    /// returns the body untouched). The program text is stored rather than
    /// the compiled filter so the rules stay `Send + Sync`.
    Jq { response: bool, program: String },
    /// `DLWMapLocalAction` — `type` 1 / `actionType` 2; the request phase
    /// short-circuits into `sendHTTPRewriteMock`.
    Mock(MapLocal),
}

/// `DLWMapLocalAction` — `status-code` (an int under 100 falls back to the
/// default 200), a `header` dict (`"k: v|k: v"`), and a `data-type` body:
/// `file` (0), `base64` (2), `tiny-gif` (1), `video` (4), else the `data`
/// string utf8 (3).
#[derive(Clone)]
pub struct MapLocal {
    pub status: u16,
    pub headers: Vec<(String, String)>,
    pub data_type: u8,
    /// `data-type=file`: served lazily from `MapLocal/<data>` like
    /// `-[DLWMapLocalFile path]` resolves — relative to the process cwd.
    pub file: Option<String>,
    /// `mimeTypeForFileExtension:` output for `file`, else nil.
    pub mime: Option<String>,
    /// Resolved at parse for string/base64/tiny-gif/video.
    pub data: Vec<u8>,
}

impl MapLocal {
    /// `-[DLWMapLocalAction data]` — file rows read the file at serve time,
    /// missing/unreadable is `NSData data` (empty).
    pub fn body(&self) -> Vec<u8> {
        if self.data_type == 0 {
            if let Some(name) = &self.file {
                if let Ok(b) = std::fs::read(std::path::Path::new("MapLocal").join(name)) {
                    return b;
                }
            }
            Vec::new()
        } else {
            self.data.clone()
        }
    }

    /// `-[DLWMapLocalAction contentType]` — video `video/mp4`, string
    /// `text/plain`, tiny-gif `image/gif`, file's extension mime else
    /// `application/octet-stream`.
    pub fn content_type(&self) -> &str {
        match self.data_type {
            4 => "video/mp4",
            3 => "text/plain",
            1 => "image/gif",
            _ => self.mime.as_deref().unwrap_or("application/octet-stream"),
        }
    }

    /// `executeMockAction:` + `-[DLWHTTPMessage messageData]` — the canned
    /// response written to the client: `http/1.1 <status> <reason>` (the
    /// binary's literal lowercase version field), the header dict, then
    /// `Content-Length` and a `Content-Type` the dict didn't already carry.
    pub fn response_bytes(&self) -> Vec<u8> {
        let body = self.body();
        let mut out = format!(
            "http/1.1 {} {}\r\n",
            self.status,
            status_reason(self.status)
        )
        .into_bytes();
        let mut has_ct = false;
        for (k, v) in &self.headers {
            if k.eq_ignore_ascii_case("Content-Type") {
                has_ct = true;
            }
            out.extend_from_slice(format!("{k}: {v}\r\n").as_bytes());
        }
        out.extend_from_slice(format!("Content-Length: {}\r\n", body.len()).as_bytes());
        if !has_ct {
            out.extend_from_slice(format!("Content-Type: {}\r\n", self.content_type()).as_bytes());
        }
        out.extend_from_slice(b"\r\n");
        out.extend_from_slice(&body);
        out
    }
}

/// The 43-byte transparent GIF the binary embeds (`unk_1007E75C0`) for
/// `data-type=tiny-gif` — `GIF89a` 1x1.
const TINY_GIF: &[u8] = &[
    0x47, 0x49, 0x46, 0x38, 0x39, 0x61, 0x01, 0x00, 0x01, 0x00, 0x80, 0x01, 0x00, 0x00, 0x00, 0x00,
    0xff, 0xff, 0xff, 0x21, 0xf9, 0x04, 0x01, 0x00, 0x00, 0x01, 0x00, 0x2c, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x00, 0x01, 0x00, 0x00, 0x02, 0x02, 0x4c, 0x01, 0x00, 0x3b,
];

/// The 665-byte canned mp4 (`unk_1007E75D0`) for `data-type=video` — an
/// `isom`-boxed placeholder clip, embedded as base64.
const CANNED_MP4_B64: &str = "AAAAGGZ0eXBpc29tAAAAAGlzb21tcDQxAAAACGZyZWUAAAAmbWRhdCELUCh9wBQ+4cAhC1AAfcAAPuHAIQtQAH3AAD7hwAAAAlNtb292AAAAbG12aGQAAAAAxzFHd8cxR3cAAV+QAAAYfQABAAABAAAAAAAAAAAAAAAAAQAAAAAAAAAAAAAAAAAAAAEAAAAAAAAAAAAAAAAAAEAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAADAAAAG2lvZHMAAAAAEA0AT////xX/DgQAAAACAAABxHRyYWsAAABcdGtoZAAAAAfHMUd3xzFHdwAAAAIAAAAAAAAYfQAAAAAAAAAAAAAAAAEAAAAAAQAAAAAAAAAAAAAAAAAAAAEAAAAAAAAAAAAAAAAAAEAAAAAAAAAAAAAAAAAAAWBtZGlhAAAAIG1kaGQAAAAAxzFHd8cxR3cAAKxEAAAL/xXHAAAAAAA0aGRscgAAAAAAAAAAc291bgAAAAAAAAAAAAAAAFNvdW5kIE1lZGlhIEhhbmRsZXIAAAABBG1pbmYAAAAQc21oZAAAAAAAAAAAAAAAJGRpbmYAAAAcZHJlZgAAAAAAAAABAAAADHVybCAAAAABAAAAyHN0YmwAAABkc3RzZAAAAAAAAAABAAAAVG1wNGEAAAAAAAAAAQAAAAAAAAAAAAIAEAAAAACsRAAAAAAAMGVzZHMAAAAAA4CAgB8AQBAEgICAFEAVAAYAAAANdQAADXUFgICAAhIQBgECAAAAGHN0dHMAAAAAAAAAAQAAAAMAAAQAAAAAHHN0c2MAAAAAAAAAAQAAAAEAAAADAAAAAQAAABRzdHN6AAAAAAAAAAoAAAADAAAAFHN0Y28AAAAAAAAAAQAAACg=";

/// `NSHTTPURLResponse httpMessageDescriptionForResponseCode:` — the reason
/// table used for the mock status line.
pub(crate) fn status_reason(code: u16) -> &'static str {
    match code {
        100 => "Continue",
        101 => "Switching Protocols",
        200 => "OK",
        201 => "Created",
        202 => "Accepted",
        203 => "Non-Authoritative Information",
        204 => "No Content",
        205 => "Reset Content",
        206 => "Partial Content",
        300 => "Multiple Choices",
        301 => "Moved Permanently",
        302 => "Found",
        303 => "See Other",
        304 => "Not Modified",
        305 => "Use Proxy",
        307 => "Temporary Redirect",
        308 => "Permanent Redirect",
        400 => "Bad Request",
        401 => "Unauthorized",
        402 => "Payment Required",
        403 => "Forbidden",
        404 => "Not Found",
        405 => "Method Not Allowed",
        406 => "Not Acceptable",
        407 => "Proxy Authentication Required",
        408 => "Request Timeout",
        409 => "Conflict",
        410 => "Gone",
        411 => "Length Required",
        412 => "Precondition Failed",
        413 => "Request Entity Too Large",
        414 => "Request-URI Too Long",
        415 => "Unsupported Media Type",
        416 => "Requested Range Not Satisfiable",
        417 => "Expectation Failed",
        500 => "Internal Server Error",
        501 => "Not Implemented",
        502 => "Bad Gateway",
        503 => "Service Unavailable",
        504 => "Gateway Timeout",
        505 => "HTTP Version Not Supported",
        _ => "",
    }
}

/// `DLWHTTPRewriteRule` — one pattern with the merged action list every
/// section line sharing the pattern appended (`_ruleMap` dedupes).
pub struct HttpRewrite {
    re: regex::Regex,
    pub actions: Vec<RewriteAction>,
}

impl HttpRewrite {
    /// `-[DLWHTTPRewriteRule match:]` — `rangeOfFirstMatchInString`, so the
    /// pattern only has to find a substring of the url.
    pub fn matches(&self, url: &str) -> bool {
        self.re.is_match(url)
    }

    /// `-[DLWHTTPRewriteSet isRequestEnabled]` — `requestEnabled` defaults
    /// on; the counter gate is "any request-side action at all" (`addAction:`
    /// bumps requestHeaderCount for header-request AND mock actions alike —
    /// actionType!=0 or type==1 both land on the same counter).
    pub fn request_enabled(&self) -> bool {
        self.actions.iter().any(|a| match a {
            RewriteAction::Header { response, .. } => !response,
            RewriteAction::Body { response, .. } | RewriteAction::Jq { response, .. } => !response,
            RewriteAction::Mock(_) => true,
        })
    }

    /// `isRequestBodyRequired` — a request-side body action makes the
    /// original buffer the whole request before acting.
    pub fn request_body_required(&self) -> bool {
        self.actions.iter().any(|a| {
            matches!(a, RewriteAction::Body { response, .. } | RewriteAction::Jq { response, .. } if !response)
        })
    }

    /// `-[DLWHTTPRewriteSet isResponseEnabled]` — `responseEnabled` defaults
    /// on; the counter gate is any response-side header or body action
    /// (`addAction:` bumps `responseHeaderCount`/`responseBodyCount`; a mock
    /// counts on the request side only).
    pub fn response_enabled(&self) -> bool {
        self.actions.iter().any(|a| match a {
            RewriteAction::Header { response, .. }
            | RewriteAction::Body { response, .. }
            | RewriteAction::Jq { response, .. } => *response,
            RewriteAction::Mock(_) => false,
        })
    }

    /// `isResponseBodyRequired` — a response-side body action makes the
    /// original buffer the whole response before acting.
    pub fn response_body_required(&self) -> bool {
        self.actions.iter().any(|a| {
            matches!(a, RewriteAction::Body { response, .. } | RewriteAction::Jq { response, .. } if *response)
        })
    }
}

/// `DLWRewriteRuleParser` — the tokenizer `[Header Rewrite]`/`[Map Local]`/
/// `[Body Rewrite]` lines share: whitespace-separated tokens, `'`/`"`
/// quoting with `\` escapes, and `nextKey` which ends a token at `=` and
/// consumes it (`_foundEqal`).
struct RewriteTok<'a> {
    s: &'a [u8],
    i: usize,
    found_equal: bool,
}

impl<'a> RewriteTok<'a> {
    fn new(s: &'a str) -> Self {
        RewriteTok {
            s: s.as_bytes(),
            i: 0,
            found_equal: false,
        }
    }

    /// `skipWhitespaces` — runetype 0x4000 (the space mask).
    fn skip_ws(&mut self) {
        while self.i < self.s.len() && (self.s[self.i] as char).is_whitespace() {
            self.i += 1;
        }
    }

    fn is_end(&self, c: u8) -> bool {
        if self.found_equal {
            c == b'='
        } else {
            (c as char).is_whitespace()
        }
    }

    /// `processQuotedTokenWithQuoteChar:` — the output carries the quote
    /// chars: a close quote followed by an end char (or end of string)
    /// returns the token with the outer pair stripped; a close quote with
    /// more token after it enters the post-quote mode where the quotes stay
    /// and the next end char is consumed. `\` escapes only the quote char.
    fn quoted(&mut self, q: u8) -> String {
        let mut out: Vec<u8> = vec![q];
        self.i += 1;
        let mut past_close = false;
        while self.i < self.s.len() {
            let c = self.s[self.i];
            if c == b'\\' {
                self.i += 1;
                if self.i >= self.s.len() {
                    out.push(b'\\');
                    break;
                }
                let n = self.s[self.i];
                if n == q {
                    out.push(n);
                } else {
                    out.push(b'\\');
                    out.push(n);
                }
                self.i += 1;
                continue;
            }
            if past_close && self.is_end(c) {
                self.i += 1;
                break;
            }
            out.push(c);
            self.i += 1;
            if c == q {
                if self.i >= self.s.len() || self.is_end(self.s[self.i]) {
                    out.remove(0);
                    out.pop();
                    break;
                }
                past_close = true;
            }
        }
        String::from_utf8_lossy(&out).into_owned()
    }

    /// `nextToken` — a quoted or whitespace-bounded token.
    fn next(&mut self) -> Option<String> {
        self.skip_ws();
        if self.i >= self.s.len() {
            return None;
        }
        let c = self.s[self.i];
        if c == b'\'' || c == b'"' {
            return Some(self.quoted(c));
        }
        let start = self.i;
        while self.i < self.s.len() && !self.is_end(self.s[self.i]) {
            self.i += 1;
        }
        (self.i > start).then(|| String::from_utf8_lossy(&self.s[start..self.i]).into_owned())
    }

    /// `nextKey` — a token ending at `=`; the `=` itself is consumed.
    fn next_key(&mut self) -> Option<String> {
        self.skip_ws();
        if self.i >= self.s.len() {
            return None;
        }
        self.found_equal = true;
        let c = self.s[self.i];
        let key = if c == b'\'' || c == b'"' {
            Some(self.quoted(c))
        } else {
            let start = self.i;
            while self.i < self.s.len() && !self.is_end(self.s[self.i]) {
                self.i += 1;
            }
            if self.i == start {
                None
            } else {
                Some(String::from_utf8_lossy(&self.s[start..self.i]).into_owned())
            }
        };
        self.i += 1; // past the '='
        self.found_equal = false;
        key
    }

    /// `lastToken` — the rest of the line verbatim, except a leading
    /// `'`/`"` that closes as the LAST char is stripped (the binary opens
    /// quoted mode, deletes the opener on a terminal close, and keeps inner
    /// quotes); `\` escapes only the active quote char, else stays literal.
    fn last(&mut self) -> Option<String> {
        self.skip_ws();
        if self.i >= self.s.len() {
            return None;
        }
        let s = self.s;
        let mut out: Vec<u8> = Vec::new();
        let mut q = 0u8;
        let mut quoted = false;
        let c0 = s[self.i];
        if c0 == b'"' || c0 == b'\'' {
            out.push(c0);
            self.i += 1;
            q = c0;
            quoted = true;
        }
        while self.i < s.len() {
            let c = s[self.i];
            if c == b'\\' {
                self.i += 1;
                if self.i >= s.len() {
                    out.push(b'\\');
                    break;
                }
                let n = s[self.i];
                if n != q {
                    out.push(b'\\');
                }
                out.push(n);
                self.i += 1;
                continue;
            }
            if quoted && c == q {
                if self.i + 1 == s.len() {
                    out.remove(0);
                    self.i += 1;
                    break;
                }
                quoted = false;
            }
            out.push(c);
            self.i += 1;
        }
        Some(String::from_utf8_lossy(&out).into_owned())
    }
}

/// `-[DLWHTTPRewriteManager parseHeaderRewriteWithString:]` — one line:
/// `[http-request|http-response] <pattern> header-<behavior> …`. An
/// untyped line is a request rule; the `-jq` types (3/4) never parse.
fn parse_header_rewrite_line(line: &str) -> Option<(String, RewriteAction)> {
    let mut t = RewriteTok::new(line);
    let first = t.next()?;
    let (response, pattern) = match first.as_str() {
        "http-request" => (false, t.next()?),
        "http-response" => (true, t.next()?),
        "http-request-jq" | "http-response-jq" => return None,
        _ => (false, first),
    };
    let behavior = match t.next()?.as_str() {
        "header-add" => 1,
        "header-del" => 2,
        "header-replace" => 3,
        "header-replace-regex" => 4,
        _ => return None,
    };
    Some((
        pattern,
        match behavior {
            // `name value` — value is `lastToken` (the rest of the line).
            1 | 3 => {
                let name = t.next()?;
                let value = t.last()?;
                RewriteAction::Header {
                    response,
                    behavior,
                    name,
                    value,
                    replace: None,
                }
            }
            // `name` — `lastToken`; the pipe-separated `names` derive at use.
            2 => RewriteAction::Header {
                response,
                behavior,
                name: t.last()?,
                value: String::new(),
                replace: None,
            },
            // `name regex value` — `regularExpressionWithPattern:options:1`
            // (caseless match).
            _ => {
                let name = t.next()?;
                let pat = t.next()?;
                let value = t.last()?;
                let replace = regex::RegexBuilder::new(&pat)
                    .case_insensitive(true)
                    .build()
                    .ok()?;
                RewriteAction::Header {
                    response,
                    behavior,
                    name,
                    value,
                    replace: Some(replace),
                }
            }
        },
    ))
}

/// `parseBodyWithString:` — `[type] <pattern> <body-pattern>`; unlike the
/// header grammar the type token is REQUIRED (`(v5-1) <= 3`). The jq types
/// build a `DLWJQManager` — `initWithType:pattern:` returns nil when
/// `jq_compile` fails, so a bad program drops the whole rule line.
fn parse_body_rewrite_line(line: &str) -> Option<(String, RewriteAction)> {
    let mut t = RewriteTok::new(line);
    let first = t.next()?;
    let (response, jq) = match first.as_str() {
        "http-request" => (false, false),
        "http-request-jq" => (false, true),
        "http-response" => (true, false),
        "http-response-jq" => (true, true),
        _ => return None,
    };
    let pattern = t.next()?;
    let body = t.last()?;
    if jq {
        if !crate::jq::compiles(&body) {
            return None;
        }
        return Some((
            pattern,
            RewriteAction::Jq {
                response,
                program: body,
            },
        ));
    }
    // `initWithType:pattern:` — the body string tokenizes into
    // alternating regex/template pairs (caseless, bad regexes dropped).
    let mut replaces = Vec::new();
    let mut bt = RewriteTok::new(&body);
    while let Some(re) = bt.next() {
        let Some(template) = bt.next() else { break };
        if let Ok(re) = regex::RegexBuilder::new(&re).case_insensitive(true).build() {
            replaces.push((re, template));
        }
    }
    Some((pattern, RewriteAction::Body { response, replaces }))
}

/// `parseMapLocalWithString:` — `<pattern> key=value …` where the value may
/// be quoted (`mapLocalDictionary` pairs `nextKey`/`nextToken`, each
/// `dlw_trim`'d).
fn parse_map_local_line(line: &str) -> Option<(String, RewriteAction)> {
    let mut t = RewriteTok::new(line);
    let pattern = t.next()?;
    let mut local = MapLocal {
        status: 200,
        headers: Vec::new(),
        data_type: 3,
        file: None,
        mime: None,
        data: Vec::new(),
    };
    // `mapLocalDictionary` — `nextKey`/`nextToken` pairs, each `dlw_trim`'d;
    // a key with no value token breaks the loop (the pair is dropped).
    while let Some(key) = t.next_key() {
        let Some(value) = t.next() else { break };
        let key = key.trim().to_string();
        let value = value.trim().to_string();
        match key.as_str() {
            // `status-code` — an int under 100 stores 200.
            "status-code" => {
                let v: i64 = value.parse().unwrap_or(0);
                local.status = if v >= 100 { v as u16 } else { 200 };
            }
            "data-type" => match value.as_str() {
                "file" => local.data_type = 0,
                "base64" => local.data_type = 2,
                "tiny-gif" => local.data_type = 1,
                "video" => local.data_type = 4,
                _ => local.data_type = 3,
            },
            "data" => {
                local.file = Some(value.clone());
                local.data = value.into_bytes();
            }
            // `header` — `k: v|k: v` pairs split on the first `:`.
            "header" => {
                for pair in value.split('|') {
                    if let Some((k, v)) = pair.split_once(':') {
                        local
                            .headers
                            .push((k.trim().to_string(), v.trim().to_string()));
                    }
                }
            }
            _ => {}
        }
    }
    // `setValuesForKeysWithDictionary:` resolves `data` by type: file keeps
    // the name + derives the mime from its extension, base64 decodes, the
    // canned types ignore `data`, anything else is the string's utf8.
    match local.data_type {
        0 => {
            let name = local.file.take().unwrap_or_default();
            local.mime = mime_for_extension(name.rsplit('.').next().filter(|e| *e != name));
            local.file = (!name.is_empty()).then_some(name);
        }
        1 => local.data = TINY_GIF.to_vec(),
        2 => {
            let b64 = String::from_utf8_lossy(&local.data).into_owned();
            local.data = crate::chain_proxy::base64::decode(&b64).unwrap_or_default();
        }
        4 => {
            local.data = crate::chain_proxy::base64::decode(CANNED_MP4_B64).unwrap_or_default();
        }
        _ => {}
    }
    Some((pattern, RewriteAction::Mock(local)))
}

/// `UTTypeCopyPreferredTagWithClass(kUTTagClassMIMEType)` — the small
/// extension→mime table `mimeTypeForFileExtension:` effectively resolves.
fn mime_for_extension(ext: Option<&str>) -> Option<String> {
    let e = ext?.to_ascii_lowercase();
    Some(
        match e.as_str() {
            "txt" | "text" | "log" => "text/plain",
            "htm" | "html" => "text/html",
            "css" => "text/css",
            "js" => "application/javascript",
            "json" => "application/json",
            "xml" => "application/xml",
            "gif" => "image/gif",
            "png" => "image/png",
            "jpg" | "jpeg" => "image/jpeg",
            "svg" => "image/svg+xml",
            "webp" => "image/webp",
            "ico" => "image/x-icon",
            "mp4" | "m4v" => "video/mp4",
            "mp3" => "audio/mpeg",
            "wav" => "audio/wav",
            "pdf" => "application/pdf",
            "zip" => "application/zip",
            "wasm" => "application/wasm",
            _ => return None,
        }
        .to_string(),
    )
}

// -- logical rules -----------------------------------------------------------

/// `DLWLogicalRuleMeta` — the fields a logical rule reads. `dest_ip` is nil
/// for a domain-destined packet (`initWithDestination:` files the argument
/// under `_domain`, not `_destIP`); only an IP-destined packet — or a DNS
/// detour that answered — fills it.
#[derive(Clone, Debug, Default)]
pub struct Meta {
    pub domain: Option<String>,
    pub host: Option<String>,
    pub dest_ip: Option<String>,
    pub src_ip: Option<String>,
    pub port: u16,
    /// "TCP", "UDP", "HTTP..." — the string `PROTOCOL`/`NETWORK` compare.
    pub protocol: Option<String>,
    pub user_agent: Option<String>,
    pub url: Option<String>,
    /// Set by QUIC sniffing upstream of the match.
    pub quic_matched: bool,
    /// `DLWUdpRuleMeta::_once` — the `domain` getter sniffs at most once.
    pub once: bool,
}

impl Meta {
    /// `finalHost` — the domain when present else the host; the DNS-detour
    /// target `handleDNSWithMeta:` resolves.
    pub fn final_host(&self) -> Option<&str> {
        self.domain.as_deref().or(self.host.as_deref())
    }
}

/// The `matchWithMeta:block:` result code: 0 no-match, 1 needs-resolve,
/// 2 matched.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum LMatch {
    No,
    NeedsResolve,
    Yes,
}

/// A leaf arg or a nested rule — `arguments`.
enum LArg {
    Str(String),
    Rule(Box<LogicalRule>),
}

/// `DLWLogicalRule` — an `OP,(args)` expression tree with the packed decision
/// value a match hands to `matchWithRules:`.
struct LogicalRule {
    /// The operator number (the `off_10071CF20` name table's index):
    /// 0-2 domain exact/keyword/suffix, 3-5 HOST variants, 6-7 port,
    /// 8 SRC-IP, 9-10 DEST-IP/DST-IP, 11 PROTOCOL, 12 GEOIP, 13 IP-ASN,
    /// 14-16 CIDR, 17 USER-AGENT, 18 URL-REGEX, 19 NETWORK,
    /// 20 AND, 21 OR, 22 NOT, 23 RULE-SET, 24 DOMAIN-SET, 25 DOMAIN-WILDCARD.
    /// 26 is the `default:` error slot.
    op: u8,
    args: Vec<LArg>,
    /// `isFinal`: exactly one string argument — the leaf shape.
    is_final: bool,
    /// The decision a match substitutes (`setValue:`).
    value: u64,
    /// The policy name the value was packed with — rides alongside like the
    /// `Entry.name` a table rule returns.
    name: Option<String>,
    /// `resolved` — `parseResolved` (ops 12-15 only) sets it and a
    /// `,no-resolve` arg tail clears it; every other op keeps the ivar's
    /// zero-init false, so a DEST-IP leaf never asks for resolution.
    resolved: bool,
    /// `extendedMatching` — `,extended-matching` on the domain-leaf arg.
    extended_matching: bool,
    /// The `argument` ivar — only the prepare paths write it (uppercased
    /// GEOIP code, or the domain arg split off `,extended-matching`).
    /// Matching falls back to the iterated arg when it stays unset.
    argument: Option<String>,
    /// Compiled arg caches per op — the `indexSet`/`rfc5280`/`regex` ivars.
    index_set: Vec<(u32, u32)>,
    cidr_v4: Option<(u32, u8)>,
    cidr_v6: Option<(u128, u8)>,
    regex: Option<regex::Regex>,
    /// `originArguments` non-nil — the RULE-SET/DOMAIN-SET expansion ran
    /// already (prepare is idempotent against it).
    expanded: bool,
}

/// The operator-name table (`off_10071CF20`) — index 0 is the odd
/// "AIN-SUFFIX" tail-alias of DOMAIN-SUFFIX; the parser maps real names.
fn logical_op(name: &str) -> Option<u8> {
    Some(match name.to_ascii_uppercase().as_str() {
        "DOMAIN" => 0,
        "DOMAIN-KEYWORD" => 1,
        "DOMAIN-SUFFIX" => 2,
        "HOST" => 3,
        "HOST-KEYWORD" => 4,
        "HOST-SUFFIX" => 5,
        "DEST-PORT" => 6,
        "DST-PORT" => 7,
        "SRC-IP" => 8,
        "DEST-IP" => 9,
        "DST-IP" => 10,
        "PROTOCOL" => 11,
        "GEOIP" => 12,
        "IP-ASN" => 13,
        "IP-CIDR" => 14,
        "IP-CIDR6" => 15,
        "IP6-CIDR" => 16,
        "USER-AGENT" => 17,
        "URL-REGEX" => 18,
        "NETWORK" => 19,
        "AND" => 20,
        "OR" => 21,
        "NOT" => 22,
        "RULE-SET" => 23,
        "DOMAIN-SET" => 24,
        "DOMAIN-WILDCARD" => 25,
        _ => return None,
    })
}

/// `NSIndexSet containsIndex:` over a range list.
fn index_set_contains(set: &[(u32, u32)], v: u32) -> bool {
    set.iter().any(|(lo, hi)| *lo <= v && v <= *hi)
}

/// `sub_100172030` — the CIDR containment the `rfc5280` ivar answers.
fn cidr_contains(rule: &LogicalRule, ip: &str) -> bool {
    if let Ok(v4) = ip.parse::<std::net::Ipv4Addr>() {
        if let Some((net, len)) = rule.cidr_v4 {
            let shift = 32 - len.min(32) as u32;
            return (u32::from(v4) >> shift) == (net >> shift);
        }
        return false;
    }
    if let Ok(v6) = ip.parse::<std::net::Ipv6Addr>() {
        if let Some((net, len)) = rule.cidr_v6 {
            let shift = 128 - len.min(128) as u32;
            return (u128::from(v6) >> shift) == (net >> shift);
        }
    }
    false
}

impl LogicalRule {
    /// `initWithOperator:arguments:` — name to op, `isFinal` shape, then the
    /// per-op prepare dispatch the original runs on leaf rules only.
    fn init(op_name: &str, args: Vec<LArg>) -> LogicalRule {
        let is_final = args.len() == 1 && matches!(args[0], LArg::Str(_));
        let mut r = LogicalRule {
            op: logical_op(op_name).unwrap_or(26),
            args,
            is_final,
            value: 0,
            name: None,
            resolved: false,
            extended_matching: false,
            argument: None,
            index_set: Vec::new(),
            cidr_v4: None,
            cidr_v6: None,
            regex: None,
            expanded: false,
        };
        if r.is_final {
            match r.op {
                0..=2 | 25 => r.prepare_domain(),
                6 | 7 => r.index_set = parse_index_set(r.first_str().unwrap_or("")),
                12 => {
                    let a = r.parse_resolved();
                    r.argument = Some(a.to_uppercase());
                }
                13 => {
                    let a = r.parse_resolved();
                    r.index_set = parse_index_set(&a);
                }
                14 | 15 => {
                    let a = r.parse_resolved();
                    r.set_cidr(&a);
                }
                // Op 16 (IP6-CIDR) is never prepared — `rfc5280` stays nil and
                // `isAvailable` drops the rule. Faithful dead end.
                18 => {
                    r.regex = regex::Regex::new(r.first_str().unwrap_or("")).ok();
                }
                _ => {}
            }
        }
        r
    }

    /// `first` — `arguments.firstObject` (script name when scripted; no script
    /// tier exists here, so it is simply the first string arg).
    fn first_str(&self) -> Option<&str> {
        match self.args.first() {
            Some(LArg::Str(s)) => Some(s.as_str()),
            _ => None,
        }
    }

    /// `parseResolved` — resolved defaults true here; a `,no-resolve` tail on
    /// the arg clears it and returns the head. Only the GEOIP/ASN/CIDR
    /// prepare paths call it, so other ops keep `resolved = false`.
    fn parse_resolved(&mut self) -> String {
        self.resolved = true;
        let first = self.first_str().unwrap_or("").to_string();
        match first.find(',') {
            None => first,
            Some(i) => {
                if first[i + 1..].trim().eq_ignore_ascii_case("no-resolve") {
                    self.resolved = false;
                }
                first[..i].trim().to_string()
            }
        }
    }

    /// `prepareDomainRule` — a `,extended-matching` tail sets the flag and the
    /// `argument` ivar keeps the head; without a comma `argument` stays nil.
    fn prepare_domain(&mut self) {
        let first = match self.first_str() {
            Some(f) => f.to_string(),
            None => return,
        };
        if let Some(i) = first.find(',') {
            if first[i + 1..]
                .trim()
                .eq_ignore_ascii_case("extended-matching")
            {
                self.extended_matching = true;
            }
            self.argument = Some(first[..i].trim().to_string());
        }
    }

    /// `prepareWithRuleManager:geoCodeLookup:asnLookup:` — RULE-SET and
    /// DOMAIN-SET expand their `first` arg's set text into child rules, once
    /// (`originArguments` guards a second run); every child then prepares
    /// recursively. The geo/asn lookups the original installs here read the
    /// manager at match time in this port.
    fn prepare(&mut self, sets: &HashMap<String, String>) {
        if !self.expanded {
            match self.op {
                23 => self.expand_rule_set(sets),
                24 => self.expand_domain_set(sets),
                _ => {}
            }
        }
        for a in &mut self.args {
            if let LArg::Rule(r) = a {
                r.prepare(sets);
            }
        }
    }

    /// `prepareRuleSetWithRuleManager:` — `first` names the set; its text is
    /// line-oriented: `;`/`#`/`//` comments and sub-2-char lines drop, a
    /// leading `payload:` switches grammars, and each surviving line builds a
    /// leaf (`op,arg` fields; under `payload:` `/`→IP-CIDR, `+.`→DOMAIN-SUFFIX,
    /// else DOMAIN). The availability gate applies per leaf.
    fn expand_rule_set(&mut self, sets: &HashMap<String, String>) {
        let text = self
            .first_str()
            .map(|n| rule_set_for_url(n, sets))
            .unwrap_or("")
            .to_string();
        let mut out: Vec<LArg> = Vec::new();
        let mut payload = false;
        for raw in text.lines() {
            let line = raw.trim();
            if line.len() < 2
                || line.starts_with(';')
                || line.starts_with('#')
                || line.starts_with("//")
            {
                continue;
            }
            if out.is_empty() && line == "payload:" {
                payload = true;
                continue;
            }
            let (op, arg) = if payload {
                (
                    if line.contains('/') {
                        "IP-CIDR"
                    } else if line.starts_with("+.") {
                        "DOMAIN-SUFFIX"
                    } else {
                        "DOMAIN"
                    },
                    line.to_string(),
                )
            } else {
                let mut parts = line.split(',');
                match (parts.next(), parts.next()) {
                    (Some(o), Some(a)) => (o.trim(), a.trim().to_string()),
                    _ => continue,
                }
            };
            let r = LogicalRule::init(op, vec![LArg::Str(arg)]);
            if r.is_available() {
                out.push(LArg::Rule(Box::new(r)));
            }
        }
        self.expanded = true;
        self.args = out;
    }

    /// `prepareDomainSetWithRuleManager:` — same line filter; a `.` prefix
    /// makes DOMAIN-SUFFIX (the dot stays in the arg), else DOMAIN. No
    /// availability gate — every line is added.
    fn expand_domain_set(&mut self, sets: &HashMap<String, String>) {
        let text = self
            .first_str()
            .map(|n| rule_set_for_url(n, sets))
            .unwrap_or("")
            .to_string();
        let mut out: Vec<LArg> = Vec::new();
        for raw in text.lines() {
            let line = raw.trim();
            if line.len() < 2
                || line.starts_with(';')
                || line.starts_with('#')
                || line.starts_with("//")
            {
                continue;
            }
            let op = if line.starts_with('.') {
                "DOMAIN-SUFFIX"
            } else {
                "DOMAIN"
            };
            out.push(LArg::Rule(Box::new(LogicalRule::init(
                op,
                vec![LArg::Str(line.to_string())],
            ))));
        }
        self.expanded = true;
        self.args = out;
    }

    /// `prepareIpCidr` — `sub_100171E84` parses `ip[/len]` into the `rfc5280`
    /// blob; a parse failure frees it (leaves `cidr_*` None → `isAvailable`
    /// drops the rule).
    fn set_cidr(&mut self, arg: &str) {
        let (addr, len) = match arg.split_once('/') {
            Some((a, l)) => (a, l.trim().parse::<u8>().ok()),
            None => (arg, None),
        };
        if let Ok(v4) = addr.trim().parse::<std::net::Ipv4Addr>() {
            self.cidr_v4 = Some((u32::from(v4), len.unwrap_or(32).min(32)));
        } else if let Ok(v6) = addr.trim().parse::<std::net::Ipv6Addr>() {
            self.cidr_v6 = Some((u128::from(v6), len.unwrap_or(128).min(128)));
        }
    }

    /// `order` — the value's order field, like `DLWRuleResult`.
    fn order(&self) -> u16 {
        order_of(self.value)
    }

    /// `needIP` — a DEST-IP/DST-IP leaf, or any composite containing one.
    fn need_ip(&self) -> bool {
        if self.is_final {
            return self.op == 9 || self.op == 10;
        }
        self.args.iter().any(|a| match a {
            LArg::Rule(r) => r.need_ip(),
            LArg::Str(_) => false,
        })
    }

    /// `isAvailable` — unknown op, no arguments at all, a leaf op with the
    /// wrong arg count, a CIDR leaf without a compiled network, or a
    /// composite with a bad child all drop the rule.
    fn is_available(&self) -> bool {
        if self.op == 26 {
            return false;
        }
        if self.args.is_empty() {
            return false;
        }
        if self.op <= 0x13 && self.args.len() != 1 {
            return false;
        }
        if matches!(self.op, 14 | 15 | 16) && self.cidr_v4.is_none() && self.cidr_v6.is_none() {
            return false;
        }
        if self.is_final {
            return true;
        }
        self.args.iter().all(|a| match a {
            LArg::Str(_) => true,
            LArg::Rule(r) => r.is_available(),
        })
    }

    /// The domain-or-host the leaf ops read (`meta.domain` wins).
    fn dom<'m>(meta: &'m Meta) -> Option<&'m str> {
        meta.domain.as_deref().or(meta.host.as_deref())
    }

    /// `matchMeta:argument:resolved:` — one leaf op on one arg string; the
    /// `resolved` out-param is what the leaf sets when it needed an IP the
    /// meta doesn't have.
    fn match_meta_arg(&self, meta: &Meta, mgr: &Rules, arg: &str, resolved: &mut bool) -> bool {
        match self.op {
            // `caseInsensitiveCompare` — the only case-insensitive domain test.
            0 | 3 => Self::dom(meta).is_some_and(|d| d.eq_ignore_ascii_case(arg)),
            // `containsString:`/`hasSuffix:` — case-sensitive in the meta path.
            1 | 4 => Self::dom(meta).is_some_and(|d| d.contains(arg)),
            2 | 5 => Self::dom(meta).is_some_and(|d| d.ends_with(arg)),
            6 | 7 => index_set_contains(&self.index_set, meta.port as u32),
            8 => meta.src_ip.as_deref() == Some(arg),
            9 | 10 => match meta.dest_ip.as_deref() {
                Some(ip) if !ip.is_empty() => ip == arg,
                _ => {
                    *resolved = self.resolved;
                    false
                }
            },
            11 | 19 => {
                let proto = match meta.protocol.as_deref() {
                    Some(p) => p,
                    None => return false,
                };
                if proto.eq_ignore_ascii_case(arg) {
                    true
                } else if arg.eq_ignore_ascii_case("QUIC") {
                    meta.quic_matched
                } else {
                    // A TCP ask also matches the HTTP-* protocol strings.
                    arg.eq_ignore_ascii_case("TCP") && proto.starts_with("HTTP")
                }
            }
            12 => match meta.dest_ip.as_deref() {
                Some(ip) if !ip.is_empty() => mgr
                    .geoip_db
                    .as_ref()
                    .and_then(|db| ip.parse().ok().map(|a| lookup_country(db, a)))
                    .is_some_and(|cc| cc == arg),
                _ => {
                    *resolved = self.resolved;
                    false
                }
            },
            13 => match meta.dest_ip.as_deref() {
                Some(ip) if !ip.is_empty() => mgr
                    .asn_db
                    .as_ref()
                    .and_then(|db| ip.parse().ok().and_then(|a| lookup_asn(db, a)))
                    .is_some_and(|asn| index_set_contains(&self.index_set, asn)),
                _ => {
                    *resolved = self.resolved;
                    false
                }
            },
            14 | 15 => match meta.dest_ip.as_deref() {
                Some(ip) if !ip.is_empty() => cidr_contains(self, ip),
                _ => {
                    *resolved = self.resolved;
                    false
                }
            },
            17 => match meta.user_agent.as_deref() {
                Some(ua) if !ua.is_empty() => glob_match(arg.as_bytes(), ua.as_bytes()),
                _ => false,
            },
            18 => match meta.url.as_deref() {
                Some(u) if !u.is_empty() => self.regex.as_ref().is_some_and(|re| re.is_match(u)),
                _ => false,
            },
            25 => Self::dom(meta).is_some_and(|d| glob_match(arg.as_bytes(), d.as_bytes())),
            // `default:` — the binary's switch has no case for 16 (IP6-CIDR)
            // and returns YES for anything unlisted. Faithful, odd as it is.
            _ => true,
        }
    }

    /// `matchWithMeta:resolved:` — the per-arg dispatch: AND fails fast, OR and
    /// the SETs take the first child match, NOT inverts its first arg, and a
    /// leaf op tests `argument ?: arg` once. The exhausted loop falls to the
    /// binary's mask tail (bit set for every op but 21/23/24 — empty AND and
    /// empty NOT both match).
    fn match_meta(&self, meta: &Meta, mgr: &Rules, resolved: &mut bool) -> bool {
        for a in &self.args {
            match self.op {
                20 => {
                    let m = match a {
                        LArg::Rule(r) => r.match_meta(meta, mgr, resolved),
                        LArg::Str(_) => false,
                    };
                    if !m {
                        return false;
                    }
                }
                21 | 23 | 24 => {
                    if let LArg::Rule(r) = a {
                        if r.match_meta(meta, mgr, resolved) {
                            return true;
                        }
                    }
                }
                22 => {
                    let m = match a {
                        LArg::Rule(r) => r.match_meta(meta, mgr, resolved),
                        LArg::Str(_) => false,
                    };
                    return if m { false } else { !*resolved };
                }
                _ => {
                    if self.is_final {
                        let raw = match a {
                            LArg::Str(s) => s.as_str(),
                            LArg::Rule(_) => "",
                        };
                        let arg = self.argument.as_deref().unwrap_or(raw);
                        return self.match_meta_arg(meta, mgr, arg, resolved) && !*resolved;
                    }
                    return false;
                }
            }
        }
        if self.op <= 0x18 {
            (0x5FFFFFu32 >> self.op) & 1 == 1
        } else {
            true
        }
    }

    /// `matchDomain:` — the domain-only pre-check `preRuleOfDomain:` runs.
    /// Both sides are lowercased up front; only the string ops can fire.
    fn match_domain(&self, domain: &str) -> bool {
        if domain.is_empty() {
            return false;
        }
        if (self.op < 20 || self.op > 24) && !self.is_final {
            return false;
        }
        if !(20..=24).contains(&self.op) {
            let arg = match self.argument.as_deref().or_else(|| self.first_str()) {
                Some(a) => a.to_lowercase(),
                None => return false,
            };
            let dom = domain.to_lowercase();
            return match self.op {
                0 | 3 => dom == arg,
                1 | 4 => dom.contains(&arg),
                2 | 5 => dom.ends_with(&arg),
                25 => glob_match(arg.as_bytes(), dom.as_bytes()),
                _ => false,
            };
        }
        for a in &self.args {
            let m = match a {
                LArg::Rule(r) => r.match_domain(domain),
                LArg::Str(_) => false,
            };
            match self.op {
                20 => {
                    if !m {
                        return false;
                    }
                }
                21 | 23 | 24 => {
                    if m {
                        return true;
                    }
                }
                22 => return !m,
                _ => {}
            }
        }
        self.op == 20
    }

    /// `matchWithMeta:block:`'s non-script arm — the result code.
    fn eval(&self, meta: &Meta, mgr: &Rules) -> LMatch {
        let mut resolved = false;
        if self.match_meta(meta, mgr, &mut resolved) {
            LMatch::Yes
        } else if resolved {
            LMatch::NeedsResolve
        } else {
            LMatch::No
        }
    }

    /// `description` — `OP,(args)` for composites, `(OP,arg)` for leaves.
    fn describe(&self) -> String {
        let op_name = [
            "DOMAIN",
            "DOMAIN-KEYWORD",
            "DOMAIN-SUFFIX",
            "HOST",
            "HOST-KEYWORD",
            "HOST-SUFFIX",
            "DEST-PORT",
            "DST-PORT",
            "SRC-IP",
            "DEST-IP",
            "DST-IP",
            "PROTOCOL",
            "GEOIP",
            "IP-ASN",
            "IP-CIDR",
            "IP-CIDR6",
            "IP6-CIDR",
            "USER-AGENT",
            "URL-REGEX",
            "NETWORK",
            "AND",
            "OR",
            "NOT",
            "RULE-SET",
            "DOMAIN-SET",
            "DOMAIN-WILDCARD",
        ]
        .get(self.op as usize)
        .copied()
        .unwrap_or("ERROR");
        if self.is_final {
            format!(
                "({},{})",
                op_name,
                self.argument
                    .as_deref()
                    .or_else(|| self.first_str())
                    .unwrap_or("-")
            )
        } else {
            let inner: Vec<String> = self
                .args
                .iter()
                .map(|a| match a {
                    LArg::Str(s) => s.clone(),
                    LArg::Rule(r) => r.describe(),
                })
                .collect();
            format!("{},({})", op_name, inner.join(","))
        }
    }
}

/// `intValue` semantics — leading whitespace, optional sign, digit run.
fn atoi(s: &str) -> u32 {
    let b = s.as_bytes();
    let mut i = 0;
    while i < b.len() && (b[i] as char).is_whitespace() {
        i += 1;
    }
    let neg = i < b.len() && b[i] == b'-';
    if neg || (i < b.len() && b[i] == b'+') {
        i += 1;
    }
    let mut v: i64 = 0;
    while i < b.len() && b[i].is_ascii_digit() {
        v = (v * 10 + (b[i] - b'0') as i64).min(i32::MAX as i64);
        i += 1;
    }
    (if neg { -v } else { v }).clamp(0, u32::MAX as i64) as u32
}

/// `parseIndexSet:` — the port/ASN arg grammar: `>=n`, `>n`, `<=n`, `<n`,
/// `a-b` (either direction), `a/b/c` lists, or a single index.
fn parse_index_set(spec: &str) -> Vec<(u32, u32)> {
    let mut out = Vec::new();
    if let Some(rest) = spec.strip_prefix(">=") {
        let n = atoi(rest.trim());
        out.push((n, n.saturating_add(0xFFFE)));
    } else if let Some(rest) = spec.strip_prefix('>') {
        let n = atoi(rest.trim()).saturating_add(1);
        out.push((n, n.saturating_add(0xFFFE)));
    } else if let Some(rest) = spec.strip_prefix("<=") {
        let n = atoi(rest.trim());
        // `addIndexesInRange(0, n)` — the bound itself is excluded upstream.
        if n >= 2 {
            out.push((0, n - 1));
        }
    } else if let Some(rest) = spec.strip_prefix('<') {
        let n = atoi(rest.trim());
        if n >= 2 {
            out.push((0, n - 2));
        }
    } else if spec.contains('-') {
        let parts: Vec<&str> = spec.split('-').collect();
        if parts.len() == 2 {
            let a = atoi(parts[0].trim());
            let b = atoi(parts[1].trim());
            out.push((a.min(b), a.max(b)));
        }
    } else if spec.contains('/') {
        for p in spec.split('/') {
            let v = atoi(p.trim());
            out.push((v, v));
        }
    } else {
        let v = atoi(spec);
        out.push((v, v));
    }
    out
}

/// The `[General]` array-valued keys — the binary's dict stores NSArrays;
/// a conf line carries them comma-joined, entries trimmed and empties
/// dropped.
fn split_list(val: &str) -> Vec<String> {
    val.split(',')
        .map(str::trim)
        .filter(|s| !s.is_empty())
        .map(str::to_string)
        .collect()
}

/// `parseGeneral`'s `udp-whitelist` loop: comma-separated items, each a bare
/// `intValue` or a `first-last` range — `addIndexesInRange` when `last >
/// first`, `addIndex` when equal, nothing when `last < first`.
pub(crate) fn parse_udp_whitelist(spec: &str) -> Vec<(u32, u32)> {
    let mut out = Vec::new();
    for item in spec.split(',') {
        if item.contains('-') {
            // `componentsSeparatedByString:` + `firstObject`/`lastObject` —
            // "1-2-3" reads as the 1..3 span.
            let parts: Vec<&str> = item.split('-').collect();
            let a = atoi(parts.first().unwrap_or(&"").trim());
            let b = atoi(parts.last().unwrap_or(&"").trim());
            if b > a {
                out.push((a, b));
            } else if b == a {
                out.push((a, a));
            }
        } else if !item.trim().is_empty() {
            let v = atoi(item.trim());
            out.push((v, v));
        }
    }
    out
}

/// `scanOperatorWithString:` — the first comma's offset, or None.
fn scan_operator(s: &[char]) -> Option<usize> {
    s.iter().position(|&c| c == ',')
}

/// The scan's insert rule — port/protocol/network leaves go to the front of
/// their group (`op <= 0x13 && (1 << op) & 0x808C0`).
fn logical_push(out: &mut Vec<LArg>, r: LogicalRule) {
    if r.op <= 0x13 && (1u32 << r.op) & 0x808C0 != 0 {
        out.insert(0, LArg::Rule(Box::new(r)));
    } else {
        out.push(LArg::Rule(Box::new(r)));
    }
}

/// `scanArgumentsWithString:location:ruleset:` — the recursive argument
/// scanner. Arguments live between a group's parentheses; a top-level comma
/// inside the group starts the next argument; quoted strings keep commas and
/// backslash escapes literal. In `ruleset` mode composites flatten and only
/// RULE-SET/DOMAIN-SET arg strings are collected.
fn scan_logical_args(s: &[char], loc: usize, ruleset: bool) -> Vec<LArg> {
    let n = s.len();
    let mut out: Vec<LArg> = Vec::new();
    if n <= loc {
        return out;
    }
    let mut depth: i64 = 0; // v10 — open-paren depth
    let mut parens: i64 = 0; // v11 — total '(' seen
    let mut start = 0usize; // v12 — current argument's start
    let mut pos = loc;
    while pos < n {
        let c = s[pos];
        if c == ',' {
            if depth == 1 && parens > 1 {
                start = pos + 1;
            }
        } else if c == ')' {
            depth -= 1;
            if !(depth != 1 && parens > 1) {
                let (saved_parens, saved_depth) = (parens, depth);
                // Phase 1: leading whitespace and '(' — only '(' moves start.
                let mut j = start;
                while j < n {
                    if s[j] == '(' {
                        j += 1;
                        start = j;
                    } else if s[j].is_whitespace() {
                        j += 1;
                    } else {
                        break;
                    }
                }
                // Phase 2 resolves to the ')' itself for any sane input.
                let end = pos;
                if start < end {
                    // Phase 3: the op/arg token scan with quote handling.
                    let mut op_len = 0usize; // v22 — chars before the separator
                    let mut arg_len = 0usize; // v23 — chars after it
                    let mut v45 = 0u32; // v45 — post-quote marker
                    let mut quote = 0u32; // v24 — active quote char
                    let mut esc = false; // v47 — last char was '\'
                    let mut in_arg = false; // v25 — separator seen
                    let mut comp_off = start; // v44 — composite span start
                    let mut op_off = start; // v46 — op token start
                    let mut arg_off = start; // v12 — arg token start
                    let mut j = start; // v26
                    let mut end = end;
                    while j < end {
                        let c = s[j] as u32;
                        if c == 0x27 || c == 0x22 {
                            if quote != 0 {
                                if v45 != 0 || esc || c != quote {
                                    if !in_arg {
                                        op_len += 1;
                                    } else {
                                        arg_len += 1;
                                    }
                                } else if in_arg {
                                    if arg_len != 0 {
                                        end = j;
                                        break;
                                    }
                                    esc = false;
                                    v45 = quote;
                                } else {
                                    quote = 0;
                                    v45 = 0;
                                    esc = false;
                                }
                            } else {
                                arg_off += in_arg as usize;
                                op_off += (!in_arg) as usize;
                                quote = c;
                            }
                        } else if quote != 0 {
                            esc = c == 0x5C;
                            if !in_arg {
                                op_len += 1;
                            } else {
                                arg_len += 1;
                            }
                        } else if s[j].is_whitespace() {
                            if !in_arg {
                                if op_len == 0 {
                                    op_off += 1;
                                    comp_off += 1;
                                }
                            } else if arg_len != 0 {
                                end = j;
                                break;
                            } else {
                                arg_off += 1;
                                in_arg = true;
                            }
                        } else if c == 0x2C {
                            if !in_arg {
                                arg_off = j + 1;
                                in_arg = true;
                            } else {
                                arg_len += 1;
                            }
                        } else if !in_arg {
                            op_len += 1;
                        } else {
                            arg_len += 1;
                            in_arg = true;
                        }
                        j += 1;
                    }
                    let op_tok: String = s[op_off..(op_off + op_len).min(n)].iter().collect();
                    if op_tok == "AND" || op_tok == "OR" || op_tok == "NOT" {
                        let sub: String = s[comp_off..end.min(n)].iter().collect();
                        if ruleset {
                            let sub_chars: Vec<char> = sub.chars().collect();
                            out.extend(scan_logical_args(&sub_chars, 0, true));
                        } else if let Some(r) = rule_with_string(&sub) {
                            logical_push(&mut out, r);
                        }
                    } else {
                        let arg_tok: String =
                            s[arg_off..(arg_off + arg_len).min(n)].iter().collect();
                        if ruleset {
                            if op_tok.eq_ignore_ascii_case("RULE-SET")
                                || op_tok.eq_ignore_ascii_case("DOMAIN-SET")
                            {
                                out.push(LArg::Str(arg_tok));
                            }
                        } else {
                            logical_push(
                                &mut out,
                                LogicalRule::init(&op_tok, vec![LArg::Str(arg_tok)]),
                            );
                        }
                    }
                }
                start = pos + 1;
                parens = saved_parens;
                depth = saved_depth;
            }
        } else if c == '(' {
            if depth == 0 {
                start = pos + 1;
            }
            parens += 1;
            depth += 1;
        }
        pos += 1;
    }
    out
}

/// `ruleWithString:` — `OP,args` → a rule, or None when the arg scan produced
/// nothing or `isAvailable` rejects it (a bare leaf arg like `x.com` scans
/// empty — logical leaves must come parenthesized or inside a group).
fn rule_with_string(s: &str) -> Option<LogicalRule> {
    let chars: Vec<char> = s.chars().collect();
    let comma = scan_operator(&chars)?;
    let op: String = chars[..comma].iter().collect();
    let args = scan_logical_args(&chars, comma + 1, false);
    if args.is_empty() {
        return None;
    }
    let r = LogicalRule::init(&op, args);
    r.is_available().then_some(r)
}

/// `ruleWithOperator:argument:` — the `logical-rules` blob path: scan the
/// argument string, then init + availability gate.
fn rule_with_operator(op: &str, arg: &str) -> Option<LogicalRule> {
    let chars: Vec<char> = arg.chars().collect();
    let args = scan_logical_args(&chars, 0, false);
    if args.is_empty() {
        return None;
    }
    let r = LogicalRule::init(op, args);
    r.is_available().then_some(r)
}

/// `ruleSetForUrl:`'s SYSTEM set — the built-in Apple-services list.
const RULE_SET_SYSTEM: &str = "USER-AGENT,*com.apple.mobileme.fmip1\nUSER-AGENT,*WeatherFoundation*\nUSER-AGENT,%E5%9C%B0%E5%9B%BE*\nUSER-AGENT,%E8%AE%BE%E7%BD%AE*\nUSER-AGENT,com.apple.geod*\nUSER-AGENT,com.apple.Maps\nUSER-AGENT,FindMyFriends*\nUSER-AGENT,FindMyiPhone*\nUSER-AGENT,FMDClient*\nUSER-AGENT,FMFD*\nUSER-AGENT,fmflocatord*\nUSER-AGENT,geod*\nUSER-AGENT,locationd*\nUSER-AGENT,Maps*\nDOMAIN,api.smoot.apple.com\nDOMAIN,captive.apple.com\nDOMAIN,configuration.apple.com\nDOMAIN,guzzoni.apple.com\nDOMAIN,smp-device-content.apple.com\nDOMAIN,xp.apple.com\nDOMAIN-SUFFIX,ess.apple.com\nDOMAIN-SUFFIX,push-apple.com.akadns.net\nDOMAIN-SUFFIX,push.apple.com\nDOMAIN,aod.itunes.apple.com\nDOMAIN,mesu.apple.com\nDOMAIN,api.smoot.apple.cn\nDOMAIN,gs-loc.apple.com\nDOMAIN,mvod.itunes.apple.com\nDOMAIN,streamingaudio.itunes.apple.com\nDOMAIN-SUFFIX,lcdn-locator.apple.com\nDOMAIN-SUFFIX,lcdn-registration.apple.com\nDOMAIN-SUFFIX,ls.apple.com\n";

/// `ruleSetForUrl:`'s LAN set — local plus RFC1918/CG-NAT prefixes.
const RULE_SET_LAN: &str = "DOMAIN-SUFFIX,local\nIP-CIDR,192.168.0.0/16\nIP-CIDR,10.0.0.0/8\nIP-CIDR,172.16.0.0/12\nIP-CIDR,127.0.0.0/8\nIP-CIDR,100.64.0.0/10\n";

/// `ruleSetForUrl:` — SYSTEM/LAN are built in; anything else reads the
/// manager dict (caller-supplied set text; absent reads as an empty string).
fn rule_set_for_url<'a>(name: &str, sets: &'a HashMap<String, String>) -> &'a str {
    if name.eq_ignore_ascii_case("SYSTEM") {
        RULE_SET_SYSTEM
    } else if name.eq_ignore_ascii_case("LAN") {
        RULE_SET_LAN
    } else {
        sets.get(name).map_or("", |s| s.as_str())
    }
}

/// The loaded rule set: every table `routingRuleOfDomain:ip:port:` consults,
/// compiled from `[Rule]`-syntax text into the structures the original keeps.
/// `DLWHostRecord` — one `[Host]`-section record. The low type nibble is the
/// record kind (`type & 0xCF`): 0 a literal-IP record, 1 a PTR/domain record
/// (`isPtr`), 2 a named-servers record (`isServer`), 3 a DNS script
/// (`isScript`). Bit 4 (`type >> 4 & 1`) is `isStar`, the `*.` wildcard mark.
/// For the text fold the kind derives from the value's shape the way the
/// config sync does: `server:`/`@` prefixes name upstreams, `script:` names a
/// script, parseable IPs fill `items`/`items6`, and anything else is a domain
/// record.
#[derive(Clone, Debug, Default)]
pub struct HostRecord {
    /// The record's value string — the `[Host]` right-hand side.
    pub value: String,
    /// `type` — kind in the low nibble, `isStar` at bit 4.
    pub rtype: u8,
    /// `items` — IPv4 answers, or the comma-item list of an IP record.
    pub items: Vec<String>,
    /// `items6` — IPv6 answers.
    pub items6: Vec<String>,
}

/// `DLWPolicyGroup` — one `[Proxy Group]` member: `name = type, items…,
/// k=v…`. `type` is the first comma component (`select` when absent); the
/// remaining components split into bare member names and `k=v` parameters.
#[derive(Clone, Debug, Default)]
pub struct PolicyGroup {
    /// The group name — the key the `policyGroups` dictionary stores under.
    pub name: String,
    /// `type` — `select`/`fallback`/`url-test`/`load-balance`/… The value is
    /// a lowercase `isEqualToString:` comparison result at parse, so the raw
    /// first component is kept verbatim here.
    pub ty: String,
    /// `items` — member proxy/policy names in declaration order.
    pub items: Vec<String>,
    /// `parameters` — the `k=v` components (`select`, `policy-select-name`,
    /// `url`, `interval`, …).
    pub parameters: HashMap<String, String>,
}

impl PolicyGroup {
    /// `-[DLWPolicyGroup isFallback]` — group type `fallback`.
    pub fn is_fallback(&self) -> bool {
        self.ty == "fallback"
    }

    /// `-[DLWPolicyGroup selectedItem]` — `parameters["policy-select-name"]`
    /// uppercased and used when it is itself an item (items are stored
    /// `uppercaseString` at `initWithName:value:`, so the membership check
    /// compares uppercase to uppercase); otherwise the first item. Without
    /// a selected name, `parameters["select"]` is an `intValue` index —
    /// missing/unparseable → 0 — and any index outside the item list falls
    /// back to the first item.
    pub fn selected_item(&self) -> Option<String> {
        if let Some(name) = self.parameters.get("policy-select-name") {
            let up = name.to_uppercase();
            if up.is_empty() || !self.items.iter().any(|item| *item == up) {
                return self.items.first().cloned();
            }
            return Some(up);
        }
        // `intValue` yields 0 on non-numeric text.
        let index = self
            .parameters
            .get("select")
            .and_then(|value| value.trim().parse::<usize>().ok())
            .unwrap_or(0);
        Some(
            self.items
                .get(index)
                .or_else(|| self.items.first())?
                .clone(),
        )
    }

    /// `-[DLWPolicyGroup selectedName]` — `parameters["policy-select-name"]`
    /// verbatim when non-empty (no uppercase, no membership check — unlike
    /// `selectedItem`); otherwise `parameters["select"]` as an `intValue`
    /// index into items, out-of-range falling back to the first item; an
    /// empty group answers `""`.
    pub fn selected_name(&self) -> String {
        if let Some(name) = self.parameters.get("policy-select-name") {
            if !name.is_empty() {
                return name.clone();
            }
        }
        let index = self
            .parameters
            .get("select")
            .and_then(|value| value.trim().parse::<usize>().ok())
            .unwrap_or(0);
        self.items
            .get(index)
            .or_else(|| self.items.first())
            .cloned()
            .unwrap_or_default()
    }

    /// `-[DLWPolicyGroup selectPolicy:]` — pick a member by name using
    /// `caseInsensitiveCompare`, record it under `policy-select-name`, and
    /// reset the tester. False when no item matches.
    pub fn select(&mut self, name: &str) -> bool {
        if name.is_empty() {
            return false;
        }
        let Some(item) = self
            .items
            .iter()
            .find(|item| item.eq_ignore_ascii_case(name))
            .cloned()
        else {
            return false;
        };
        self.parameters
            .insert("policy-select-name".to_string(), item);
        true
    }

    /// `-[DLWPolicyGroup isFallback]`/`isLoadBalance`/`isRandom` —
    /// lowercase type-string equality, verbatim per the binary.
    pub fn is_load_balance(&self) -> bool {
        self.ty == "load-balance"
    }

    pub fn is_random(&self) -> bool {
        self.ty == "random"
    }

    /// `-[DLWPolicyGroup speedTest]` — every type but `select` carries a
    /// tester.
    pub fn speed_test(&self) -> bool {
        self.ty != "select"
    }

    /// `-[DLWPolicyGroup policy]` — the member the group currently answers
    /// for `lookupMatchedPolicy:`: a `speedTest` group consults its tester's
    /// `lastPolicy`, which is `items[0]` for `fallback` and `selectedItem`
    /// otherwise until a test round lands a winner; `select` groups always
    /// answer `selectedItem`.
    pub fn policy(&self) -> Option<String> {
        if self.speed_test() && self.is_fallback() {
            self.items.first().cloned()
        } else {
            self.selected_item()
        }
    }

    /// `-[DLWPolicyGroup URL]` — `parameters["url"]`, but only an
    /// `http://`/`https://` value survives; anything else is the captive-
    /// portal probe `http://www.gstatic.com/generate_204`.
    pub fn url(&self) -> String {
        match self.parameters.get("url") {
            Some(u) if u.starts_with("http://") || u.starts_with("https://") => u.clone(),
            _ => "http://www.gstatic.com/generate_204".to_string(),
        }
    }

    /// `-[DLWPolicyGroup interval]` — `select` groups re-arm daily; every
    /// other type takes `parameters["interval"].intValue`, a missing or
    /// zero value meaning 600 s.
    pub fn interval(&self) -> u64 {
        if self.ty == "select" {
            return 86400;
        }
        self.parameters
            .get("interval")
            .and_then(|v| v.trim().parse::<u64>().ok())
            .filter(|v| *v > 0)
            .unwrap_or(600)
    }

    /// `-[DLWPolicyGroup timeout]` — `parameters["timeout"].intValue` or 5.
    pub fn timeout(&self) -> u64 {
        self.parameters
            .get("timeout")
            .and_then(|v| v.trim().parse::<u64>().ok())
            .filter(|v| *v > 0)
            .unwrap_or(5)
    }

    /// `-[DLWPolicyGroup tolerance]` — `parameters["tolerance"].intValue`
    /// or 100.
    pub fn tolerance(&self) -> u64 {
        self.parameters
            .get("tolerance")
            .and_then(|v| v.trim().parse::<u64>().ok())
            .unwrap_or(100)
    }

    /// `-[DLWPolicyGroup isUse]` — `parameters["use"] == "true"`.
    pub fn is_use(&self) -> bool {
        self.parameters.get("use").is_some_and(|v| v == "true")
    }

    /// `-[DLWPolicyGroup isHidden]` — `parameters["hidden"]` ∈ {1,true}.
    pub fn is_hidden(&self) -> bool {
        self.parameters
            .get("hidden")
            .is_some_and(|v| v == "1" || v == "true")
    }
}

/// `-[DLWPolicyFeedback fallback]`'s result — which arm ran.
#[derive(Debug, Clone, PartialEq, Eq)]
pub enum FeedbackOutcome {
    /// `supportsFallback` granted — the streak's first failure, log-only.
    Absorbed,
    /// The group's tester ring advanced to `item`.
    Rotated { group: String, item: String },
    /// No server to absorb and no group to rotate.
    Idle,
}

/// `-[DLWGroupTesterResult scoreForOnce]` — the url-test score:
/// `0.4·e^(tcp/−300)·100 + 0.4·e^(ttfb/−500)·100 + 0.2·e^(total/−800)·100`
/// over milliseconds, a sub-1 ms leg pinned to its divisor constant,
/// clamped to [0, 100].
pub fn group_score(tcp_ms: f64, ttfb_ms: f64) -> f64 {
    let total = tcp_ms + ttfb_ms;
    let t = if tcp_ms < 1.0 {
        -0.00333333333
    } else {
        tcp_ms / -300.0
    };
    let b = if ttfb_ms < 1.0 {
        -0.002
    } else {
        ttfb_ms / -500.0
    };
    let w = if total < 1.0 {
        -0.00125
    } else {
        total / -800.0
    };
    (t.exp() * 40.0 + b.exp() * 40.0 + w.exp() * 20.0).clamp(0.0, 100.0)
}

/// `DLWGroupTesterResult` — one finished `DLWTestStream` probe:
/// `initWithConnectTime:responseTime:` takes seconds and stores
/// milliseconds; `scoreForOnce` fills `score`.
#[derive(Clone, Debug, Default)]
pub struct TestResult {
    /// The probed server's display name — `title`.
    pub title: Option<String>,
    /// The probed server's stable id — `uuid`.
    pub uuid: Option<String>,
    /// `tcpTime` — ms spent establishing the tunnel connect.
    pub tcp_ms: f64,
    /// `ttfbTime` — ms from the first HEAD write to the first response byte.
    pub ttfb_ms: f64,
    /// `totalTime` — `tcp_ms + ttfb_ms`.
    pub total_ms: f64,
    /// `score` — the `scoreForOnce` weighted decay.
    pub score: f64,
}

impl TestResult {
    /// `initWithConnectTime:responseTime:` — seconds in, milliseconds stored.
    pub fn new(connect_secs: f64, response_secs: f64) -> Self {
        let tcp_ms = connect_secs * 1000.0;
        let ttfb_ms = response_secs * 1000.0;
        TestResult {
            tcp_ms,
            ttfb_ms,
            total_ms: tcp_ms + ttfb_ms,
            score: group_score(tcp_ms, ttfb_ms),
            ..TestResult::default()
        }
    }
}

/// `DLWGroupTester` — the live selection state behind a `speedTest` group's
/// `policy`/`policyWithHost:`. One instance per group; `items` is the tester's
/// own ring (`_resetPolicyGroup` reseeds it from the group, `_finishTesting`
/// prunes it), `times` the last round's `name → result` map.
#[derive(Debug, Default)]
pub struct GroupTester {
    /// `lastPolicy` — the incumbent answer.
    pub last_policy: Option<String>,
    /// `lastServerId` — the incumbent result's `uuid`.
    pub last_server_id: Option<String>,
    /// `lastActive` — wall-clock seconds of the last policy consult.
    pub last_active: f64,
    /// `policyIndex` — the load-balance round-robin cursor.
    pub policy_index: usize,
    /// `items` — the working ring; seeded from `group.items` on reset.
    pub items: Vec<String>,
    /// `cache` — `GCDLRUCache` host → policy stickiness for load-balance.
    pub host_cache: HashMap<String, String>,
    /// `times` — item name → last probe result.
    pub times: HashMap<String, TestResult>,
    /// `flags & 4` — a test round is in flight.
    pub testing: bool,
    /// `flags & 1` — closed.
    pub closed: bool,
    /// Set when `_resetPolicyGroup` would re-arm the probe round — the
    /// engine consumes and clears it (the binary dispatches async).
    pub needs_test: bool,
    /// xorshift64 state feeding the `random` group's `arc4random_uniform`.
    rng: u64,
}

impl GroupTester {
    /// `initWithPolicyGroup:` — items start as a copy of the group's.
    pub fn new(group: &PolicyGroup) -> Self {
        let now = std::time::SystemTime::now()
            .duration_since(std::time::UNIX_EPOCH)
            .map(|d| d.as_secs_f64())
            .unwrap_or(0.0);
        GroupTester {
            items: group.items.clone(),
            rng: (now.to_bits() ^ group.name.len() as u64).max(1),
            ..GroupTester::default()
        }
    }

    /// `-[DLWGroupTester _resetPolicyGroup]` — `items` reseeds from the
    /// group and `policyIndex` lands on the incumbent's position.
    pub fn reset_items(&mut self, group: &PolicyGroup) {
        self.items = group.items.clone();
        if let Some(last) = &self.last_policy {
            if let Some(index) = self.items.iter().position(|item| item == last) {
                self.policy_index = index;
            }
        }
    }

    /// `-[DLWGroupTester _lookupNextPolicy:]` — rotate: remove the current
    /// name from the ring and answer the new `firstObject`; an emptied ring
    /// clears `lastPolicy` and re-seeds through the policy consult. A lone
    /// non-fallback speedTest member re-arms a probe round.
    pub fn lookup_next_policy(&mut self, group: &PolicyGroup, current: &str) -> Option<String> {
        if !current.is_empty() {
            self.items.retain(|item| item != current);
        }
        if self.items.is_empty() {
            self.last_policy = None;
            return self.policy_with_host(group, None);
        }
        if !self.testing && self.items.len() == 1 && group.speed_test() && !group.is_fallback() {
            self.needs_test = true;
        }
        self.items.first().cloned()
    }

    /// `-[DLWGroupTester _lookupPolicyWithHost:]` — the consult behind both
    /// `policy` (host nil) and `policyWithHost:`. The destination host only
    /// steers `load-balance` (per-host sticky round-robin) and `random`
    /// (per-call uniform pick); every other type answers `lastPolicy`.
    pub fn policy_with_host(&mut self, group: &PolicyGroup, host: Option<&str>) -> Option<String> {
        if self.testing {
            // `flags & 4` — mid-round: non-fallback groups answer
            // `selectedName`, fallback keeps `lastPolicy`.
            return if group.is_fallback() {
                self.last_policy.clone()
            } else {
                Some(group.selected_name())
            };
        }
        let now = std::time::SystemTime::now()
            .duration_since(std::time::UNIX_EPOCH)
            .map(|d| d.as_secs_f64())
            .unwrap_or(0.0);
        if self.last_policy.is_some() {
            // Stale incumbent — `lastActive` passes `interval`: re-arm.
            if now - self.last_active > group.interval() as f64 {
                self.last_active = now;
                self.reset_items(group);
                self.needs_test = true;
            }
        } else {
            // First consult — `lastPolicy` seeds to `items[0]` for
            // `fallback`, `selectedItem` otherwise.
            self.last_active = now;
            self.last_policy = if group.is_fallback() {
                group.items.first().cloned()
            } else {
                group.selected_item()
            };
            self.reset_items(group);
            self.needs_test = true;
        }
        if group.speed_test() {
            self.needs_test = true;
        }
        if self.items.is_empty() {
            return self.last_policy.clone();
        }
        if group.is_load_balance() {
            let Some(host) = host else {
                return group.selected_item();
            };
            if self.policy_index >= self.items.len() {
                self.policy_index = 0;
            }
            let candidate = self.items[self.policy_index].clone();
            // `GCDLRUCache objectForKey:object:` — a get-or-INSERT: a miss
            // writes the default at the LRU head and returns it.
            let cached = match self.host_cache.get(host) {
                Some(hit) => hit.clone(),
                None => {
                    self.host_cache.insert(host.to_string(), candidate.clone());
                    candidate.clone()
                }
            };
            if cached == candidate || !self.items.contains(&cached) {
                // Fresh/stale entry: the candidate wins, the cursor
                // advances, a stale entry is overwritten.
                if cached != candidate {
                    self.host_cache.insert(host.to_string(), candidate.clone());
                }
                self.policy_index += 1;
                return Some(candidate);
            }
            // A still-member cached policy sticks without advancing.
            return Some(cached);
        }
        if group.is_random() {
            if host.is_none() {
                return group.selected_item();
            }
            // `arc4random_uniform(count)` — uniform over the live ring.
            self.rng ^= self.rng << 13;
            self.rng ^= self.rng >> 7;
            self.rng ^= self.rng << 17;
            return Some(self.items[(self.rng % self.items.len() as u64) as usize].clone());
        }
        self.last_policy.clone()
    }

    /// `-[DLWGroupTester _finishTesting]` — lands a finished probe round.
    /// `fallback`: `items` prunes to entries holding a result and
    /// `lastPolicy` is the first alive in declared order (none alive →
    /// `items[0]` or the incumbent). Other types: `items` sorts by score
    /// descending and the winner is gated by
    /// `_needsUpdatePolicyWithWinner:currentKey:` — a strictly better score
    /// whose `totalTime` differs from the incumbent's by more than
    /// `tolerance` ms (same `uuid`, equal non-empty `title`, or a missing
    /// incumbent all short-circuit).
    pub fn finish_testing(&mut self, group: &PolicyGroup) {
        self.testing = false;
        if group.is_fallback() {
            let mut first_alive = None;
            self.items.retain(|item| {
                let alive = self
                    .times
                    .get(item)
                    .or_else(|| self.times.get(&item.to_uppercase()))
                    .is_some();
                if alive && first_alive.is_none() {
                    first_alive = Some(item.clone());
                }
                alive
            });
            match first_alive {
                Some(name) => {
                    if let Some(result) = self
                        .times
                        .get(&name)
                        .or_else(|| self.times.get(&name.to_uppercase()))
                    {
                        self.last_server_id = result.uuid.clone();
                    }
                    self.last_policy = Some(name);
                }
                None => {
                    self.last_server_id = None;
                    if self.last_policy.is_none() {
                        self.last_policy = group.items.first().cloned();
                    }
                }
            }
            return;
        }
        // `_sortUrlTestResultItems` — score descending, no-result sinks.
        let score_of = |item: &String| {
            self.times
                .get(item)
                .or_else(|| self.times.get(&item.to_uppercase()))
                .map(|r| r.score)
                .unwrap_or(0.0)
        };
        self.items
            .sort_by(|a, b| score_of(b).total_cmp(&score_of(a)));
        let winner = self
            .items
            .first()
            .cloned()
            .or_else(|| group.selected_item());
        let Some(winner) = winner else {
            return;
        };
        let winner_result = self
            .times
            .get(&winner)
            .or_else(|| self.times.get(&winner.to_uppercase()));
        let incumbent = self.last_policy.as_ref().and_then(|key| {
            self.times
                .get(key)
                .or_else(|| self.times.get(&key.to_uppercase()))
        });
        let update = match (winner_result, self.last_policy.as_ref()) {
            (None, _) => false,
            // `currentKey` empty → update; a missing incumbent record →
            // update too.
            (Some(_), None) => true,
            (Some(w), Some(p)) if p.is_empty() => {
                let _ = w;
                true
            }
            (Some(w), Some(_)) => match incumbent {
                None => true,
                Some(i) => {
                    if w.uuid.is_some() && w.uuid == i.uuid {
                        false
                    } else if w.title.as_ref().is_some_and(|t| !t.is_empty()) && w.title == i.title
                    {
                        false
                    } else {
                        w.score > i.score
                            && (w.total_ms - i.total_ms).abs() > group.tolerance() as f64
                    }
                }
            },
        };
        if update {
            let result = winner_result.unwrap();
            self.last_server_id = result.uuid.clone();
            self.last_policy = Some(result.title.clone().unwrap_or(winner));
        }
    }
}

impl HostRecord {
    /// `initWithValue:type:` — a comma list or an `inet_pton`-parseable value
    /// fills the item arrays; everything else leaves them empty.
    pub fn new(value: &str, rtype: u8) -> HostRecord {
        let mut rec = HostRecord {
            value: value.to_string(),
            rtype,
            ..Default::default()
        };
        if (rtype & 0xCF) == 0 {
            if value.contains(',') {
                rec.parse_items();
            } else if value.parse::<std::net::Ipv4Addr>().is_ok() {
                rec.items = vec![value.to_string()];
            } else if value.parse::<std::net::Ipv6Addr>().is_ok() {
                rec.items6 = vec![value.to_string()];
            }
        } else if (rtype & 0xCF) == 1 && value.contains(',') {
            rec.parse_items();
        }
        rec
    }

    /// The `[Host]` text form of `initWithValue:type:` — kind inferred from
    /// the value: `server:`/`@` named upstreams (2), `script:` a script (3),
    /// an IP or comma-IP list a literal answer (0), anything else a domain
    /// record (1). The prefixes are consumed rather than stored — the
    /// `host` table rows the binary reads carry the bare value, which is what
    /// `servers`/`DNSScriptWithName:` and `queryValue` all consume. A leading
    /// `*.` on the left-hand name is `isStar`, set by the caller.
    pub fn from_host_value(value: &str) -> HostRecord {
        let v = value.trim();
        let (value, rtype) = if let Some(rest) = v.strip_prefix("server:") {
            (rest.to_string(), 2u8)
        } else if v == "@" {
            ("system".to_string(), 2)
        } else if let Some(rest) = v.strip_prefix("script:") {
            (rest.to_string(), 3)
        } else if v.parse::<std::net::IpAddr>().is_ok() || v.contains(',') {
            (v.to_string(), 0)
        } else {
            (v.to_string(), 1)
        };
        HostRecord::new(&value, rtype)
    }

    /// `parseItems` — the comma/space/tab item list, deduped in first-seen
    /// order like `parseServersWithValue:`'s `NSOrderedSet`.
    fn parse_items(&mut self) {
        let mut items = Vec::new();
        let mut items6 = Vec::new();
        for item in self.value.split([',', ' ', '\t']).filter(|s| !s.is_empty()) {
            if let Ok(ip) = item.parse::<std::net::IpAddr>() {
                let list = if ip.is_ipv4() {
                    &mut items
                } else {
                    &mut items6
                };
                if !list.iter().any(|s| s == item) {
                    list.push(item.to_string());
                }
            } else if !items.iter().any(|s| s == item) {
                items.push(item.to_string());
            }
        }
        self.items = items;
        self.items6 = items6;
    }

    /// `isIP` — `type & 0xCF == 0`.
    pub fn is_ip(&self) -> bool {
        self.rtype & 0xCF == 0
    }

    /// `isPtr` — `type & 0xCF == 1`.
    pub fn is_ptr(&self) -> bool {
        self.rtype & 0xCF == 1
    }

    /// `isServer` — `type & 0xCF == 2`.
    pub fn is_server(&self) -> bool {
        self.rtype & 0xCF == 2
    }

    /// `isScript` — `type & 0xCF == 3`.
    pub fn is_script(&self) -> bool {
        self.rtype & 0xCF == 3
    }

    /// `isStar` — `(type >> 4) & 1`, the `*.` wildcard mark.
    pub fn is_star(&self) -> bool {
        self.rtype & 0x10 != 0
    }

    /// `ipWithType:` — `items` for an A question, `items6` otherwise; a
    /// multi-item record answers one entry at random (`arc4random_uniform`).
    pub fn ip_with_type(&self, qtype: u16) -> Option<&str> {
        let list = if qtype == 1 {
            &self.items
        } else {
            &self.items6
        };
        if list.is_empty() {
            return None;
        }
        if list.len() == 1 {
            return list.first().map(String::as_str);
        }
        let mut b = [0u8; 4];
        let idx = match getrandom::fill(&mut b) {
            Ok(()) => (u32::from_be_bytes(b) as usize) % list.len(),
            Err(_) => 0,
        };
        Some(&list[idx])
    }

    /// `servers` — a server record's value split on `, \t` and deduped in
    /// first-seen order (`parseServersWithValue:`'s `NSOrderedSet`).
    pub fn servers(&self) -> Vec<String> {
        if !self.is_server() {
            return Vec::new();
        }
        let mut out = Vec::new();
        for item in self.value.split([',', ' ', '\t']).filter(|s| !s.is_empty()) {
            if !out.iter().any(|s| *s == item) {
                out.push(item.to_string());
            }
        }
        out
    }

    /// `hasAssignedDNSServers` — a non-empty `servers` list.
    pub fn has_assigned_dns_servers(&self) -> bool {
        !self.servers().is_empty()
    }

    /// `queryCacheKeyForHost:` — an assigned-servers record caches the
    /// substituted query under the *asked* name; everything else caches it
    /// under `queryValue` (the substitute itself).
    pub fn query_cache_key_for_host<'a>(&'a self, host: &'a str) -> &'a str {
        if self.has_assigned_dns_servers() {
            host
        } else {
            self.query_value()
        }
    }

    /// `queryValue` — `ptr`, else the first item, else `value`.
    pub fn query_value(&self) -> &str {
        self.items
            .first()
            .or_else(|| self.items6.first())
            .map(String::as_str)
            .unwrap_or(&self.value)
    }
}

pub struct Rules {
    /// DOMAIN and DOMAIN-SUFFIX rules — the compiled trie's stand-in.
    domains: SuffixTrie,
    /// DOMAIN-KEYWORD (`*kw*`) and DOMAIN-WILDCARD entries: (glob, value, name)
    /// in file order — the first pattern that matches is the only one tested
    /// against the running order.
    wildcards: Vec<(String, u64, Option<String>)>,
    v4: LongestPrefix<u32>,
    v6: LongestPrefix<u128>,
    /// `asns` dict: asn -> (value, policy name). Looked up only when an ASN
    /// MMDB maps the queried address — inert without one, matching a manager
    /// whose `asnMmdb` is nil.
    asns: HashMap<u32, Entry>,
    /// `geoips` dict: ISO country code -> (value, policy name). Same caveat.
    geoips: HashMap<String, Entry>,
    /// The ASN database — `[MMDB asn]` (`GeoLite2-ASN.mmdb`).
    asn_db: Option<Mmdb>,
    /// The country database — `[MMDB country]` (`GeoLite2-Country.mmdb`).
    geoip_db: Option<Mmdb>,
    /// Order bounds, tracked at parse time the way `parseAsns`/`parseGeoips`/
    /// `parseCidr` track `minAsnValue`/`minGeoipValue`/`minCidrValue`: a lookup
    /// tier is skipped outright when its lowest possible order can't beat the
    /// running result. `u32::MAX` reads as the original's 0xFFFFFFFF init.
    min_asn_order: u32,
    min_geoip_order: u32,
    /// `minCidrValue`/`maxCidrValue` — the user-agent tier reads them to decide
    /// whether a winning UA rule still needs a resolve (`flags|4`).
    min_cidr_order: u32,
    max_cidr_order: u32,
    /// `userAgents` — `[pattern, value]` pairs in rule order; consulted by
    /// `ruleOfUserAgent:host:` from the HTTP sniffing tier.
    user_agents: Vec<(String, Entry)>,
    /// `urlRewrites` — the `[URL Rewrite]` section compiled to `DLWRegexRule`s.
    url_rewrites: Vec<RegexRule>,
    /// `httpRewriteManager._parsedRules` — `[Header Rewrite]` /
    /// `[Body Rewrite]` / `[Map Local]` actions merged by pattern
    /// (`_ruleMap`); `lookupWithUrlString:` collects every match.
    pub http_rewrites: Vec<HttpRewrite>,
    /// `_ruleMap` — pattern → index into `http_rewrites` so the same
    /// pattern across sections merges its actions.
    rewrite_map: HashMap<String, usize>,
    /// `rewriteEnable` — `[General] rewrite-enable`, default true.
    rewrite_enable: bool,
    /// `alwaysRejectUrlRewrite` — `[General] always-reject-url-rewrite`,
    /// default false; a routing-mode config keeps `REJECT*` rewrites only
    /// when it is set.
    always_reject_url_rewrite: bool,
    /// `logicalRules` — the `logical-rules` triples compiled to
    /// `DLWLogicalRule` trees and sorted by `compareRule:` (ascending order).
    logical_rules: Vec<LogicalRule>,
    /// `dst-ports`.
    ports: PortMap,
    /// Re-packed FINAL (order 0xFFFF), see `setupTrieRule`.
    final_value: u64,
    /// 0 rules, 1 proxy-all, 2 direct-all.
    routing_type: u8,
    /// `dnsDirectFallbackProxy`: FINAL is vpn with byte1-hi 1.
    pub dns_direct_fallback_proxy: bool,
    /// `quicBlockingPolicy` — `[General] block-quic`: `all-proxy`->1,
    /// `all`->2, `always-allow`->3, anything else/absent->0.
    pub quic_blocking_policy: u8,
    /// `udpPolicyNotSupportedBehaviour` — `[General]
    /// udp-policy-not-supported-behaviour` uppercased, `DIRECT` when absent.
    pub udp_policy_not_supported: String,
    /// `udpWhitelist` — `[General] udp-whitelist`: an index set of ports a
    /// UDP packet may use; empty means every port is allowed
    /// (`allowUdpPort:`).
    pub udp_whitelist: Vec<(u32, u32)>,
    /// `skipHTTPHostPort` — `[General] skip-http-host-port`, default true.
    pub skip_http_host_port: bool,
    /// `excludeSimpleHostnames` — `[General] exclude-simple-hostnames`,
    /// default true.
    pub exclude_simple_hostnames: bool,
    /// `scriptingEnable` — `[General] scripting-enable`, default true.
    pub scripting_enable: bool,
    /// `hideVPNIcon` — `[General] hide-vpn-icon`, default false.
    pub hide_vpn_icon: bool,
    /// `allowDNSSvcb` — `[General] allow-dns-svcb`, default false: whether a
    /// SVCB/HTTPS question may run the packet-path tree at all.
    pub allow_dns_svcb: bool,
    /// `allowDNSAll` — `[General] allow-dns-all`, default **true** when the
    /// key is absent: whether a non-A/AAAA/PTR question for a non-local name
    /// may dispatch upstream.
    pub allow_dns_all: bool,
    /// `allowDNSProbe` — `[General] allow-dns-probe`, default false.
    pub allow_dns_probe: bool,
    /// `alwaysIPAddress` — `[General] always-ip-address`, default false: every
    /// name answered with a real upstream resolution instead of a fake one.
    pub always_ip_address: bool,
    /// `allowPrivateIp` — `[General] private-ip-answer`, default ON in the
    /// binary (`v15 == nil -> 1`): reserved upstream answers are accepted
    /// unless the key is present with a non-"true" value.
    pub allow_private_ip: bool,
    /// `icmpAutoReply` — `[General] icmp-auto-reply`, default ON in the
    /// binary (`v13 == nil -> 1`): every ICMP packet the demux routes to
    /// `DLWIcmpTunnel` is mangled into its reply locally. Off moves the same
    /// packets onto the raw-socket ping path (`sendPacket4:host:` /
    /// `sendPacket6:`), which this stack does not carry.
    pub icmp_auto_reply: bool,
    /// `hijackDnsSet` — the `[General] hijack-dns` rule list the UDP demux
    /// consults (`addRule:`): each entry is `address:port`, `*` wildcards the
    /// address and a stored port of `0` matches any port on that address.
    pub hijack_dns: crate::udp::HijackDns,
    /// `_stunResponseIp`/`_stunResponseIpv6` — the `[General] stun-response-ip`
    /// (v4) and `stun-response-ipv6` (v6) strings. Kept raw because the
    /// binary's fallback runs on key *presence*: `stun-response-ip` present
    /// but empty still wins over `stun-response-ip-if-reject`, and the
    /// consumer's `inet_addr`/`inet_pton` is what rejects an unusable value.
    pub stun_response_ip: Option<String>,
    pub stun_response_ip_if_reject: Option<String>,
    pub stun_response_ipv6: Option<String>,
    pub stun_response_ipv6_if_reject: Option<String>,
    /// `useLocalHostItemForProxy` — `[General] use-local-host-item-for-proxy`,
    /// default false: a proxy server's own hostname resolves through `[Host]`
    /// before DNS (`resolvePtrWithDomain:` — raw `type` 1 yields the record's
    /// `queryValue`, raw `type` 0 its `ptr`; anything else — wildcard hits
    /// included, `type|0x10` — stays DNS).
    pub use_local_host_item_for_proxy: bool,
    /// `alwaysRealIPTrie` — the `[General] always-real-ip` domain list.
    pub always_real_ip: Vec<String>,
    /// `lowPowerMode` — `[General] system-service-low-power`; absent ⇒ on,
    /// an explicit non-`true` value ⇒ off and the trie stays empty.
    pub low_power_mode: bool,
    /// `lowPowerSystemDomainTrie` — domain → class (1 ⇒ 1800s stale, 2 ⇒
    /// 21600s) consulted by `lowPowerDNSStaleTTLForDomain:`. Seeded with the
    /// two Apple push domains (class 2) and the 21 `lowPowerSystemRules`
    /// names (class 1); `[General] low-power-system-domains` appends at 1.
    pub low_power_domains: Vec<(String, u8)>,
    /// `isDNSDirectSystem` — `[General] dns-direct-system`, default false:
    /// a domain-direct packet-path dispatch falls to `"system"` when no
    /// direct pool exists.
    pub dns_direct_system: bool,
    /// `isIPv6Enable` — `[General] ipv6`, default false: the `ipv6` opt-in
    /// narrows `supportsIPv6` to the path's own claim instead of
    /// `!supportsIPv4`.
    pub is_ipv6_enable: bool,
    /// `allowIPv6Only` — `[General] ipv6-only-if-no-ipv4-dns`, default false:
    /// a v6-capable path with no IPv4 resolver reports `supportsIPv4 = 0`.
    pub allow_ipv6_only: bool,
    /// `hostTrie` — the `[Host]` section's records keyed by domain.
    pub hosts: HashMap<String, HostRecord>,
    /// `policyGroups` — the `[Proxy Group]` section keyed by group name.
    /// Membership and selection live here.
    pub policy_groups: HashMap<String, PolicyGroup>,
    /// `DLWPolicyGroup tester` — the `DLWGroupTester` per `speedTest`
    /// group, keyed by group name and lazily created at the first policy
    /// consult. The probe engine lands results through
    /// `GroupTester::finish_testing`.
    pub testers: Mutex<HashMap<String, GroupTester>>,
    /// The `dispatch_async` the consult fires when a `speedTest` group
    /// re-arms — the probe engine registers the receiving end at startup;
    /// `None` keeps the flag set without notifying (tests, no engine).
    pub tester_notify: Mutex<Option<std::sync::mpsc::Sender<String>>>,
    /// `close-if-proxy-chain-missing` — `[General]` switch consulted by
    /// `shouldCloseOnChainMissing`: a proxy whose `chain` name resolves to
    /// nothing closes at connect time instead of running direct.
    pub close_if_proxy_chain_missing: bool,
    /// `proxyTestUrl` — `[General] proxy-test-url`, empty when absent
    /// (`stru_100735290`). `_doNextTesting` substitutes it when the group's
    /// `URL` resolves hostless, ahead of the group-manager URL.
    pub proxy_test_url: String,
    /// `proxyTestUdp` — `[General] proxy-test-udp`, stored verbatim like
    /// the binary's ivar; nothing in the binary reads it back.
    pub proxy_test_udp: String,
    /// `tunIncludedRoutes` — `[General] tun-included-routes`, the array a
    /// consumer installs as the tunnel's included routes.
    pub tun_included_routes: Vec<String>,
    /// `tunExcludedRoutes` — `[General] tun-excluded-routes` unioned with
    /// `bypass-tun` (the binary reads both keys into one set).
    pub tun_excluded_routes: Vec<String>,
    /// `exceptionDomainList` — `[General] skip-proxy`, the proxy-bypass
    /// domain list.
    pub exception_domains: Vec<String>,
    /// `_compatibilityMode` — `[General] compatibility-mode`, `intValue`
    /// with 0 when absent. `setupIPSettings` reads 5 as "no default route".
    pub compatibility_mode: u64,
    /// `_IPv6VIF` — `[General] ipv6-vif`, verbatim string, `"auto"` when
    /// absent or empty. `setupIPSettings` skips IPv6 settings on `"off"`.
    pub ipv6_vif: String,
    /// `_httpHostsTrie` — `[General] force-http-engine-hosts`, built by
    /// `-[DLWRuleManager parseHttpHosts:]` at parse time. Absent/empty
    /// leaves the trie nil; `startWithDomain:` consults it for
    /// `matchType` 3.
    pub http_hosts: Option<crate::tcp_sniff::DomainTrie>,
    /// Whether any non-FINAL rule exists — the signal `setupTrieRule` checks
    /// before deriving a routing type.
    any_rule: bool,
}

impl Rules {
    /// An empty manager: `routingType` 0 and FINAL,DIRECT.
    pub fn empty() -> Rules {
        Rules::default()
    }

    /// `_stunResponseIp` after `parseGeneral`'s fallback and the consumer's
    /// `inet_addr`: `stun-response-ip` wins on key presence alone — a present
    /// but empty/unparseable primary answers `None`, it does not fall back to
    /// `stun-response-ip-if-reject`.
    pub fn stun_response_v4(&self) -> Option<Ipv4Addr> {
        self.stun_response_ip
            .as_deref()
            .or(self.stun_response_ip_if_reject.as_deref())
            .and_then(|s| s.parse().ok())
    }

    /// `_stunResponseIpv6` — the v6 pair under the same presence rule.
    pub fn stun_response_v6(&self) -> Option<Ipv6Addr> {
        self.stun_response_ipv6
            .as_deref()
            .or(self.stun_response_ipv6_if_reject.as_deref())
            .and_then(|s| s.parse().ok())
    }

    /// `-[DLWRuleManager lookupMatchedPolicy:group:]` — chase a policy name
    /// through the group table, depth-capped at 5. `TAILSCALE` answers
    /// itself immediately. Returns the terminal name plus the last group
    /// the path went through (the out-param the original fills).
    pub fn resolve_policy<'a>(&'a self, name: &str) -> (String, Option<&'a PolicyGroup>) {
        self.resolve_policy_with_host(name, None)
    }

    /// `-[DLWRuleManager proxyNameAtIndex:host:group:]` — the same chase
    /// with the destination host flowing into `policyWithHost:`: a
    /// `load-balance` group answers its per-host sticky round-robin and a
    /// `random` group its per-call uniform pick; hostless calls take the
    /// `policy` path (both answer `selectedItem` for those types).
    pub fn resolve_policy_with_host<'a>(
        &'a self,
        name: &str,
        host: Option<&str>,
    ) -> (String, Option<&'a PolicyGroup>) {
        if name == "TAILSCALE" {
            return (name.to_string(), None);
        }
        let mut terminal = name.to_string();
        let mut last_group = None;
        for _ in 0..5 {
            let Some(group) = self.policy_groups.get(terminal.as_str()) else {
                break;
            };
            last_group = Some(group);
            // `-[DLWPolicyGroup policy]`/`policyWithHost:` — a speedTest
            // group's tester consult, `selectedItem` for `select`.
            let item = if group.speed_test() {
                let mut testers = self.testers.lock().unwrap();
                let tester = testers
                    .entry(group.name.clone())
                    .or_insert_with(|| GroupTester::new(group));
                let item = tester.policy_with_host(group, host);
                // The binary dispatches `_startTestStream` on the tester's
                // queue — here the engine consumes the raised flag.
                if tester.needs_test && !tester.testing {
                    if let Some(tx) = self.tester_notify.lock().unwrap().as_ref() {
                        let _ = tx.send(group.name.clone());
                    }
                }
                item
            } else {
                group.selected_item()
            };
            match item {
                Some(item) => terminal = item,
                // A group with nothing selectable answers the *input* name.
                None => return (name.to_string(), last_group),
            }
        }
        (terminal, last_group)
    }

    /// `-[DLWPolicyFeedback fallback]` (0x1000a1210) — a connection
    /// failure event. With a bound `server` the node's own absorb gate
    /// runs first: `supportsFallback` grants the streak's first failure
    /// (log-only in the binary) and later ones fall through. The group
    /// arm then fires `[DLWPolicyGroup next]` — but only when the group
    /// `isFallback`; `next` lands on `-[DLWGroupTester _next]` =
    /// `lastPolicy = _lookupNextPolicy:(lastPolicy)`, and
    /// `reloadRouting` is implicit since testers are consulted per flow.
    /// Every other `DLWPolicyGroup` kind, and `DLWGroup` objects
    /// (`fallbackWithGroup:` switches the *running* server — no such
    /// surface exists here), yield `Idle`.
    pub fn policy_fallback(
        &self,
        server: Option<&crate::backend::Server>,
        group_name: Option<&str>,
    ) -> FeedbackOutcome {
        if let Some(srv) = server {
            if srv.supports_fallback() {
                return FeedbackOutcome::Absorbed;
            }
        }
        let Some(group) = group_name.and_then(|n| self.policy_groups.get(n)) else {
            return FeedbackOutcome::Idle;
        };
        // `-[DLWPolicyFeedback fallback]` — the tester-ring `next` only
        // fires for `isFallback` groups; other policy-group kinds fall to
        // the `DLWGroup`/`fallbackWithGroup:` arm (switching the running
        // server — no such surface here).
        if !group.is_fallback() {
            return FeedbackOutcome::Idle;
        }
        let mut testers = self.testers.lock().unwrap();
        let tester = testers
            .entry(group.name.clone())
            .or_insert_with(|| GroupTester::new(group));
        // `-[DLWGroupTester next]` is gated on `flags & 1` — the closed/
        // cleanup mark — not on a live probe round (`flags & 4`).
        if tester.closed {
            return FeedbackOutcome::Idle;
        }
        let current = tester.last_policy.clone().unwrap_or_default();
        let next = tester.lookup_next_policy(group, &current);
        tester.last_policy = next.clone();
        match next {
            Some(item) => FeedbackOutcome::Rotated {
                group: group.name.clone(),
                item,
            },
            None => FeedbackOutcome::Idle,
        }
    }

    /// `-[DLWPolicyFeedback success]` — `setFails:0` on the bound node;
    /// the binary also bumps `DLWNetworkUsage` (no such surface here).
    pub fn policy_success(&self, server: &crate::backend::Server) {
        server.set_fails(0);
    }

    /// `resolvePtrWithDomain:` — the dial-path consult behind
    /// `[General] use-local-host-item-for-proxy`: the raw record `type`
    /// decides — `1` (a domain record) yields `queryValue`, `0` (an IP
    /// record) `ptr`, which is a random item or the value. Every other type —
    /// `server:`/`script:` records and wildcard hits carrying `type|0x10` —
    /// returns nil and the dial resolves through DNS.
    pub fn resolve_ptr(&self, domain: &str) -> Option<&str> {
        if !self.use_local_host_item_for_proxy {
            return None;
        }
        let rec = self.host_record(domain)?;
        match rec.rtype {
            1 => Some(rec.query_value()),
            0 => Some(rec.ip_with_type(1).unwrap_or_else(|| rec.query_value())),
            _ => None,
        }
    }

    /// `-[DLWHTTPRewriteManager addAction:]` — merge by pattern
    /// (`_ruleMap`); the rule itself compiles with NSRegularExpression
    /// options 1 (caseless). A bad pattern logs and drops the line —
    /// `parseHTTPRewrites`' block keeps going on nil.
    fn add_http_rewrite(&mut self, pattern: &str, action: RewriteAction) -> Result<(), String> {
        match self.rewrite_map.get(pattern) {
            Some(&i) => self.http_rewrites[i].actions.push(action),
            None => {
                let re = regex::RegexBuilder::new(pattern)
                    .case_insensitive(true)
                    .build()
                    .map_err(|e| format!("http rewrite pattern {pattern:?}: {e}"))?;
                self.rewrite_map
                    .insert(pattern.to_string(), self.http_rewrites.len());
                self.http_rewrites.push(HttpRewrite {
                    re,
                    actions: vec![action],
                });
            }
        }
        Ok(())
    }

    /// `lookupWithUrlString:` — every rule whose pattern matches, in
    /// insertion order (`parsedRules` enumerates in `addRule:` order).
    pub fn rewrite_rules_matching<'a>(
        &'a self,
        url: &'a str,
    ) -> impl Iterator<Item = &'a HttpRewrite> + 'a {
        self.http_reviews_iter(url)
    }

    /// `scriptRequestWithBlock:`'s request gate for one url —
    /// `isRequestScriptEnabled` without the script leg: any matched rule
    /// that is request-enabled (header/mock/body action). Body-required
    /// means the original buffers the whole request first.
    pub fn rewrite_request_gate(&self, url: &str) -> (bool, bool) {
        let mut enabled = false;
        let mut body = false;
        for r in self.http_reviews_iter(url) {
            enabled |= r.request_enabled();
            body |= r.request_body_required();
        }
        (enabled, body)
    }

    /// The response-side gate — `isResponseEnabled`/`isResponseBodyRequired`
    /// over the matched rules. Body-required means the original buffers the
    /// whole response through `DLWHTTPMessage` before rewriting.
    pub fn rewrite_response_gate(&self, url: &str) -> (bool, bool) {
        let mut enabled = false;
        let mut body = false;
        for r in self.http_reviews_iter(url) {
            enabled |= r.response_enabled();
            body |= r.response_body_required();
        }
        (enabled, body)
    }

    fn http_reviews_iter<'a>(&'a self, url: &'a str) -> impl Iterator<Item = &'a HttpRewrite> + 'a {
        self.http_rewrites.iter().filter(move |r| r.matches(url))
    }

    /// `setupMmdb`/`mmdbWithName:` — the two databases are looked up by their
    /// fixed names in the directory the rules came from (`GeoLite2-Country`
    /// binds the country tier, `GeoLite2-ASN` the ASN tier; a missing or
    /// unreadable file leaves its tier inert, exactly like a nil `mmdb`).
    pub fn load_mmdb_dir(&mut self, dir: &std::path::Path) {
        if let Ok(r) = Mmdb::open_readfile(dir.join("GeoLite2-Country.mmdb")) {
            self.geoip_db = Some(r);
        }
        if let Ok(r) = Mmdb::open_readfile(dir.join("GeoLite2-ASN.mmdb")) {
            self.asn_db = Some(r);
        }
    }

    /// `updateMmdb:` equivalents — bind one database by an explicit path.
    pub fn set_geoip_mmdb(&mut self, path: &std::path::Path) -> Result<(), String> {
        self.geoip_db =
            Some(Mmdb::open_readfile(path).map_err(|e| format!("{}: {e}", path.display()))?);
        Ok(())
    }

    /// Same for the ASN tier.
    pub fn set_asn_mmdb(&mut self, path: &std::path::Path) -> Result<(), String> {
        self.asn_db =
            Some(Mmdb::open_readfile(path).map_err(|e| format!("{}: {e}", path.display()))?);
        Ok(())
    }

    /// `ruleOfDomain:` — the domain path alone.
    pub fn rule_of_domain(&self, name: &str) -> Decision {
        // `.local` / `.local.` is built in before any table is consulted.
        if name.ends_with(".local") || name.ends_with(".local.") {
            let mut d = Decision::new(LOCAL_VALUE);
            d.query = Some("local".into());
            return d;
        }
        let (mut value, mut query, mut pname) = match self.domains.lookup(name) {
            Some((v, key, n)) => (v, Some(key), n),
            None => (self.final_value, None, None),
        };
        // The wildcard pass: first glob that matches decides — it overrides
        // only when its order beats the running value, and the scan stops
        // there either way.
        for (pat, wv, wn) in &self.wildcards {
            if glob_match(pat.as_bytes(), name.as_bytes()) {
                if order_of(*wv) < order_of(value) {
                    value = *wv;
                    query = Some(pat.clone());
                    pname = wn.clone();
                }
                break;
            }
        }
        let mut d = Decision::new(value);
        if query.is_some() {
            // A trie hit or a wildcard override — a real rule produced the
            // value, so the prematch flag rides on it.
            d.value |= V_PREMATCH;
        }
        d.flags |= F_DOMAIN;
        d.query = query;
        d.name = pname;
        d
    }

    /// `ruleOfHost:resolved:` — IP literal through CIDR/ASN/GeoIP, anything
    /// else through the domain path.
    pub fn rule_of_host(&self, host: &str, resolved: bool) -> Decision {
        let final_marked = resolve_subtype(self.final_value) == RESOLVE_MARKED;
        if host.is_empty() {
            return Decision::new(stamp_final(self.final_value));
        }
        if resolved && final_marked {
            let mut d = Decision::new(stamp_final(self.final_value));
            d.query = Some(host.to_string());
            return d;
        }
        let ip: IpAddr = match host.parse() {
            Ok(ip) => ip,
            Err(_) => return self.rule_of_domain(host),
        };
        // The running state the original keeps: the winning value so far (the
        // FINAL's when nothing has matched yet), its order (0xFFFF = unset),
        // whether a real rule produced it, and the query the result reports.
        let mut value = self.final_value;
        let mut order = u16::MAX;
        let mut matched = false;
        let mut query: Option<String> = Some(host.to_string());
        let mut pname: Option<String> = None;
        let mut prefix_len: u8 = 0;
        let hit = match ip {
            IpAddr::V4(a) => self.v4.lookup(u32::from(a), mask4),
            IpAddr::V6(a) => self.v6.lookup(u128::from(a), mask6),
        };
        if let Some((v, n, len)) = hit {
            // A resolve-gated CIDR rule does not fire when the address was
            // already resolved — it had its chance at the name.
            if !(resolved && resolve_subtype(v) == RESOLVE_MARKED) {
                value = v;
                order = order_of(v);
                pname = n;
                prefix_len = len;
                matched = true;
            }
        }
        // ASN: the `asns` dict keyed by the MMDB's autonomous_system_number.
        // The lookup runs only when the smallest order in the table can still
        // beat the running one (`minAsnValue >= order` skips it), and a hit
        // wins only when it strictly outranks — or nothing matched before.
        if let Some(db) = &self.asn_db {
            if !self.asns.is_empty() && self.min_asn_order < order as u32 {
                if let Some(asn) = lookup_asn(db, ip) {
                    if let Some(e) = self.asns.get(&asn) {
                        if !(resolved && resolve_subtype(e.value) == RESOLVE_MARKED)
                            && (!matched || order_of(e.value) < order)
                        {
                            // `cidr` keeps the trie match's prefix length —
                            // the original never resets it on an ASN win.
                            value = e.value;
                            order = order_of(e.value);
                            pname = e.name.clone();
                            query = Some(asn.to_string());
                            matched = true;
                        }
                    }
                }
            }
        }
        // GeoIP: the `geoips` dict keyed by country.iso_code. Unlike ASN it
        // never competes on order — it fills in only when nothing matched.
        if let Some(db) = &self.geoip_db {
            if !self.geoips.is_empty() && self.min_geoip_order < order as u32 {
                // A miss reads "--" and is still looked up — a `GEOIP,--,x`
                // rule would match it, which the original's dict does too.
                let code = lookup_country(db, ip);
                if let Some(e) = self.geoips.get(code.as_str()) {
                    if !(resolved && resolve_subtype(e.value) == RESOLVE_MARKED) && !matched {
                        value = e.value;
                        pname = e.name.clone();
                        query = Some(code);
                    }
                }
            }
        }
        let mut d = Decision::new(stamp_ip_path(value));
        if matched {
            d.value |= V_PREMATCH;
        }
        d.query = query;
        d.name = pname;
        d.cidr = prefix_len as u16;
        d
    }

    /// `ruleOfDstPort:last:` — a dst-port rule overrides a non-routing
    /// decision whose order is >= its own.
    pub fn rule_of_dst_port(&self, port: u16, last: Decision) -> Decision {
        if last.is_routing_rule() {
            return last;
        }
        match self.ports.value_of_port(port) {
            Some((v, n)) if last.order() >= order_of(v) => {
                let mut d = Decision::new(v);
                d.cidr = port;
                d.name = n;
                d
            }
            _ => last,
        }
    }

    /// `ruleOfUserAgent:` — first glob hit on the UA string wins; no hit
    /// falls to FINAL with the UA as the query.
    pub fn rule_of_user_agent(&self, ua: &str) -> Decision {
        for (pat, e) in &self.user_agents {
            if glob_match(pat.as_bytes(), ua.as_bytes()) {
                let mut d = Decision::new(e.value);
                d.query = Some(pat.clone());
                d.name = e.name.clone();
                return d;
            }
        }
        let mut d = Decision::new(self.final_value);
        d.query = Some(ua.to_string());
        d
    }

    /// `ruleOfUserAgent:host:` — the header tier's consult: the host goes
    /// through `ruleOfHost:` and, unless the host result already outranks
    /// the whole `user-agents` table, the UA glob gets its say.
    pub fn rule_of_user_agent_host(&self, ua: &str, host: &str) -> Decision {
        let h = self.rule_of_host(host, false);
        if !ua.is_empty() && !self.user_agents.is_empty() {
            // A non-final host result with an order below the table's first
            // entry wins outright — the UA tier is not even consulted.
            if !h.is_final_rule() && h.order() < order_of(self.user_agents[0].1.value) {
                return h;
            }
            let u = self.rule_of_user_agent(ua);
            if !u.is_final_rule() && (h.is_final_rule() || h.order() == 0 || u.order() < h.order())
            {
                let mut r = u;
                // `flags|4`: the host result came from the domain path and a
                // CIDR rule sits ahead of the UA rule, so resolving the name
                // could still change the answer — mark it for a re-query.
                if h.flags & F_DOMAIN != 0 && self.min_cidr_order < r.order() as u32 {
                    r.flags |= F_NEEDS_RESOLVE;
                }
                return r;
            }
        }
        h
    }

    /// `routingRuleOfUserAgent:host:` — routing mode answers directly.
    pub fn routing_rule_of_user_agent_host(&self, ua: &str, host: &str) -> Decision {
        if self.routing_type == 1 || self.routing_type == 2 {
            return self.routing_result();
        }
        self.rule_of_user_agent_host(ua, host)
    }

    /// `ruleOfUrl:routingResult:` — the url-rewrite tier. Returns the passed
    /// `routing` decision unchanged when the tier doesn't fire (rewrite
    /// disabled, empty table, url without a `xxxx://` shape, no match) —
    /// the original returns nil and the caller substitutes it.
    pub fn rule_of_url(&self, url: &str, routing: Option<Decision>) -> Option<Decision> {
        if !self.rewrite_enable
            || self.url_rewrites.is_empty()
            || url.len() <= 7
            || url.as_bytes()[6] != b'/'
        {
            return routing;
        }
        for rr in &self.url_rewrites {
            if let Some(rewritten) = rr.replace_matches(url) {
                let ty: u64 = if rr.is_url_regex { 0xA } else { 0xB };
                let mut d = match rr.policy.as_str() {
                    // 302/307: byte1-high 1 (isRedirect) + direct.
                    "302" | "307" => Decision::new(ty | V_DIRECT | (1 << 12)),
                    // HEADER: byte1-high 2 (isHeader); carries `routing`.
                    "HEADER" => Decision::new(ty | (2 << 12)),
                    // Anything else resolves through `lookupMatchedPolicy:`
                    // — with no policy groups loaded the name passes through.
                    _ => {
                        let name = rr.policy.as_str();
                        let mut d = Decision::new(if name == "DIRECT" {
                            ty | V_DIRECT
                        } else if name == "TAILSCALE" {
                            ty | V_VPN | 0x4_0000_0000
                        } else if name == "REJECT" {
                            ty | V_REJECT
                        } else if name.starts_with("REJECT-") {
                            ty | V_REJECT | (reject_option(name) << 8)
                        } else {
                            // A named policy: vpn bit + the 0x3F server
                            // index sentinel the original packs.
                            ty | V_VPN | 0x3F00
                        });
                        d.name = Some(name.to_string());
                        d
                    }
                };
                // `[v9 setUrl:v18]` — nil for a non-rewrite match, the
                // substituted string (possibly empty) for a rewrite.
                d.url = rewritten;
                if rr.policy == "HEADER" {
                    d.result = routing.map(Box::new);
                }
                return Some(d);
            }
        }
        routing
    }

    /// `ruleOfUrl:` — the nil-wrapper: a tier that didn't fire answers FINAL
    /// with the url as the query.
    pub fn rule_of_url_fallback(&self, url: &str) -> Decision {
        match self.rule_of_url(url, None) {
            Some(d) => d,
            None => {
                let mut d = Decision::new(self.final_value);
                d.query = Some(url.to_string());
                d
            }
        }
    }

    /// `ruleOfUrl:userAgent:host:` — a HEADER rewrite wraps the
    /// `ruleOfUserAgent:host:` answer; any other url match stands alone.
    pub fn rule_of_url_user_agent_host(&self, url: &str, ua: &str, host: &str) -> Decision {
        if self.routing_type == 1 || self.routing_type == 2 {
            return self.routing_rule_of_url(url);
        }
        match self.rule_of_url(url, None) {
            None => self.rule_of_user_agent_host(ua, host),
            Some(mut d) => {
                if d.is_header() {
                    d.result = Some(Box::new(self.rule_of_user_agent_host(ua, host)));
                }
                d
            }
        }
    }

    /// `ruleOfUrl:userAgent:host:port:` — then the dst-port map may override.
    pub fn rule_of_url_user_agent_host_port(
        &self,
        url: &str,
        ua: &str,
        host: &str,
        port: u16,
    ) -> Decision {
        let d = self.rule_of_url_user_agent_host(url, ua, host);
        if !self.ports.ranges.is_empty() {
            self.rule_of_dst_port(port, d)
        } else {
            d
        }
    }

    /// `routingRuleOfUrl:` — the routing-mode entry: a HEADER rewrite wraps
    /// the routing result instead.
    pub fn routing_rule_of_url(&self, url: &str) -> Decision {
        match self.rule_of_url(url, None) {
            Some(mut d) => {
                if d.is_header() {
                    d.result = Some(Box::new(self.routing_result()));
                }
                d
            }
            None => self.routing_result(),
        }
    }

    /// `routingRuleOfDomain:ip:port:` — the composed decision the UDP path
    /// asks for: routing mode short-circuits; IP and domain results compete on
    /// order; the dst-port map gets the last word.
    pub fn routing_rule_of_domain_ip_port(
        &self,
        domain: Option<&str>,
        ip: Option<&str>,
        port: u16,
    ) -> Decision {
        if self.routing_type == 1 || self.routing_type == 2 {
            return self.routing_result();
        }
        let has_ip = ip.map_or(false, |s| !s.is_empty());
        let has_domain = domain.map_or(false, |s| !s.is_empty());
        let mut current = if has_ip {
            let mut r = self.rule_of_host(ip.unwrap_or(""), false);
            if has_domain {
                let d = self.rule_of_domain(domain.unwrap_or(""));
                if d.order() < r.order() {
                    r = d;
                }
            }
            r
        } else {
            self.rule_of_domain(domain.unwrap_or(""))
        };
        if !self.ports.ranges.is_empty() {
            current = self.rule_of_dst_port(port, current);
        }
        current
    }

    /// `routingRuleOfHost:port:` — the TCP path's composed decision.
    pub fn routing_rule_of_host_port(&self, host: &str, port: u16) -> Decision {
        if self.routing_type == 1 || self.routing_type == 2 {
            return self.routing_result();
        }
        let mut d = self.rule_of_host(host, false);
        if !self.ports.ranges.is_empty() {
            d = self.rule_of_dst_port(port, d);
        }
        d
    }

    /// `routingRuleOfIp:resolved:port:` — the question asked again after a
    /// `needsResolve` answer sent the meta layer off to resolve the name.
    pub fn routing_rule_of_ip_resolved_port(
        &self,
        ip: &str,
        resolved: bool,
        port: u16,
    ) -> Decision {
        if self.routing_type == 1 || self.routing_type == 2 {
            return self.routing_result();
        }
        let mut d = self.rule_of_host(ip, resolved);
        if !self.ports.ranges.is_empty() {
            d = self.rule_of_dst_port(port, d);
        }
        d
    }

    /// `ruleOfFinal`.
    pub fn rule_of_final(&self) -> Decision {
        if self.routing_type == 1 || self.routing_type == 2 {
            return self.routing_result();
        }
        Decision::new(self.final_value)
    }

    /// `newRoutingResult`: value 29 for type 1, 77 for type 2.
    fn routing_result(&self) -> Decision {
        Decision::new(if self.routing_type == 1 {
            ROUTING_PROXY
        } else {
            ROUTING_DIRECT
        })
    }

    /// `maybeVpnWithHost:`'s flag layer, minus the server table: a vpn
    /// decision whose policy name resolved to a backend stays vpn; a name
    /// nothing claimed shadows to direct — or to reject when the name itself
    /// began with `REJECT`.
    pub fn settle(&self, d: &mut Decision, bound: bool) {
        // `maybeVpnWithHost:` — a chained result settles on its own; the
        // outer wrapper keeps its rewrite shape untouched.
        if let Some(inner) = d.result.as_deref_mut() {
            self.settle(inner, bound);
            return;
        }
        if d.flags & F_OVERRIDE == 0 && d.is_vpn() {
            d.flags |= F_OVERRIDE;
            if bound {
                d.flags |= F_SERVER_BOUND;
            } else if d.name.as_deref().map_or(false, |n| n.starts_with("REJECT")) {
                d.flags |= F_NO_SERVER_REJECT;
            } else {
                d.flags |= F_NO_SERVER_DIRECT;
            }
        }
    }

    /// `maybeVpnWithHost:name:` with the `serverWithName:group:` lookup
    /// folded in: a tailscale answer is rewritten to the TAILSCALE marker,
    /// a resolvable policy binds its server into the decision, and a name
    /// nothing claimed shadows the way `settle`'s flag arms do.
    pub fn settle_server(&self, d: &mut Decision, server: Option<crate::backend::Server>) {
        self.settle_server_with_group(
            d,
            server.map(|s| crate::backend::BoundAnswer {
                server: Some(s),
                group: None,
                name: None,
            }),
        );
    }

    /// The `group` out-param arm of `settle_server` — `serverWithName:
    /// group:` reports the group the bind chased through and the terminal
    /// name `proxyNameWithResult:` resolved, both stored on the result
    /// even when the terminal answers `DIRECT`/`REJECT` and no server
    /// comes back (`flags|=0x10`/`0x20` then, no `0x40`).
    pub fn settle_server_with_group(
        &self,
        d: &mut Decision,
        bound: Option<crate::backend::BoundAnswer>,
    ) {
        // `maybeVpnWithHost:name:` — the chained result settles, not the
        // wrapper carrying it.
        if let Some(inner) = d.result.as_deref_mut() {
            self.settle_server_with_group(inner, bound);
            return;
        }
        if !d.vpn_pending() {
            return;
        }
        d.flags |= F_OVERRIDE;
        if d.is_tailscale() {
            d.name = Some("TAILSCALE".to_string());
            d.server = None;
            d.group = None;
            d.flags |= F_TAILSCALE;
            return;
        }
        let (server, group, name) = match bound {
            Some(ans) => (ans.server, ans.group, ans.name),
            None => (None, None, None),
        };
        // `self->_name = proxyNameWithResult:`'s terminal — only when the
        // chase produced one.
        if name.is_some() {
            d.name = name;
        }
        d.server = server;
        d.group = group;
        if d.server.is_some() {
            d.flags |= F_SERVER_BOUND;
        } else if d.name.as_deref().map_or(false, |n| n.starts_with("REJECT")) {
            d.flags |= F_NO_SERVER_REJECT;
        } else {
            d.flags |= F_NO_SERVER_DIRECT;
        }
    }

    /// `setDnsDirectFallbackProxy:` — `parseGeneral` sets it from the
    /// `dns-direct-fallback-proxy` key and `setupTrieRule` can only ever set
    /// it true, so the effective value is config OR derived.
    pub fn set_dns_direct_fallback_proxy(&mut self, on: bool) {
        self.dns_direct_fallback_proxy |= on;
    }

    /// `allowUdpPort:` — a nil or empty `udpWhitelist` allows everything;
    /// otherwise the port must be in the set.
    pub fn allow_udp_port(&self, port: u16) -> bool {
        self.udp_whitelist.is_empty() || index_set_contains(&self.udp_whitelist, port as u32)
    }

    /// `lowPowerDNSStaleTTLForDomain:` — a domain's stale window in seconds:
    /// the trie's class-2 entries earn 21600s, class-1 entries 1800s, and
    /// everything else (or low-power off entirely) earns none.
    pub fn low_power_dns_stale_ttl(&self, domain: &str) -> u64 {
        if !self.low_power_mode || domain.is_empty() {
            return 0;
        }
        match suffix_value(&self.low_power_domains, domain) {
            Some(2) => 21600,
            Some(_) => 1800,
            None => 0,
        }
    }

    /// `alwaysRealAddressWithDomain:` — `alwaysIPAddress` globally, or a
    /// `alwaysRealIPTrie.searchDomain` hit: a suffix match over the
    /// `always-real-ip` list, wildcard entries included.
    pub fn always_real(&self, host: &str) -> bool {
        if self.always_ip_address {
            return true;
        }
        suffix_hit(&self.always_real_ip, host)
    }

    /// `lookupAddrressWithDomain:` — `hostTrie.searchDomain`'s fold: the
    /// longest suffix match over the `[Host]` keys, where a `*.`-keyed record
    /// (`isStar`) matches deeper names but not the apex itself. The exact
    /// name is tried first, then each progressively shorter parent suffix —
    /// wildcard keys sit one label deeper than the plain key at the same
    /// suffix, so each parent probes `*.` first.
    pub fn host_record(&self, host: &str) -> Option<&HostRecord> {
        let mut name = host.trim_end_matches('.');
        if let Some(rec) = self.hosts.get(name) {
            return Some(rec);
        }
        while let Some((_, rest)) = name.split_once('.') {
            name = rest;
            if let Some(rec) = self.hosts.get(&format!("*.{name}")) {
                return Some(rec);
            }
            if let Some(rec) = self.hosts.get(name) {
                return Some(rec);
            }
        }
        self.hosts.get("*")
    }

    /// `preRuleOfDomain:` — logical rules are a pre-domain tier. Routing modes
    /// answer their fixed result directly; otherwise the first logical rule
    /// whose `matchDomain:` accepts wins iff its order is at least as good as
    /// the domain result's.
    pub fn pre_rule_of_domain(&self, host: &str) -> Decision {
        if self.routing_type == 1 || self.routing_type == 2 {
            return self.routing_result();
        }
        let d = self.rule_of_domain(host);
        let name = host.to_lowercase();
        for r in &self.logical_rules {
            // `v16->order >= v7->order ? domain : logical` — strictly better
            // order only; a tie keeps the domain result.
            if r.match_domain(&name) && r.order() < d.order() {
                return Self::logical_decision(r);
            }
        }
        d
    }

    /// `DLWMatchContext drive` — logical rules over a live meta: iterate in
    /// order, skip a rule whose order is worse than the running result's, and
    /// on `matchWithMeta:` -> 2 substitute the rule's decision wholesale
    /// (`handleMatchResult:rule:` — `finish:` ends the loop). A needs-resolve
    /// leaf sends `meta.finalHost` through `resolve`, then re-drives the same
    /// index — `handleDNSWithMeta:`'s completion writes `destIP` on success
    /// and advances on failure. `_resolved` is one-shot: whatever result
    /// finishes — base or substituted — carries `markResolved` when a detour
    /// ran, because `finish:` marks it unconditionally.
    pub fn match_logical(
        &self,
        meta: &mut Meta,
        result: &mut Decision,
        resolve: &mut dyn FnMut(&Meta) -> Option<String>,
    ) {
        let mut detoured = false;
        let mut i = 0;
        while i < self.logical_rules.len() {
            let r = &self.logical_rules[i];
            if result.order() < r.order() {
                i += 1;
                continue;
            }
            match r.eval(meta, self) {
                LMatch::Yes => {
                    *result = Self::logical_decision(r);
                    if detoured {
                        result.mark_resolved();
                    }
                    return;
                }
                LMatch::NeedsResolve => {
                    if detoured {
                        i += 1;
                        continue;
                    }
                    detoured = true;
                    match resolve(meta) {
                        Some(ip) => meta.dest_ip = Some(ip),
                        None => i += 1,
                    }
                }
                LMatch::No => i += 1,
            }
        }
        if detoured {
            result.mark_resolved();
        }
    }

    /// `DLWRuleResult` for a logical match: the rule's packed value and its
    /// description as the query — the name rides for `maybeVpnWithHost:`.
    fn logical_decision(r: &LogicalRule) -> Decision {
        let mut d = Decision::new(r.value | V_PREMATCH);
        d.query = Some(r.describe());
        d.name = r.name.clone();
        d
    }
}

impl Default for Rules {
    fn default() -> Self {
        // No file loaded: the absent-*FINAL default composed the way
        // `setupTrieRule` composes it — byte1 0x20 (no IP rules), order 0xFFFF.
        Rules {
            domains: SuffixTrie::default(),
            wildcards: Vec::new(),
            v4: LongestPrefix::new(32),
            v6: LongestPrefix::new(128),
            asns: HashMap::new(),
            geoips: HashMap::new(),
            asn_db: None,
            geoip_db: None,
            min_asn_order: u32::MAX,
            min_geoip_order: u32::MAX,
            min_cidr_order: u32::MAX,
            max_cidr_order: 0,
            logical_rules: Vec::new(),
            ports: PortMap::default(),
            final_value: DEFAULT_FINAL | (0x20 << 8) | 0xFFFF_0000,
            user_agents: Vec::new(),
            url_rewrites: Vec::new(),
            http_rewrites: Vec::new(),
            rewrite_map: HashMap::new(),
            rewrite_enable: true,
            always_reject_url_rewrite: false,
            routing_type: 0,
            dns_direct_fallback_proxy: false,
            quic_blocking_policy: 0,
            udp_policy_not_supported: "DIRECT".to_string(),
            udp_whitelist: Vec::new(),
            skip_http_host_port: true,
            exclude_simple_hostnames: true,
            scripting_enable: true,
            hide_vpn_icon: false,
            allow_dns_svcb: false,
            allow_dns_all: true,
            allow_dns_probe: false,
            always_ip_address: false,
            allow_private_ip: true,
            icmp_auto_reply: true,
            hijack_dns: crate::udp::HijackDns::default(),
            // `_stunResponseIp`/`_stunResponseIpv6` — absent stores `""` on the
            // manager, which the consumer's inet parse rejects the same way.
            stun_response_ip: None,
            stun_response_ip_if_reject: None,
            stun_response_ipv6: None,
            stun_response_ipv6_if_reject: None,
            use_local_host_item_for_proxy: false,
            always_real_ip: Vec::new(),
            low_power_mode: true,
            low_power_domains: seeded_low_power_domains(),
            dns_direct_system: false,
            is_ipv6_enable: false,
            allow_ipv6_only: false,
            hosts: HashMap::new(),
            policy_groups: HashMap::new(),
            testers: Mutex::new(HashMap::new()),
            tester_notify: Mutex::new(None),
            // `closeIfProxyChainMissing` — absent leaves the switch off.
            close_if_proxy_chain_missing: false,
            // `proxy-test-url`/`proxy-test-udp` — absent stores the empty
            // string (`v44 == nil -> stru_100735290`).
            proxy_test_url: String::new(),
            http_hosts: None,
            proxy_test_udp: String::new(),
            tun_included_routes: Vec::new(),
            tun_excluded_routes: Vec::new(),
            exception_domains: Vec::new(),
            compatibility_mode: 0,
            ipv6_vif: "auto".to_string(),
            any_rule: false,
        }
    }
}

// -- parsing -----------------------------------------------------------------

/// The vendored `MMDB` class wraps libmaxminddb; this crate reads the same
/// format. `Vec<u8>` rather than mmap keeps the reader portable.
type Mmdb = maxminddb::Reader<Vec<u8>>;

/// One parsed `[Rule]` line ready to compile.
#[derive(Clone)]
struct Entry {
    value: u64,
    name: Option<String>,
}

/// Policy text -> packed value. The mapping the binary's predicates define:
/// `DIRECT` bit 6, `REJECT` bit 5, drop/no-drop through action subtypes 6/7,
/// anything else routes through a proxy — `vpn` bit 4 with the name kept for
/// `maybeVpnWithHost:` to bind.
/// `rejectOptionWithString:` — the suffix after `REJECT-` maps to the action
/// subtype byte1 carries.
fn reject_option(policy: &str) -> u64 {
    match policy.get(7..).unwrap_or("") {
        "DICT" => 1,
        "ARRAY" => 2,
        "IMG" => 3,
        "TINYGIF" => 4,
        "200" => 5,
        "DROP" => 6,
        "NO-DROP" => 7,
        "VIDEO" => 8,
        _ => 0,
    }
}

fn policy_value(policy: &str, tag: u64, order: u16, no_resolve: bool) -> Entry {
    let p = policy.trim();
    let (mut v, name) = match p.to_ascii_uppercase().as_str() {
        "DIRECT" => (V_DIRECT | tag, None),
        "REJECT" => (V_REJECT | tag, None),
        p if p.starts_with("REJECT-") => (V_REJECT | (reject_option(p) << 8) | tag, None),
        "PROXY" => (V_VPN | tag, None),
        other => (V_VPN | tag, Some(other.to_string())),
    };
    // `no-resolve`: the resolve subtype-2 mark in byte1's high field.
    if no_resolve {
        v |= if v & V_VPN != 0 { 0x80 << 8 } else { 0x20 << 8 };
    }
    v |= (order as u64) << ORDER_SHIFT;
    Entry { value: v, name }
}

/// Compile `[Rule]`-syntax text into a `Rules`.
///
/// Recognised lines (case-insensitive type, `#`/`//` comments, optional
/// `no-resolve` 4th field):
///   `DOMAIN,name,policy` · `DOMAIN-SUFFIX,suffix,policy` ·
///   `DOMAIN-KEYWORD,word,policy` · `DOMAIN-WILDCARD,glob,policy` ·
///   `IP-CIDR,cidr,policy[,no-resolve]` · `IP-CIDR6,cidr,policy[,no-resolve]` ·
///   `GEOIP,cc,policy` · `IP-ASN,asn,policy` ·
///   `DST-PORT,spec,policy` (spec: `p`, `a-b`, `p1/p2/...`) · `FINAL,policy` ·
///   `USER-AGENT,glob,policy`
///
/// A `[URL Rewrite]` section switches the grammar to
/// `pattern replacement policy` (space-separated; a two-field line reads
/// `pattern policy` with the delete-replacement `_`).
///
/// Order is the rule's file index — lower wins, matching the original's
/// first-match rule precedence and the order field's comparison direction.
pub fn load(text: &str) -> Result<Rules, String> {
    load_with_routing(text, 0)
}

/// `loadWithFileName:routingType:` — a caller-pinned routing mode is set
/// before any parsing, which is exactly what makes `parseRewrites`' whitelist
/// filter apply (the original reads `routingType` mid-parse).
pub fn load_with_routing(text: &str, routing: u8) -> Result<Rules, String> {
    load_full(text, routing, &HashMap::new())
}

/// The blob paths the loader mirrors take their named rule sets from the
/// manager dict — `rule-set-url-result` content an outer fetch populated.
/// Callers with fetched set text pass it here; the built-in SYSTEM/LAN sets
/// resolve regardless.
pub fn load_with_rule_sets(
    text: &str,
    routing: u8,
    sets: &HashMap<String, String>,
) -> Result<Rules, String> {
    load_full(text, routing, sets)
}

fn load_full(text: &str, routing: u8, sets: &HashMap<String, String>) -> Result<Rules, String> {
    let mut rules = Rules::default();
    rules.routing_type = routing;
    // `parseGeneral` runs before `parseRewrites` in the original, so the one
    // flag the rewrite filter reads is collected ahead of the main pass.
    for raw in text.lines() {
        if let Some((key, val)) = raw.trim().split_once('=') {
            if key.trim().eq_ignore_ascii_case("always-reject-url-rewrite") {
                rules.always_reject_url_rewrite = val.trim() == "true";
            }
        }
    }
    load_into(&mut rules, text, sets)?;
    SKIP_HTTP_HOST_PORT.store(rules.skip_http_host_port, Ordering::Relaxed);
    Ok(rules)
}

/// A `[Rule]`-section logical line — `OP,args,POLICY` where the args span may
/// hold paren-nested commas. The policy field is the last depth-0 comma's
/// tail; a further `,no-resolve` rides after it.
fn split_logical_line(line: &str) -> Option<(String, String, String)> {
    let chars: Vec<char> = line.chars().collect();
    let comma = chars.iter().position(|&c| c == ',')?;
    let op: String = chars[..comma].iter().collect();
    let rest: String = chars[comma + 1..].iter().collect();
    let mut depth = 0i32;
    let mut last = None;
    for (i, c) in rest.char_indices() {
        match c {
            '(' => depth += 1,
            ')' => depth -= 1,
            ',' if depth == 0 => last = Some(i),
            _ => {}
        }
    }
    let i = last?;
    Some((
        op.trim().to_string(),
        rest[..i].trim().to_string(),
        rest[i + 1..].trim().to_string(),
    ))
}

/// Which grammar a section's lines take. `Head` covers the headerless top of
/// a file — general keys and rule lines can both appear there. `Other`
/// sections (`[Host]`, `[Proxy]`, …) carry material this loader doesn't read;
/// their lines are skipped rather than mis-parsed as rules.
#[derive(Clone, Copy, PartialEq)]
enum Section {
    Head,
    General,
    Rule,
    UrlRewrite,
    /// `[Host]` — `domain = value` lines feeding `hostTrie`, the records the
    /// packet-path dispatcher reads through `lookupAddrressWithDomain:`.
    Host,
    /// `[Proxy Group]` — `name = type, items…, k=v…` lines feeding
    /// `policyGroups`.
    ProxyGroup,
    /// `[Header Rewrite]` — `[type] pattern header-*` lines feeding
    /// `header-rewrites` (`parseHeaderRewriteWithString:`).
    HeaderRewrite,
    /// `[Body Rewrite]` — `type pattern body-pattern` lines feeding
    /// `body-rewrites` (`parseBodyRewriteWithString:` — the type token is
    /// required here, unlike the header grammar's request default).
    BodyRewrite,
    /// `[Map Local]` — `pattern k=v …` lines feeding `map-locals`
    /// (`parseMapLocalWithString:`).
    MapLocal,
    Other,
}

fn load_into(rules: &mut Rules, text: &str, sets: &HashMap<String, String>) -> Result<(), String> {
    let mut final_raw: Option<u64> = None;
    let mut index: u16 = 0;
    let mut section = Section::Head;
    for (lineno, raw) in text.lines().enumerate() {
        let line = raw.trim();
        if line.is_empty() || line.starts_with('#') || line.starts_with("//") {
            continue;
        }
        if line.starts_with('[') {
            let name = line
                .trim_matches(|c| c == '[' || c == ']')
                .trim()
                .to_ascii_lowercase();
            section = match name.as_str() {
                "general" => Section::General,
                "rule" => Section::Rule,
                "url rewrite" => Section::UrlRewrite,
                "host" => Section::Host,
                "proxy group" => Section::ProxyGroup,
                "header rewrite" => Section::HeaderRewrite,
                "body rewrite" => Section::BodyRewrite,
                "map local" => Section::MapLocal,
                _ => Section::Other,
            };
            continue;
        }
        if section == Section::Host {
            // `parseHosts` — `name = value` rows; a `*.`-headed name stores the
            // record with `isStar` set and the wildcard kept in the key so the
            // search fold can tell `*.a.com` from `a.com`.
            if let Some((key, val)) = line.split_once('=') {
                let key = key.trim();
                if !key.is_empty() {
                    let mut rec = HostRecord::from_host_value(val);
                    if key.starts_with("*.") || key == "*" {
                        rec.rtype |= 0x10;
                    }
                    rules.hosts.insert(key.to_string(), rec);
                }
            }
            continue;
        }
        if section == Section::ProxyGroup {
            // `name = type, items…, k=v…` — `-[DLWPolicyGroup
            // initWithName:value:]`: `componentsSeparatedByString:@","` —
            // a plain comma split, no quote awareness. The first component
            // `lowercaseString` is `type` (a `""` value stores `""` —
            // `setType:@"select"` is the init default the write replaces);
            // of the rest, a component containing `=` splits on its first
            // `=` into `parameters` with BOTH sides `dlw_stripSpace`'d, and
            // a bare component is a member item stored `uppercaseString`.
            if let Some((name, value)) = line.split_once('=') {
                let name = name.trim();
                if !name.is_empty() {
                    let mut group = PolicyGroup {
                        name: name.to_string(),
                        ty: "select".to_string(),
                        ..PolicyGroup::default()
                    };
                    for (i, component) in value.split(',').enumerate() {
                        let component = component.trim();
                        if i == 0 {
                            group.ty = component.to_lowercase();
                            continue;
                        }
                        if let Some((key, val)) = component.split_once('=') {
                            group
                                .parameters
                                .insert(key.trim().to_string(), val.trim().to_string());
                        } else {
                            group.items.push(component.to_uppercase());
                        }
                    }
                    rules.policy_groups.insert(group.name.clone(), group);
                }
            }
            continue;
        }
        // `parseHTTPRewrites` — the three section parsers each produce a
        // (pattern, action) pair that `addAction:` merges by pattern.
        if section == Section::HeaderRewrite
            || section == Section::BodyRewrite
            || section == Section::MapLocal
        {
            let parsed = match section {
                Section::HeaderRewrite => parse_header_rewrite_line(line),
                Section::BodyRewrite => parse_body_rewrite_line(line),
                _ => parse_map_local_line(line),
            };
            if let Some((pattern, action)) = parsed {
                rules
                    .add_http_rewrite(&pattern, action)
                    .map_err(|e| format!("line {}: {e}", lineno + 1))?;
            }
            continue;
        }
        // `key = value` is `[General]` material — `parseGeneral` reads
        // `dns-direct-fallback-proxy`, `rewrite-enable`, and
        // `always-reject-url-rewrite`. The key must be a bare identifier:
        // `>=`/`<=` inside rule args (e.g. `DST-PORT,>=9000`) also hit the
        // `=` split and must fall through to the rule grammar.
        if section != Section::Rule && section != Section::UrlRewrite {
            if let Some((key, val)) = line.split_once('=') {
                let key = key.trim();
                if !key.is_empty()
                    && key
                        .bytes()
                        .all(|b| b.is_ascii_alphanumeric() || b == b'-' || b == b'_')
                {
                    if key.eq_ignore_ascii_case("dns-direct-fallback-proxy") {
                        rules.set_dns_direct_fallback_proxy(val.trim() == "true");
                    } else if key.eq_ignore_ascii_case("rewrite-enable") {
                        rules.rewrite_enable = val.trim() == "true";
                    } else if key.eq_ignore_ascii_case("always-reject-url-rewrite") {
                        rules.always_reject_url_rewrite = val.trim() == "true";
                    } else if key.eq_ignore_ascii_case("block-quic") {
                        // `isEqualToString:` — `all-proxy`->1, `all`->2,
                        // `always-allow`->3, anything else leaves 0.
                        rules.quic_blocking_policy = match val.trim() {
                            "all-proxy" => 1,
                            "all" => 2,
                            "always-allow" => 3,
                            _ => 0,
                        };
                    } else if key.eq_ignore_ascii_case("udp-policy-not-supported-behaviour") {
                        rules.udp_policy_not_supported = val.trim().to_uppercase();
                    } else if key.eq_ignore_ascii_case("udp-whitelist") {
                        // The empty-set result stores nil — `allowUdpPort:`
                        // allows everything either way.
                        rules.udp_whitelist = parse_udp_whitelist(val);
                    } else if key.eq_ignore_ascii_case("skip-http-host-port") {
                        rules.skip_http_host_port = val.trim() == "true";
                    } else if key.eq_ignore_ascii_case("exclude-simple-hostnames") {
                        rules.exclude_simple_hostnames = val.trim() == "true";
                    } else if key.eq_ignore_ascii_case("scripting-enable") {
                        rules.scripting_enable = val.trim() == "true";
                    } else if key.eq_ignore_ascii_case("hide-vpn-icon") {
                        rules.hide_vpn_icon = val.trim() == "true";
                    } else if key.eq_ignore_ascii_case("allow-dns-svcb") {
                        // `isEqualToString:"true"` — absent stays false.
                        rules.allow_dns_svcb = val.trim() == "true";
                    } else if key.eq_ignore_ascii_case("allow-dns-all") {
                        // Absent defaults true; only an explicit value flips it.
                        rules.allow_dns_all = val.trim() == "true";
                    } else if key.eq_ignore_ascii_case("allow-dns-probe") {
                        rules.allow_dns_probe = val.trim() == "true";
                    } else if key.eq_ignore_ascii_case("always-ip-address") {
                        rules.always_ip_address = val.trim() == "true";
                    } else if key.eq_ignore_ascii_case("private-ip-answer") {
                        // Absent -> on; only the literal "true" keeps it.
                        rules.allow_private_ip = val.trim() == "true";
                    } else if key.eq_ignore_ascii_case("icmp-auto-reply") {
                        // `v13 == nil -> 1` — absent stays on.
                        rules.icmp_auto_reply = val.trim() == "true";
                    } else if key.eq_ignore_ascii_case("hijack-dns") {
                        // `addRule:` per element — `addr:port` with exactly one
                        // colon; `*` wildcards the address, `inet_addr` parses
                        // the rest (so `0.0.0.0`/garbage are dropped).
                        for entry in split_list(val) {
                            // `componentsSeparatedByString:":"` — exactly two
                            // parts, so a second colon rejects the entry.
                            if entry.matches(':').count() != 1 {
                                continue;
                            }
                            let (addr, port) = entry.split_once(':').expect("one colon");
                            let port = atoi(port) as u16;
                            if addr == "*" {
                                rules.hijack_dns.add(None, port);
                            } else if let Ok(ip) = addr.parse::<Ipv4Addr>() {
                                if ip != Ipv4Addr::UNSPECIFIED {
                                    rules.hijack_dns.add(Some(ip), port);
                                }
                            }
                        }
                    } else if key.eq_ignore_ascii_case("stun-response-ip") {
                        rules.stun_response_ip = Some(val.trim().to_string());
                    } else if key.eq_ignore_ascii_case("stun-response-ip-if-reject") {
                        rules.stun_response_ip_if_reject = Some(val.trim().to_string());
                    } else if key.eq_ignore_ascii_case("stun-response-ipv6") {
                        rules.stun_response_ipv6 = Some(val.trim().to_string());
                    } else if key.eq_ignore_ascii_case("stun-response-ipv6-if-reject") {
                        rules.stun_response_ipv6_if_reject = Some(val.trim().to_string());
                    } else if key.eq_ignore_ascii_case("close-if-proxy-chain-missing") {
                        // `shouldCloseOnChainMissing` reads this switch; absent
                        // leaves the default off.
                        rules.close_if_proxy_chain_missing = val.trim() == "true";
                    } else if key.eq_ignore_ascii_case("proxy-test-url") {
                        // `_proxyTestUrl` — the value is stored verbatim, no
                        // scheme check (`parseGeneral` copies the subscript).
                        rules.proxy_test_url = val.trim().to_string();
                    } else if key.eq_ignore_ascii_case("proxy-test-udp") {
                        // `_proxyTestUdp` — parsed for fidelity; the binary
                        // has no reader for it.
                        rules.proxy_test_udp = val.trim().to_string();
                    } else if key.eq_ignore_ascii_case("force-http-engine-hosts") {
                        // `_httpHostsTrie` — `parseGeneral` calls
                        // `parseHttpHosts:` when the raw value is non-empty
                        // and stores nil otherwise; each entry is trimmed
                        // inside `parse_http_hosts`.
                        rules.http_hosts = if val.is_empty() {
                            None
                        } else {
                            Some(crate::tcp_sniff::parse_http_hosts(val))
                        };
                    } else if key.eq_ignore_ascii_case("use-local-host-item-for-proxy") {
                        rules.use_local_host_item_for_proxy = val.trim() == "true";
                    } else if key.eq_ignore_ascii_case("always-real-ip") {
                        rules.always_real_ip = val
                            .split(',')
                            .map(str::trim)
                            .filter(|s| !s.is_empty())
                            .map(str::to_string)
                            .collect();
                    } else if key.eq_ignore_ascii_case("dns-direct-system") {
                        rules.dns_direct_system = val.trim() == "true";
                    } else if key.eq_ignore_ascii_case("ipv6") {
                        rules.is_ipv6_enable = val.trim() == "true";
                    } else if key.eq_ignore_ascii_case("ipv6-only-if-no-ipv4-dns") {
                        rules.allow_ipv6_only = val.trim() == "true";
                    } else if key.eq_ignore_ascii_case("system-service-low-power") {
                        // Absent ⇒ `lowPowerMode = 1`; an explicit non-true
                        // value clears the whole trie.
                        rules.low_power_mode = val.trim() == "true";
                        if !rules.low_power_mode {
                            rules.low_power_domains.clear();
                        }
                    } else if key.eq_ignore_ascii_case("low-power-system-domains") {
                        for d in val.split(',').map(str::trim).filter(|s| !s.is_empty()) {
                            rules.low_power_domains.push((d.to_string(), 1));
                        }
                    } else if key.eq_ignore_ascii_case("tun-included-routes") {
                        // `parseGeneral` keeps the key only when the array is
                        // non-empty; `tunIncludedRoutes` reads `[]` otherwise.
                        rules.tun_included_routes = split_list(val);
                    } else if key.eq_ignore_ascii_case("tun-excluded-routes")
                        || key.eq_ignore_ascii_case("bypass-tun")
                    {
                        // `tunExcludedRoutes` unions both keys' arrays.
                        rules.tun_excluded_routes.extend(split_list(val));
                        rules.tun_excluded_routes.sort();
                        rules.tun_excluded_routes.dedup();
                    } else if key.eq_ignore_ascii_case("skip-proxy") {
                        // `exceptionDomainList` — the proxy-bypass domains.
                        rules.exception_domains = split_list(val);
                    } else if key.eq_ignore_ascii_case("compatibility-mode") {
                        // `_compatibilityMode` — `intValue`, 0 when absent.
                        rules.compatibility_mode = atoi(val) as u64;
                    } else if key.eq_ignore_ascii_case("ipv6-vif") {
                        // `_IPv6VIF` — verbatim, `"auto"` when absent/empty.
                        let t = val.trim();
                        rules.ipv6_vif = if t.is_empty() { "auto" } else { t }.to_string();
                    }
                    continue;
                }
                // `a.com = 1.2.3.4` and friends — other-section material. A
                // rule line always carries its `KIND,` field before any `=`
                // in an arg, so only comma-bearing lines fall through.
                let before = &line[..line.find('=').unwrap_or(0)];
                if section != Section::Head || !before.contains(',') {
                    continue;
                }
            }
        }
        if section == Section::Other {
            continue;
        }
        if section == Section::UrlRewrite {
            if let Some((pattern, replacement, policy)) = parse_urlrewrite_line(line) {
                // `parseRewrites`' routing-mode whitelist: only the rewrite
                // verbs survive, plus REJECT* when always-reject is set.
                if rules.routing_type == 1 || rules.routing_type == 2 {
                    let reject = policy == "REJECT" || policy.starts_with("REJECT-");
                    if reject {
                        if !rules.always_reject_url_rewrite {
                            continue;
                        }
                    } else if !matches!(policy.as_str(), "302" | "307" | "HEADER") {
                        continue;
                    }
                }
                let rr = RegexRule::compile(&pattern, &policy, &replacement)
                    .map_err(|e| format!("line {}: {e}", lineno + 1))?;
                rules.url_rewrites.push(rr);
                rules.any_rule = true;
            }
            continue;
        }
        let fields: Vec<&str> = line.split(',').map(|f| f.trim()).collect();
        if fields.len() < 2 {
            return Err(format!("line {}: {} is not a rule", lineno + 1, line));
        }
        let kind = fields[0].to_ascii_uppercase();
        // `parseScripts`' `logical-rules` triple: `OP,args,POLICY` — the args
        // span is paren-nested, so the field split above is only good for the
        // operator name. A bare set name scans to no args — the leaf-shaped
        // RULE-SET/DOMAIN-SET form is built directly like `(RULE-SET,x)` does.
        if matches!(
            kind.as_str(),
            "AND" | "OR" | "NOT" | "RULE-SET" | "DOMAIN-SET"
        ) {
            if let Some((op, arg, tail)) = split_logical_line(line) {
                let (policy, extra) = match tail.split_once(',') {
                    Some((p, x)) => (p.trim(), x),
                    None => (tail.as_str(), ""),
                };
                let no_resolve = extra
                    .split(',')
                    .any(|f| f.trim().eq_ignore_ascii_case("no-resolve"));
                let order = index;
                index = index.wrapping_add(1);
                let e = policy_value(policy, 0, order, no_resolve);
                let built = rule_with_operator(&op, &arg).or_else(|| {
                    // A bare set name scans to no args — `(RULE-SET,x)` inside
                    // a composite produces this same leaf shape, so the
                    // top-level `RULE-SET,name,POLICY` line builds it directly.
                    if !matches!(op.as_str(), "RULE-SET" | "DOMAIN-SET") {
                        return None;
                    }
                    let r = LogicalRule::init(&op, vec![LArg::Str(arg.clone())]);
                    r.is_available().then_some(r)
                });
                if let Some(mut r) = built {
                    // `setValue:` then `prepareWithRuleManager:` then the
                    // post-prepare `isAvailable` gate — `prepareLogicalRules`.
                    r.value = e.value;
                    r.name = e.name;
                    r.prepare(sets);
                    if r.is_available() {
                        rules.logical_rules.push(r);
                        rules.any_rule = true;
                    }
                }
                continue;
            }
        }
        // FINAL carries no match argument: `FINAL,policy`.
        if kind == "FINAL" {
            let no_resolve = fields[2..]
                .iter()
                .any(|f| f.eq_ignore_ascii_case("no-resolve"));
            let e = policy_value(fields[1], TYPE_FINAL, index, no_resolve);
            index = index.wrapping_add(1);
            final_raw = Some(e.value);
            continue;
        }
        if fields.len() < 3 {
            return Err(format!("line {}: {} is not a rule", lineno + 1, line));
        }
        let (arg, policy) = (fields[1], fields[2]);
        let no_resolve = fields[3..]
            .iter()
            .any(|f| f.eq_ignore_ascii_case("no-resolve"));
        let order = index;
        index = index.wrapping_add(1);
        match kind.as_str() {
            "DOMAIN" => {
                let e = policy_value(policy, TYPE_DOMAIN, order, no_resolve);
                rules.domains.insert(arg, e.value, e.name, false);
            }
            "DOMAIN-SUFFIX" => {
                let e = policy_value(policy, TYPE_DOMAIN, order, no_resolve);
                rules.domains.insert(arg, e.value, e.name, true);
            }
            "DOMAIN-KEYWORD" => {
                let e = policy_value(policy, TYPE_DOMAIN, order, no_resolve);
                rules
                    .wildcards
                    .push((format!("*{}*", arg), e.value, e.name));
            }
            "DOMAIN-WILDCARD" => {
                let e = policy_value(policy, TYPE_DOMAIN, order, no_resolve);
                rules.wildcards.push((arg.to_string(), e.value, e.name));
            }
            "IP-CIDR" | "IP-CIDR6" => {
                let e = policy_value(policy, TYPE_CIDR, order, no_resolve);
                // `parseCidr` bounds only rules that are not resolve-gated:
                // a `no-resolve` entry can't win a lookup that asks, so it
                // doesn't tighten the order bounds the gates read.
                if resolve_subtype(e.value) != RESOLVE_MARKED {
                    let o = order_of(e.value) as u32;
                    if rules.min_cidr_order > o {
                        rules.min_cidr_order = o;
                    }
                    if rules.max_cidr_order < o {
                        rules.max_cidr_order = o;
                    }
                }
                insert_cidr(rules, arg, e)?;
            }
            "GEOIP" => {
                let e = policy_value(policy, TYPE_GEOIP, order, no_resolve);
                let o = order_of(e.value) as u32;
                if rules.min_geoip_order > o {
                    rules.min_geoip_order = o;
                }
                rules.geoips.insert(arg.to_ascii_uppercase(), e);
            }
            "IP-ASN" => {
                let e = policy_value(policy, TYPE_IP_ASN, order, no_resolve);
                let asn: u32 = arg
                    .trim_start_matches("AS")
                    .parse()
                    .map_err(|_| format!("line {}: {arg} is not an ASN", lineno + 1))?;
                let o = order_of(e.value) as u32;
                if rules.min_asn_order > o {
                    rules.min_asn_order = o;
                }
                rules.asns.insert(asn, e);
            }
            "USER-AGENT" => {
                let e = policy_value(policy, TYPE_UA, order, no_resolve);
                rules.user_agents.push((arg.to_string(), e));
            }
            "DST-PORT" => {
                let e = policy_value(policy, TYPE_DST_PORT, order, no_resolve);
                insert_port_spec(rules, arg, e, lineno)?;
            }
            other => {
                return Err(format!(
                    "line {}: rule type {other} is not implemented",
                    lineno + 1
                ));
            }
        }
        rules.any_rule = true;
    }
    finish(rules, final_raw);
    Ok(())
}

/// One `[URL Rewrite]` line, `NSScanner` semantics: whitespace-skipping tokens
/// cut at a literal space; the third field is the rest of the line trimmed.
/// A two-field line reads `pattern policy` with the delete-replacement `_`.
/// Returns `(pattern, replacement, policy)` with the policy uppercased.
fn parse_urlrewrite_line(line: &str) -> Option<(String, String, String)> {
    let b = line.as_bytes();
    let mut pos = 0usize;
    fn token(b: &[u8], pos: &mut usize) -> Option<String> {
        while *pos < b.len() && (b[*pos] as char).is_whitespace() {
            *pos += 1;
        }
        let start = *pos;
        while *pos < b.len() && b[*pos] != b' ' {
            *pos += 1;
        }
        (start < *pos).then(|| String::from_utf8_lossy(&b[start..*pos]).into_owned())
    }
    let pattern = token(b, &mut pos)?;
    let second = token(b, &mut pos)?;
    let (replacement, policy) = if pos < b.len() {
        (second, line[pos..].trim().to_string())
    } else {
        ("_".to_string(), second)
    };
    Some((pattern, replacement, policy.to_ascii_uppercase()))
}

/// `IP-CIDR,net/len` — v4 default 32, v6 default 128; `::ffff:` v6 prefixes
/// feed the v4 table too, clamped the way `parseCidr:policy:` clamps them.
fn insert_cidr(rules: &mut Rules, arg: &str, e: Entry) -> Result<(), String> {
    let (addr, len) = match arg.split_once('/') {
        Some((a, l)) => (
            a,
            l.parse::<u8>()
                .map_err(|_| format!("{arg} has no valid prefix length"))?,
        ),
        None => (arg, u8::MAX),
    };
    if let Ok(v4) = addr.parse::<std::net::Ipv4Addr>() {
        let len = if len == u8::MAX { 32 } else { len };
        rules
            .v4
            .insert(mask4(u32::from(v4), len), len, e.value, e.name);
        return Ok(());
    }
    if let Ok(v6) = addr.parse::<std::net::Ipv6Addr>() {
        let len = if len == u8::MAX { 128 } else { len };
        rules
            .v6
            .insert(mask6(u128::from(v6), len), len, e.value, e.name.clone());
        // `::ffff:a.b.c.d` is also stored as v4, with the original's clamp:
        // an embedded prefix wider than /32 becomes /32.
        if let Some(emb) = v6.to_ipv4_mapped() {
            let l4 = if len & 0xE0 != 0 { 32 } else { len };
            rules
                .v4
                .insert(mask4(u32::from(emb), l4), l4, e.value, e.name);
        }
        return Ok(());
    }
    Err(format!("{arg} is not an IP network"))
}

/// `dst-ports` specs: `min-max`, `p1/p2/p3`, or a single port — the shapes
/// `parseDstPorts` enumerates.
fn insert_port_spec(rules: &mut Rules, spec: &str, e: Entry, lineno: usize) -> Result<(), String> {
    if let Some((lo, hi)) = spec.split_once('-') {
        let (lo, hi) = (lo.trim(), hi.trim());
        let lo: u16 = lo
            .parse()
            .map_err(|_| format!("line {}: {spec} is not a port range", lineno + 1))?;
        let hi: u16 = hi
            .parse()
            .map_err(|_| format!("line {}: {spec} is not a port range", lineno + 1))?;
        rules.ports.add(lo, hi, e.value, e.name);
        return Ok(());
    }
    if spec.contains('/') {
        for part in spec.split('/') {
            let p: u16 = part
                .trim()
                .parse()
                .map_err(|_| format!("line {}: {spec} is not a port list", lineno + 1))?;
            rules.ports.add(p, p, e.value, e.name.clone());
        }
        return Ok(());
    }
    let p: u16 = spec
        .parse()
        .map_err(|_| format!("line {}: {spec} is not a port", lineno + 1))?;
    rules.ports.add(p, p, e.value, e.name);
    Ok(())
}

/// `setupTrieRule`'s epilogue: re-pack FINAL with order 0xFFFF, derive a
/// routing type when nothing else exists, and compute the fallback flag.
fn finish(rules: &mut Rules, final_raw: Option<u64>) {
    let raw = final_raw.unwrap_or(0);
    let low = if raw != 0 { raw } else { DEFAULT_FINAL };
    // Without IP rules the byte1 gains the "no-resolve-necessary" marker:
    // 0x20 in the 4-bit layout, 0x80 in the 6-bit one.
    let mut value = raw & 0xFFFF_FFFF_0000_0000;
    let mut byte1 = if low & V_VPN != 0 {
        (low >> 8) & 0x3F
    } else {
        (low >> 8) & 0xF
    };
    if rules.v4.by_len.is_empty() && rules.v6.by_len.is_empty() {
        byte1 |= if low & V_VPN != 0 { 0x80 } else { 0x20 };
    }
    value = (value | (byte1 << 8) | (low & 0xFF)) + 0xFFFF_0000;
    rules.final_value = value;
    rules.dns_direct_fallback_proxy = low & V_VPN != 0 && ((low >> 8) & 0xFF) >> 6 == 1;
    if rules.routing_type == 0 && !rules.any_rule {
        if raw & ROUTE_PROXY_MASK == 0x10 {
            rules.routing_type = 1;
        } else if raw & ROUTE_HOLD_MASK != 0 {
            // bit34: the type stays 0 — the decompile skips the setter here.
        } else {
            rules.routing_type = 2;
        }
    }
    // `sortUsingComparator:` — `compareRule:` orders ascending; a stable sort
    // keeps file order on ties.
    rules.logical_rules.sort_by_key(|r| r.order());
}

// -- tests -------------------------------------------------------------------

#[cfg(test)]
mod tests {
    use super::*;

    fn decide(rules: &Rules, domain: Option<&str>, ip: Option<&str>, port: u16) -> Decision {
        rules.routing_rule_of_domain_ip_port(domain, ip, port)
    }

    #[test]
    fn an_empty_manager_decides_everything_final_direct() {
        let rules = Rules::empty();
        // No rules at all: setupTrieRule leaves FINAL,DIRECT — but with
        // any_rule false the derived routing type is 2 (direct-all) when the
        // raw final carries neither marker... check the actual contract.
        let d = decide(&rules, None, Some("203.0.113.7"), 443);
        assert!(d.is_routing_rule() || d.is_final_rule());
        assert!(d.is_direct());
    }

    #[test]
    fn a_domain_rule_beats_final() {
        let rules = load("DOMAIN,example.com,DIRECT\nFINAL,PROXY").unwrap();
        let d = rules.rule_of_domain("example.com");
        assert!(d.is_direct());
        assert_eq!(d.query.as_deref(), Some("example.com"));
    }

    #[test]
    fn a_suffix_matches_deeper_names() {
        let rules = load("DOMAIN-SUFFIX,google.com,DIRECT\nFINAL,REJECT").unwrap();
        assert!(rules.rule_of_domain("www.google.com").is_direct());
        assert!(rules.rule_of_domain("google.com").is_direct());
        assert!(rules.rule_of_domain("notgoogle.com").is_final_rule());
    }

    #[test]
    fn local_is_a_builtin_direct() {
        let rules = load("FINAL,REJECT").unwrap();
        let d = rules.rule_of_domain("printer.local");
        assert!(d.is_direct());
        assert_eq!(d.query.as_deref(), Some("local"));
    }

    #[test]
    fn a_cidr_rule_matches_the_longest_prefix() {
        let rules =
            load("IP-CIDR,10.0.0.0/8,PROXY\nIP-CIDR,10.1.0.0/16,DIRECT\nFINAL,REJECT").unwrap();
        let d = rules.rule_of_host("10.1.2.3", false);
        assert!(d.is_direct());
        assert!(d.is_ip_rule());
        let d = rules.rule_of_host("10.9.9.9", false);
        assert!(d.is_vpn());
    }

    #[test]
    fn cidr_no_match_falls_to_final() {
        let rules = load("IP-CIDR,10.0.0.0/8,DIRECT\nFINAL,REJECT").unwrap();
        let d = rules.rule_of_host("192.0.2.1", false);
        assert!(d.is_reject());
        assert!(d.is_final_rule());
    }

    #[test]
    fn an_earlier_domain_rule_beats_a_later_cidr() {
        // routingRuleOfDomain:ip:port: both answers compete on order — the
        // domain rule (index 0) beats the CIDR (index 1).
        let rules = load("DOMAIN,host.test,DIRECT\nIP-CIDR,0.0.0.0/0,REJECT\nFINAL,PROXY").unwrap();
        let d = decide(&rules, Some("host.test"), Some("1.2.3.4"), 80);
        assert!(d.is_direct());
        let d = decide(&rules, Some("other.test"), Some("1.2.3.4"), 80);
        assert!(d.is_reject());
    }

    #[test]
    fn a_dst_port_rule_overrides_weaker_decisions() {
        // The port rule's order must be <= the running decision's to override:
        // it is earlier in the file, so it beats both the CIDR and FINAL.
        let rules = load("DST-PORT,443,DIRECT\nIP-CIDR,0.0.0.0/0,REJECT\nFINAL,PROXY").unwrap();
        let d = decide(&rules, None, Some("1.2.3.4"), 443);
        assert!(d.is_direct());
        assert_eq!(d.cidr, 443);
        let d = decide(&rules, None, Some("1.2.3.4"), 80);
        assert!(d.is_reject());
    }

    #[test]
    fn a_dst_port_range_and_list_parse() {
        let rules =
            load("DST-PORT,8000-9000,DIRECT\nDST-PORT,53/5353,REJECT\nFINAL,PROXY").unwrap();
        assert!(decide(&rules, None, Some("9.9.9.9"), 8443).is_direct());
        assert!(decide(&rules, None, Some("9.9.9.9"), 5353).is_reject());
        assert!(decide(&rules, None, Some("9.9.9.9"), 80).is_vpn());
    }

    #[test]
    fn reject_drop_and_no_drop_read_the_action_subtype() {
        let rules =
            load("DOMAIN,a.test,REJECT-DROP\nDOMAIN,b.test,REJECT-NO-DROP\nFINAL,PROXY").unwrap();
        assert!(rules.rule_of_domain("a.test").is_reject_drop());
        assert!(rules.rule_of_domain("b.test").is_reject_no_drop());
        assert!(!rules.rule_of_domain("b.test").is_reject_drop());
    }

    #[test]
    fn a_keyword_becomes_a_glob() {
        let rules = load("DOMAIN-KEYWORD,ads,REJECT\nFINAL,PROXY").unwrap();
        assert!(rules.rule_of_domain("x.ads.y.com").is_reject());
        assert!(rules.rule_of_domain("clean.com").is_vpn());
    }

    #[test]
    fn the_first_matching_wildcard_decides() {
        // Both globs match; only the first is ever consulted (order gate):
        // wildcard[0] has order 0 < final's 0xFFFF, so it overrides.
        let rules =
            load("DOMAIN-WILDCARD,*.mail.*,DIRECT\nDOMAIN-WILDCARD,*.mail.*,REJECT\nFINAL,PROXY")
                .unwrap();
        assert!(rules.rule_of_domain("a.mail.com").is_direct());
    }

    #[test]
    fn a_wildcard_cannot_override_an_earlier_rule() {
        // Trie hit has order 0; the wildcard's order 1 is not lower, so the
        // wildcard match changes nothing — and stops the scan anyway.
        let rules =
            load("DOMAIN,exact.test,DIRECT\nDOMAIN-WILDCARD,*exact*,REJECT\nFINAL,PROXY").unwrap();
        assert!(rules.rule_of_domain("exact.test").is_direct());
    }

    #[test]
    fn glob_match_semantics() {
        assert!(glob_match(b"*.google.com", b"www.google.com"));
        // The star spans characters, not the literal dot: `*.google.com`
        // needs a real `.google.com` tail, so bare `google.com` does not
        // match — the original's matcher is the same way.
        assert!(!glob_match(b"*.google.com", b"google.com"));
        assert!(!glob_match(b"*.google.com", b"google.com.evil"));
        assert!(glob_match(b"a?c", b"abc"));
        assert!(!glob_match(b"a?c", b"ac"));
        assert!(glob_match(b"*TRACK*", b"xtracky"));
        assert!(glob_match(b"a*c*e", b"aXcYe"));
        assert!(glob_match(b"*", b"anything"));
        assert!(glob_match(b"a*", b"a"));
    }

    #[test]
    fn routing_types_short_circuit_everything() {
        // FINAL,PROXY with no other rules: vpn+bit32 -> routingType 1 is not
        // derivable from text (bit32 isn't settable), so exercise the setters'
        // result directly via a forced type.
        let mut rules = load("FINAL,DIRECT").unwrap();
        rules.routing_type = 1;
        let d = decide(&rules, Some("anything.test"), Some("1.2.3.4"), 443);
        assert!(d.is_routing_rule());
        assert_eq!(d.value, ROUTING_PROXY);
        rules.routing_type = 2;
        let d = decide(&rules, None, Some("1.2.3.4"), 443);
        assert_eq!(d.value, ROUTING_DIRECT);
    }

    #[test]
    fn an_empty_host_returns_final() {
        let rules = load("FINAL,REJECT").unwrap();
        let d = rules.rule_of_host("", false);
        assert!(d.is_final_rule());
        assert!(d.is_reject());
    }

    #[test]
    fn a_resolved_input_skips_marked_cidr_rules() {
        // `no-resolve` stamps resolve-subtype 2; a resolved input skips the
        // rule, and a resolved input under a marked FINAL returns FINAL early.
        let rules = load("IP-CIDR,10.0.0.0/8,DIRECT,no-resolve\nFINAL,PROXY").unwrap();
        let d = rules.rule_of_host("10.1.2.3", true);
        assert!(!d.is_direct() || d.is_final_rule());
        let d = rules.rule_of_host("10.1.2.3", false);
        assert!(d.is_direct());
    }

    #[test]
    fn v6_and_mapped_v4_rules() {
        let rules = load("IP-CIDR6,::ffff:10.0.0.0/104,DIRECT\nFINAL,REJECT").unwrap();
        let d = rules.rule_of_host("::ffff:10.1.2.3", false);
        assert!(d.is_direct());
        // The embedded-v4 store carries the original's clamp: a v6 prefix
        // whose len touches bits 5-7 collapses to a v4 /32, so only the base
        // address matches — the original stores it that way.
        let d = rules.rule_of_host("10.0.0.0", false);
        assert!(d.is_direct());
        let d = rules.rule_of_host("10.0.0.1", false);
        assert!(d.is_reject());
    }

    #[test]
    fn order_field_is_16_bits() {
        let rules = load("DOMAIN,a.test,DIRECT").unwrap();
        assert_eq!(rules.rule_of_domain("a.test").order(), 0);
        let rules = load("DOMAIN,a.test,DIRECT\nDOMAIN,b.test,REJECT").unwrap();
        assert_eq!(rules.rule_of_domain("b.test").order(), 1);
    }

    // -- MMDB fixtures -------------------------------------------------------
    //
    // A hand-built MaxMind DB file in the real format (the same one the
    // vendored libmaxminddb reads): a 24-bit-pointer search tree whose only
    // populated leaf hangs off the `::/96` + v4-bits path to 8.8.8.8, the
    // 16-byte separator, one data record, and the metadata map behind the
    // `MaxMind.com` marker.
    mod mmdb {
        /// One 24-bit record: two big-endian 3-byte pointers.
        fn node(l: u32, r: u32) -> [u8; 6] {
            let (l, r) = (l.to_be_bytes(), r.to_be_bytes());
            [l[1], l[2], l[3], r[1], r[2], r[3]]
        }

        fn map(buf: &mut Vec<u8>, n: u8) {
            buf.push(0xE0 | n);
        }
        fn str_(buf: &mut Vec<u8>, s: &str) {
            buf.push(0x40 | s.len() as u8);
            buf.extend_from_slice(s.as_bytes());
        }
        fn u16_(buf: &mut Vec<u8>, v: u16) {
            let b = v.to_be_bytes();
            let len = if b[0] == 0 { 1 } else { 2 };
            buf.push(0xA0 | len);
            buf.extend_from_slice(&b[2 - len as usize..]);
        }
        fn u32_(buf: &mut Vec<u8>, v: u32) {
            let b = v.to_be_bytes();
            let pad = b.iter().take_while(|&&x| x == 0).count();
            let len = (4 - pad) as u8;
            buf.push(0xC0 | len);
            buf.extend_from_slice(&b[pad..]);
        }
        fn u64_(buf: &mut Vec<u8>, v: u64) {
            // Type 9 is extended: control byte carries just the size and a
            // second byte holds `type - 7`.
            buf.extend_from_slice(&[0x08, 0x02]);
            buf.extend_from_slice(&v.to_be_bytes());
        }
        fn array(buf: &mut Vec<u8>, n: u8) {
            // Type 11, extended the same way.
            buf.extend_from_slice(&[n, 0x04]);
        }

        /// The data record an ASN database keeps per leaf.
        pub fn asn_record(asn: u32) -> Vec<u8> {
            let mut d = Vec::new();
            map(&mut d, 1);
            str_(&mut d, "autonomous_system_number");
            u32_(&mut d, asn);
            d
        }

        /// The record a country database keeps.
        pub fn country_record(code: &str) -> Vec<u8> {
            let mut d = Vec::new();
            map(&mut d, 1);
            str_(&mut d, "country");
            map(&mut d, 1);
            str_(&mut d, "iso_code");
            str_(&mut d, code);
            d
        }

        /// Wrap a record in a whole database file. The tree has 128 nodes:
        /// the first 96 force a left edge each (the `::/96` prefix an IPv4
        /// lookup rides in on), and nodes 96..127 follow the bits of `target`.
        /// Everything off that path points at `node_count` — the miss marker.
        pub fn build(target: std::net::Ipv4Addr, db_type: &str, record: &[u8]) -> Vec<u8> {
            const NODES: usize = 128;
            const EMPTY: u32 = NODES as u32;
            const SEP: u32 = 16;
            let bits = u32::from(target);
            let mut buf = Vec::new();
            for i in 0..NODES {
                // i < 96: the IPv4 carrier prefix, always bit 0 (left).
                // i >= 96: bit i-96 of the target address, MSB first.
                let dir = if i < 96 {
                    0
                } else {
                    ((bits >> (127 - i)) & 1) as usize
                };
                // The last node on the path points into the data section:
                // value = node_count + separator + data offset (0).
                let on_path = if i == NODES - 1 {
                    NODES as u32 + SEP
                } else {
                    i as u32 + 1
                };
                let (mut l, mut r) = (EMPTY, EMPTY);
                if dir == 0 {
                    l = on_path;
                } else {
                    r = on_path;
                }
                buf.extend_from_slice(&node(l, r));
            }
            buf.extend_from_slice(&[0u8; 16]);
            buf.extend_from_slice(record);
            // Metadata: marker, then the map the reader validates.
            buf.extend_from_slice(b"\xab\xcd\xefMaxMind.com");
            let mut m = Vec::new();
            map(&mut m, 9);
            str_(&mut m, "binary_format_major_version");
            u16_(&mut m, 2);
            str_(&mut m, "binary_format_minor_version");
            u16_(&mut m, 0);
            str_(&mut m, "build_epoch");
            u64_(&mut m, 1_700_000_000);
            str_(&mut m, "database_type");
            str_(&mut m, db_type);
            str_(&mut m, "description");
            map(&mut m, 1);
            str_(&mut m, "en");
            str_(&mut m, "test database");
            str_(&mut m, "ip_version");
            u16_(&mut m, 6);
            str_(&mut m, "languages");
            array(&mut m, 1);
            str_(&mut m, "en");
            str_(&mut m, "node_count");
            u32_(&mut m, NODES as u32);
            str_(&mut m, "record_size");
            u16_(&mut m, 24);
            buf.extend_from_slice(&m);
            buf
        }

        /// 8.8.8.8 carries the only record; 7.7.7.7 is the natural miss.
        pub const TARGET: std::net::Ipv4Addr = std::net::Ipv4Addr::new(8, 8, 8, 8);
        pub const MISS: std::net::Ipv4Addr = std::net::Ipv4Addr::new(7, 7, 7, 7);
    }

    fn rules_with_mmdb(text: &str, asn: Option<u32>, country: Option<&str>) -> Rules {
        let mut rules = load(text).unwrap();
        if let Some(a) = asn {
            rules.asn_db = Some(
                Mmdb::from_source(mmdb::build(
                    mmdb::TARGET,
                    "GeoLite2-ASN",
                    &mmdb::asn_record(a),
                ))
                .expect("asn fixture parses"),
            );
        }
        if let Some(c) = country {
            rules.geoip_db = Some(
                Mmdb::from_source(mmdb::build(
                    mmdb::TARGET,
                    "GeoLite2-Country",
                    &mmdb::country_record(c),
                ))
                .expect("geoip fixture parses"),
            );
        }
        rules
    }

    #[test]
    fn an_ip_asn_rule_matches_through_the_database() {
        let rules = rules_with_mmdb("IP-ASN,13335,PROXY\nFINAL,DIRECT", Some(13335), None);
        let d = rules.rule_of_host("8.8.8.8", false);
        assert!(d.is_vpn(), "the ASN tier answered");
        assert_eq!(
            d.query.as_deref(),
            Some("13335"),
            "the asn becomes the query"
        );
        let d = rules.rule_of_host("7.7.7.7", false);
        assert!(d.is_final_rule(), "a miss falls through to FINAL");
    }

    #[test]
    fn geoip_is_last_resort_only() {
        // A matching CIDR and a matching GeoIP: the CIDR keeps the decision —
        // GeoIP never competes on order, it only fills a vacuum.
        let rules = rules_with_mmdb(
            "IP-CIDR,8.8.8.8/32,DIRECT\nGEOIP,CN,REJECT\nFINAL,PROXY",
            None,
            Some("CN"),
        );
        let d = rules.rule_of_host("8.8.8.8", false);
        assert!(d.is_direct(), "the CIDR match survives the GeoIP hit");
        // With no CIDR match the GeoIP code is adopted and becomes the query.
        let rules = rules_with_mmdb("GEOIP,CN,REJECT\nFINAL,PROXY", None, Some("CN"));
        let d = rules.rule_of_host("8.8.8.8", false);
        assert!(d.is_reject());
        assert_eq!(d.query.as_deref(), Some("CN"));
    }

    #[test]
    fn an_asn_rule_wins_only_on_a_lower_order() {
        // The CIDR rule comes first (order 0); the ASN rule's order 1 is not
        // strictly lower, so the earlier rule stands.
        let rules = rules_with_mmdb(
            "IP-CIDR,8.8.8.8/32,DIRECT\nIP-ASN,13335,REJECT\nFINAL,PROXY",
            Some(13335),
            None,
        );
        assert!(rules.rule_of_host("8.8.8.8", false).is_direct());
        // Reversed: the ASN rule's order 0 beats the CIDR's order 1.
        let rules = rules_with_mmdb(
            "IP-ASN,13335,REJECT\nIP-CIDR,8.8.8.8/32,DIRECT\nFINAL,PROXY",
            Some(13335),
            None,
        );
        assert!(rules.rule_of_host("8.8.8.8", false).is_reject());
    }

    #[test]
    fn an_asn_dict_without_a_database_is_inert() {
        // `asnMmdb` nil: the parsed rules exist but nothing consults them.
        let rules = rules_with_mmdb("IP-ASN,13335,PROXY\nFINAL,DIRECT", None, None);
        let d = rules.rule_of_host("8.8.8.8", false);
        assert!(d.is_final_rule());
        assert!(d.is_direct());
    }

    #[test]
    fn the_order_gate_skips_the_database_entirely() {
        // minAsnValue 1 >= the CIDR match's order 0: the ASN lookup cannot
        // change the answer, and the result keeps the CIDR's.
        let rules = rules_with_mmdb(
            "IP-CIDR,8.8.8.8/32,REJECT\nIP-ASN,13335,DIRECT\nFINAL,PROXY",
            Some(13335),
            None,
        );
        assert!(rules.rule_of_host("8.8.8.8", false).is_reject());
        assert_eq!(rules.min_asn_order, 1);
        assert_eq!(rules.min_geoip_order, u32::MAX, "no geoip rules");
    }

    // -- user-agent tier ------------------------------------------------------

    #[test]
    fn user_agent_first_glob_match_wins() {
        let rules =
            load("USER-AGENT,*bot*,UA-BOT\nUSER-AGENT,curl*,UA-CURL\nFINAL,DIRECT").unwrap();
        let d = rules.rule_of_user_agent("mybot/1.0");
        assert_eq!(d.rule_type(), TYPE_UA as u8);
        assert_eq!(d.name.as_deref(), Some("UA-BOT"));
        assert_eq!(d.query.as_deref(), Some("*bot*"));
        let d = rules.rule_of_user_agent("curl/8.0");
        assert_eq!(d.name.as_deref(), Some("UA-CURL"));
        // A miss answers FINAL with the UA string as the query.
        let d = rules.rule_of_user_agent("firefox");
        assert!(d.is_final_rule());
        assert_eq!(d.query.as_deref(), Some("firefox"));
    }

    #[test]
    fn user_agent_tier_competes_with_the_host_on_order() {
        // The host rule (order 0) sits ahead of the whole UA table — it wins
        // without the UA string ever being consulted.
        let rules =
            load("DOMAIN,example.com,DIRECT\nUSER-AGENT,*bot*,REJECT\nFINAL,PROXY").unwrap();
        let d = rules.rule_of_user_agent_host("mybot/1.0", "example.com");
        assert!(d.is_direct());
        assert_eq!(d.query.as_deref(), Some("example.com"));

        // Reversed orders: the UA rule outranks the host's, so it wins.
        let rules =
            load("USER-AGENT,*bot*,REJECT\nDOMAIN,example.com,DIRECT\nFINAL,PROXY").unwrap();
        let d = rules.rule_of_user_agent_host("mybot/1.0", "example.com");
        assert!(d.is_reject());
        assert_eq!(d.query.as_deref(), Some("*bot*"));

        // An unmatched host (FINAL, order 0xFFFF) always yields to a UA hit.
        let d = rules.rule_of_user_agent_host("mybot/1.0", "other.test");
        assert!(d.is_reject());

        // An unmatched UA yields to whatever the host produced — here FINAL.
        let d = rules.rule_of_user_agent_host("firefox", "other.test");
        assert!(d.is_final_rule());
        assert!(d.is_vpn(), "FINAL,PROXY answered");
    }

    #[test]
    fn a_winning_user_agent_rule_marks_needs_resolve() {
        // Host is a domain that hits no rule: flags|2 (domain path) and the
        // CIDR rule at order 0 outranks the UA winner — resolving the name
        // could still flip the answer, so the result asks for it.
        let rules =
            load("IP-CIDR,10.0.0.0/8,REJECT\nUSER-AGENT,*bot*,PROXY\nFINAL,DIRECT").unwrap();
        let d = rules.rule_of_user_agent_host("mybot/1.0", "example.com");
        assert!(d.is_vpn());
        assert!(d.flags & F_NEEDS_RESOLVE != 0);

        // The CIDR bound (order 2) is behind the UA winner — no resolve can
        // change the answer, so the flag stays clear.
        let rules =
            load("USER-AGENT,*bot*,PROXY\nIP-CIDR,10.0.0.0/8,REJECT\nFINAL,DIRECT").unwrap();
        let d = rules.rule_of_user_agent_host("mybot/1.0", "example.com");
        assert!(d.is_vpn());
        assert!(d.flags & F_NEEDS_RESOLVE == 0);
    }

    #[test]
    fn user_agent_tier_needs_a_string_and_rules() {
        let rules =
            load("DOMAIN,example.com,REJECT\nUSER-AGENT,*bot*,DIRECT\nFINAL,PROXY").unwrap();
        // No UA string: the host decision stands alone.
        let d = rules.rule_of_user_agent_host("", "example.com");
        assert!(d.is_reject());
        // No UA rules at all: same.
        let rules = load("DOMAIN,example.com,REJECT\nFINAL,PROXY").unwrap();
        let d = rules.rule_of_user_agent_host("mybot/1.0", "example.com");
        assert!(d.is_reject());
        // Routing mode answers without consulting either tier.
        let mut rules = load("USER-AGENT,*bot*,DIRECT\nFINAL,PROXY").unwrap();
        rules.routing_type = 1;
        let d = rules.routing_rule_of_user_agent_host("mybot/1.0", "x.test");
        assert_eq!(d.value, ROUTING_PROXY);
    }

    // -- url-rewrite tier ------------------------------------------------------

    #[test]
    fn url_rewrite_needs_the_scheme_shape_and_enable() {
        let rules =
            load("[URL Rewrite]\n^https?://a\\.test http://b.test 302\nFINAL,PROXY").unwrap();
        // A real URL matches: value = 0xB | direct | byte1-high 1.
        let d = rules.rule_of_url("http://a.test/x", None).unwrap();
        assert_eq!(d.rule_type(), 0xB);
        assert!(d.is_direct());
        assert!(d.is_redirect());
        assert_eq!(d.url.as_deref(), Some("http://b.test/x"));
        // Too short to carry "xxxx://" — the tier passes the routing result.
        let d = rules.rule_of_url("a.test", None);
        assert!(d.is_none());
        // index 6 is not '/'.
        let d = rules.rule_of_url("http:/a.test", None);
        assert!(d.is_none());
        // rewrite-enable = false turns the tier off entirely.
        let rules = load(
            "rewrite-enable = false\n[URL Rewrite]\n^https?://a\\.test http://b.test 302\nFINAL,PROXY",
        )
        .unwrap();
        assert!(rules.rule_of_url("http://a.test/x", None).is_none());
    }

    #[test]
    fn url_rewrite_two_field_line_and_substitution() {
        // `pattern policy` — no third field — means the "_" replacement.
        let rules = load(
            "[URL Rewrite]\n^https?://a\\.test/ 302\n^https?://m\\.test/(.*) http://n.test/$1 302\nFINAL,DIRECT",
        )
        .unwrap();
        // First rule matches first — the whole match is replaced by "_"... but
        // "302" is the policy here: field2 absent, so policy = "302" verbatim.
        let d = rules.rule_of_url("http://a.test/x", None).unwrap();
        assert!(d.is_redirect());
        // The second rule splices capture group 1 into the rewrite.
        let d = rules.rule_of_url("https://m.test/path?q=1", None).unwrap();
        assert_eq!(d.url.as_deref(), Some("http://n.test/path?q=1"));
    }

    #[test]
    fn url_regex_dash_is_type_a_and_match_only() {
        // replacement "-": a non-rewrite rule — URL-REGEX, type 0xA, and
        // `replaceMatchesWithString:` answers nil + matched: the result's
        // url is nil (the matched input lands on the RULE's `url` field,
        // which is logging surface this port doesn't carry).
        let rules = load("[URL Rewrite]\n^https?://ads\\. - REJECT\nFINAL,DIRECT").unwrap();
        let d = rules.rule_of_url("http://ads.example.com/", None).unwrap();
        assert_eq!(d.rule_type(), 0xA);
        assert!(d.is_reject());
        assert!(d.url.is_none());
        assert!(!d.is_redirect() && !d.is_header());
    }

    #[test]
    fn url_rewrite_named_and_reject_policies() {
        let rules = load(
            "[URL Rewrite]\n^http://a\\. - WORK\n^http://b\\. - REJECT-IMG\n^http://c\\. - DIRECT\nFINAL,PROXY",
        )
        .unwrap();
        // Named policy: vpn bit + the 0x3F sentinel, name resolved.
        let d = rules.rule_of_url("http://a.x/", None).unwrap();
        assert!(d.is_vpn());
        assert_eq!(d.name.as_deref(), Some("WORK"));
        // REJECT-*: reject bit + the option subtype in byte1.
        let d = rules.rule_of_url("http://b.x/", None).unwrap();
        assert!(d.is_reject());
        assert_eq!(action_subtype(d.value), 3, "IMG is option 3");
        let d = rules.rule_of_url("http://c.x/", None).unwrap();
        assert!(d.is_direct());
    }

    #[test]
    fn url_header_wraps_the_user_agent_host_result() {
        let rules = load(
            "[URL Rewrite]\n^http://h\\. - HEADER\n[Rule]\nUSER-AGENT,*bot*,REJECT\nFINAL,DIRECT",
        )
        .unwrap();
        let d = rules.rule_of_url_user_agent_host("http://h.x/", "mybot", "h.x");
        assert!(d.is_header(), "HEADER stays a header result");
        // The chained result carries the UA/host decision.
        let inner = d.result.as_deref().expect("chained result");
        assert!(inner.is_reject());
        // A non-HEADER url match stands alone — no chain.
        let rules = load("[URL Rewrite]\n^http://h\\. - DIRECT\nFINAL,PROXY").unwrap();
        let d = rules.rule_of_url_user_agent_host("http://h.x/", "ua", "h.x");
        assert!(d.is_direct());
        assert!(d.result.is_none());
    }

    #[test]
    fn url_routing_mode_whitelists_rewrites() {
        // routingType 1|2 keeps only 302/307/HEADER — plus REJECT* when the
        // always-reject flag is set.
        let rules = load_with_routing(
            "always-reject-url-rewrite = true\n[URL Rewrite]\n^http://a\\. - REJECT\n^http://b\\. - DIRECT\n^http://c\\. http://d.test 302\nFINAL,PROXY",
            1,
        )
        .unwrap();
        assert!(rules.rule_of_url("http://a.x/", None).unwrap().is_reject());
        assert!(
            rules.rule_of_url("http://b.x/", None).is_none(),
            "named policies filtered"
        );
        assert!(rules
            .rule_of_url("http://c.x/", None)
            .unwrap()
            .is_redirect());
        // Without the flag, REJECT rewrites drop too.
        let rules =
            load_with_routing("[URL Rewrite]\n^http://a\\. - REJECT\nFINAL,DIRECT", 1).unwrap();
        assert!(rules.rule_of_url("http://a.x/", None).is_none());
        // routingRuleOfUrl wraps nil in the routing result.
        assert_eq!(
            rules.routing_rule_of_url("http://a.x/").value,
            ROUTING_PROXY
        );
    }

    // -- logical rules (`DLWLogicalRule` / `DLWMatchContext`) ----------------

    fn meta(domain: Option<&str>, ip: Option<&str>, port: u16) -> Meta {
        Meta {
            domain: domain.map(|s| s.to_string()),
            host: domain.map(|s| s.to_string()),
            dest_ip: ip.map(|s| s.to_string()),
            port,
            ..Default::default()
        }
    }

    /// `match_logical` over a FINAL,DIRECT base — the pair
    /// `matchWithRules:meta:result:block:` takes. Answers the substituted
    /// decision, or None when the base survived.
    fn drive(rules: &Rules, meta: &Meta) -> Option<Decision> {
        let base = rules.rule_of_domain(meta.domain.as_deref().unwrap_or(""));
        logical(rules, meta, &base, &mut |_| None)
    }

    /// The drive as the call sites run it: `match_logical` mutates the
    /// running decision in place; a substitution is observable as a changed
    /// value (the resolved flag does not count as a substitution).
    fn logical(
        rules: &Rules,
        meta: &Meta,
        base: &Decision,
        resolve: &mut dyn FnMut(&Meta) -> Option<String>,
    ) -> Option<Decision> {
        let mut meta = meta.clone();
        let mut d = base.clone();
        rules.match_logical(&mut meta, &mut d, resolve);
        if d.value == base.value && d.name == base.name && d.query == base.query {
            None
        } else {
            Some(d)
        }
    }

    #[test]
    fn a_logical_leaf_matches_domain_exact_keyword_suffix() {
        let rules = load(
            "AND,((DOMAIN,exact.test)),PROXY\nOR,((DOMAIN-KEYWORD,kw)),REJECT\nOR,((DOMAIN-SUFFIX,suf.test)),DIRECT\nFINAL,DIRECT",
        )
        .unwrap();
        assert_eq!(rules.logical_rules.len(), 3);
        let base = rules.rule_of_domain("x.test");
        // DOMAIN is exact only.
        let m = meta(Some("exact.test"), None, 80);
        let d = logical(&rules, &m, &base, &mut |_| None).unwrap();
        assert!(d.is_vpn());
        assert_eq!(d.query.as_deref(), Some("AND,((DOMAIN,exact.test))"));
        let m = meta(Some("sub.exact.test"), None, 80);
        assert!(logical(&rules, &m, &base, &mut |_| None).is_none());
        // KEYWORD/SUFFIX through OR.
        let m = meta(Some("a.kw.b"), None, 80);
        assert!(logical(&rules, &m, &base, &mut |_| None)
            .unwrap()
            .is_reject());
        let m = meta(Some("deep.suf.test"), None, 80);
        assert!(logical(&rules, &m, &base, &mut |_| None)
            .unwrap()
            .is_direct());
    }

    #[test]
    fn host_variants_and_wildcard_match() {
        let rules = load(
            "OR,((HOST,h.test)),PROXY\nOR,((HOST-KEYWORD,hk)),PROXY\nOR,((HOST-SUFFIX,.hs.test)),PROXY\nOR,((DOMAIN-WILDCARD,w?ld.test)),REJECT\nFINAL,DIRECT",
        )
        .unwrap();
        let base = rules.rule_of_domain("z.test");
        for name in ["h.test", "x-hk-y", "a.hs.test"] {
            let m = Meta {
                host: Some(name.to_string()),
                port: 1,
                ..Default::default()
            };
            let d = logical(&rules, &m, &base, &mut |_| None);
            assert!(d.is_some_and(|d| d.is_vpn()), "{name} should vpn");
        }
        let m = meta(Some("wild.test"), None, 1);
        assert!(logical(&rules, &m, &base, &mut |_| None).is_some_and(|d| d.is_reject()));
        // `?` needs exactly one char — `wld` is too short.
        let m = meta(Some("wld.test"), None, 1);
        assert!(logical(&rules, &m, &base, &mut |_| None).is_none());
    }

    /// `resolvePtrWithDomain:` — `use-local-host-item-for-proxy` gates the
    /// `[Host]` consult; an exact type-0 record answers a random item and a
    /// type-1 its value, while `server:`/`script:` records and wildcard hits
    /// (`type|0x10`) stay on DNS.
    #[test]
    fn use_local_host_item_for_proxy_gates_the_host_consult() {
        let text = "use-local-host-item-for-proxy = true\n[Host]\n\
                    ip.test = 10.0.0.9\n\
                    multi.test = 10.0.0.8,10.0.0.9\n\
                    ptr.test = real.test\n\
                    srv.test = server:8.8.8.8\n\
                    *.wild.test = 10.0.0.1\n\
                    FINAL,DIRECT";
        let rules = load(text).unwrap();
        assert_eq!(rules.resolve_ptr("ip.test"), Some("10.0.0.9"));
        assert_eq!(rules.resolve_ptr("ptr.test"), Some("real.test"));
        let multi = rules.resolve_ptr("multi.test");
        assert!(
            multi == Some("10.0.0.8") || multi == Some("10.0.0.9"),
            "an IP record picks an item: {multi:?}"
        );
        // Raw `type` decides: a server record (2) and a wildcard hit
        // (0x10) never substitute.
        assert_eq!(rules.resolve_ptr("srv.test"), None);
        assert_eq!(rules.resolve_ptr("x.wild.test"), None);
        assert_eq!(rules.resolve_ptr("unknown.test"), None);

        let off = load("[Host]\nip.test = 10.0.0.9\nFINAL,DIRECT").unwrap();
        assert_eq!(off.resolve_ptr("ip.test"), None, "the key gates it");
    }

    #[test]
    fn and_or_not_composites_short_circuit() {
        let rules =
            load("AND,((DOMAIN-SUFFIX,a.test),(DOMAIN-KEYWORD,kw)),PROXY\nFINAL,DIRECT").unwrap();
        let base = rules.rule_of_domain("z.test");
        // AND needs both.
        let m = meta(Some("x.a.test"), None, 1);
        assert!(logical(&rules, &m, &base, &mut |_| None).is_none());
        let m = meta(Some("kw.a.test"), None, 1);
        assert!(logical(&rules, &m, &base, &mut |_| None).unwrap().is_vpn());
        // NOT inverts its first child.
        let rules = load("NOT,((DOMAIN-SUFFIX,n.test)),REJECT\nFINAL,DIRECT").unwrap();
        let base = rules.rule_of_domain("z.test");
        let m = meta(Some("x.test"), None, 1);
        assert!(logical(&rules, &m, &base, &mut |_| None)
            .unwrap()
            .is_reject());
        let m = meta(Some("y.n.test"), None, 1);
        assert!(logical(&rules, &m, &base, &mut |_| None).is_none());
    }

    #[test]
    fn empty_composites_follow_the_exhausted_mask() {
        // The scanner produces nothing for `()` — a lone composite name with
        // an empty group drops at `ruleWithOperator`, so build the shapes
        // directly to test `matchWithMeta:`'s mask tail.
        let and = LogicalRule::init("AND", vec![]);
        let mut res = false;
        let rules = Rules::default();
        assert!(
            and.match_meta(&Meta::default(), &rules, &mut res),
            "empty AND matches"
        );
        let or = LogicalRule::init("OR", vec![]);
        assert!(
            !or.match_meta(&Meta::default(), &rules, &mut res),
            "empty OR does not"
        );
        let not = LogicalRule::init("NOT", vec![]);
        assert!(
            not.match_meta(&Meta::default(), &rules, &mut res),
            "empty NOT matches"
        );
        let set = LogicalRule::init("RULE-SET", vec![]);
        assert!(!set.match_meta(&Meta::default(), &rules, &mut res));
        // `matchDomain:` — the same tail: empty AND is a domain match too.
        assert!(and.match_domain("x.test"));
        assert!(!or.match_domain("x.test"));
    }

    #[test]
    fn port_protocol_and_network_leaves() {
        let rules = load(
            "OR,((DEST-PORT,8080-8090),(DST-PORT,>=9000)),PROXY\nAND,((PROTOCOL,tcp)),REJECT\nOR,((NETWORK,udp)),PROXY\nFINAL,DIRECT",
        )
        .unwrap();
        let base = rules.rule_of_domain("x.test");
        let m = meta(Some("x.test"), None, 8085);
        assert!(logical(&rules, &m, &base, &mut |_| None).unwrap().is_vpn());
        let m = meta(Some("x.test"), None, 9500);
        assert!(logical(&rules, &m, &base, &mut |_| None).unwrap().is_vpn());
        // Ports miss → AND PROTOCOL tcp fires.
        let m = Meta {
            port: 80,
            protocol: Some("TCP".into()),
            ..meta(Some("x.test"), None, 80)
        };
        assert!(logical(&rules, &m, &base, &mut |_| None)
            .unwrap()
            .is_reject());
        // A TCP ask matches the HTTP-* protocol spellings.
        let m = Meta {
            port: 80,
            protocol: Some("HTTP".into()),
            ..meta(Some("x.test"), None, 80)
        };
        assert!(logical(&rules, &m, &base, &mut |_| None)
            .unwrap()
            .is_reject());
        // NETWORK udp — but the first OR lists ports only; NETWORK leaf is a
        // separate rule. meta.protocol UDP fires it.
        let m = Meta {
            port: 1,
            protocol: Some("UDP".into()),
            ..meta(Some("x.test"), None, 1)
        };
        assert!(logical(&rules, &m, &base, &mut |_| None).unwrap().is_vpn());
        // QUIC arg matches quic_matched.
        let rules = load("OR,((NETWORK,quic)),PROXY\nFINAL,DIRECT").unwrap();
        let base = rules.rule_of_domain("x.test");
        let m = Meta {
            port: 1,
            protocol: Some("UDP".into()),
            quic_matched: true,
            ..meta(Some("x.test"), None, 1)
        };
        assert!(logical(&rules, &m, &base, &mut |_| None).unwrap().is_vpn());
    }

    #[test]
    fn ip_leaves_resolve_then_match() {
        let rules = load("AND,((IP-CIDR,10.9.0.0/16)),PROXY\nFINAL,DIRECT").unwrap();
        let base = rules.rule_of_domain("x.test");
        // No dest_ip yet — the CIDR leaf asks for resolution; the detour
        // supplies it and the same rule re-drives to a match.
        let m = meta(Some("x.test"), None, 443);
        let d = logical(&rules, &m, &base, &mut |meta| {
            assert_eq!(meta.final_host(), Some("x.test"));
            Some("10.9.1.1".to_string())
        })
        .unwrap();
        assert!(d.is_vpn(), "resolved destIP let the CIDR leaf match");
        // `,no-resolve` leaves never ask — a missing dest_ip is just a miss.
        let rules = load("AND,((IP-CIDR,10.9.0.0/16,no-resolve)),PROXY\nFINAL,DIRECT").unwrap();
        let base = rules.rule_of_domain("x.test");
        let m = meta(Some("x.test"), None, 443);
        assert!(logical(&rules, &m, &base, &mut |_| panic!(
            "no-resolve must not resolve"
        ))
        .is_none());
    }

    #[test]
    fn a_failed_detour_skips_and_the_flag_is_one_shot() {
        // Two needs-resolve rules: a failed detour skips the first AND the
        // `_resolved` flag means the second never asks either.
        let rules = load(
            "AND,((IP-CIDR,10.9.0.0/16)),PROXY\nAND,((IP-CIDR,10.8.0.0/16)),REJECT\nFINAL,DIRECT",
        )
        .unwrap();
        let base = rules.rule_of_domain("x.test");
        let m = meta(Some("x.test"), None, 443);
        let mut calls = 0u32;
        let out = logical(&rules, &m, &base, &mut |_| {
            calls += 1;
            None
        });
        assert!(out.is_none());
        assert_eq!(calls, 1, "one detour per drive, like `_resolved`");
    }

    #[test]
    fn logical_order_gates_and_substitutes() {
        // A logical rule listed after a direct domain rule still wins because
        // the substitution check is `result.order < rule.order` — skipped.
        let rules =
            load("DOMAIN-SUFFIX,a.test,DIRECT\nAND,((DOMAIN-SUFFIX,a.test)),PROXY\nFINAL,PROXY")
                .unwrap();
        let base = rules.rule_of_domain("x.a.test");
        assert!(base.is_direct());
        let m = meta(Some("x.a.test"), None, 1);
        assert!(
            logical(&rules, &m, &base, &mut |_| None).is_none(),
            "the logical rule's order 1 loses to the domain result's 0"
        );
        // Reversed file order — the logical rule (order 0) substitutes.
        let rules =
            load("AND,((DOMAIN-SUFFIX,a.test)),PROXY\nDOMAIN-SUFFIX,a.test,DIRECT\nFINAL,PROXY")
                .unwrap();
        let base = rules.rule_of_domain("x.a.test");
        let m = meta(Some("x.a.test"), None, 1);
        assert!(logical(&rules, &m, &base, &mut |_| None).unwrap().is_vpn());
    }

    #[test]
    fn pre_rule_of_domain_needs_a_strictly_better_order() {
        // Logical first: order 0 beats the domain rule's order 1.
        let rules =
            load("AND,((DOMAIN-SUFFIX,a.test)),PROXY\nDOMAIN-SUFFIX,a.test,DIRECT\nFINAL,DIRECT")
                .unwrap();
        assert!(rules.pre_rule_of_domain("X.A.TEST").is_vpn());
        // Domain rule first: equal-order compare keeps the domain result —
        // `v16->order >= v7->order` keeps v7.
        let rules =
            load("DOMAIN-SUFFIX,a.test,DIRECT\nAND,((DOMAIN-SUFFIX,a.test)),PROXY\nFINAL,PROXY")
                .unwrap();
        assert!(rules.pre_rule_of_domain("x.a.test").is_direct());
        // Routing modes answer the fixed result without scanning.
        let rules =
            load_with_routing("AND,((DOMAIN-SUFFIX,a.test)),PROXY\nFINAL,DIRECT", 1).unwrap();
        assert_eq!(rules.pre_rule_of_domain("x.a.test").value, ROUTING_PROXY);
    }

    #[test]
    fn user_agent_url_regex_and_src_ip_leaves() {
        let rules = load(
            "OR,((USER-AGENT,*bot*)),REJECT\nOR,((URL-REGEX,^https?://ads\\.)),PROXY\nOR,((SRC-IP,192.168.1.9)),DIRECT\nFINAL,DIRECT",
        )
        .unwrap();
        let base = rules.rule_of_domain("x.test");
        let m = Meta {
            user_agent: Some("mybot-1".into()),
            ..meta(Some("x.test"), None, 1)
        };
        assert!(logical(&rules, &m, &base, &mut |_| None)
            .unwrap()
            .is_reject());
        let m = Meta {
            url: Some("http://ads.x/a".into()),
            ..meta(Some("x.test"), None, 1)
        };
        assert!(logical(&rules, &m, &base, &mut |_| None).unwrap().is_vpn());
        let m = Meta {
            src_ip: Some("192.168.1.9".into()),
            ..meta(Some("x.test"), None, 1)
        };
        let d = logical(&rules, &m, &base, &mut |_| None).unwrap();
        assert!(d.is_direct());
        assert_eq!(d.query.as_deref(), Some("OR,((SRC-IP,192.168.1.9))"));
    }

    #[test]
    fn geoip_and_asn_leaves_read_the_mmdb() {
        let rules = rules_with_mmdb(
            "OR,((GEOIP,CN)),REJECT\nOR,((IP-ASN,13335)),PROXY\nFINAL,DIRECT",
            Some(13335),
            Some("CN"),
        );
        let base = rules.rule_of_domain("x.test");
        let m = meta(Some("x.test"), Some("8.8.8.8"), 1);
        let d = logical(&rules, &m, &base, &mut |_| None).unwrap();
        assert!(d.is_reject(), "GEOIP matched first in file order");
        let rules = rules_with_mmdb(
            "OR,((GEOIP,US)),REJECT\nOR,((IP-ASN,13335)),PROXY\nFINAL,DIRECT",
            Some(13335),
            Some("CN"),
        );
        let base = rules.rule_of_domain("x.test");
        let m = meta(Some("x.test"), Some("8.8.8.8"), 1);
        let d = logical(&rules, &m, &base, &mut |_| None).unwrap();
        assert!(d.is_vpn(), "the ASN leaf fired after GEOIP missed");
    }

    #[test]
    fn rule_set_and_domain_set_expand() {
        // `RULE-SET,LAN` — the built-in set expands to its leaf list.
        let rules = load("RULE-SET,LAN,PROXY\nFINAL,DIRECT").unwrap();
        let base = rules.rule_of_domain("x.test");
        let m = meta(Some("x.test"), Some("192.168.4.4"), 1);
        assert!(logical(&rules, &m, &base, &mut |_| None).unwrap().is_vpn());
        // DOMAIN-SET from a caller-supplied map: `.` lines are suffixes.
        let mut sets = HashMap::new();
        sets.insert(
            "ads".to_string(),
            "# comment\nads.test\n.tracker.test\nx\n".to_string(),
        );
        let rules = load_with_rule_sets("DOMAIN-SET,ads,REJECT\nFINAL,DIRECT", 0, &sets).unwrap();
        let base = rules.rule_of_domain("x.test");
        for (name, want) in [
            ("ads.test", true),
            ("deep.tracker.test", true),
            ("nope.test", false),
        ] {
            let m = meta(Some(name), None, 1);
            let got = logical(&rules, &m, &base, &mut |_| None);
            assert_eq!(got.is_some_and(|d| d.is_reject()), want, "{name}");
        }
        // `payload:` grammar: CIDR by `/`, `+.` suffix, bare name DOMAIN.
        // The `+.` prefix stays in the arg — `hasSuffix:` is literal, so
        // `+.payload.test` matches only that exact string (the original's
        // quirk, kept verbatim).
        let mut sets = HashMap::new();
        sets.insert(
            "mix".to_string(),
            "payload:\n10.0.0.0/8\n+.payload.test\nplain.test\n".to_string(),
        );
        let rules = load_with_rule_sets("RULE-SET,mix,PROXY\nFINAL,DIRECT", 0, &sets).unwrap();
        let base = rules.rule_of_domain("x.test");
        let m = meta(Some("x.test"), Some("10.1.2.3"), 1);
        assert!(logical(&rules, &m, &base, &mut |_| None).unwrap().is_vpn());
        let m = meta(Some("x.payload.test"), None, 1);
        assert!(logical(&rules, &m, &base, &mut |_| None).is_none());
        // The DOMAIN child only answers when the CIDR sibling doesn't flag
        // needs-resolve first: the shared `*resolved` short-circuits every
        // later leaf's `match && !*resolved`. A dest_ip outside the set's
        // CIDR leaves it clear, and `plain.test` matches.
        let m = meta(Some("plain.test"), Some("1.2.3.4"), 1);
        assert!(logical(&rules, &m, &base, &mut |_| None).unwrap().is_vpn());
        // Without one, the CIDR child asks for resolution — a failed detour
        // skips the whole set.
        let m = meta(Some("plain.test"), None, 1);
        assert!(logical(&rules, &m, &base, &mut |_| None).is_none());
        let m = meta(Some("plain.test"), None, 1);
        let d = logical(&rules, &m, &base, &mut |_| Some("1.2.3.4".to_string()));
        assert!(
            d.is_some_and(|d| d.is_vpn()),
            "the detour re-drives to a match"
        );
    }

    #[test]
    fn ip6_cidr_and_unknown_ops_are_unavailable() {
        // Op 16 is never `prepareIpCidr`'d so `isAvailable` drops it; op 26 is
        // the error slot. Neither survives loading.
        let rules =
            load("AND,((IP6-CIDR,::1/64)),PROXY\nAND,((NOPE,x)),REJECT\nFINAL,DIRECT").unwrap();
        assert!(rules.logical_rules.is_empty());
        let rules = load("AND,((IP-CIDR6,::1/64)),PROXY\nFINAL,DIRECT").unwrap();
        assert_eq!(rules.logical_rules.len(), 1);
        let base = rules.rule_of_domain("x.test");
        let m = meta(Some("x.test"), Some("::1"), 1);
        assert!(logical(&rules, &m, &base, &mut |_| None).unwrap().is_vpn());
    }

    #[test]
    fn port_and_network_children_sort_to_the_front() {
        // `insertObject:atIndex:0` for ops {6,7,11,19}: inside one group a
        // trailing port leaf ends up first in `arguments` — visible through
        // the description's arg order.
        let rules = load("AND,((DOMAIN,x.test),(DEST-PORT,443)),PROXY\nFINAL,DIRECT").unwrap();
        assert_eq!(
            rules.logical_rules[0].describe(),
            "AND,((DEST-PORT,443),(DOMAIN,x.test))"
        );
        let m = meta(Some("x.test"), None, 443);
        let base = rules.rule_of_domain("x.test");
        assert!(logical(&rules, &m, &base, &mut |_| None).unwrap().is_vpn());
        let m = meta(Some("x.test"), None, 80);
        assert!(logical(&rules, &m, &base, &mut |_| None).is_none());
    }

    #[test]
    fn logical_rules_block_the_routing_derivation() {
        // `setupTrieRule` derives only when every table is empty — a logical
        // rule alone keeps routing_type 0.
        let rules = load("AND,((DOMAIN,x.test)),PROXY\nFINAL,DIRECT").unwrap();
        assert_eq!(rules.routing_type, 0);
    }

    #[test]
    fn quoted_args_keep_their_commas() {
        // The scanner's quote handling: `"a,b"` is one argument.
        let rules = load("AND,((DOMAIN-KEYWORD,\"a,b\")),PROXY\nFINAL,DIRECT").unwrap();
        assert_eq!(rules.logical_rules.len(), 1);
        let base = rules.rule_of_domain("x.test");
        let m = meta(Some("x.a,b.y"), None, 1);
        // The arg keeps its quotes — the raw token is what `contains` tests.
        let _ = logical(&rules, &m, &base, &mut |_| None);
        let m = meta(Some("x.test"), None, 1);
        assert!(logical(&rules, &m, &base, &mut |_| None).is_none());
    }

    #[test]
    fn proxy_group_parses_type_items_and_parameters() {
        // `-[DLWPolicyGroup initWithName:value:]`: first component is
        // `type` lowercased, bare components are `uppercaseString` items,
        // `k=v` components are parameters stripped on both sides.
        let rules = load(
            "[Proxy Group]\n\
             grp = URL-Test, node-a, node-b, url=http://g.test, interval=60\n\
             sel = select, x, y\n\
             empty =\n",
        )
        .unwrap();
        let g = &rules.policy_groups["grp"];
        assert_eq!(g.ty, "url-test");
        assert_eq!(g.items, ["NODE-A", "NODE-B"]);
        assert_eq!(g.parameters["url"], "http://g.test");
        assert_eq!(g.parameters["interval"], "60");
        assert_eq!(rules.policy_groups["sel"].ty, "select");
        // An empty value still overwrites the init default — `type=""`.
        assert_eq!(rules.policy_groups["empty"].ty, "");
    }

    #[test]
    fn proxy_group_selected_item_contract() {
        // `selectedItem`: `policy-select-name` uppercased wins when it is
        // itself an item; otherwise the first item. `select` is an index
        // falling back to the first item when out of range.
        let rules = load(
            "[Proxy Group]\n\
             g1 = select, node-a, NODE-B, node-c, policy-select-name=node-b\n\
             g2 = select, node-a, node-b, select=1\n\
             g3 = select, node-a, node-b, select=7\n\
             g4 = select, node-a, node-b\n",
        )
        .unwrap();
        // Items arrive `uppercaseString` — every answer is uppercase.
        assert_eq!(rules.policy_groups["g1"].selected_item().unwrap(), "NODE-B");
        assert_eq!(rules.policy_groups["g2"].selected_item().unwrap(), "NODE-B");
        // Out-of-range falls back to the first item.
        assert_eq!(rules.policy_groups["g3"].selected_item().unwrap(), "NODE-A");
        assert_eq!(rules.policy_groups["g4"].selected_item().unwrap(), "NODE-A");
    }

    #[test]
    fn proxy_group_select_policy_is_case_insensitive() {
        // `selectPolicy:` — `caseInsensitiveCompare` finds the item and the
        // stored (uppercased) spelling is what `policy-select-name` keeps.
        let rules = load("[Proxy Group]\ng = select, Node-A, node-b\n").unwrap();
        let mut g = rules.policy_groups["g"].clone();
        assert!(g.select("node-a"));
        assert_eq!(g.parameters["policy-select-name"], "NODE-A");
        assert!(!g.select("node-z"));
        assert!(!g.select(""));
    }

    #[test]
    fn resolve_policy_chases_groups_with_depth_cap() {
        // `lookupMatchedPolicy:group:` — chains through groups, depth 5.
        // The binary stores items uppercased while `policyGroups` keys stay
        // verbatim: a group-to-group hop only lands when the *referenced*
        // group's name is spelled uppercase in the config.
        let rules = load(
            "[Proxy Group]\n\
             outer = select, MID\n\
             MID = select, INNER\n\
             INNER = select, leaf-node\n\
             TAILSCALE = select, leaf-node\n",
        )
        .unwrap();
        let (terminal, group) = rules.resolve_policy("outer");
        assert_eq!(terminal, "LEAF-NODE");
        assert_eq!(group.unwrap().name, "INNER");
        // Not a group — returns itself, no group.
        let (terminal, group) = rules.resolve_policy("leaf-node");
        assert_eq!(terminal, "leaf-node");
        assert!(group.is_none());
        // `TAILSCALE` the *policy name* answers itself — the group table is
        // never consulted for it.
        let (terminal, group) = rules.resolve_policy("TAILSCALE");
        assert_eq!(terminal, "TAILSCALE");
        assert!(group.is_none());
        // A group with no items answers the input name.
        let rules = load("[Proxy Group]\nempty = select\n").unwrap();
        let (terminal, group) = rules.resolve_policy("empty");
        assert_eq!(terminal, "empty");
        assert!(group.is_some());
        // Depth cap: a self-referencing uppercase group chases until the cap.
        let rules = load("[Proxy Group]\nLOOP = select, loop\n").unwrap();
        let (terminal, group) = rules.resolve_policy("LOOP");
        assert_eq!(terminal, "LOOP");
        assert!(group.is_some());
    }

    /// `-[DLWPolicyGroup policy]` + `-[DLWGroupTester policy]`'s initial
    /// `lastPolicy` — a `fallback` group answers `items[0]` (never the
    /// `select=` index), a `url-test` group answers `selectedItem` until a
    /// test round lands a winner.
    #[test]
    fn group_policy_initial_last_policy() {
        let rules = load(
            "[Proxy Group]\n\
             fb = fallback, node-a, node-b, select=1\n\
             ut = url-test, node-a, node-b, select=1\n\
             lb = load-balance, node-a, node-b\n\
             rr = random, node-a, node-b\n",
        )
        .unwrap();
        let fb = &rules.policy_groups["fb"];
        assert!(fb.is_fallback() && fb.speed_test());
        // `fallback`'s initial lastPolicy is `firstObject` — the `select=1`
        // index is a select-type arm the tester ignores. Items store
        // uppercased per `initWithName:value:`.
        assert_eq!(fb.policy().unwrap(), "NODE-A");
        assert_eq!(rules.resolve_policy("fb").0, "NODE-A");
        // `url-test` starts at `selectedItem`.
        assert_eq!(rules.resolve_policy("ut").0, "NODE-B");
        // `load-balance`/`random` are speedTest types answering
        // `selectedItem` before any probe lands.
        let lb = &rules.policy_groups["lb"];
        assert!(lb.is_load_balance() && !lb.is_fallback());
        assert!(rules.policy_groups["rr"].is_random());
        assert_eq!(rules.resolve_policy("lb").0, "NODE-A");
    }

    /// The `DLWPolicyGroup` parameter accessors — `url` keeps only an
    /// `http(s)` value; `interval`/`timeout`/`tolerance` take
    /// `intValue` with the decoded defaults (select → 86400, else 600/5/100).
    #[test]
    fn group_parameters_and_defaults() {
        let rules = load(
            "[Proxy Group]\n\
             a = url-test, n1, url=http://cp.test/g204, interval=30, timeout=2, tolerance=50\n\
             b = select, n1\n\
             c = fallback, n1, url=ftp://bad, hidden=true, use=true\n",
        )
        .unwrap();
        let a = &rules.policy_groups["a"];
        assert_eq!(a.url(), "http://cp.test/g204");
        assert_eq!(a.interval(), 30);
        assert_eq!(a.timeout(), 2);
        assert_eq!(a.tolerance(), 50);
        assert!(!a.is_hidden() && !a.is_use());
        let b = &rules.policy_groups["b"];
        assert_eq!(b.url(), "http://www.gstatic.com/generate_204");
        assert_eq!(b.interval(), 86400, "a select group re-arms daily");
        assert_eq!(b.timeout(), 5);
        let c = &rules.policy_groups["c"];
        // A non-http(s) `url` is rejected to the captive-probe default.
        assert_eq!(c.url(), "http://www.gstatic.com/generate_204");
        assert_eq!(c.interval(), 600);
        assert!(c.is_hidden() && c.is_use());
    }

    /// `-[DLWGroupTesterResult scoreForOnce]` — the 0.4/0.4/0.2 weighted
    /// exponential decay over tcp/ttfb/total milliseconds.
    #[test]
    fn group_score_matches_the_binary_formula() {
        // Sub-1 ms legs are pinned to the divisor constants.
        let fast = group_score(0.0, 0.0);
        let want = (-0.00333333333f64).exp() * 40.0
            + (-0.002f64).exp() * 40.0
            + (-0.00125f64).exp() * 20.0;
        assert!((fast - want).abs() < 1e-6);
        assert!(fast < 100.0);
        // A slow probe decays; the score never leaves [0, 100].
        assert_eq!(group_score(0.0, 0.0), group_score(0.5, 0.5));
        assert!(group_score(300.0, 500.0) < fast);
        assert_eq!(group_score(f64::MAX, f64::MAX), 0.0);
        assert!(group_score(-1.0, -1.0) <= 100.0);
    }

    #[test]
    fn close_if_proxy_chain_missing_parses() {
        let rules = load("[General]\nclose-if-proxy-chain-missing = true\n").unwrap();
        assert!(rules.close_if_proxy_chain_missing);
        let rules = load("[General]\n").unwrap();
        assert!(!rules.close_if_proxy_chain_missing);
    }

    /// `[General] force-http-engine-hosts` — a non-empty value builds
    /// the trie via `parseHttpHosts:`; absent leaves it nil.
    #[test]
    fn force_http_engine_hosts_parses() {
        let rules =
            load("[General]\nforce-http-engine-hosts = a.com, *.b.com:8080, -off.net\n").unwrap();
        let t = rules.http_hosts.expect("trie built");
        assert!(t.http_match("a.com", 80));
        assert!(t.http_match("x.b.com", 8080));
        assert!(!t.http_match("x.b.com", 80));
        assert!(!t.http_match("off.net", 80));
        // absent → nil, matching `_httpHostsTrie = nil`
        let rules = load("[General]\nproxy-test-url = http://x/\n").unwrap();
        assert!(rules.http_hosts.is_none());
    }

    /// `parseGeneral` stores `[General] proxy-test-url`/`proxy-test-udp`
    /// verbatim; absent lands the empty string.
    #[test]
    fn proxy_test_url_parses() {
        let rules =
            load("[General]\nproxy-test-url = http://cp.test/g204\nproxy-test-udp = 1.2.3.4:53\n")
                .unwrap();
        assert_eq!(rules.proxy_test_url, "http://cp.test/g204");
        assert_eq!(rules.proxy_test_udp, "1.2.3.4:53");
        let rules = load("[General]\n").unwrap();
        assert!(rules.proxy_test_url.is_empty());
        assert!(rules.proxy_test_udp.is_empty());
    }

    /// `tunIncludedRoutes`/`tunExcludedRoutes`/`exceptionDomainList` —
    /// `parseGeneral` keeps the keys only for non-empty arrays; the excluded
    /// set unions `tun-excluded-routes` and `bypass-tun`.
    #[test]
    fn general_route_lists_and_exception_domains() {
        let rules = load(
            "[General]\n\
             tun-included-routes = 10.0.0.0/8, 192.168.0.0/16\n\
             tun-excluded-routes = 1.1.1.1/32, 8.8.8.8/32\n\
             bypass-tun = 8.8.8.8/32, 224.0.0.0/24\n\
             skip-proxy = lan, localhost, *.lan\n",
        )
        .unwrap();
        assert_eq!(
            rules.tun_included_routes,
            vec!["10.0.0.0/8".to_string(), "192.168.0.0/16".to_string()]
        );
        // Union with the duplicate collapsed.
        assert_eq!(
            rules.tun_excluded_routes,
            vec![
                "1.1.1.1/32".to_string(),
                "224.0.0.0/24".to_string(),
                "8.8.8.8/32".to_string()
            ]
        );
        assert_eq!(
            rules.exception_domains,
            vec![
                "lan".to_string(),
                "localhost".to_string(),
                "*.lan".to_string()
            ]
        );
        // Empty/absent values land empty arrays.
        let rules = load("[General]\ntun-included-routes = \n").unwrap();
        assert!(rules.tun_included_routes.is_empty());
        assert!(rules.tun_excluded_routes.is_empty());
        assert!(rules.exception_domains.is_empty());
    }

    /// `hijack-dns` elements each run `addRule:` — `addr:port` with exactly one
    /// colon, `*` wildcards the address, `intValue` on the port, `inet_addr`
    /// rejects `0.0.0.0` and non-dotted text.
    #[test]
    fn hijack_dns_rules_follow_the_sets_contract() {
        let rules = load(
            "[General]\n\
             hijack-dns = *:53, 1.1.1.1:5353, 9.9.9.9:0, bad, 1.2.3.4:5:6, 0.0.0.0:9\n",
        )
        .unwrap();
        let h = &rules.hijack_dns;
        // `*:53` wildcards the address for that port.
        assert!(h.contains(Ipv4Addr::new(8, 8, 8, 8), 53));
        assert!(h.contains(Ipv4Addr::new(1, 1, 1, 1), 5353));
        // A stored port of 0 matches the address on any port.
        assert!(h.contains(Ipv4Addr::new(9, 9, 9, 9), 80));
        assert!(!h.contains(Ipv4Addr::new(1, 1, 1, 1), 54));
        assert!(!h.contains(Ipv4Addr::new(2, 2, 2, 2), 54));
    }

    /// `_stunResponseIp` — `stun-response-ip` wins on presence alone, else the
    /// `-if-reject` spelling stands in; the consumer's inet parse is what
    /// rejects an unusable string.
    #[test]
    fn stun_response_keys_fall_back_on_absence_not_emptiness() {
        let rules = load("[General]\nstun-response-ip-if-reject = 198.51.100.9\n").unwrap();
        assert_eq!(
            rules.stun_response_v4(),
            Some(Ipv4Addr::new(198, 51, 100, 9))
        );
        // A present primary — even unparseable — shadows the fallback.
        let rules = load(
            "[General]\n\
             stun-response-ip =\n\
             stun-response-ip-if-reject = 198.51.100.9\n\
             stun-response-ipv6 = ::1\n",
        )
        .unwrap();
        assert_eq!(rules.stun_response_v4(), None);
        assert_eq!(rules.stun_response_v6(), Some("::1".parse().unwrap()));
    }

    /// `-[DLWGroupTester _lookupPolicyWithHost:]` — `load-balance` is a
    /// per-host sticky round-robin: a cached member answer doesn't advance
    /// the cursor, a miss takes `items[policyIndex++]`.
    #[test]
    fn load_balance_is_a_per_host_sticky_round_robin() {
        let rules = load("[Proxy Group]\nlb = load-balance, node-a, node-b, node-c\n").unwrap();
        let g = &rules.policy_groups["lb"];
        let mut t = GroupTester::new(g);
        // Hostless consults answer `selectedItem` — no rotation.
        assert_eq!(t.policy_with_host(g, None).unwrap(), "NODE-A");
        assert_eq!(t.policy_with_host(g, None).unwrap(), "NODE-A");
        // A new host takes the cursor item and advances it.
        assert_eq!(t.policy_with_host(g, Some("h1")).unwrap(), "NODE-A");
        assert_eq!(t.policy_with_host(g, Some("h2")).unwrap(), "NODE-B");
        // A cached host sticks without consuming the cursor.
        assert_eq!(t.policy_with_host(g, Some("h1")).unwrap(), "NODE-A");
        assert_eq!(t.policy_with_host(g, Some("h3")).unwrap(), "NODE-C");
        // The cursor wraps.
        assert_eq!(t.policy_with_host(g, Some("h4")).unwrap(), "NODE-A");
    }

    /// `_resetPolicyGroup` points `policyIndex` at the incumbent so the
    /// round-robin resumes where the last answer landed.
    #[test]
    fn reset_policy_group_resumes_at_the_incumbent() {
        let rules = load("[Proxy Group]\nlb = load-balance, node-a, node-b, node-c\n").unwrap();
        let g = &rules.policy_groups["lb"];
        let mut t = GroupTester::new(g);
        t.last_policy = Some("NODE-B".to_string());
        t.reset_items(g);
        assert_eq!(t.policy_index, 1);
        assert_eq!(t.policy_with_host(g, Some("h")).unwrap(), "NODE-B");
    }

    /// `-[DLWGroupTester _lookupNextPolicy:]` — rotation drops the current
    /// name and answers the new first; an emptied ring re-seeds.
    #[test]
    fn lookup_next_policy_rotates_the_ring() {
        let rules = load("[Proxy Group]\nfb = fallback, node-a, node-b\n").unwrap();
        let g = &rules.policy_groups["fb"];
        let mut t = GroupTester::new(g);
        assert_eq!(
            t.lookup_next_policy(g, "NODE-A").unwrap(),
            "NODE-B",
            "dropping the incumbent answers the next member"
        );
        // Empty ring → lastPolicy clears and the consult re-seeds to
        // fallback's `items[0]`.
        let next = t.lookup_next_policy(g, "NODE-B");
        assert_eq!(next.as_deref(), Some("NODE-A"));
    }

    /// `-[DLWGroupTester _finishTesting]` fallback arm — `items` keeps only
    /// members with a landed result and `lastPolicy` is the first alive in
    /// declared order.
    #[test]
    fn finish_testing_fallback_picks_the_first_alive() {
        let rules = load("[Proxy Group]\nfb = fallback, node-a, node-b, node-c\n").unwrap();
        let g = &rules.policy_groups["fb"];
        let mut t = GroupTester::new(g);
        t.last_policy = Some("NODE-A".to_string());
        // node-a dead, node-b + node-c answered.
        for name in ["NODE-B", "NODE-C"] {
            t.times
                .insert(name.to_string(), TestResult::new(0.05, 0.05));
        }
        t.testing = true;
        t.finish_testing(g);
        assert_eq!(t.items, ["NODE-B", "NODE-C"]);
        assert_eq!(t.last_policy.as_deref(), Some("NODE-B"));
    }

    /// url-test winner gating — `_needsUpdatePolicyWithWinner:currentKey:`:
    /// a strictly-better score still loses when `|Δtotal| <= tolerance`.
    #[test]
    fn finish_testing_url_test_respects_the_tolerance() {
        let rules = load("[Proxy Group]\nut = url-test, node-a, node-b, tolerance=100\n").unwrap();
        let g = &rules.policy_groups["ut"];
        let mut t = GroupTester::new(g);
        t.last_policy = Some("NODE-A".to_string());
        // Incumbent 100/100, challenger 90/90 — better score but Δtotal
        // 20 < tolerance 100 → the incumbent stays.
        t.times
            .insert("NODE-A".to_string(), TestResult::new(0.1, 0.1));
        t.times
            .insert("NODE-B".to_string(), TestResult::new(0.09, 0.09));
        t.finish_testing(g);
        assert_eq!(t.last_policy.as_deref(), Some("NODE-A"));
        // Next round the challenger wins by 200 ms — beyond tolerance.
        t.times
            .insert("NODE-B".to_string(), TestResult::new(0.01, 0.01));
        t.finish_testing(g);
        assert_eq!(t.last_policy.as_deref(), Some("NODE-B"));
    }

    /// `_needsUpdatePolicyWithWinner:` — an equal `uuid` never switches even
    /// with a better score; a missing incumbent record always does.
    #[test]
    fn finish_testing_uuid_and_missing_incumbent_short_circuit() {
        let rules = load("[Proxy Group]\nut = url-test, node-a, node-b\n").unwrap();
        let g = &rules.policy_groups["ut"];
        let mut t = GroupTester::new(g);
        t.last_policy = Some("NODE-A".to_string());
        let mut a = TestResult::new(0.1, 0.1);
        a.uuid = Some("same".into());
        let mut b = TestResult::new(0.001, 0.001);
        b.uuid = Some("same".into());
        t.times.insert("NODE-A".to_string(), a);
        t.times.insert("NODE-B".to_string(), b);
        t.finish_testing(g);
        // Sorting put NODE-B first but the same uuid refuses the switch.
        assert_eq!(t.last_policy.as_deref(), Some("NODE-A"));
        // No incumbent record at all → the winner always lands.
        t.last_policy = Some("MISSING".to_string());
        t.finish_testing(g);
        assert_eq!(t.last_policy.as_deref(), Some("NODE-B"));
    }

    /// `resolve_policy_with_host` threads the destination host into the
    /// group consult; the hostless `resolve_policy` keeps `policy`.
    #[test]
    fn resolve_policy_with_host_drives_load_balance() {
        let rules = load("[Proxy Group]\nlb = load-balance, node-a, node-b\n").unwrap();
        assert_eq!(rules.resolve_policy("lb").0, "NODE-A");
        assert_eq!(rules.resolve_policy_with_host("lb", Some("a")).0, "NODE-A");
        assert_eq!(rules.resolve_policy_with_host("lb", Some("b")).0, "NODE-B");
    }

    /// `maybeVpnWithHost:name:` — the settle arms: a bound server rides into
    /// the decision, a miss shadows direct or reject, and TAILSCALE rewrites
    /// the name and sets 0x240.
    #[test]
    fn settle_server_binds_shadows_and_marks_tailscale() {
        let rules = load("DOMAIN,a.test,NODE-B\nFINAL,PROXY\n").unwrap();
        let srv = crate::backend::Server {
            title: "NODE-B".into(),
            ..Default::default()
        };
        // A resolvable name binds its server — the vpn bit stays set.
        let mut d = rules.routing_rule_of_domain_ip_port(Some("a.test"), None, 443);
        assert!(d.vpn_pending());
        rules.settle_server(&mut d, Some(srv.clone()));
        assert!(d.is_vpn());
        assert_eq!(d.server.as_ref().map(|s| s.title.as_str()), Some("NODE-B"));
        // A name nothing claims shadows direct; REJECT-prefixed shadows reject.
        let mut d = rules.routing_rule_of_domain_ip_port(Some("a.test"), None, 443);
        rules.settle_server(&mut d, None);
        assert!(d.is_direct() && !d.is_vpn() && !d.is_reject());
        let rules = load("DOMAIN,a.test,REJECT-FOO\nFINAL,PROXY\n").unwrap();
        let mut d = rules.routing_rule_of_domain_ip_port(Some("a.test"), None, 443);
        rules.settle_server(&mut d, None);
        assert!(d.is_reject() && !d.is_reject_drop());
        // TAILSCALE: name rewritten, no server bound, flags 0x240.
        let rules = load("DOMAIN,a.test,TAILSCALE\nFINAL,PROXY\n").unwrap();
        let mut d = rules.routing_rule_of_domain_ip_port(Some("a.test"), None, 443);
        assert!(d.is_tailscale());
        rules.settle_server(&mut d, Some(srv));
        assert!(d.is_tailscale() && d.server.is_none());
        assert_eq!(d.name.as_deref(), Some("TAILSCALE"));
        // A settled or non-vpn decision is untouched.
        let mut d = rules.routing_rule_of_domain_ip_port(Some("a.test"), None, 443);
        rules.settle_server(&mut d, None);
        let before = d.flags;
        rules.settle_server(&mut d, None);
        assert_eq!(d.flags, before);
        let rules = load("DOMAIN,a.test,DIRECT\nFINAL,PROXY\n").unwrap();
        let mut d = rules.routing_rule_of_domain_ip_port(Some("a.test"), None, 443);
        rules.settle_server(&mut d, None);
        assert!(d.is_direct() && d.server.is_none());
    }

    /// `-[DLWServer supportsFallback]` + `PolicyFeedback fallback` — the
    /// streak's first failure is absorbed (log-only in the binary), the
    /// second rotates the producing group's tester ring, and a success
    /// re-arms the absorb.
    #[test]
    fn policy_feedback_absorbs_once_then_rotates_the_group() {
        let rules = load("[Proxy Group]\nfb = fallback, NODE-A, NODE-B\n\nFINAL,PROXY\n").unwrap();
        let srv = crate::backend::Server {
            title: "NODE-A".into(),
            ..Default::default()
        };
        // The dial path resolved "fb" → NODE-A first, seeding the tester
        // ring's `lastPolicy` — the failure feedback then starts there.
        let (terminal, group) = rules.resolve_policy("fb");
        assert_eq!(terminal, "NODE-A");
        assert_eq!(group.map(|g| g.name.as_str()), Some("fb"));
        // Fresh node: the first failure consult is absorbed, fails 0→1.
        assert_eq!(
            rules.policy_fallback(Some(&srv), Some("fb")),
            FeedbackOutcome::Absorbed
        );
        assert_eq!(srv.fails(), 1);
        // Marked node with a nonzero streak — the next failure rotates.
        match rules.policy_fallback(Some(&srv), Some("fb")) {
            FeedbackOutcome::Rotated { group, item } => {
                assert_eq!((group.as_str(), item.as_str()), ("fb", "NODE-B"));
            }
            other => panic!("expected rotation, got {other:?}"),
        }
        // `success` re-arms: fails=0 → the next failure is absorbed again.
        rules.policy_success(&srv);
        assert_eq!(srv.fails(), 0);
        assert!(matches!(
            rules.policy_fallback(Some(&srv), Some("fb")),
            FeedbackOutcome::Absorbed
        ));
        // No server — the group arm still rotates.
        assert!(matches!(
            rules.policy_fallback(None, Some("fb")),
            FeedbackOutcome::Rotated { .. }
        ));
        // No group — nothing to rotate.
        assert_eq!(
            rules.policy_fallback(Some(&srv), None),
            FeedbackOutcome::Idle
        );
        // A non-fallback group never rotates — the binary's `[group next]`
        // arm is `isFallback`-gated (other kinds would take the
        // running-server switch, which has no surface here). `srv` is
        // still marked, so its absorb gate is spent for this consult.
        let rules = load("[Proxy Group]\nurl = url-test, NODE-A, NODE-B\n\nFINAL,PROXY\n").unwrap();
        let srv2 = crate::backend::Server {
            title: "NODE-A".into(),
            ..Default::default()
        };
        // Spend the absorb first, then confirm Idle rather than Rotated.
        assert_eq!(
            rules.policy_fallback(Some(&srv2), Some("url")),
            FeedbackOutcome::Absorbed
        );
        assert_eq!(
            rules.policy_fallback(Some(&srv2), Some("url")),
            FeedbackOutcome::Idle
        );
    }

    /// `settle_server_with_group` — the `serverWithName:group:` out-param
    /// lands on the decision so the feedback pair survives to the dial.
    #[test]
    fn settle_server_with_group_keeps_the_producing_group() {
        let rules = load("DOMAIN,a.test,NODE-B\nFINAL,PROXY\n").unwrap();
        let srv = crate::backend::Server {
            title: "NODE-B".into(),
            ..Default::default()
        };
        let mut d = rules.routing_rule_of_domain_ip_port(Some("a.test"), None, 443);
        rules.settle_server_with_group(
            &mut d,
            Some(crate::backend::BoundAnswer {
                server: Some(srv),
                group: Some("fb".to_string()),
                name: None,
            }),
        );
        assert_eq!(d.server.as_ref().map(|s| s.title.as_str()), Some("NODE-B"));
        assert_eq!(d.group.as_deref(), Some("fb"));
    }

    /// `isTailscale` — value bit 34 and the chained result's answer both
    /// count, like the binary's four-way check.
    #[test]
    fn is_tailscale_reads_the_value_bit_and_chain() {
        let d = Decision::new(1u64 << 34);
        assert!(d.is_tailscale());
        let mut inner = Decision::new(0);
        inner.name = Some("TAILSCALE".into());
        let mut d2 = Decision::new(0);
        d2.result = Some(Box::new(inner));
        assert!(d2.is_tailscale());
        assert!(!Decision::new(0).is_tailscale());
    }

    /// `isDirect`/`isVpn`/`isReject`/`isQUICBlocked` — every answer a
    /// chained HEADER result wraps reads from the chain's tail, exactly
    /// the binary's `result`-first accessor order.
    #[test]
    fn chained_result_answers_the_family_accessors() {
        let mut outer = Decision::new(0);
        outer.result = Some(Box::new({
            let mut inner = Decision::new(V_VPN);
            inner.name = Some("NODE-A".into());
            inner
        }));
        // The outer is a bare HEADER-shaped wrapper: only the inner's
        // vpn bit may answer.
        assert!(outer.is_vpn());
        assert!(!outer.is_direct() && !outer.is_reject());
        assert!(outer.vpn_pending());
        assert_eq!(outer.effective().name.as_deref(), Some("NODE-A"));
        // QUIC flag order: own flag first, then the chain.
        let mut q = Decision::new(0);
        q.result = Some(Box::new({
            let mut inner = Decision::new(0);
            inner.flags = F_QUIC_BLOCKED;
            inner
        }));
        assert!(q.is_quic_blocked());
        assert!(!Decision::new(0).is_quic_blocked());
    }

    /// `maybeVpnWithHost:` on a chained decision settles the inner result
    /// and leaves the wrapper's flags/name alone.
    #[test]
    fn a_chained_decision_settles_its_inner_result() {
        let rules = load("DOMAIN,a.test,NODE-A\nFINAL,PROXY\n").unwrap();
        let srv = crate::backend::Server {
            title: "NODE-A".into(),
            ..Default::default()
        };
        let mut outer = Decision::new(0);
        outer.result = Some(Box::new({
            let mut inner = Decision::new(V_VPN);
            inner.name = Some("NODE-A".into());
            inner
        }));
        rules.settle_server_with_group(
            &mut outer,
            Some(crate::backend::BoundAnswer {
                server: Some(srv),
                group: None,
                name: None,
            }),
        );
        let inner = outer.result.as_deref().expect("chain kept");
        assert!(inner.flags & F_OVERRIDE != 0);
        assert!(inner.flags & F_SERVER_BOUND != 0);
        assert_eq!(
            inner.server.as_ref().map(|s| s.title.as_str()),
            Some("NODE-A")
        );
        // The wrapper is untouched — no override flag, no server.
        assert_eq!(outer.flags & F_OVERRIDE, 0);
        assert!(outer.server.is_none());
        // The settled inner reports vpn through the wrapper's accessor.
        assert!(outer.is_vpn());
    }

    // -- http rewrite parsing (`parseHTTPRewrites`) ----------------------

    /// `[Header Rewrite]` and `[Map Local]` lines sharing one pattern land
    /// on the same `DLWHTTPRewriteRule` (`_ruleMap` dedupes by pattern).
    #[test]
    fn rewrite_sections_merge_actions_by_pattern() {
        let rules = load(
            "[Header Rewrite]\n\
             ^x\\.test header-add X-A one\n\
             [Map Local]\n\
             ^x\\.test status-code=404 data=hi\n",
        )
        .unwrap();
        let rules: Vec<_> = rules.rewrite_rules_matching("x.test").collect();
        assert_eq!(rules.len(), 1, "same pattern = one rule");
        assert_eq!(rules[0].actions.len(), 2);
    }

    /// `-[DLWHTTPRewriteRule match:]` is `rangeOfFirstMatchInString` —
    /// unanchored and caseless (NSRegularExpression options 1).
    #[test]
    fn rewrite_match_is_caseless_and_unanchored() {
        let rules = load("[Header Rewrite]\nexample\\.com header-add X-A b\n").unwrap();
        assert!(rules
            .rewrite_rules_matching("HTTP://EXAMPLE.COM/x")
            .next()
            .is_some());
        assert!(rules
            .rewrite_rules_matching("http://a/b.example.com/c")
            .next()
            .is_some());
        assert!(rules
            .rewrite_rules_matching("http://other.test/")
            .next()
            .is_none());
    }

    /// `parseHeaderWithString:` — a `-jq` type fails the `(v5-1) <= 1` gate
    /// even in the header grammar, so only the plain `http-response` line
    /// registers.
    #[test]
    fn jq_types_do_not_parse_in_the_header_grammar() {
        let rules = load(
            "[Header Rewrite]\n\
             http-request-jq x\\.test header-add A b\n\
             http-response x\\.test header-add R b\n",
        )
        .unwrap();
        let rules: Vec<_> = rules.rewrite_rules_matching("x.test").collect();
        assert_eq!(rules.len(), 1);
        assert!(
            matches!(
                rules[0].actions[0],
                RewriteAction::Header { response: true, .. }
            ),
            "only the http-response line survived"
        );
    }

    /// The tokenizer's quoting: a double-quoted value keeps its inner
    /// whitespace; `\'`/`\"` escapes pass through.
    #[test]
    fn rewrite_tokens_support_quoting() {
        let rules = load("[Header Rewrite]\nx\\.test header-add X-A \"v with spaces\"\n").unwrap();
        let rule = rules.rewrite_rules_matching("x.test").next().unwrap();
        match &rule.actions[0] {
            RewriteAction::Header { name, value, .. } => {
                assert_eq!(name, "X-A");
                assert_eq!(value, "v with spaces");
            }
            _ => panic!("header action"),
        }
    }

    /// `isRequestEnabled`/`isRequestBodyRequired` — the request gate counts
    /// request-side actions of any type; a response-only rule keeps it shut.
    #[test]
    fn rewrite_request_gate_counts_only_request_actions() {
        let rules = load(
            "[Header Rewrite]\n\
             http-request a\\.test header-add X b\n\
             http-response b\\.test header-add X b\n\
             [Body Rewrite]\n\
             http-request c\\.test body-regex\n\
             http-response d\\.test body-regex\n\
             [Map Local]\n\
             e\\.test data=hi\n",
        )
        .unwrap();
        assert_eq!(rules.rewrite_request_gate("http://a.test/"), (true, false));
        assert_eq!(rules.rewrite_request_gate("http://b.test/"), (false, false));
        assert_eq!(rules.rewrite_request_gate("http://c.test/"), (true, true));
        assert_eq!(rules.rewrite_request_gate("http://d.test/"), (false, false));
        // A map-local action counts as request-enabled on its own.
        assert_eq!(rules.rewrite_request_gate("http://e.test/"), (true, false));
    }

    /// `parseBodyWithString:` types 3/4 — a `http-request-jq` line's tail is
    /// the jq program verbatim (spaces included); `jq_compile` failing drops
    /// the line, and the action still counts as request-body-required.
    #[test]
    fn a_jq_body_rewrite_parses_and_gates_the_body() {
        let rules = load(
            "[Body Rewrite]\n\
             http-request-jq j\\.test .a = 2\n\
             http-response-jq k\\.test .b = 3\n\
             http-request-jq bad\\.test this is | not jq\n",
        )
        .unwrap();
        let j = rules
            .rewrite_rules_matching("j.test")
            .next()
            .and_then(|r| {
                r.actions.iter().find_map(|a| match a {
                    RewriteAction::Jq { response, program } => Some((*response, program.clone())),
                    _ => None,
                })
            })
            .unwrap();
        assert_eq!(j, (false, ".a = 2".to_string()));
        assert_eq!(rules.rewrite_request_gate("http://j.test/"), (true, true));
        // The response-jq action parses but is response-side.
        assert!(rules
            .rewrite_rules_matching("k.test")
            .flat_map(|r| &r.actions)
            .any(|a| matches!(a, RewriteAction::Jq { response: true, .. })));
        assert_eq!(rules.rewrite_request_gate("http://k.test/"), (false, false));
        // `jq_compile` failed → `initWithType:pattern:` nil → line dropped.
        assert_eq!(rules.rewrite_rules_matching("bad.test").count(), 0);
    }

    /// `parseMapLocalWithString:` — `status-code` under 100 stores 200,
    /// `header` splits on `|` into `k:v` pairs, `data-type` selects the
    /// body's decoder.
    #[test]
    fn map_local_fields_decode() {
        let rules = load(
            "[Map Local]\n\
             m\\.test status-code=404 header=X-A:b|X-C:d data-type=text data=hello\n\
             low\\.test status-code=42 data=x\n",
        )
        .unwrap();
        let m = rules
            .rewrite_rules_matching("m.test")
            .next()
            .and_then(|r| {
                r.actions.iter().find_map(|a| match a {
                    RewriteAction::Mock(m) => Some(m),
                    _ => None,
                })
            })
            .unwrap();
        assert_eq!(m.status, 404);
        assert_eq!(
            m.headers,
            vec![
                ("X-A".to_string(), "b".to_string()),
                ("X-C".to_string(), "d".to_string())
            ]
        );
        assert_eq!(m.body(), b"hello");
        assert_eq!(m.content_type(), "text/plain");
        let low = rules
            .rewrite_rules_matching("low.test")
            .next()
            .and_then(|r| {
                r.actions.iter().find_map(|a| match a {
                    RewriteAction::Mock(m) => Some(m),
                    _ => None,
                })
            })
            .unwrap();
        assert_eq!(low.status, 200, "an int under 100 stores 200");
    }

    /// `data-type=tiny-gif` serves the binary's 43-byte canned GIF;
    /// `data-type=base64` decodes the `data` value.
    #[test]
    fn map_local_canned_bodies() {
        let rules = load(
            "[Map Local]\n\
             g\\.test data-type=tiny-gif\n\
             v\\.test data-type=video\n\
             b\\.test data-type=base64 data=aGk=\n",
        )
        .unwrap();
        let pick = |u: &str| {
            rules
                .rewrite_rules_matching(u)
                .next()
                .and_then(|r| {
                    r.actions.iter().find_map(|a| match a {
                        RewriteAction::Mock(m) => Some(m.body()),
                        _ => None,
                    })
                })
                .unwrap()
        };
        let gif = pick("g.test");
        assert_eq!(gif.len(), 43);
        assert_eq!(&gif[..6], b"GIF89a");
        assert_eq!(pick("v.test").len(), 665, "the canned mp4");
        assert_eq!(pick("b.test"), b"hi");
    }

    /// `executeMockAction:` — the status line is `http/1.1` lowercase, the
    /// `header` dict precedes an always-corrected `Content-Length`, and a
    /// `Content-Type` is appended when the dict lacks one.
    #[test]
    fn map_local_response_bytes_layout() {
        let rules = load(
            "[Map Local]\n\
             a\\.test status-code=404 header=X-A:b data=nine-nine\n\
             b\\.test header=Content-Type:application/json data={}\n",
        )
        .unwrap();
        let resp = |u: &str| {
            rules
                .rewrite_rules_matching(u)
                .next()
                .and_then(|r| {
                    r.actions.iter().find_map(|a| match a {
                        RewriteAction::Mock(m) => Some(m.response_bytes()),
                        _ => None,
                    })
                })
                .unwrap()
        };
        let a = String::from_utf8_lossy(&resp("a.test")).into_owned();
        assert!(a.starts_with("http/1.1 404 Not Found\r\n"), "{a}");
        assert!(a.contains("X-A: b\r\n"));
        assert!(a.contains("Content-Length: 9\r\n"), "real body length");
        assert!(
            a.contains("Content-Type: text/plain\r\n"),
            "synthesized type"
        );
        assert!(a.ends_with("\r\n\r\nnine-nine"));
        let b = String::from_utf8_lossy(&resp("b.test")).into_owned();
        assert_eq!(b.matches("Content-Type").count(), 1, "dict type wins");
        assert!(b.contains("Content-Type: application/json\r\n"));
    }
}
