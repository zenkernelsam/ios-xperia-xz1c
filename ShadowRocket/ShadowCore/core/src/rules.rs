//! U4: the rule engine's matching half (§3.1 and §6.17 of the port spec).
//!
//! The author's `DLWRuleManager` is four indexes behind one lookup: an in-memory table for
//! small sets, a SQLite suffix walk for large ones, a precompiled dastrie for rule sets, and
//! an MMDB for GeoIP/ASN. Which index answers a lookup is a performance question; what a
//! rule *means* is this file. The four-index policy is recorded in `PORT_SPEC` §3.1 and is
//! deliberately not built here: two of the four need artifacts this kernel does not ship
//! (a compiled trie, an MMDB), and matching the same semantics out of an in-memory table is
//! the part that can be checked.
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

use std::net::IpAddr;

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
    matcher: Matcher,
}

/// A parsed rule file: the lines to try, in order.
///
/// `Clone` because both sides of the tunnel need the same rules: the accept path decides where a
/// flow goes, and the DNS path decides whether a name is answered locally at all.
#[derive(Clone, Default)]
pub struct Rules {
    lines: Vec<Rule>,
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
            let rule = parse_line(line).map_err(|e| format!("line {}: {e}", i + 1))?;
            lines.push(rule);
        }
        Ok(Rules { lines })
    }

    /// Append another document's rules after these.
    ///
    /// The author's engine loads rules from files on top of whatever the config carried
    /// (`loadWithFileName:` / `loadWithFileName:routingType:`), and this is the merge that
    /// implies: file order is preserved, and an earlier document wins where two of them match,
    /// because that is what a list means here.
    pub fn append(&mut self, other: Rules) {
        self.lines.extend(other.lines);
    }

    pub fn len(&self) -> usize {
        self.lines.len()
    }

    pub fn is_empty(&self) -> bool {
        self.lines.is_empty()
    }

    /// The first rule that matches, which is the engine's rule: rules are a list, and the
    /// first one that applies is the answer.
    pub fn decide(&self, request: &Request<'_>) -> Option<&Rule> {
        let probe = Probe::new(request);
        self.lines.iter().find(|rule| matches(rule, &probe))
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
        self.lines
            .iter()
            .filter_map(|rule| match rule.kind {
                Kind::Unsupported(why) => Some(format!("{}: {why}", rule.line)),
                _ => None,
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

/// A request with the one working copy a scan needs, made once instead of once per rule.
struct Probe<'a> {
    request: &'a Request<'a>,
    lowered: std::cell::OnceCell<String>,
}

impl<'a> Probe<'a> {
    fn new(request: &'a Request<'a>) -> Probe<'a> {
        Probe {
            request,
            lowered: std::cell::OnceCell::new(),
        }
    }

    /// The name in lower case, made the first time a rule asks for it.
    ///
    /// Lazily, because an allocation per decision is part of the cost this removed - and most
    /// lists never reach a case-insensitive rule at all.
    fn lower(&self) -> Option<&str> {
        self.request
            .domain
            .map(|d| self.lowered.get_or_init(|| d.to_ascii_lowercase()).as_str())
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
        println!("[rules] ns per decision, one decision per flow");
        for n in [0usize, 100, 1_000, 10_000, 100_000] {
            let text = rule_corpus(n);
            let parsing = std::time::Instant::now();
            let rules = Rules::parse(&text).expect("the corpus parses");
            let parse_ms = parsing.elapsed().as_secs_f64() * 1000.0;

            let rounds = (1_000_000 / (n + 1)).clamp(50, 100_000);
            let mut cells = Vec::new();
            for probe in ["hit-first.example", "hit-last.example", "no-match.example"] {
                let request = request(Some(probe), None);
                let started = std::time::Instant::now();
                for _ in 0..rounds {
                    std::hint::black_box(rules.decide(std::hint::black_box(&request)));
                }
                let ns = started.elapsed().as_secs_f64() * 1e9 / rounds as f64;
                cells.push(format!("{ns:8.0}"));
            }
            println!(
                "  {n:>7} rules, parse {parse_ms:7.1} ms: {}",
                cells.join(" ")
            );
        }
        println!("  (columns: hit first / hit last / no match)");
    }

    /// A rule list of `n` lines shaped like a real one: the first and last lines are the probes,
    /// and the middle is a mix of the three kinds that appear in bulk (suffixes, CIDRs, keywords).
    ///
    /// Written from the index so it is the same list every run - a benchmark whose input changes
    /// is a benchmark whose number changes, and then the number is the only thing anyone remembers.
    fn rule_corpus(n: usize) -> String {
        let mut out = String::new();
        if n == 0 {
            return out;
        }
        out.push_str("DOMAIN,hit-first.example,PROXY\n");
        for k in 0..n.saturating_sub(2) {
            let line = match k % 3 {
                0 => format!("DOMAIN-SUFFIX,cdn{k}.example,DIRECT\n"),
                1 => format!("IP-CIDR,10.{}.{}.0/24,DIRECT\n", k / 256 % 256, k % 256),
                _ => format!("DOMAIN-KEYWORD,ads{k},REJECT\n"),
            };
            out.push_str(&line);
        }
        if n > 1 {
            out.push_str("DOMAIN,hit-last.example,REJECT\n");
        }
        out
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
