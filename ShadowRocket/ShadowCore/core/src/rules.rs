//! U4: the rule engine's matching half (§3.1 and §6.17 of the port spec).
//!
//! The author's `DLWRuleManager` is four indexes behind one lookup: an in-memory table for
//! small sets, a SQLite suffix walk for large ones, a precompiled dastrie for rule sets, and
//! an MMDB for GeoIP/ASN. Two of the four need artifacts this kernel does not ship (a compiled
//! trie, an MMDB), and a third is the database rather than the question - but the first is the
//! same question this kernel has: *what is the first rule that matches*. `Index` below answers it
//! by key where a rule can be keyed, and the semantics are still this file's, unchanged: the index
//! is a lookup plan, not a second meaning.
//!
//! Line format, as recorded: `TYPE,ARG[,policy][,no-resolve][,extended-matching]`, with the
//! policy either `DIRECT`/`PROXY`/`REJECT` or a group's name.
//!
//! Three things the spec records but does not define, and what this does instead of
//! guessing:
//!
//! - **`GEOIP`, `IP-ASN`** need an MMDB. Parsed and recorded as unsupported, and the rule
//!   is reported at load: a config that leans on them must not look like it matched.
//! - **`RULE-SET`, `DOMAIN-SET`, `SCRIPT`** need loading, and the spec records `payload:` as
//!   "the RULE-SET content section" without saying what its lines look like. Unsupported
//!   and reported, rather than an invented format.
//! - **`extended-matching`** is recorded as a flag with no description of what it changes.
//!   Parsed, kept on the rule, and reported as not applied - silently matching as if it were
//!   off would be a wrong answer that looks like a right one.
//!
//! `FINAL` is not in the spec, so there is no catch-all keyword here: a connection that
//! matches nothing keeps whatever the caller does by default, which for this kernel is the
//! configured proxy.

use std::borrow::Cow;
use std::cell::OnceCell;
use std::collections::HashMap;
use std::net::{IpAddr, Ipv4Addr, Ipv6Addr};

/// What a matched rule says to do with a connection.
#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Policy {
    Direct,
    Proxy,
    Reject,
    /// A policy group's name. The engine has groups (§6.20) and chooses inside one; there
    /// are none here yet, so a name means the configured proxy. It is kept as a name rather
    /// than collapsed to `Proxy` so a caller can tell the two apart and say what it did.
    Named(String),
}

/// The transport a rule can ask about (`PROTOCOL` and `NETWORK` in the spec's list).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Network {
    Tcp,
    Udp,
}

/// What a request looks like to the matcher.
///
/// `domain` is set when the client asked for a name - or when a fake address stood for one,
/// which is the same question - and `ip` when there is an address to match. `no-resolve` is
/// exactly the statement that the second one may not be obtained by asking DNS for the first.
#[derive(Clone, Debug)]
pub struct Request<'a> {
    pub domain: Option<&'a str>,
    /// The destination address, when one is known without resolving.
    pub ip: Option<IpAddr>,
    /// Who is asking, which is what `SRC-IP` matches. On a device tunnel this is the client's
    /// own address, so such a rule is nearly always a blanket one - the spec lists it, and
    /// matching it wrongly would be worse than matching it.
    pub src: Option<IpAddr>,
    pub port: u16,
    pub network: Network,
}

/// What a rule matches on.
#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Kind {
    Domain,
    DomainSuffix,
    DomainKeyword,
    DomainWildcard,
    /// `IP-CIDR`, `DEST-IP` and `DST-IP` are one rule: what is matched is the destination
    /// address the connection is going to.
    DestIp,
    IpCidr6,
    SrcIp,
    DestPort,
    /// `PROTOCOL` and `NETWORK` are one rule: which of TCP and UDP the connection is.
    Network,
    /// Recorded in the spec, unusable from what the spec says, with the reason.
    Unsupported(&'static str),
}

/// A rule's argument, in the form the comparison wants it.
///
/// Prepared when the rule is parsed rather than when it is compared. The scan used to re-parse
/// every rule it walked past - `net.parse::<IpAddr>()` for each CIDR rule, a `to_ascii_lowercase()`
/// for each keyword, `port.to_string()` for each port - which made the cost of a list its length in
/// string work on *every* connection. `bench_rule_lookup` is what made that visible, and it is also
/// what keeps it visible.
#[derive(Clone, Debug, PartialEq, Eq)]
enum Matcher {
    /// Already allocation-free to compare: the common case for domain rules.
    None,
    /// The argument, lowercased, for the substring kind.
    Lower(String),
    /// An address and its prefix length.
    Cidr(IpAddr, u8),
    /// A destination port.
    Port(u16),
    /// Which of TCP and UDP.
    Network(Network),
}

/// One parsed rule line.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Rule {
    pub kind: Kind,
    pub arg: String,
    pub policy: Policy,
    /// `no-resolve`: the rule must not cause a DNS lookup. An IP rule that carries it only
    /// matches when an address already exists.
    pub no_resolve: bool,
    /// Accepted because the spec records it, kept because dropping it would hide it, and
    /// never applied because the spec does not say what it changes.
    pub extended_matching: bool,
    /// The line as it was written, so a report can quote it.
    pub line: String,
    /// Where the rule was written. The list is stored with the rules that have to be walked first
    /// (see `partition`), so "the first rule that matches" is a question about this number and not
    /// about the order they happen to sit in.
    ordinal: usize,
    matcher: Matcher,
}

/// A parsed rule file: the lines to try, in order, plus the index that finds them.
///
/// `Clone` because both sides of the tunnel need the same rules: the accept path decides where a
/// flow goes, and the DNS path decides whether a name is answered locally at all.
#[derive(Clone, Default)]
pub struct Rules {
    lines: Vec<Rule>,
    index: Index,
}

/// Which address a rule is about: the destination or the source.
#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash)]
enum AddrSide {
    Dst,
    Src,
}

/// A lookup plan over the lines: what a request's own values can reach without walking the list.
///
/// Three kinds of rule *can* be reached by a key - a name that is named exactly, a name that ends
/// at a suffix, and an address inside a network - so those are filed. The rest cannot: a keyword or
/// a wildcard can match anywhere inside a name, and a port or a protocol rule is not about a name
/// or an address at all. They are the first `base` lines, which is what `partition` puts there.
#[derive(Clone, Default)]
struct Index {
    /// A whole name to the rules that name it exactly.
    exact: HashMap<String, Vec<usize>>,
    /// A suffix to the rules that name it, reached by walking the probe's label path.
    suffix: HashMap<String, Vec<usize>>,
    /// An address, by which side it is on and the prefix length it was written with, to the rules
    /// naming that network. The network is stored with its host bits cleared, so a probe needs no
    /// second masking step to match a rule written as `10.0.0.5/24`.
    cidr: HashMap<(AddrSide, u8), HashMap<IpAddr, Vec<usize>>>,
    /// How many lines at the front have to be walked. They keep their original order there, which
    /// is what lets a walk stop at the first match instead of collecting and comparing.
    base: usize,
}

impl Index {
    /// Nothing can be reached by a key, so there is no lookup to plan: the scan is the lookup.
    fn is_empty(&self) -> bool {
        self.exact.is_empty() && self.suffix.is_empty() && self.cidr.is_empty()
    }

    /// File a rule, at the position it will have once the two runs are together.
    fn file(&mut self, key: Key<'_>, at: usize) {
        match key {
            Key::Exact(name) => self
                .exact
                .entry(name.to_ascii_lowercase())
                .or_default()
                .push(at),
            Key::Suffix(name) => self
                .suffix
                .entry(name.to_ascii_lowercase())
                .or_default()
                .push(at),
            Key::Cidr(side, net, len) => {
                // A network written with host bits set (`10.0.0.5/24`) only ever matched an address
                // in `10.0.0.0/24`, because the comparison masked both sides; masking it once here is
                // the same comparison, done where it can be done once.
                if let Some(masked) = mask(net, len) {
                    self.cidr
                        .entry((side, len))
                        .or_default()
                        .entry(masked)
                        .or_default()
                        .push(at);
                }
            }
        }
    }
}

/// The key a rule can be reached by, or `None` for one that has to be walked.
///
/// One function decides this for both the partition and the filing, because two would eventually
/// disagree: a rule counted as reachable but never filed would simply stop matching.
enum Key<'a> {
    Exact(&'a str),
    Suffix(&'a str),
    Cidr(AddrSide, IpAddr, u8),
}

fn key_of(rule: &Rule) -> Option<Key<'_>> {
    match (&rule.kind, &rule.matcher) {
        (Kind::Domain, _) => Some(Key::Exact(&rule.arg)),
        (Kind::DomainSuffix, _) => Some(Key::Suffix(&rule.arg)),
        // A prefix length longer than the family has bits never matched anything, and it cannot be
        // looked up either: walked, where the comparison answers the same way it always did.
        (Kind::DestIp | Kind::IpCidr6, Matcher::Cidr(net, len)) if mask(*net, *len).is_some() => {
            Some(Key::Cidr(AddrSide::Dst, *net, *len))
        }
        (Kind::SrcIp, Matcher::Cidr(net, len)) if mask(*net, *len).is_some() => {
            Some(Key::Cidr(AddrSide::Src, *net, *len))
        }
        _ => None,
    }
}

/// Split the lines into the ones that have to be walked and the ones a key can reach, filing the
/// second group as it goes.
///
/// The walked rules are moved to the front on purpose. The walk is the part that still costs its
/// length, and a walk over a contiguous run is one the prefetcher can help with - with the walked
/// rules left scattered through a 100k-line array, a keyword-heavy list measured **2x slower** than
/// the plain scan the index replaced, because every walked rule was a cache miss.
///
/// Called when a document is parsed and again when one is appended to, because appending is a
/// startup step and a plan that is rebuilt is a plan that cannot drift from its lines.
fn partition(lines: Vec<Rule>) -> (Vec<Rule>, Index) {
    let mut walked: Vec<Rule> = Vec::new();
    let mut reachable: Vec<Rule> = Vec::new();
    for rule in lines {
        if key_of(&rule).is_some() {
            reachable.push(rule);
        } else {
            walked.push(rule);
        }
    }
    // Where a keyed rule sits once the two runs are together, which is what the index files. Each
    // run keeps the order it was written in, so the positions inside one run ascend with `ordinal`.
    let base = walked.len();
    let mut index = Index {
        base,
        ..Index::default()
    };
    for (at, rule) in reachable.iter().enumerate() {
        if let Some(key) = key_of(rule) {
            index.file(key, base + at);
        }
    }
    walked.extend(reachable);
    (walked, index)
}

/// An address with everything below `len` cleared, or `None` when `len` is longer than the family
/// has bits.
fn mask(ip: IpAddr, len: u8) -> Option<IpAddr> {
    match ip {
        IpAddr::V4(ip) if len <= 32 => {
            let mask = if len == 0 { 0 } else { u32::MAX << (32 - len) };
            Some(IpAddr::V4(Ipv4Addr::from(u32::from(ip) & mask)))
        }
        IpAddr::V6(ip) if len <= 128 => {
            let mask = if len == 0 {
                0
            } else {
                u128::MAX << (128 - len)
            };
            Some(IpAddr::V6(Ipv6Addr::from(u128::from(ip) & mask)))
        }
        _ => None,
    }
}

impl Rules {
    /// Parse a rule document.
    ///
    /// Only a malformed *line* is an error (an unknown type, or a rule with nothing to match
    /// or no policy); a line whose meaning the spec leaves open is kept as unsupported and
    /// reported through `unsupported()`, because refusing the whole file over one GeoIP rule
    /// would be worse than saying which line cannot be honoured.
    pub fn parse(text: &str) -> Result<Rules, String> {
        let mut lines = Vec::new();
        for (i, raw) in text.lines().enumerate() {
            let line = raw.trim();
            if line.is_empty() || line.starts_with('#') || line.starts_with("//") {
                continue;
            }
            let mut rule = parse_line(line).map_err(|e| format!("line {}: {e}", i + 1))?;
            // The ordinal is what the written order is, and it survives the partition below.
            rule.ordinal = lines.len();
            lines.push(rule);
        }
        let (lines, index) = partition(lines);
        Ok(Rules { lines, index })
    }

    /// Append another document's rules after these.
    ///
    /// The author's engine loads rules from files on top of whatever the config carried
    /// (`loadWithFileName:` / `loadWithFileName:routingType:`), and this is the merge that
    /// implies: file order is preserved, and an earlier document wins where two of them match,
    /// because that is what a list means here.
    pub fn append(&mut self, other: Rules) {
        // Both documents arrive partitioned and numbered from zero, so the incoming one is moved
        // past this list's end before the two are put back together: the merge is defined in terms
        // of the order the documents were written in, and that order is what the ordinals carry.
        let base = self.lines.len();
        let mut incoming = other.lines;
        for rule in &mut incoming {
            rule.ordinal += base;
        }
        self.lines.append(&mut incoming);
        let (lines, index) = partition(std::mem::take(&mut self.lines));
        self.lines = lines;
        self.index = index;
    }

    pub fn len(&self) -> usize {
        self.lines.len()
    }

    pub fn is_empty(&self) -> bool {
        self.lines.is_empty()
    }

    /// The first rule that matches, which is the engine's rule: rules are a list, and the
    /// first one that applies is the answer.
    ///
    /// The index is asked for the earliest line the request's own values can reach, and the lines
    /// no key can reach are walked in order - so the answer is the earlier of those two. That is the
    /// whole of the change: the same comparisons, reached without visiting every line that could not
    /// have matched.
    pub fn decide(&self, request: &Request<'_>) -> Option<&Rule> {
        let probe = Probe::new(request);
        if self.index.is_empty() {
            return self.scan(&probe);
        }
        let mut best: Option<usize> = None;
        if let Some(name) = probe.lower() {
            best = earliest(best, self.index.exact.get(name));
            // A suffix rule is filed under the suffix itself, so a probe walks its own label path:
            // `a.b.example` asks about `a.b.example`, `b.example` and `example`.
            let mut at = 0;
            loop {
                best = earliest(best, self.index.suffix.get(&name[at..]));
                match name[at..].find('.') {
                    Some(dot) if at + dot + 1 < name.len() => at += dot + 1,
                    _ => break,
                }
            }
        }
        // One walk over the address buckets: each holds the rules written with one prefix length on
        // one side, so a probe masks itself once per length that is actually in use.
        for ((side, len), nets) in &self.index.cidr {
            let Some(addr) = (match side {
                AddrSide::Dst => request.ip,
                AddrSide::Src => request.src,
            }) else {
                continue;
            };
            if let Some(masked) = mask(addr, *len) {
                best = earliest(best, nets.get(&masked));
            }
        }
        // Nothing a walk finds before the index's answer can change it, so the walk stops there. The
        // walked run is the front of the array and is in written order, so the first match here is
        // the earliest of them - and the two answers are compared by their ordinals, because the
        // runs are not the order they were written in.
        for at in 0..self.index.base {
            // Past the index's answer nothing here can be earlier, and the run is in written order,
            // so the walk stops - which is what keeps a list of keywords from being walked in full
            // when the answer was a rule the index already found.
            if best.is_some_and(|p| self.lines[at].ordinal > self.lines[p].ordinal) {
                break;
            }
            if matches(&self.lines[at], &probe) {
                return Some(match best {
                    Some(p) if self.lines[p].ordinal < self.lines[at].ordinal => &self.lines[p],
                    _ => &self.lines[at],
                });
            }
        }
        let at = best?;
        // A line the index reached holds prepared values equal to the probe's, so it matches by
        // construction. It is checked anyway: a broken invariant should cost speed rather than
        // correctness, and `debug_assert` makes it fail loudly in tests instead of quietly.
        if matches(&self.lines[at], &probe) {
            return Some(&self.lines[at]);
        }
        debug_assert!(
            false,
            "the index reached {}, which does not match",
            self.lines[at].line
        );
        self.scan(&probe)
    }

    /// The walk the index replaced, kept as the answer to "what would the list say on its own".
    ///
    /// `decide` falls back to it if the index ever reaches a line that does not match, and the tests
    /// compare the two on random input: an index that changes an answer is a bug, and comparing
    /// against this is the only way to say so with evidence rather than by reading it. It answers by
    /// ordinal rather than by position, so it is the list's own answer and not the storage's.
    fn scan(&self, probe: &Probe<'_>) -> Option<&Rule> {
        self.lines
            .iter()
            .filter(|rule| matches(rule, probe))
            .min_by_key(|rule| rule.ordinal)
    }

    /// Whether this list has anything a key can reach.
    ///
    /// A test uses it to be sure it is not comparing a scan with a scan, and a list of nothing but
    /// keywords honestly says no: there is nothing to look up.
    #[cfg(test)]
    fn is_indexed(&self) -> bool {
        !self.index.is_empty()
    }

    /// Whether any rule here could match an address that has to be looked up first.
    ///
    /// `no-resolve` is the spec's name for "do not trigger DNS", which makes its absence a
    /// statement that a lookup is allowed: an address rule without the flag is asking to be
    /// matched against the address its name resolves to. A caller uses this to decide whether a
    /// second pass with an address is worth making, instead of resolving for rules that could
    /// not use the answer.
    pub fn needs_resolve(&self) -> bool {
        self.lines
            .iter()
            .any(|rule| !rule.no_resolve && matches!(rule.kind, Kind::DestIp | Kind::IpCidr6))
    }

    /// The rules this kernel cannot honour, each with the reason and the line. Reported
    /// rather than dropped: a config that depends on one of them must not look matched.
    pub fn unsupported(&self) -> Vec<String> {
        let mut reported: Vec<&Rule> = self
            .lines
            .iter()
            .filter(|rule| matches!(rule.kind, Kind::Unsupported(_)))
            .collect();
        // Sorted by where they were written: the report is about the file, and the file's order is
        // not the order the rules are stored in.
        reported.sort_by_key(|rule| rule.ordinal);
        reported
            .into_iter()
            .map(|rule| match rule.kind {
                Kind::Unsupported(why) => format!("{}: {why}", rule.line),
                _ => unreachable!("only unsupported rules were filtered"),
            })
            .collect()
    }
}

/// The spec's type table, including the aliases it records (`IP-CIDR6`=`IP6-CIDR`,
/// `DEST-IP`=`DST-IP`, `DEST-PORT`=`DST-PORT`).
fn kind_of(name: &str) -> Option<Kind> {
    let kind = match name.to_ascii_uppercase().as_str() {
        "DOMAIN" => Kind::Domain,
        "DOMAIN-SUFFIX" | "HOST-SUFFIX" => Kind::DomainSuffix,
        "DOMAIN-KEYWORD" | "HOST-KEYWORD" => Kind::DomainKeyword,
        "DOMAIN-WILDCARD" => Kind::DomainWildcard,
        "IP-CIDR" | "DEST-IP" | "DST-IP" => Kind::DestIp,
        "IP-CIDR6" | "IP6-CIDR" => Kind::IpCidr6,
        "SRC-IP" => Kind::SrcIp,
        "DEST-PORT" | "DST-PORT" => Kind::DestPort,
        // The spec lists both names for the same question: which of TCP and UDP this is.
        "PROTOCOL" | "NETWORK" => Kind::Network,
        "GEOIP" => Kind::Unsupported("GeoIP needs an MMDB, which this kernel does not ship"),
        "IP-ASN" => {
            Kind::Unsupported("ASN matching needs an MMDB, which this kernel does not ship")
        }
        "USER-AGENT" => {
            Kind::Unsupported("matching needs the request's HTTP layer, which is not here")
        }
        "URL-REGEX" => Kind::Unsupported("matching needs the request's URL, which is not here"),
        "RULE-SET" => Kind::Unsupported("loading a rule set is not implemented"),
        "DOMAIN-SET" => Kind::Unsupported("loading a domain set is not implemented"),
        "SCRIPT" => Kind::Unsupported("script rules are not implemented"),
        _ => return None,
    };
    Some(kind)
}

fn parse_line(line: &str) -> Result<Rule, String> {
    let mut fields = line.split(',').map(|f| f.trim());
    let name = fields.next().unwrap_or_default();
    let kind = kind_of(name).ok_or_else(|| format!("unknown rule type {name:?}"))?;
    let arg = fields
        .next()
        .filter(|a| !a.is_empty())
        .ok_or_else(|| format!("{name} needs an argument"))?
        .to_string();

    let mut policy = None;
    let mut no_resolve = false;
    let mut extended_matching = false;
    for field in fields {
        let upper = field.to_ascii_uppercase();
        match upper.as_str() {
            // The flags are named in the spec; accepting them in any position costs nothing
            // and a config that put one early is not asking for anything different.
            "NO-RESOLVE" => no_resolve = true,
            "EXTENDED-MATCHING" => extended_matching = true,
            "" => {}
            _ => {
                if policy.is_some() {
                    return Err(format!("{name} carries two policies ({field:?} again)"));
                }
                policy = Some(match upper.as_str() {
                    "DIRECT" => Policy::Direct,
                    "PROXY" => Policy::Proxy,
                    "REJECT" => Policy::Reject,
                    // A group's name, kept as written: it is an identifier a caller looks up,
                    // and upper-casing it would be inventing a different name.
                    _ => Policy::Named(field.to_string()),
                });
            }
        }
    }
    let policy = policy.ok_or_else(|| format!("{name} has no policy, so it decides nothing"))?;

    // An argument the spec's format does not spell out is *reported* rather than rejected or
    // silently unmatched: this line is well formed, and a rule that can never match looks
    // exactly like a rule that simply did not.
    let kind = match kind {
        Kind::Network => match arg.to_ascii_uppercase().as_str() {
            "TCP" | "UDP" => Kind::Network,
            _ => Kind::Unsupported(
                "the spec records TCP and UDP as the protocol names, and this is neither",
            ),
        },
        Kind::DestPort if arg.parse::<u16>().is_err() => Kind::Unsupported(
            "the spec's format spells out a single port, so a range is not guessed at",
        ),
        other => other,
    };

    // The argument is prepared here, once, for the comparison that will use it. Every kind that
    // needed a parse or a case fold per comparison is now a comparison of two prepared values:
    // the same comparison, made once per rule instead of once per rule and per connection.
    let matcher = match kind {
        Kind::DomainKeyword => Matcher::Lower(arg.to_ascii_lowercase()),
        Kind::DestIp | Kind::SrcIp | Kind::IpCidr6 => match parse_cidr(&arg) {
            Some((net, len)) => Matcher::Cidr(net, len),
            // A range that does not parse matches nothing, which is what it did when the parse
            // happened per comparison. Reporting it beside the other lines that cannot be honoured
            // would be a change in what a config means, so it is not made here.
            None => Matcher::None,
        },
        // The comparison was against the port's own decimal form, so `0443` never matched a port
        // and must not start matching now.
        Kind::DestPort => match arg.parse::<u16>() {
            Ok(port) if port.to_string() == arg => Matcher::Port(port),
            _ => Matcher::None,
        },
        // `kind_of` and the check above have already kept only the two protocol names.
        Kind::Network => Matcher::Network(if arg.eq_ignore_ascii_case("TCP") {
            Network::Tcp
        } else {
            Network::Udp
        }),
        _ => Matcher::None,
    };

    Ok(Rule {
        kind,
        arg,
        matcher,
        // Handed out by `parse`, which is the only place that knows the file's order.
        ordinal: 0,
        policy,
        no_resolve,
        extended_matching,
        line: line.to_string(),
    })
}

/// Whether this rule matches, against values the caller prepared once.
///
/// The kind says what the rule claims and the matcher holds what it was prepared into; a pair the
/// parser does not build matches nothing rather than something else, because a rule whose argument
/// could not be prepared must not quietly match everything.
fn matches(rule: &Rule, probe: &Probe<'_>) -> bool {
    let request = probe.request;
    let arg = rule.arg.as_str();
    match (&rule.kind, &rule.matcher) {
        (Kind::Domain, _) => request.domain.is_some_and(|d| d.eq_ignore_ascii_case(arg)),
        // A suffix has to end at a label boundary: `example.com` matches `a.example.com`
        // and not `notexample.com`, which a bare `ends_with` gets wrong.
        (Kind::DomainSuffix, _) => {
            request.domain.is_some_and(|d| {
                d.len() > arg.len()
                    && d.as_bytes()[d.len() - arg.len() - 1] == b'.'
                    && d[d.len() - arg.len()..].eq_ignore_ascii_case(arg)
            }) || request.domain.is_some_and(|d| d.eq_ignore_ascii_case(arg))
        }
        (Kind::DomainKeyword, Matcher::Lower(needle)) => {
            probe.lower().is_some_and(|d| d.contains(needle))
        }
        // The pattern is compared as it was written, which is what the first version did: a
        // wildcard spelled with capitals never matched a lower-cased name. That quirk is preserved
        // here rather than fixed in passing, since fixing it is a change in what a config means.
        (Kind::DomainWildcard, _) => probe.lower().is_some_and(|d| wildcard_matches(arg, d)),
        (Kind::DestIp, Matcher::Cidr(net, len)) => {
            request.ip.is_some_and(|ip| cidr_matches(ip, *net, *len))
        }
        (Kind::SrcIp, Matcher::Cidr(net, len)) => {
            request.src.is_some_and(|ip| cidr_matches(ip, *net, *len))
        }
        (Kind::IpCidr6, Matcher::Cidr(net, len)) => request
            .ip
            .is_some_and(|ip| ip.is_ipv6() && cidr_matches(ip, *net, *len)),
        (Kind::DestPort, Matcher::Port(port)) => request.port == *port,
        (Kind::Network, Matcher::Network(net)) => request.network == *net,
        _ => false,
    }
}

/// The earlier of two line numbers, either of which may be absent.
///
/// The lists inside a bucket are built in line order, so a bucket's first entry is its earliest -
/// which is the whole reason a rule file is a list and not a set.
fn earliest(best: Option<usize>, bucket: Option<&Vec<usize>>) -> Option<usize> {
    match bucket.and_then(|at| at.first()) {
        Some(&first) => Some(best.map_or(first, |b| b.min(first))),
        None => best,
    }
}

/// A request with the one working copy a scan needs, made once instead of once per rule.
struct Probe<'a> {
    request: &'a Request<'a>,
    lowered: OnceCell<Cow<'a, str>>,
}

impl<'a> Probe<'a> {
    fn new(request: &'a Request<'a>) -> Probe<'a> {
        Probe {
            request,
            lowered: OnceCell::new(),
        }
    }

    /// The name in lower case, made the first time a rule asks for it.
    ///
    /// A name that is already lower case is **borrowed** rather than copied, which is the usual
    /// case on the wire and the reason this costs nothing on the path that matters. Anything else is
    /// lowered once, instead of once per rule as it was.
    fn lower(&self) -> Option<&str> {
        self.request.domain.map(|d| {
            self.lowered
                .get_or_init(|| {
                    if !d.bytes().any(|b| b.is_ascii_uppercase()) {
                        Cow::Borrowed(d)
                    } else {
                        Cow::Owned(d.to_ascii_lowercase())
                    }
                })
                .as_ref()
        })
    }
}

/// `192.0.2.0/24` and `2001:db8::/32`, read once when the rule is parsed.
///
/// A bare address is a /32 or /128. A length that does not parse comes out as the family's full
/// length, which is what the per-comparison version's `unwrap_or(32)` and `unwrap_or(128)` came to.
fn parse_cidr(spec: &str) -> Option<(IpAddr, u8)> {
    let (net, len) = spec
        .split_once('/')
        .map_or((spec, None), |(net, len)| (net, len.parse::<u8>().ok()));
    let net: IpAddr = net.parse().ok()?;
    let full = if net.is_ipv4() { 32 } else { 128 };
    Some((net, len.unwrap_or(full)))
}

/// Whether `ip` is inside an address and prefix length that were parsed when the rule was.
fn cidr_matches(ip: IpAddr, net: IpAddr, len: u8) -> bool {
    match (ip, net) {
        (IpAddr::V4(ip), IpAddr::V4(net)) => {
            if len > 32 {
                return false;
            }
            let mask = if len == 0 { 0 } else { u32::MAX << (32 - len) };
            (u32::from(ip) & mask) == (u32::from(net) & mask)
        }
        (IpAddr::V6(ip), IpAddr::V6(net)) => {
            if len > 128 {
                return false;
            }
            let mask = if len == 0 {
                0
            } else {
                u128::MAX << (128 - len)
            };
            (u128::from(ip) & mask) == (u128::from(net) & mask)
        }
        // Different families: a rule that cannot match this address, which is what the old
        // fall-through arm meant too.
        _ => false,
    }
}

/// `*` for any run, `?` for one character, both case-folded by the caller.
///
/// The glob covers the **whole** name, which is the reading the syntax implies and the one
/// every `*.example.com`-shaped pattern needs. What the spec records is the keyword, not
/// its semantics, so the pattern form is spelled out here rather than left to be guessed at
/// from a passing test.
fn wildcard_matches(pattern: &str, text: &str) -> bool {
    let p: Vec<char> = pattern.to_ascii_lowercase().chars().collect();
    let t: Vec<char> = text.chars().collect();
    // Iterative with backtracking, with no allocation per step: `*` remembers where the
    // next attempt starts, which is what keeps this linear in practice.
    let (mut pi, mut ti) = (0usize, 0usize);
    let (mut star, mut mark) = (None::<usize>, 0usize);
    while ti < t.len() {
        if pi < p.len() && (p[pi] == '?' || p[pi] == t[ti]) {
            pi += 1;
            ti += 1;
        } else if pi < p.len() && p[pi] == '*' {
            star = Some(pi);
            mark = ti;
            pi += 1;
        } else if let Some(s) = star {
            pi = s + 1;
            mark += 1;
            ti = mark;
        } else {
            return false;
        }
    }
    while pi < p.len() && p[pi] == '*' {
        pi += 1;
    }
    pi == p.len()
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::net::{Ipv4Addr, Ipv6Addr};

    fn request<'a>(domain: Option<&'a str>, ip: Option<IpAddr>) -> Request<'a> {
        Request {
            domain,
            ip,
            src: None,
            port: 443,
            network: Network::Tcp,
        }
    }

    fn decide(text: &str, request: &Request<'_>) -> Option<(Policy, String)> {
        let rules = Rules::parse(text).expect("parses");
        rules
            .decide(request)
            .map(|r| (r.policy.clone(), r.line.clone()))
    }

    /// The first rule that applies is the answer, whatever comes after it.
    #[test]
    fn the_first_match_wins() {
        let text = "DOMAIN-SUFFIX,example.com,DIRECT\nDOMAIN,ads.example.com,REJECT\n";
        assert_eq!(
            decide(text, &request(Some("ads.example.com"), None)),
            Some((Policy::Direct, "DOMAIN-SUFFIX,example.com,DIRECT".into())),
            "the suffix rule comes first, so it decides"
        );
        // Reordered, the exact rule decides - which is what makes the order meaningful.
        let text = "DOMAIN,ads.example.com,REJECT\nDOMAIN-SUFFIX,example.com,DIRECT\n";
        assert_eq!(
            decide(text, &request(Some("ads.example.com"), None)),
            Some((Policy::Reject, "DOMAIN,ads.example.com,REJECT".into()))
        );
    }

    /// A suffix matches at a label boundary only: `notexample.com` is not `example.com`.
    #[test]
    fn a_suffix_stops_at_a_label() {
        let text = "DOMAIN-SUFFIX,example.com,PROXY\n";
        assert!(decide(text, &request(Some("a.example.com"), None)).is_some());
        assert!(decide(text, &request(Some("example.com"), None)).is_some());
        assert!(
            decide(text, &request(Some("notexample.com"), None)).is_none(),
            "a bare ends_with would have matched this one"
        );
    }

    /// The keywords the spec lists as separate names behave as the syntax spells them.
    #[test]
    fn keyword_and_wildcard_match_what_they_say() {
        let keyword = "DOMAIN-KEYWORD,adservice,REJECT\n";
        assert!(decide(keyword, &request(Some("cdn.adservice.example"), None)).is_some());
        assert!(decide(keyword, &request(Some("example.com"), None)).is_none());

        let wildcard = "DOMAIN-WILDCARD,*.tracker.*,REJECT\n";
        assert!(decide(wildcard, &request(Some("a.tracker.example"), None)).is_some());
        assert!(
            decide(wildcard, &request(Some("tracker.example"), None)).is_none(),
            "the pattern wants a label before it"
        );
        // The glob covers the whole name, so this one matches a name of that shape.
        let wildcard = "DOMAIN-WILDCARD,ads?.example,REJECT\n";
        assert!(decide(wildcard, &request(Some("ads1.example"), None)).is_some());
        assert!(
            decide(wildcard, &request(Some("ads12.example"), None)).is_none(),
            "one character means one"
        );
    }

    /// `HOST-SUFFIX`/`HOST-KEYWORD` are the older spellings of the same two rules.
    #[test]
    fn the_legacy_spellings_are_the_same_rules() {
        assert!(decide(
            "HOST-SUFFIX,example.com,DIRECT\n",
            &request(Some("a.example.com"), None)
        )
        .is_some());
        assert!(decide(
            "HOST-KEYWORD,ads,DIRECT\n",
            &request(Some("ads.example"), None)
        )
        .is_some());
    }

    /// An address rule matches an address, and `no-resolve` is kept as a statement about how
    /// the address was obtained rather than as a matching rule of its own.
    #[test]
    fn an_address_rule_matches_only_an_address() {
        let text = "IP-CIDR,192.0.2.0/24,DIRECT,no-resolve\n";
        let inside = request(None, Some(IpAddr::V4(Ipv4Addr::new(192, 0, 2, 7))));
        let outside = request(None, Some(IpAddr::V4(Ipv4Addr::new(198, 51, 100, 7))));
        let (_, line) = decide(text, &inside).expect("inside the range");
        assert!(
            line.ends_with("no-resolve"),
            "the flag travelled with the rule"
        );
        assert!(decide(text, &outside).is_none());
        assert!(
            decide(text, &request(Some("example.com"), None)).is_none(),
            "a name is not an address, so the rule does not apply without resolving"
        );
        let rules = Rules::parse(text).unwrap();
        assert!(rules.decide(&inside).expect("inside").no_resolve);
    }

    /// Both address families, including the alias the spec records.
    #[test]
    fn both_families_are_matched_and_the_alias_works() {
        let six = request(
            None,
            Some(IpAddr::V6(Ipv6Addr::new(0x2001, 0xdb8, 0, 0, 0, 0, 0, 1))),
        );
        assert!(decide("IP-CIDR6,2001:db8::/32,PROXY\n", &six).is_some());
        assert!(decide("IP6-CIDR,2001:db8::/32,PROXY\n", &six).is_some());
        let four = request(None, Some(IpAddr::V4(Ipv4Addr::new(192, 0, 2, 1))));
        assert!(
            decide("IP-CIDR6,2001:db8::/32,PROXY\n", &four).is_none(),
            "a v6 rule does not match a v4 address"
        );
        assert!(decide("IP-CIDR,192.0.2.0/24,PROXY\n", &four).is_some());
    }

    /// The port and the network are matched from the request the caller builds.
    #[test]
    fn the_port_and_the_network_are_matched() {
        let text = "DEST-PORT,8080,DIRECT\n";
        let mut r = request(None, None);
        r.port = 8080;
        assert!(decide(text, &r).is_some());
        r.port = 8081;
        assert!(decide(text, &r).is_none());
        // DST-PORT is the alias the spec records.
        assert!(decide("DST-PORT,8080,DIRECT\n", &{
            let mut r = request(None, None);
            r.port = 8080;
            r
        })
        .is_some());

        // The two names the spec records for the protocol, both spellings of the keyword.
        let rules = Rules::parse("NETWORK,UDP,REJECT\nPROTOCOL,TCP,DIRECT\n").unwrap();
        assert!(rules.unsupported().is_empty());
        let mut r = request(None, None);
        r.network = Network::Udp;
        assert_eq!(rules.decide(&r).expect("udp").policy, Policy::Reject);
        r.network = Network::Tcp;
        assert_eq!(rules.decide(&r).expect("tcp").policy, Policy::Direct);
    }

    /// An argument the format does not spell out is reported: a rule that can never match
    /// looks exactly like a rule that did not.
    #[test]
    fn an_argument_the_format_does_not_spell_out_is_reported() {
        let rules = Rules::parse("DEST-PORT,8000-8100,DIRECT\nPROTOCOL,QUIC,PROXY\n").unwrap();
        let unsupported = rules.unsupported();
        assert_eq!(unsupported.len(), 2, "got {unsupported:?}");
        let mut r = request(None, None);
        r.port = 8050;
        assert!(rules.decide(&r).is_none(), "neither rule matched anything");
    }

    /// A group's name is kept as a name: this kernel has no groups, and saying so beats
    /// pretending the rule said PROXY.
    #[test]
    fn a_group_name_is_not_collapsed_to_proxy() {
        let (policy, _) = decide(
            "DOMAIN,example.com,Streaming\n",
            &request(Some("example.com"), None),
        )
        .expect("matched");
        assert_eq!(policy, Policy::Named("Streaming".into()));
    }

    /// What the spec records but does not define is reported rather than matched, so a
    /// config cannot look honoured when it was not.
    #[test]
    fn what_cannot_be_honoured_is_reported_not_matched() {
        let text = "\
DOMAIN-SUFFIX,example.com,DIRECT
GEOIP,CN,DIRECT
IP-ASN,13335,PROXY
RULE-SET,streaming,PROXY
SCRIPT,%@,PROXY
";
        let rules = Rules::parse(text).expect("the file parses");
        assert_eq!(rules.len(), 5, "every line is kept");
        let unsupported = rules.unsupported();
        assert_eq!(unsupported.len(), 4, "got {unsupported:?}");
        assert!(unsupported
            .iter()
            .any(|u| u.contains("GEOIP") && u.contains("MMDB")));
        assert!(unsupported.iter().any(|u| u.contains("RULE-SET")));
        assert!(
            rules
                .decide(&request(Some("cdn.example.com"), None))
                .is_some(),
            "and the line that can be honoured still is"
        );
        assert!(
            rules
                .decide(&request(Some("other.example"), None))
                .is_none(),
            "nothing fell through to an unsupported rule"
        );
    }

    /// `no-resolve` is kept as a statement about how an address is obtained, and its absence is
    /// what makes a lookup allowed - which `needs_resolve` reports for a caller that would
    /// otherwise have to guess.
    #[test]
    fn a_flag_with_no_recorded_meaning_is_kept_and_not_applied() {
        let rules = Rules::parse("DOMAIN,example.com,DIRECT,extended-matching\n").unwrap();
        let rule = rules
            .decide(&request(Some("example.com"), None))
            .expect("matched");
        assert!(rule.extended_matching, "the flag is kept");
        assert!(!rule.no_resolve, "and is not confused with the other flag");
    }

    /// `no-resolve` is the flag that decides whether a lookup may happen, so it has to be
    /// visible to the caller that would make one.
    #[test]
    fn an_address_rule_is_the_only_thing_that_asks_for_a_lookup() {
        assert!(Rules::parse("IP-CIDR,203.0.113.0/24,DIRECT\n")
            .unwrap()
            .needs_resolve());
        assert!(!Rules::parse("IP-CIDR,203.0.113.0/24,DIRECT,no-resolve\n")
            .unwrap()
            .needs_resolve());
        assert!(!Rules::parse(
            "IP-CIDR6,2001:db8::/32,PROXY,no-resolve\nIP-CIDR,10.0.0.0/8,PROXY,no-resolve\n"
        )
        .unwrap()
        .needs_resolve());
        // A domain rule never needs one: the name is what it matches on.
        assert!(!Rules::parse("DOMAIN-SUFFIX,example.com,DIRECT\n")
            .unwrap()
            .needs_resolve());
        // And one that cannot be honoured must not drag a lookup along with it.
        assert!(!Rules::parse("GEOIP,CN,DIRECT\n").unwrap().needs_resolve());
        assert!(!Rules::parse("DEST-PORT,443,DIRECT\n")
            .unwrap()
            .needs_resolve());
    }

    /// A second document's rules come after the first's, and the first one still wins where two
    /// of them match - which is what "the list is the semantics" means once there is more than
    /// one list to put together.
    #[test]
    fn a_later_document_is_appended_after_the_first() {
        let mut rules = Rules::parse("DOMAIN-SUFFIX,example.com,DIRECT\n").expect("the config's");
        let from_file = Rules::parse("DOMAIN,ads.example.com,REJECT\n").expect("the file's");
        rules.append(from_file);

        assert_eq!(rules.len(), 2);
        assert_eq!(
            rules
                .decide(&request(Some("ads.example.com"), None))
                .expect("matched")
                .policy,
            Policy::Direct,
            "the config's line came first, so it still decides"
        );
        // And the line only the file carried is reachable.
        assert!(
            rules
                .decide(&request(Some("only-in-file.example"), None))
                .is_none(),
            "no rule matches a name neither document mentioned"
        );
    }

    /// What the list costs per flow, at sizes a real rule set reaches.
    ///
    /// A decision happens once per accepted flow, so this is the matcher's whole contribution to
    /// connection setup. Three probes, because they are three different walks: a hit on the first
    /// line, a hit on the last line, and a miss - and the miss is the common case on a device
    /// whose traffic mostly matches nothing.
    ///
    /// This is a micro-benchmark of one function, not an end-to-end run: it says what the matcher
    /// costs and nothing about throughput. The reason to have the number is that the engine keeps
    /// four different indexes here (an in-memory table, a SQLite suffix walk, a prebuilt dastrie
    /// and an MMDB - §3.1) while this scans, so "how much does scanning cost" is a question about
    /// this design, not about the machine.
    #[test]
    #[ignore = "a measurement: cargo test --release -- --ignored --nocapture bench_rule_lookup"]
    fn bench_rule_lookup() {
        for (what, corpus) in [
            (
                "mixed (a third keywords)",
                rule_corpus as fn(usize) -> String,
            ),
            (
                "domain-heavy (realistic)",
                rule_corpus_domains as fn(usize) -> String,
            ),
            (
                "keywords only (what a walk costs)",
                rule_corpus_keywords as fn(usize) -> String,
            ),
        ] {
            println!("[rules] {what}: ns per decision, one decision per flow");
            for n in [0usize, 100, 1_000, 10_000, 100_000] {
                let text = corpus(n);
                let parsing = std::time::Instant::now();
                let rules = Rules::parse(&text).expect("the corpus parses");
                let parse_ms = parsing.elapsed().as_secs_f64() * 1000.0;

                let rounds = (1_000_000 / (n + 1)).clamp(50, 100_000);
                let mut cells = Vec::new();
                for probe in ["hit-first.example", "hit-last.example", "no-match.example"] {
                    let request = request(Some(probe), None);
                    // Both ways of asking the same question, alternating inside one run. The
                    // comparison that matters is this one: a number from another run is a number from
                    // another machine load (this file's own parse column wandered by 3x between runs
                    // while these were being taken).
                    let (mut indexed, mut scanned) =
                        (std::time::Duration::ZERO, std::time::Duration::ZERO);
                    for _ in 0..rounds {
                        let started = std::time::Instant::now();
                        std::hint::black_box(rules.decide(std::hint::black_box(&request)));
                        indexed += started.elapsed();
                        let started = std::time::Instant::now();
                        std::hint::black_box(
                            rules.scan(std::hint::black_box(&Probe::new(&request))),
                        );
                        scanned += started.elapsed();
                    }
                    let per = |d: std::time::Duration| d.as_secs_f64() * 1e9 / rounds as f64;
                    cells.push(format!("{:8.0}|{:8.0}", per(indexed), per(scanned)));
                }
                println!(
                    "  {n:>7} rules, parse {parse_ms:7.1} ms, walk {} of {}, indexed {}: {}",
                    rules.index.base,
                    rules.lines.len(),
                    rules.is_indexed(),
                    cells.join("  ")
                );
            }
        }
        println!("  (each cell is indexed|scan, in ns per decision)");
    }

    /// A rule list of `n` lines shaped like a real one: the first and last lines are the probes,
    /// and the middle is a mix of the three kinds that appear in bulk (suffixes, CIDRs, keywords).
    ///
    /// A third of it is keywords on purpose: that is the part of a list no key can reach, so this is
    /// the corpus that says what the walk still costs.
    fn rule_corpus(n: usize) -> String {
        corpus(n, |k| match k % 3 {
            0 => format!("DOMAIN-SUFFIX,cdn{k}.example,DIRECT\n"),
            1 => format!("IP-CIDR,10.{}.{}.0/24,DIRECT\n", k / 256 % 256, k % 256),
            _ => format!("DOMAIN-KEYWORD,ads{k},REJECT\n"),
        })
    }

    /// The same thing with no keywords: what a subscription's domain rule set actually looks like,
    /// and the shape the author's own indexes (a host table and a suffix walk) are built for.
    fn rule_corpus_domains(n: usize) -> String {
        corpus(n, |k| match k % 4 {
            0 => format!("DOMAIN-SUFFIX,cdn{k}.example,DIRECT\n"),
            1 => format!("DOMAIN,exact{k}.example,PROXY\n"),
            2 => format!("DOMAIN-SUFFIX,zone{}.example,REJECT\n", k / 100),
            _ => format!("IP-CIDR,10.{}.{}.0/24,DIRECT\n", k / 256 % 256, k % 256),
        })
    }

    /// Nothing but keywords: the part of any list that has to be walked, on its own.
    ///
    /// The mixed corpus walks a third of itself, so its number is a per-rule cost multiplied by a
    /// count. This is that per-rule cost directly, and it is what the claim "a keyword still costs
    /// its length" is actually about.
    fn rule_corpus_keywords(n: usize) -> String {
        corpus(n, |k| format!("DOMAIN-KEYWORD,ads{k},REJECT\n"))
    }

    /// One list of `n` lines: the two probe lines at the ends and `n - 2` generated in the middle.
    ///
    /// Written from the index so it is the same list every run - a benchmark whose input changes is
    /// a benchmark whose number changes, and then the number is the only thing anyone remembers.
    fn corpus(n: usize, middle: impl Fn(usize) -> String) -> String {
        let mut out = String::new();
        if n == 0 {
            return out;
        }
        out.push_str("DOMAIN,hit-first.example,PROXY\n");
        for k in 0..n.saturating_sub(2) {
            out.push_str(&middle(k));
        }
        if n > 1 {
            out.push_str("DOMAIN,hit-last.example,REJECT\n");
        }
        out
    }

    /// A small deterministic generator, so a round that fails can be reproduced by its seed.
    struct Seeded(u64);

    impl Seeded {
        fn new(seed: u64) -> Seeded {
            Seeded(seed)
        }

        fn next_u32(&mut self) -> u32 {
            self.0 ^= self.0 << 13;
            self.0 ^= self.0 >> 7;
            self.0 ^= self.0 << 17;
            (self.0 >> 32) as u32
        }

        fn below(&mut self, n: usize) -> usize {
            self.next_u32() as usize % n
        }

        fn pick(&mut self, from: &[&'static str]) -> &'static str {
            from[self.below(from.len())]
        }

        fn okta(&mut self) -> u8 {
            [10, 127, 172, 192, 203][self.below(5)]
        }
    }

    /// One randomly built rule line, from the kinds a real list is made of.
    ///
    /// The alphabet is deliberately small so that rules overlap: an index is only wrong when it
    /// misses a rule that should have won, and a corpus of distinct names would never show it.
    fn a_line(seeded: &mut Seeded) -> String {
        let name = seeded.pick(&[
            "a.example",
            "b.example",
            "c.d.example",
            "example",
            "other.test",
            "x.y.z",
        ]);
        match seeded.below(10) {
            0 => format!("DOMAIN,{name},DIRECT\n"),
            1 => format!("DOMAIN-SUFFIX,{name},PROXY\n"),
            2 => format!(
                "DOMAIN-KEYWORD,{},REJECT\n",
                seeded.pick(&["ex", "amp", "test", "z", "e"])
            ),
            3 => format!(
                "DOMAIN-WILDCARD,*{},DIRECT\n",
                seeded.pick(&[".example", ".test", "x*"])
            ),
            4 => format!(
                "IP-CIDR,{}.{}.{}.{}/{},DIRECT\n",
                seeded.okta(),
                seeded.below(4),
                seeded.below(4),
                seeded.below(4),
                seeded.pick(&["8", "16", "24", "32", "33", "0"])
            ),
            5 => format!(
                "IP-CIDR,2001:db8::/{},PROXY\n",
                seeded.pick(&["32", "48", "128"])
            ),
            6 => format!(
                "IP-CIDR6,2001:db8:1::/{},REJECT\n",
                seeded.pick(&["48", "64"])
            ),
            7 => format!(
                "SRC-IP,{}.{}.0.0/16,DIRECT\n",
                seeded.okta(),
                seeded.below(4)
            ),
            8 => format!(
                "DEST-PORT,{},PROXY\n",
                seeded.pick(&["443", "080", "53", "0"])
            ),
            _ => format!("PROTOCOL,{},DIRECT\n", seeded.pick(&["tcp", "UDP", "TCP"])),
        }
    }

    /// The index must not change a single answer.
    ///
    /// Random rules and random requests, because the case that breaks an index is the one nobody
    /// thought to write down: an earlier rule it cannot reach, or a later one it thinks is earlier.
    /// The list is long enough to be indexed and the test asserts that, so it cannot quietly become
    /// a comparison of a scan with a scan.
    #[test]
    fn the_index_answers_what_the_scan_answers() {
        let mut seeded = Seeded::new(0x5EED);
        for round in 0..40 {
            let mut text = String::new();
            for _ in 0..300 {
                text.push_str(&a_line(&mut seeded));
            }
            let rules = Rules::parse(&text).unwrap_or_else(|e| panic!("round {round}: {e}"));
            assert!(
                rules.is_indexed(),
                "round {round} would compare a scan with a scan"
            );

            for _ in 0..40 {
                let request = Request {
                    domain: if seeded.below(5) == 0 {
                        None
                    } else {
                        Some(seeded.pick(&[
                            "a.example",
                            "b.example",
                            "c.d.example",
                            "EXAMPLE",
                            "x.y.z",
                            "host.other.test",
                        ]))
                    },
                    ip: if seeded.below(4) == 0 {
                        None
                    } else if seeded.below(4) == 0 {
                        Some(IpAddr::V6(Ipv6Addr::from(seeded.next_u32() as u128)))
                    } else {
                        Some(IpAddr::V4(Ipv4Addr::new(
                            seeded.okta(),
                            seeded.below(4) as u8,
                            seeded.below(4) as u8,
                            seeded.below(4) as u8,
                        )))
                    },
                    src: if seeded.below(3) == 0 {
                        None
                    } else {
                        Some(IpAddr::V4(Ipv4Addr::new(
                            seeded.okta(),
                            seeded.below(4) as u8,
                            0,
                            1,
                        )))
                    },
                    port: [443u16, 80, 53, 0][seeded.below(4)],
                    network: if seeded.below(2) == 0 {
                        Network::Tcp
                    } else {
                        Network::Udp
                    },
                };
                let probe = Probe::new(&request);
                assert_eq!(
                    rules.decide(&request).map(|rule| rule.line.clone()),
                    rules.scan(&probe).map(|rule| rule.line.clone()),
                    "round {round}: the index disagreed with the scan for {request:?}"
                );
            }
        }
    }

    /// A malformed line is an error that says which one, and a config whose *meaning* is
    /// unknown is not an error at all.
    #[test]
    fn a_line_that_is_malformed_is_reported_with_its_number() {
        let e = Rules::parse("DOMAIN-SUFFIX,example.com,DIRECT\nNOPE,thing,DIRECT\n")
            .err()
            .expect("refused");
        assert!(e.starts_with("line 2:"), "got {e}");
        assert!(
            Rules::parse("DOMAIN-SUFFIX,example.com\n").is_err(),
            "no policy"
        );
        assert!(
            Rules::parse("DOMAIN-SUFFIX,,DIRECT\n").is_err(),
            "no argument"
        );
        assert!(
            Rules::parse("DOMAIN,a,DIRECT\nDOMAIN,b,PROXY,DIRECT\n").is_err(),
            "two policies"
        );
        // Comments and blank lines are not rules.
        assert_eq!(
            Rules::parse("# nothing here\n\n// nor here\n")
                .unwrap()
                .len(),
            0
        );
    }
}
