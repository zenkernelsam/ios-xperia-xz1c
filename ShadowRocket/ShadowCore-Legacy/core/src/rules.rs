//! U4: the rule engine's matching half (§3.1 and §6.17 of the port spec).
//!
//! The author's `DLWRuleManager` is four indexes behind one lookup, and the source is chosen by the
//! size of the set (§3.1): an in-memory table for small ones, a SQLite suffix walk for large ones, a
//! precompiled dastrie for rule sets, an MMDB for GeoIP/ASN. **The first two are here.** `Index`
//! answers a small set by key; `Store` puts a large one in a table and answers it one label at a
//! time, with the spec's own threshold (`hostCount <= 1023`) choosing between them. What the two
//! share is the question - *what is the first rule that matches* - and the semantics stay this
//! file's, unchanged: a source is a lookup plan, not a second meaning. The other two need artifacts
//! this kernel does not ship (a compiled trie, an MMDB) and are refused rather than approximated.
//!
//! Line format, as recorded: `TYPE,ARG[,policy][,no-resolve][,extended-matching]`, with the policy
//! either `DIRECT`/`PROXY`/`REJECT` or a group's name.
//!
//! Three things the spec records but does not define, and what this does instead of
//! guessing:
//!
//! - **`GEOIP`, `IP-ASN`** are matched against an MMDB (`crate::mmdb`), which is what the engine
//!   does. The databases are attached with `set_geo`; a list whose lines need one and a run that
//!   loaded none reports those lines at load time, because a config that leans on them must not
//!   look like it matched.
//! - **`RULE-SET`, `DOMAIN-SET`** are loaded: the line names a file and its rules are spliced in at
//!   that position (the mapping is the one recovered from the engine - `payload:` marks the bare-value
//!   section, `/` means `IP-CIDR`, `+.` means `DOMAIN-SUFFIX`; see `analysis/FORMATS_RECOVERED.md` §3).
//!   The only way they end up unsupported is a file that could not be read, which stops the load.
//! - **`SCRIPT`** rules need the scripting engine wired to the matcher: parsed, kept, and reported
//!   as unsupported rather than an invented format.
//! - **`extended-matching`** is recorded as a flag with no description of what it changes.
//!   Parsed, kept on the rule, and reported as not applied - silently matching as if it were
//!   off would be a wrong answer that looks like a right one.
//!
//! `FINAL` is not in the spec, so there is no catch-all keyword here: a connection that
//! matches nothing keeps whatever the caller does by default, which for this kernel is the
//! configured proxy.
//!
//! The spec's other index kinds (`alwaysRealIPTrie`, the MITM and HTTP-host tries, the dastrie that
//! `saveTrieWithPath:`/`loadTrieAtPath:` loads) are the app's own lookups rather than the rule list's,
//! so nothing here pretends to cover them.

use rusqlite::Connection;
use std::borrow::Cow;
use std::cell::OnceCell;
use std::collections::HashMap;
use std::net::{IpAddr, Ipv4Addr, Ipv6Addr};
use std::path::PathBuf;
use std::sync::atomic::{AtomicUsize, Ordering};
use std::sync::{Arc, Mutex};

/// How many host rules a document may hold before the set is stored rather than indexed.
///
/// This is the spec's threshold, recorded as `hostCount <= 1023` around the branch itself (§3.1), so
/// it is the engine's number and not a tuning knob invented here. The reason for a threshold at all
/// is the one that makes it worth having: the map is fast, while a query costs the name's label
/// count rather than the set's size - so past a certain size the set stops being a heap allocation
/// that grows with the config.
///
/// Only the host rules switch source. The address buckets, the walked run and the line order are the
/// same either way, which is what lets one test require both sources to answer identically.
pub const IN_MEMORY_HOSTS: usize = 1023;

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
    /// `DEST-PORT` and `DST-PORT` are one rule: the port the connection is going to. What the
    /// argument may be is the engine's own index-set grammar, not one port - `-[DLWLogicalRule
    /// prepareDestPort]` calls `-parseIndexSet:`, the same function `IP-ASN` goes through, and
    /// `-matchMeta:argument:resolved:` asks the set with `containsIndex: meta.port`.
    DestPort,
    /// `PROTOCOL` and `NETWORK` are one rule: which of TCP and UDP the connection is.
    Network,
    /// `GEOIP`: the country code of the address the connection is going to, from an MMDB.
    Geoip,
    /// `IP-ASN`: the autonomous system number of that address, from an MMDB.
    Asn,
    /// `AND`, `OR`, `NOT`: the operators that combine sub-rules (`-[DLWLogicalRule]` numbers them
    /// 20, 21 and 22), whose text form is `OP,(child,child)`.
    Logical(Logical),
    /// Recorded in the spec, unusable from what the spec says, with the reason.
    Unsupported(&'static str),
}

/// The three operators that combine sub-rules.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Logical {
    And,
    Or,
    Not,
}

impl Logical {
    fn name(self) -> &'static str {
        match self {
            Logical::And => "AND",
            Logical::Or => "OR",
            Logical::Not => "NOT",
        }
    }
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
    /// The country code a `GEOIP` rule wants, upper-cased.
    Country(String),
    /// What a `DEST-PORT` or `IP-ASN` rule accepts, as inclusive ranges - the engine holds an
    /// `NSIndexSet` here and asks it with `containsIndex:`.
    Index(Vec<(u32, u32)>),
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
    /// The sub-rules of a logical rule, in the order they were written.
    ///
    /// Empty for every other kind. A child is built like a rule - it has a kind, an argument and a
    /// prepared matcher - but it never decides: `logical_matches` reduces them to one answer, and
    /// the policy they carry is the enclosing line's so that nothing has to invent one.
    pub children: Vec<Rule>,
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
    /// The host rules in a table, when there are more of them than a map should hold. `Arc` because
    /// the two sides of a tunnel hold the same rules and share the one connection.
    store: Option<Arc<Store>>,
    /// Where each written line sits in `lines`, by its ordinal. The store answers with an ordinal - it
    /// holds what was written, not where the plan put it - so this turns that into a position. Built
    /// only when a store exists, because the small path does not need it.
    by_ordinal: Vec<usize>,
    /// The two databases a `GEOIP` or `IP-ASN` rule is matched against, when they were loaded.
    ///
    /// The engine keeps them on the rule manager (`mmdb` and `asnMmdb`, set in `-setupMmdb`) and
    /// looks them up per rule match, which is the same shape: the rules hold what was written and
    /// the databases hold what is known. `Arc` because a rule list is cloned per device (the
    /// tunnel hands each one the same rules) and a second mapping of ten megabytes is not what a
    /// clone should cost.
    geo: Option<Arc<Geo>>,
}

/// The country and ASN databases, as the rule engine needs them.
pub struct Geo {
    pub country: crate::mmdb::Database,
    pub asn: crate::mmdb::Database,
}

/// The large-set half: the host rules in a SQLite table, answered one label at a time.
///
/// The spec records the query this is (§3.1): `select value,type from host where name=? and
/// host=? ORDER BY name,host DESC limit 1`, run again for each ancestor of the name until one
/// answers. Two things about that are deliberately different here, and for one reason: the engine's
/// store is **per file** (`name` is `hash(fileName)`) and holds **one row per host**, while this
/// kernel's rules arrive as one ordered list whose ordinals already say which document came first.
///
/// - **No `name` column.** A per-file key exists to keep two files' rows apart; here nothing would
///   ever filter on it, and a column nothing reads is a claim rather than a lookup.
/// - **The row carries the ordinal, and the query orders by it.** The engine's answer *is* its row
///   (`value,type`), so one row per host is enough for it. Here the answer is the line itself - the
///   caller reads its policy and a report quotes its text - and one host may carry several lines,
///   whose order is the list's own meaning ("the first one written wins"). A stored copy of the
///   policy would be a second version of the same rule, free to disagree with it.
///
/// The walk is the one `decide` makes over the map: the name, then each ancestor, because that is
/// what makes one row answer a suffix rule. Only *what answers each step* changes, which is what lets
/// a formal test require the two sources to agree line for line.
struct Store {
    /// One connection behind one lock: SQLite's is not shareable, and the rules are read from
    /// whichever thread is deciding a flow.
    db: Mutex<Connection>,
    /// Where the database lives, so the file can go when the last holder does. It is on disk on
    /// purpose: keeping the rows on the heap would remove the one thing this half is for.
    path: PathBuf,
    /// How many steps have been answered, and how many could not be. A count is how a test says the
    /// store was consulted rather than silently skipped.
    lookups: AtomicUsize,
    errors: AtomicUsize,
}

/// The kind a row is filed under, in the dastrie's own terms (§3.1: a node's type bits are `1` for an
/// exact name, `2` for a suffix).
///
/// The row has to carry it, because one name can be in the table as a whole name, as a suffix, or
/// both - and the walk asks about a name's ancestors as well as the name itself. Only the name itself
/// may be answered by an exact rule: `DOMAIN,other.test` must not match `host.other.test`, which is
/// what the map's two buckets keep apart and what a single `host = ?` would run together.
const KIND_EXACT: i64 = 1;
const KIND_SUFFIX: i64 = 2;

impl Store {
    /// Put the host rules in a table, in a file of this kernel's own making.
    fn build(rules: &[Rule]) -> Result<Store, String> {
        let path = unique_path();
        let mut db = Connection::open(&path).map_err(|e| format!("{}: {e}", path.display()))?;
        db.execute_batch("create table host (host text not null, kind integer not null, ordinal integer not null);")
            .map_err(|e| format!("{}: {e}", path.display()))?;
        {
            // One transaction, and the index built after the rows rather than before: the store is
            // derived from the document and is rebuilt at every load, so what it must not cost is a
            // flush - or an index update - per rule.
            let tx = db.transaction().map_err(|e| e.to_string())?;
            {
                let mut insert = tx
                    .prepare("insert into host (host, kind, ordinal) values (?1, ?2, ?3)")
                    .map_err(|e| e.to_string())?;
                for rule in rules {
                    // The same function that decides what the map would file decides what the store
                    // holds, kind included: an exact rule is filed under its own name, a suffix rule
                    // under the suffix, and the kind is what tells the walk which of them may answer.
                    let (name, kind) = match key_of(rule) {
                        Some(Key::Exact(name)) => (name.to_ascii_lowercase(), KIND_EXACT),
                        Some(Key::Suffix(name)) => (name.to_ascii_lowercase(), KIND_SUFFIX),
                        _ => continue,
                    };
                    insert
                        .execute(rusqlite::params![name, kind, rule.ordinal as i64])
                        .map_err(|e| e.to_string())?;
                }
            }
            tx.commit().map_err(|e| e.to_string())?;
        }
        db.execute_batch("create index host_by_name on host (host, kind, ordinal);")
            .map_err(|e| format!("{}: {e}", path.display()))?;
        Ok(Store {
            db: Mutex::new(db),
            path,
            lookups: AtomicUsize::new(0),
            errors: AtomicUsize::new(0),
        })
    }

    /// The earliest line written for `name` that may answer it. The query is the spec's shape, minus
    /// its per-file key and with the kind in the selection.
    ///
    /// `suffix_only` is the difference between asking about the name itself and asking about one of
    /// its ancestors: both an exact and a suffix rule may answer the former, only a suffix rule the
    /// latter.
    fn get(&self, name: &str, suffix_only: bool) -> Result<Option<usize>, String> {
        self.lookups.fetch_add(1, Ordering::Relaxed);
        match self.query(name, suffix_only) {
            Ok(found) => Ok(found),
            Err(e) => {
                // Counted here rather than at the caller, so no path out of this type can fail
                // without the failure being visible.
                self.errors.fetch_add(1, Ordering::Relaxed);
                Err(e)
            }
        }
    }

    fn query(&self, name: &str, suffix_only: bool) -> Result<Option<usize>, String> {
        let db = self
            .db
            .lock()
            .map_err(|_| "the rule store's lock was poisoned".to_string())?;
        let sql = if suffix_only {
            "select ordinal from host where host = ?1 and kind = ?2 order by ordinal limit 1"
        } else {
            "select ordinal from host where host = ?1 order by ordinal limit 1"
        };
        let mut st = db.prepare_cached(sql).map_err(|e| e.to_string())?;
        let found = if suffix_only {
            st.query_row(rusqlite::params![name, KIND_SUFFIX], |row| {
                row.get::<_, i64>(0)
            })
        } else {
            st.query_row([name], |row| row.get::<_, i64>(0))
        };
        match found {
            Ok(at) => Ok(Some(at as usize)),
            Err(rusqlite::Error::QueryReturnedNoRows) => Ok(None),
            Err(e) => Err(e.to_string()),
        }
    }
}

impl Drop for Store {
    fn drop(&mut self) {
        // The file is this kernel's, so it goes with the rules that made it. A failure here is not a
        // rule-lookup failure and there is nothing useful to do about it.
        let _ = std::fs::remove_file(&self.path);
    }
}

/// A path for one document's store, distinct within the process so two of them cannot collide.
fn unique_path() -> PathBuf {
    static NEXT: AtomicUsize = AtomicUsize::new(0);
    std::env::temp_dir().join(format!(
        "shadowcore-rules-{}-{}.db",
        std::process::id(),
        NEXT.fetch_add(1, Ordering::Relaxed)
    ))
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

/// Put the lines in the order the lookup wants them, and choose which source answers the host rules.
///
/// The walked rules are moved to the front on purpose. The walk is the part that still costs its
/// length, and a walk over a contiguous run is one the prefetcher can help with - with the walked
/// rules left scattered through a 100k-line array, a keyword-heavy list measured **2x slower** than
/// the plain scan the index replaced, because every walked rule was a cache miss.
///
/// The source is the spec's decision and it is about size, not taste: at or below `IN_MEMORY_HOSTS`
/// host rules the map answers, above it the table does (§3.1). Only the host rules move - the address
/// buckets are filed either way and the line order is untouched - and no rule is ever in both, because
/// two copies of one rule are two chances to answer differently.
///
/// **A failure here is a failure to load the document.** The alternative would be a config that looks
/// loaded and quietly answers from half its rules.
///
/// Called when a document is parsed and again when one is appended to, because appending is a
/// startup step and a plan that is rebuilt is a plan that cannot drift from its lines.
fn plan(lines: Vec<Rule>) -> Result<Rules, String> {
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
    let hosts = reachable
        .iter()
        .filter(|rule| matches!(key_of(rule), Some(Key::Exact(_) | Key::Suffix(_))))
        .count();
    let store = match hosts > IN_MEMORY_HOSTS {
        true => Some(Arc::new(Store::build(&reachable)?)),
        false => None,
    };
    let mut index = Index {
        base,
        ..Index::default()
    };
    for (at, rule) in reachable.iter().enumerate() {
        let Some(key) = key_of(rule) else { continue };
        // The host rules belong to one source or the other, never both.
        if store.is_some() && matches!(key, Key::Exact(_) | Key::Suffix(_)) {
            continue;
        }
        index.file(key, base + at);
    }
    walked.extend(reachable);
    // Where each written line ended up, which is how a store's answer becomes a line to return.
    // Built only when a store answers, because the small path does not need it.
    let by_ordinal = if store.is_some() {
        let mut map = vec![0usize; walked.len()];
        for (at, rule) in walked.iter().enumerate() {
            map[rule.ordinal] = at;
        }
        map
    } else {
        Vec::new()
    };
    Ok(Rules {
        lines: walked,
        index,
        store,
        by_ordinal,
        geo: None,
    })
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
    /// Expand `RULE-SET,<path>,<policy>` and `DOMAIN-SET,<path>,<policy>` lines into the rules their
    /// files hold, **in place**, and hand back the text `parse` can read.
    ///
    /// In place, because the order is the semantics: a set's rules take the position of the line that
    /// pulled them in, so "first match wins" still means what was written.
    ///
    /// The mapping is the one recovered from the engine (`analysis/FORMATS_RECOVERED.md` §3) rather
    /// than invented:
    ///
    /// * `DOMAIN-SET`: a line starting with `.` is a `DOMAIN-SUFFIX` (the dot is notation for "this and
    ///   below", so it is not part of the argument); anything else is a `DOMAIN`.
    /// * `RULE-SET`: `payload:` marks the section whose lines are bare values - one with a `/` is an
    ///   `IP-CIDR`, one starting `+.` is a `DOMAIN-SUFFIX`, anything else is a `DOMAIN`. Lines *before*
    ///   the marker are already `TYPE,ARG` rules and are passed through as they are.
    /// * Both kinds skip blank lines and comments (`;`, `#`, `//`), and the policy (and `no-resolve`) the
    ///   set line carried applies to everything it expanded to - unless a line inside the file names its
    ///   own.
    pub fn expand_sets(
        text: &str,
        read: &mut dyn FnMut(&str) -> Result<String, String>,
    ) -> Result<String, String> {
        let mut out = String::new();
        for (i, raw) in text.lines().enumerate() {
            let line = raw.trim();
            if line.is_empty() || line.starts_with('#') || line.starts_with("//") {
                out.push_str(raw);
                out.push('\n');
                continue;
            }
            let mut fields = line.split(',').map(str::trim);
            let first = fields.next().unwrap_or_default().to_ascii_uppercase();
            if first != "RULE-SET" && first != "DOMAIN-SET" {
                out.push_str(raw);
                out.push('\n');
                continue;
            }
            let mut rest: Vec<&str> = fields.collect();
            let path = rest
                .first()
                .copied()
                .filter(|p| !p.is_empty())
                .ok_or_else(|| format!("line {}: {first} needs a file", i + 1))?;
            rest.remove(0);
            // What the set line carried, for every rule the file turns into.
            let suffix = if rest.is_empty() {
                String::new()
            } else {
                format!(",{}", rest.join(","))
            };
            let body = read(path).map_err(|e| format!("line {}: {first} {path}: {e}", i + 1))?;
            let expanded = if first == "DOMAIN-SET" {
                expand_domain_set(&body, &suffix)
            } else {
                expand_rule_set(&body, &suffix)
            };
            out.push_str(&expanded);
        }
        Ok(out)
    }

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
        let planned = plan(lines)?;
        Ok(planned)
    }

    /// Append another document's rules after these.
    ///
    /// The author's engine loads rules from files on top of whatever the config carried
    /// (`loadWithFileName:` / `loadWithFileName:routingType:`), and this is the merge that
    /// implies: file order is preserved, and an earlier document wins where two of them match,
    /// because that is what a list means here.
    pub fn append(&mut self, other: Rules) -> Result<(), String> {
        // Both documents arrive partitioned and numbered from zero, so the incoming one is moved
        // past this list's end before the two are put back together: the merge is defined in terms
        // of the order the documents were written in, and that order is what the ordinals carry.
        let base = self.lines.len();
        let mut incoming = other.lines;
        for rule in &mut incoming {
            rule.ordinal += base;
        }
        self.lines.append(&mut incoming);
        let lines = std::mem::take(&mut self.lines);
        *self = plan(lines)?;
        Ok(())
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
        let geo = self.geo.as_deref();
        if self.index.is_empty() && self.store.is_none() {
            return self.scan(&probe);
        }
        let mut best: Option<usize> = None;
        if let Some(name) = probe.lower() {
            best = match &self.store {
                Some(store) => match self.store_walk(store, name) {
                    Ok(found) => found,
                    // A step that could not be answered costs speed and nothing else: the scan needs
                    // no store and asks the same question. The store counts it as it happens, because
                    // silently not consulting the store is how a test stops proving anything.
                    Err(_) => return self.scan(&probe),
                },
                None => self.map_walk(name),
            };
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
            if matches(&self.lines[at], &probe, geo) {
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
        if matches(&self.lines[at], &probe, geo) {
            return Some(&self.lines[at]);
        }
        debug_assert!(
            false,
            "the index reached {}, which does not match",
            self.lines[at].line
        );
        self.scan(&probe)
    }

    /// The label walk over the in-memory map: the name itself, then each ancestor.
    ///
    /// A suffix rule is filed under the suffix itself, so `a.b.example` asks about `a.b.example`,
    /// `b.example` and `example` - and the earliest of everything that answers wins. This is the walk
    /// the store repeats one query at a time, which is why the two can be held to the same answers.
    fn map_walk(&self, name: &str) -> Option<usize> {
        let mut best = earliest(None, self.index.exact.get(name));
        let mut at = 0;
        loop {
            best = earliest(best, self.index.suffix.get(&name[at..]));
            match name[at..].find('.') {
                Some(dot) if at + dot + 1 < name.len() => at += dot + 1,
                _ => break,
            }
        }
        best
    }

    /// The same walk, asked of the table: one query per label instead of one probe per label.
    ///
    /// What comes back is an ordinal, because the store holds what was written rather than where the
    /// plan put it; `by_ordinal` turns that into a position, which is what `decide` compares and
    /// returns. A query that fails is the caller's to fall back from, so it is an `Err` and not an
    /// empty answer: "nothing matched" and "nothing could be asked" must not be the same value.
    fn store_walk(&self, store: &Store, name: &str) -> Result<Option<usize>, String> {
        let mut best: Option<usize> = None;
        let mut at = 0;
        loop {
            // The name itself may be answered by an exact or a suffix rule; an ancestor only by a
            // suffix one. That is the map's two buckets, said as a flag.
            if let Some(ordinal) = store.get(&name[at..], at > 0)? {
                best = Some(best.map_or(ordinal, |b| b.min(ordinal)));
            }
            match name[at..].find('.') {
                Some(dot) if at + dot + 1 < name.len() => at += dot + 1,
                _ => break,
            }
        }
        Ok(best.map(|ordinal| self.by_ordinal[ordinal]))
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
            .filter(|rule| matches(rule, probe, self.geo.as_deref()))
            .min_by_key(|rule| rule.ordinal)
    }

    /// Whether this list has something a key or a store can reach.
    ///
    /// A test uses it to be sure it is not comparing a scan with a scan, and a list of nothing but
    /// keywords honestly says no: there is nothing to look up. A store counts even when the address
    /// buckets are empty, because the host rules are being looked up - just not here.
    #[cfg(test)]
    fn is_indexed(&self) -> bool {
        !self.index.is_empty() || self.store.is_some()
    }

    /// Whether the host rules are stored rather than indexed, which is what the threshold decides.
    ///
    /// `pub(crate)` because the test for the *shipping* path lives where that path is - a store the
    /// binary installs is a claim about the binary, so it is asked from its own tests and not only
    /// from this file's.
    #[cfg(test)]
    pub(crate) fn uses_store(&self) -> bool {
        self.store.is_some()
    }

    /// How many steps the store has answered, and how many it could not.
    #[cfg(test)]
    fn store_steps(&self) -> (usize, usize) {
        match &self.store {
            Some(store) => (
                store.lookups.load(Ordering::Relaxed),
                store.errors.load(Ordering::Relaxed),
            ),
            None => (0, 0),
        }
    }

    /// The store's file, so a test can ask whether it really is one, and whether it goes away.
    #[cfg(test)]
    fn store_path(&self) -> Option<std::path::PathBuf> {
        self.store.as_ref().map(|store| store.path.clone())
    }

    /// Take the table away underneath the store, so a test can ask what a store that cannot answer
    /// does to the answer. Nothing in the kernel calls this.
    #[cfg(test)]
    fn break_store(&self) {
        if let Some(store) = &self.store {
            store
                .db
                .lock()
                .expect("the store")
                .execute_batch("drop table host;")
                .expect("the table is there to drop");
        }
    }

    /// Attach the databases `GEOIP` and `IP-ASN` are matched against.
    ///
    /// Separate from `parse` because it is the one part of a rule list that is not in the text: the
    /// engine loads them the same way (`-setupMmdb` runs after the rules are read, and
    /// `-lookupGeoCode:` goes through the manager that holds both). A list whose lines need them and
    /// an engine that does not have them reports those lines through `unsupported` rather than
    /// matching nothing quietly.
    pub fn set_geo(&mut self, geo: Geo) {
        self.geo = Some(Arc::new(geo));
    }

    /// Whether any line here needs a database, which is what tells a caller whether loading one is
    /// worth the mapping. The engine keeps the same kind of count (`minGeoipValue`/`minAsnValue`) to
    /// skip the lookup when no rule asks for it.
    pub fn needs_geo(&self) -> bool {
        self.lines
            .iter()
            .any(|rule| matches!(rule.kind, Kind::Geoip | Kind::Asn))
    }

    /// Whether any rule here could match an address that has to be looked up first.
    ///
    /// `no-resolve` is the spec's name for "do not trigger DNS", which makes its absence a
    /// statement that a lookup is allowed: an address rule without the flag is asking to be
    /// matched against the address its name resolves to. A caller uses this to decide whether a
    /// second pass with an address is worth making, instead of resolving for rules that could
    /// not use the answer.
    pub fn needs_resolve(&self) -> bool {
        self.lines.iter().any(needs_resolve)
    }

    /// The rules this kernel cannot honour, each with the reason and the line. Reported
    /// rather than dropped: a config that depends on one of them must not look matched.
    pub fn unsupported(&self) -> Vec<String> {
        let mut reported: Vec<(&Rule, String)> = self
            .lines
            .iter()
            .filter_map(|rule| unhonoured(rule, self.geo.is_none()).map(|why| (rule, why)))
            .collect();
        // Sorted by where they were written: the report is about the file, and the file's order is
        // not the order the rules are stored in.
        reported.sort_by_key(|(rule, _)| rule.ordinal);
        reported
            .into_iter()
            .map(|(rule, why)| format!("{}: {why}", rule.line))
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
        "GEOIP" => Kind::Geoip,
        "IP-ASN" => Kind::Asn,
        // The three that combine sub-rules. They are rules like any other in the list, and the
        // engine's own table numbers them 20, 21 and 22.
        "AND" => Kind::Logical(Logical::And),
        "OR" => Kind::Logical(Logical::Or),
        "NOT" => Kind::Logical(Logical::Not),
        "USER-AGENT" => {
            Kind::Unsupported("matching needs the request's HTTP layer, which is not here")
        }
        "URL-REGEX" => Kind::Unsupported("matching needs the request's URL, which is not here"),
        "RULE-SET" => {
            Kind::Unsupported("a rule set that was not expanded (its file could not be read)")
        }
        "DOMAIN-SET" => {
            Kind::Unsupported("a domain set that was not expanded (its file could not be read)")
        }
        "SCRIPT" => Kind::Unsupported("script rules are not implemented"),
        _ => return None,
    };
    Some(kind)
}

/// `DOMAIN-SET`: one value per line, a leading `.` meaning "this and below".
fn expand_domain_set(body: &str, suffix: &str) -> String {
    let mut out = String::new();
    for raw in body.lines() {
        let line = raw.trim();
        if set_line_skipped(line) {
            continue;
        }
        match line.strip_prefix('.') {
            Some(rest) if !rest.is_empty() => {
                out.push_str(&format!("DOMAIN-SUFFIX,{rest}{suffix}\n"));
            }
            _ => out.push_str(&format!("DOMAIN,{line}{suffix}\n")),
        }
    }
    out
}

/// A line no set file can mean: blank, a comment, or shorter than two characters (the engine's own
/// `len < 2` rule).
fn set_line_skipped(line: &str) -> bool {
    line.len() < 2 || line.starts_with(';') || line.starts_with('#') || line.starts_with("//")
}

/// `RULE-SET`: `payload:` marks the section whose lines are bare values; before it, a line is already a
/// rule and is passed through.
fn expand_rule_set(body: &str, suffix: &str) -> String {
    let mut out = String::new();
    let mut in_payload = false;
    for raw in body.lines() {
        let line = raw.trim();
        if set_line_skipped(line) {
            continue;
        }
        if !in_payload {
            if line == "payload:" {
                in_payload = true;
                continue;
            }
            // Already a `TYPE,ARG[,policy]`. A policy it named itself wins over the set's.
            if line.split(',').count() > 2 {
                out.push_str(&format!("{line}\n"));
            } else {
                out.push_str(&format!("{line}{suffix}\n"));
            }
            continue;
        }
        if line.contains('/') {
            out.push_str(&format!("IP-CIDR,{line}{suffix}\n"));
        } else if let Some(rest) = line.strip_prefix("+.") {
            out.push_str(&format!("DOMAIN-SUFFIX,{rest}{suffix}\n"));
        } else {
            out.push_str(&format!("DOMAIN,{line}{suffix}\n"));
        }
    }
    out
}

/// Split a rule line on the commas that are **not** inside parentheses.
///
/// A logical rule's argument is `((DOMAIN,a),(DEST-PORT,443))`, so a plain `split(',')` would take
/// it apart into pieces that are not fields. Parentheses are the only nesting the format has; the
/// engine's scanner also honours quotes, which this does not - a value carrying a comma is not
/// something a config here has ever carried - and an unbalanced one is refused rather than guessed.
fn split_fields(line: &str) -> Result<Vec<&str>, String> {
    let mut fields = Vec::new();
    let mut depth = 0usize;
    let mut start = 0usize;
    for (at, ch) in line.char_indices() {
        match ch {
            '(' => depth += 1,
            ')' => {
                depth = depth
                    .checked_sub(1)
                    .ok_or_else(|| format!("unbalanced `)` in {line:?}"))?;
            }
            ',' if depth == 0 => {
                fields.push(&line[start..at]);
                start = at + 1;
            }
            _ => {}
        }
    }
    if depth != 0 {
        return Err(format!("unbalanced `(` in {line:?}"));
    }
    fields.push(&line[start..]);
    Ok(fields)
}

/// The sub-rules inside a logical rule's argument.
///
/// The format is the engine's: the argument is one parenthesised list and every item in it is
/// itself parenthesised - `((DOMAIN,a),(DEST-PORT,443))`. An item whose name is `AND`/`OR`/`NOT` is
/// another logical rule, because that is what the engine's scanner does with one (it recurses on
/// `ruleWithString:`); everything else is a leaf. `inherited` is the policy of the line that
/// carries the group, which every child counts as its own - see `Rule::children`.
fn parse_children(argument: &str, inherited: &Policy) -> Result<Vec<Rule>, String> {
    let inner = argument
        .trim()
        .strip_prefix('(')
        .and_then(|text| text.strip_suffix(')'))
        .ok_or_else(|| {
            format!(
                "a logical group's argument is a parenthesised list of parenthesised rules, and \
                 {argument:?} is not"
            )
        })?;
    let inner = inner.trim();
    if inner.is_empty() {
        return Ok(Vec::new());
    }
    let mut children = Vec::new();
    for item in split_fields(inner)? {
        let item = item.trim();
        let body = item
            .strip_prefix('(')
            .and_then(|text| text.strip_suffix(')'))
            .ok_or_else(|| {
                format!("every rule in a logical group is parenthesised, and {item:?} is not")
            })?;
        children.push(parse_rule(body, Some(inherited.clone()))?);
    }
    Ok(children)
}

fn parse_line(line: &str) -> Result<Rule, String> {
    parse_rule(line, None)
}

/// One rule line.
///
/// `inherited` is the policy a *child* of a logical group runs under: a child is a matcher, so it
/// carries the policy of the line the group is written on and may not write one of its own (the
/// engine keeps the policy on the outer rule too). `None` is a line, and a line has to carry one.
fn parse_rule(line: &str, inherited: Option<Policy>) -> Result<Rule, String> {
    let fields = split_fields(line)?;
    let name = fields.first().copied().unwrap_or_default().trim();
    let kind = kind_of(name).ok_or_else(|| format!("unknown rule type {name:?}"))?;
    let arg = fields
        .get(1)
        .map(|field| field.trim())
        .filter(|field| !field.is_empty())
        .ok_or_else(|| format!("{name} needs an argument"))?
        .to_string();

    let mut found = None;
    let mut no_resolve = false;
    let mut extended_matching = false;
    for field in fields.iter().skip(2) {
        let field = field.trim();
        let upper = field.to_ascii_uppercase();
        match upper.as_str() {
            // The flags are named in the spec; accepting them in any position costs nothing
            // and a config that put one early is not asking for anything different.
            "NO-RESOLVE" => no_resolve = true,
            "EXTENDED-MATCHING" => extended_matching = true,
            "" => {}
            _ => {
                // A policy inside a group is refused instead of being read as part of the value,
                // which is what the engine's scanner does with one: `(DOMAIN-SUFFIX,a.com,PROXY)`
                // becomes a suffix rule for `a.com` there, silently, because only a value's own
                // prepare looks past its first comma. A line that says something the format does
                // not define is worth hearing about.
                if inherited.is_some() {
                    return Err(format!(
                        "{name} inside a logical group carries {field:?}; a group's policy is on \
                         the line that carries the group"
                    ));
                }
                if found.is_some() {
                    return Err(format!("{name} carries two policies ({field:?} again)"));
                }
                found = Some(match upper.as_str() {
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
    let policy = match (found, inherited) {
        (Some(policy), _) => policy,
        // A child: the group's line carries the policy, and this is that one.
        (None, Some(policy)) => policy,
        (None, None) => return Err(format!("{name} has no policy, so it decides nothing")),
    };

    // An argument the spec's format does not spell out is *reported* rather than rejected or
    // silently unmatched: this line is well formed, and a rule that can never match looks
    // exactly like a rule that simply did not.
    let mut children = Vec::new();
    let kind = match kind {
        Kind::Network => match arg.to_ascii_uppercase().as_str() {
            "TCP" | "UDP" => Kind::Network,
            _ => Kind::Unsupported(
                "the spec records TCP and UDP as the protocol names, and this is neither",
            ),
        },
        // `0x444553542D504F5254` is "DEST-PORT" and its argument is an index set there too, so a
        // range or a list is what the format means rather than something invented here.
        Kind::DestPort if parse_index_set(&arg).is_none() => Kind::Unsupported(
            "a port argument is a number, `a-b`, `>=`/`>`/`<=`/`<`, or several of those separated \
             by `/`; the engine reads anything else as 0",
        ),
        // `[NSString intValue]` reads an argument with no digits as 0, which is also what a missed
        // lookup gives - so the engine's own reading makes a typo match every address its database
        // does not know. That reading is not copied: the line is reported, and matches nothing.
        Kind::Asn if parse_index_set(&arg).is_none() => Kind::Unsupported(
            "an ASN argument is a number, `a-b`, `>=`/`>`/`<=`/`<`, or several of those separated \
             by `/`; the engine reads anything else as 0",
        ),
        Kind::Logical(op) => {
            children = parse_children(&arg, &policy)?;
            if children.is_empty() {
                // `ruleWithString:` builds nothing when the scan produced no arguments, so an empty
                // group is a line the engine drops - which would look here like a rule that simply
                // did not match.
                Kind::Unsupported("an empty logical group: the engine builds no rule for one")
            } else {
                Kind::Logical(op)
            }
        }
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
        Kind::DestPort => match parse_index_set(&arg) {
            Some(ranges) => Matcher::Index(ranges),
            None => Matcher::None,
        },
        // `kind_of` and the check above have already kept only the two protocol names.
        Kind::Network => Matcher::Network(if arg.eq_ignore_ascii_case("TCP") {
            Network::Tcp
        } else {
            Network::Udp
        }),
        // `GEOIP` compares the database's answer with the argument, upper-cased once - which is
        // where the engine upper-cases it, in `-[DLWLogicalRule prepareGeoip]`.
        Kind::Geoip => Matcher::Country(arg.to_ascii_uppercase()),
        Kind::Asn => match parse_index_set(&arg) {
            Some(ranges) => Matcher::Index(ranges),
            None => Matcher::None,
        },
        _ => Matcher::None,
    };

    Ok(Rule {
        kind,
        arg,
        matcher,
        children,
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
/// could not be prepared must not quietly match everything. The databases come in beside the probe
/// because two of the kinds are only answerable by looking an address up.
fn matches(rule: &Rule, probe: &Probe<'_>, geo: Option<&Geo>) -> bool {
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
        (Kind::DestPort, Matcher::Index(ranges)) => ranges
            .iter()
            .any(|(lo, hi)| (*lo..=*hi).contains(&(request.port as u32))),
        (Kind::Network, Matcher::Network(net)) => request.network == *net,
        // The engine's answer for an address the database does not know is the string `--`, and
        // that is what an argument is compared with: `GEOIP,CN` on an unknown address is a miss
        // because `--` is not `CN`, which is what the comparison below says without a special case.
        (Kind::Geoip, Matcher::Country(wanted)) => request.ip.is_some_and(|ip| {
            geo.is_some_and(|geo| geo.country.country(ip).unwrap_or("--") == wanted)
        }),
        // And a missed ASN lookup is 0, which an `IP-ASN,0` rule does match - the engine's own
        // reading of an integer, kept here as the value the comparison is made against.
        (Kind::Asn, Matcher::Index(ranges)) => request
            .ip
            .and_then(|ip| geo.map(|geo| geo.asn.asn(ip)))
            .is_some_and(|asn| ranges.iter().any(|(lo, hi)| (*lo..=*hi).contains(&asn))),
        (Kind::Logical(op), _) => logical_matches(*op, &rule.children, probe, geo),
        _ => false,
    }
}

/// Whether a logical rule matches, which is the engine's own evaluation
/// (`-[DLWLogicalRule matchWithMeta:resolved:]`, read line by line).
///
/// `AND` answers at the first child that does not match and is true when none does; `OR` answers at
/// the first that does and is false when none does.
///
/// `NOT` is the one worth naming twice over, because it is not the complement of its group. It
/// answers from its **first child** (the loop returns on the first iteration either way, so the rest
/// are never asked), and a child that does not match makes the answer `!resolved(child)`, where
/// `resolved` means "this child's verdict depends on a name that has not been resolved". So
/// `NOT,((IP-CIDR,10.0.0.0/8))` is false for an address outside `10/8` until the rule says
/// `no-resolve` - the address it should have been asked about is a name's - while
/// `NOT,((DOMAIN-SUFFIX,example.com))` is simply true when the name is not under it. That flag is
/// the engine's `-parseResolved`, which sets 1 unless `no-resolve` is present and is called by the
/// address kinds only.
fn logical_matches(op: Logical, children: &[Rule], probe: &Probe<'_>, geo: Option<&Geo>) -> bool {
    match op {
        Logical::And => {
            for child in children {
                if !matches(child, probe, geo) {
                    return false;
                }
            }
            true
        }
        Logical::Or => {
            for child in children {
                if matches(child, probe, geo) {
                    return true;
                }
            }
            false
        }
        Logical::Not => match children.first() {
            Some(child) if matches(child, probe, geo) => false,
            Some(child) => !resolved(child),
            // No children at all is true, which is the engine's own default for the operator - and
            // exactly why an empty group is refused when the line is parsed rather than honoured:
            // `NOT,()` would be a rule that matches everything.
            None => true,
        },
    }
}

/// Whether a rule could match an address that has to be looked up first: the address kinds, and -
/// because a group is only as needy as its children - anything with children that need one.
fn needs_resolve(rule: &Rule) -> bool {
    resolved(rule) || rule.children.iter().any(needs_resolve)
}

/// Why a line cannot be honoured, if it cannot.
///
/// Recursive, because a logical rule is only as usable as its children: a group holding a rule this
/// kernel cannot match cannot match either, and the line a reader has to fix is the whole line.
fn unhonoured(rule: &Rule, no_database: bool) -> Option<String> {
    match rule.kind {
        Kind::Unsupported(why) => return Some(why.to_string()),
        // A `GEOIP` or `IP-ASN` line is only unusable when no database was loaded: the kernel can
        // honour it, and saying which key it needs is what stops a config from looking applied.
        // This is the engine's own behaviour too - a lookup with no database answers nothing.
        Kind::Geoip | Kind::Asn if no_database => {
            return Some(
                "needs a GeoIP database (geoip=<path> and asn=<path>, or the two files beside the \
                 config)"
                    .to_string(),
            )
        }
        _ => {}
    }
    rule.children
        .iter()
        .find_map(|child| unhonoured(child, no_database))
}

/// The engine's `resolved` flag for one rule: 1 for the address kinds unless the rule says
/// `no-resolve`, and 0 for everything else (`-parseResolved` is called by `prepareIpCidr`,
/// `prepareIpAsn` and `prepareGeoip` and by nobody else, so every other kind keeps the zero value).
///
/// It says "this rule's verdict may change once a name is resolved", which is what `NOT` needs and
/// what a caller deciding whether to resolve is asking.
fn resolved(rule: &Rule) -> bool {
    !rule.no_resolve
        && matches!(
            rule.kind,
            Kind::DestIp | Kind::IpCidr6 | Kind::Geoip | Kind::Asn
        )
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

/// What an `IP-ASN` or `DEST-PORT` argument accepts, as inclusive ranges.
///
/// The grammar is the engine's own: `-[DLWLogicalRule parseIndexSet:]` is what both `prepareIpAsn`
/// and `prepareDestPort` call, so this is the shape its author wrote rather than one invented here.
/// Three details are its arithmetic rather than a guess:
///
/// - an open-ended comparison is **65535 wide** (`addIndexesInRange:` is given a length of
///   `0xFFFF`), so `>=500` stops somewhere above the ASN space rather than at its top;
/// - `<=1` and `<2` add **nothing at all** (both arms are guarded by `n >= 2`), so they match
///   nothing rather than the low numbers they appear to name;
/// - `-` is looked for **before** `/`, and the branch it lands in wants exactly two parts - so a
///   spec that uses both ("80/8000-9000") adds nothing there, and adds nothing here.
///
/// What is *not* copied is `[NSString intValue]`'s reading of an argument with no digits: it is 0,
/// which is also what a missed lookup answers, so a typo would match every address the database does
/// not know. That comes back as `None`, and the line is reported instead.
fn parse_index_set(spec: &str) -> Option<Vec<(u32, u32)>> {
    // The length the engine hands `addIndexesInRange:` for an open-ended comparison.
    const OPEN: u32 = 65_535;

    let number = |text: &str| -> Option<u32> { text.trim().parse::<u32>().ok() };
    let spec = spec.trim();
    if let Some(rest) = spec.strip_prefix(">=") {
        let from = number(rest)?;
        return Some(vec![(from, from.saturating_add(OPEN - 1))]);
    }
    if let Some(rest) = spec.strip_prefix('>') {
        let from = number(rest)?.saturating_add(1);
        return Some(vec![(from, from.saturating_add(OPEN - 1))]);
    }
    if let Some(rest) = spec.strip_prefix("<=") {
        let to = number(rest)?;
        return Some(if to >= 2 {
            vec![(0, to - 1)]
        } else {
            Vec::new()
        });
    }
    if let Some(rest) = spec.strip_prefix('<') {
        let to = number(rest)?;
        return Some(if to >= 2 {
            vec![(0, to - 2)]
        } else {
            Vec::new()
        });
    }
    if spec.contains('-') {
        let mut parts = spec.split('-');
        let ends = (parts.next().and_then(number), parts.next().and_then(number));
        return Some(match (ends, parts.next()) {
            ((Some(a), Some(b)), None) => vec![(a.min(b), a.max(b))],
            // Three parts or more, or a part that is not a number: nothing is added.
            _ => Vec::new(),
        });
    }
    if spec.contains('/') {
        let mut ranges = Vec::new();
        for part in spec.split('/') {
            let one = number(part)?;
            ranges.push((one, one));
        }
        return Some(ranges);
    }
    let one = number(spec)?;
    Some(vec![(one, one)])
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

    /// What an `IP-ASN` argument means, which is the engine's own index-set grammar rather than a
    /// number with a range welded on: the same function is what `DEST-PORT` goes through there.
    ///
    /// The three shapes worth naming are the ones a reading of the source would get wrong: an
    /// open-ended comparison covers 65535 values rather than the whole space, `<=1` covers nothing
    /// at all, and a spec with both `-` and `/` covers nothing either.
    #[test]
    fn an_asn_argument_is_read_the_way_the_engine_reads_it() {
        assert_eq!(parse_index_set("13335"), Some(vec![(13335, 13335)]));
        assert_eq!(parse_index_set("100-200"), Some(vec![(100, 200)]));
        assert_eq!(
            parse_index_set("200-100"),
            Some(vec![(100, 200)]),
            "either way round"
        );
        assert_eq!(parse_index_set("1/2/3"), Some(vec![(1, 1), (2, 2), (3, 3)]));
        assert_eq!(
            parse_index_set(">=65536"),
            Some(vec![(65536, 65536 + 65534)])
        );
        assert_eq!(parse_index_set(">7"), Some(vec![(8, 8 + 65534)]));
        assert_eq!(parse_index_set("<=5"), Some(vec![(0, 4)]));
        assert_eq!(
            parse_index_set("<2"),
            Some(vec![(0, 0)]),
            "the guard is `n >= 2`"
        );
        // The two guarded arms: an argument below the guard adds nothing, so nothing is what it
        // matches - not the low numbers it appears to name.
        assert_eq!(parse_index_set("<=1"), Some(Vec::new()));
        assert_eq!(parse_index_set("<1"), Some(Vec::new()));
        // And the shapes that add nothing there, which must not start matching here.
        assert_eq!(
            parse_index_set("80/8000-9000"),
            Some(Vec::new()),
            "- is tried first"
        );
        assert_eq!(parse_index_set("1-2-3"), Some(Vec::new()), "three parts");
        // An argument with no number in it is refused rather than read as 0, which is the one
        // place this deliberately differs: `[NSString intValue]` would answer 0, and a rule that
        // matches every address the database does not know is not what a typo should mean.
        assert_eq!(parse_index_set("AS13335"), None);
        assert_eq!(parse_index_set("abc"), None);
        assert_eq!(parse_index_set("1/abc"), None);
    }

    /// The two rules against the engine's own databases, end to end - and the line that matched is
    /// what is asserted, because "which rule applied" is the whole of what a rule list means.
    ///
    /// `scripts/interop.sh` runs this: it needs the two files the app ships, which are the only
    /// authoritative databases on this machine.
    #[test]
    #[ignore = "needs the engine's databases: run scripts/interop.sh"]
    fn geoip_and_asn_are_matched_against_the_engines_own_databases() {
        let dir = std::path::PathBuf::from(
            std::env::var("SHADOWCORE_MMDB_DIR").expect("set it to PacketTunnel.appex"),
        );
        // A database is a mapping and is not `Clone`, so each rule list that needs one gets its own:
        // what is being tested is the matching, and the load is the same call the kernel makes.
        let geo = || Geo {
            country: crate::mmdb::Database::open(&dir.join("GeoLite2-Country.mmdb"))
                .expect("the country one"),
            asn: crate::mmdb::Database::open(&dir.join("GeoLite2-ASN.mmdb")).expect("the ASN one"),
        };

        let decided = |rules: &Rules, ip: &str| -> String {
            let ip: IpAddr = ip.parse().expect("an address");
            rules
                .decide(&request(None, Some(ip)))
                .map_or("none".to_string(), |rule| rule.line.clone())
        };

        // Order is the semantics, so the two countries are two lines and the first one that matches
        // is the answer.
        let mut rules = Rules::parse("GEOIP,CN,DIRECT\nGEOIP,US,PROXY\n").expect("parse");
        assert!(
            rules.needs_geo(),
            "a caller has to know a database is worth loading"
        );
        // Before one is attached, both lines are reported: a run with no database must not look
        // like it applied them. Then the same list, with the databases, reports nothing and matches.
        assert_eq!(rules.unsupported().len(), 2, "{:?}", rules.unsupported());
        rules.set_geo(geo());
        assert!(rules.unsupported().is_empty(), "{:?}", rules.unsupported());

        assert_eq!(decided(&rules, "114.114.114.114"), "GEOIP,CN,DIRECT");
        assert_eq!(decided(&rules, "8.8.8.8"), "GEOIP,US,PROXY");
        // An address no version of the file knows: the lookup answers `--`, which is neither line.
        assert_eq!(decided(&rules, "192.168.1.1"), "none");

        // The same two files through `IP-ASN`, whose argument is an index set rather than a string:
        // Cloudflare's number, Google's number, and an open-ended comparison that neither is in.
        let mut rules =
            Rules::parse("IP-ASN,13335,DIRECT\nIP-ASN,15169,REJECT\nIP-ASN,>=300000,PROXY\n")
                .expect("parse");
        rules.set_geo(geo());
        assert_eq!(decided(&rules, "1.1.1.1"), "IP-ASN,13335,DIRECT");
        assert_eq!(decided(&rules, "8.8.8.8"), "IP-ASN,15169,REJECT");
        assert_eq!(
            decided(&rules, "223.5.5.5"),
            "none",
            "this database has AS45102 there"
        );
        // A range, which is the part a single-number reading would miss: 45102 is inside it, and
        // the address that is not (Google's 15169) is not.
        let mut rules = Rules::parse("IP-ASN,45000-46000,REJECT\n").expect("parse");
        rules.set_geo(geo());
        assert_eq!(decided(&rules, "223.5.5.5"), "IP-ASN,45000-46000,REJECT");
        assert_eq!(decided(&rules, "8.8.8.8"), "none");
    }

    /// The three operators that combine sub-rules, in the form the engine's own `-description`
    /// defines: `OP,(child,child)`, every child parenthesised, a leaf as `(TYPE,value)`.
    ///
    /// What is asserted is which *line* decided, because that is what a rule list means.
    #[test]
    fn a_logical_group_combines_its_children() {
        let rules = Rules::parse(
            "AND,((DOMAIN-SUFFIX,example.com),(DEST-PORT,443)),PROXY\n\
             DOMAIN,other.test,DIRECT\n",
        )
        .expect("parses");
        assert!(rules.unsupported().is_empty(), "{:?}", rules.unsupported());

        let decided = |domain: &str, port: u16| -> Option<String> {
            let mut r = request(Some(domain), None);
            r.port = port;
            rules.decide(&r).map(|rule| rule.line.clone())
        };
        // Both children hold, so the group is the answer.
        assert_eq!(
            decided("a.example.com", 443).as_deref(),
            Some("AND,((DOMAIN-SUFFIX,example.com),(DEST-PORT,443)),PROXY")
        );
        // One child missing is enough for `AND` to be false, so the next line decides - and for a
        // name no line matches, nothing does.
        assert_eq!(decided("a.example.com", 80).as_deref(), None);
        assert_eq!(
            decided("other.test", 443).as_deref(),
            Some("DOMAIN,other.test,DIRECT")
        );

        // `OR` is the mirror: one child is enough.
        let rules = Rules::parse("OR,((DOMAIN,a.test),(DOMAIN,b.test)),PROXY\n").expect("parses");
        let matched = |domain: &str| rules.decide(&request(Some(domain), None)).is_some();
        assert!(matched("b.test"));
        assert!(!matched("c.test"));
    }

    /// `NOT` is the engine's own rule rather than the complement of its group, and the difference
    /// is `resolved`: a child whose verdict could change once a name is resolved makes `NOT` false.
    ///
    /// The engine answers from the **first** child (its loop returns on the first iteration either
    /// way), so a group with several children is decided by the first one - which is what the first
    /// assertion pair below pins: the second child is never consulted.
    #[test]
    fn not_is_the_engines_not() {
        let matched = |text: &str, domain: Option<&str>, ip: Option<&str>| -> bool {
            let rules = Rules::parse(text).expect("parses");
            rules
                .decide(&request(
                    domain,
                    ip.map(|ip| ip.parse().expect("an address")),
                ))
                .is_some()
        };
        // A domain child never needs resolving, so `NOT` of one is "it is not under x".
        assert!(matched(
            "NOT,((DOMAIN-SUFFIX,example.com)),DIRECT\n",
            Some("other.test"),
            None
        ));
        assert!(!matched(
            "NOT,((DOMAIN-SUFFIX,example.com)),DIRECT\n",
            Some("a.example.com"),
            None
        ));
        // An address child without `no-resolve` could match once the name behind the address is
        // known, so the engine will not conclude: `NOT` is false whether or not it matches.
        for ip in ["192.0.2.1", "10.1.2.3"] {
            assert!(
                !matched("NOT,((IP-CIDR,10.0.0.0/8)),DIRECT\n", None, Some(ip)),
                "{ip} without no-resolve"
            );
        }
        // With `no-resolve` the verdict is final, and `NOT` answers.
        assert!(matched(
            "NOT,((IP-CIDR,10.0.0.0/8,no-resolve)),DIRECT\n",
            None,
            Some("192.0.2.1")
        ));
        assert!(!matched(
            "NOT,((IP-CIDR,10.0.0.0/8,no-resolve)),DIRECT\n",
            None,
            Some("10.1.2.3")
        ));
        // And the first child is the one that answers: `10.1.2.3` is outside the *first* CIDR, so
        // the verdict is the same as if the second child were not there.
        assert!(matched(
            "NOT,((IP-CIDR,10.0.0.0/8,no-resolve),(IP-CIDR,0.0.0.0/0,no-resolve)),DIRECT\n",
            None,
            Some("192.0.2.1")
        ));
    }

    /// A group's children are rules too: they nest, they carry their own flags, and what they may
    /// not carry is a policy - the engine would read one as part of a value, silently, and a line
    /// that says something the format does not define is worth hearing about.
    #[test]
    fn a_groups_children_nest_and_may_not_carry_policies() {
        let rules =
            Rules::parse("AND,((OR,((DOMAIN,a.test),(DOMAIN,b.test))),(DEST-PORT,443)),PROXY\n")
                .expect("parses");
        let decided = |domain: &str, port: u16| -> bool {
            let mut r = request(Some(domain), None);
            r.port = port;
            rules.decide(&r).is_some()
        };
        assert!(
            decided("b.test", 443),
            "the nested OR holds and so does the port"
        );
        assert!(!decided("c.test", 443), "no domain child matches");
        assert!(!decided("b.test", 80), "the port child does not");

        let why = match Rules::parse("AND,((DOMAIN,a.test,PROXY)),DIRECT\n") {
            Ok(_) => panic!("a policy inside a child has to be refused"),
            Err(why) => why,
        };
        assert!(why.contains("inside a logical group"), "{why}");

        // A child this kernel cannot honour makes the whole line unhonourable, named by the line.
        let rules = Rules::parse("OR,((SCRIPT,%@),(DOMAIN,a.test)),DIRECT\n").expect("parses");
        let unsupported = rules.unsupported();
        assert_eq!(unsupported.len(), 1, "{unsupported:?}");
        assert!(unsupported[0].contains("OR,((SCRIPT"), "{unsupported:?}");
    }

    /// An empty group is refused rather than honoured: the engine builds no rule for one, and the
    /// shape it would have is one that matches everything (`NOT` of nothing is true).
    #[test]
    fn an_empty_logical_group_is_reported() {
        let rules = Rules::parse("AND,(),DIRECT\n").expect("the line is well formed");
        let unsupported = rules.unsupported();
        assert_eq!(unsupported.len(), 1, "{unsupported:?}");
        assert!(
            unsupported[0].contains("empty logical group"),
            "{unsupported:?}"
        );
        assert!(rules.decide(&request(Some("a.test"), None)).is_none());

        // Parentheses that do not pair up are a line that cannot be read, not one to guess at.
        assert!(Rules::parse("DOMAIN,a(test,DIRECT\n").is_err());
        assert!(Rules::parse("AND,(DOMAIN,a.test)),DIRECT\n").is_err());
    }

    /// A group is as needy as its children, which is what a caller asks before resolving a name.
    #[test]
    fn a_group_needs_resolving_when_a_child_does() {
        let needs = |text: &str| Rules::parse(text).unwrap().needs_resolve();
        assert!(needs("AND,((IP-CIDR,10.0.0.0/8),(DEST-PORT,443)),DIRECT\n"));
        assert!(needs(
            "AND,((OR,((GEOIP,CN),(DOMAIN,a.test))),(DEST-PORT,443)),DIRECT\n"
        ));
        assert!(!needs(
            "AND,((IP-CIDR,10.0.0.0/8,no-resolve),(DEST-PORT,443)),DIRECT\n"
        ));
        assert!(!needs("AND,((DOMAIN,a.test),(DEST-PORT,443)),DIRECT\n"));
    }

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
        let rules = Rules::parse("DEST-PORT,http,DIRECT\nPROTOCOL,QUIC,PROXY\n").unwrap();
        let unsupported = rules.unsupported();
        assert_eq!(unsupported.len(), 2, "got {unsupported:?}");
        assert!(
            unsupported.iter().any(|u| u.contains("DEST-PORT,http")),
            "by the line, and with what a port argument may be: {unsupported:?}"
        );
        let mut r = request(None, None);
        r.port = 80;
        assert!(rules.decide(&r).is_none(), "neither rule matched anything");
    }

    /// A `DEST-PORT` argument is the same index set `IP-ASN`'s is, because that is the one function
    /// the engine's `-prepareDestPort` calls: a range, a list, an open-ended comparison - and a
    /// number with leading zeros, which `[NSString intValue]` reads as that number.
    ///
    /// The last one reverses something this kernel used to do on purpose (a comment here said `0443`
    /// would never match a port, and a test pinned it). What it was based on was the spec's prose;
    /// what overrides it is the engine's own code, which is where the meaning of a config lives.
    #[test]
    fn a_port_argument_is_an_index_set_too() {
        let port = |n: u16| {
            let mut r = request(None, None);
            r.port = n;
            r
        };
        assert!(decide("DEST-PORT,8080,DIRECT\n", &port(8080)).is_some());
        assert!(decide("DEST-PORT,8080,DIRECT\n", &port(8081)).is_none());
        // A range, which is the shape the spec's prose does not spell out.
        let (policy, _) = decide("DEST-PORT,8000-8100,DIRECT\n", &port(8050)).expect("inside");
        assert_eq!(policy, Policy::Direct);
        assert!(decide("DEST-PORT,8000-8100,DIRECT\n", &port(7999)).is_none());
        // A list of single ports, and both aliases the spec records.
        assert!(decide("DEST-PORT,80/443,DIRECT\n", &port(443)).is_some());
        assert!(decide("DEST-PORT,80/443,DIRECT\n", &port(8443)).is_none());
        assert!(decide("DST-PORT,80/443,DIRECT\n", &port(80)).is_some());
        // An open-ended comparison, and the leading zero `intValue` accepts.
        assert!(decide("DEST-PORT,>=1024,DIRECT\n", &port(65535)).is_some());
        assert!(decide("DEST-PORT,>=1024,DIRECT\n", &port(1023)).is_none());
        assert!(decide("DEST-PORT,0443,DIRECT\n", &port(443)).is_some());
        // And the guarded arm, which adds nothing: `<=1` matches no port at all, not port 0 and 1.
        assert!(decide("DEST-PORT,<=1,DIRECT\n", &port(1)).is_none());
        assert!(decide("DEST-PORT,<=1,DIRECT\n", &port(0)).is_none());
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
        // No database is attached here, and that is the case being tested: `GEOIP` and `IP-ASN` are
        // matchable now, so what is reported is the missing database and the line that wants it -
        // by name, so the config's own key is what the message points at.
        let unsupported = rules.unsupported();
        assert_eq!(unsupported.len(), 4, "got {unsupported:?}");
        assert!(unsupported
            .iter()
            .any(|u| u.contains("GEOIP,CN") && u.contains("geoip=<path>")));
        assert!(unsupported
            .iter()
            .any(|u| u.contains("IP-ASN,13335") && u.contains("geoip=<path>")));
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
        // And a rule that matches on the address does drag one along, `GEOIP` included: it is the
        // destination address that is looked up, and a name has to be resolved before there is one.
        assert!(Rules::parse("GEOIP,CN,DIRECT\n").unwrap().needs_resolve());
        assert!(Rules::parse("IP-ASN,13335,DIRECT\n")
            .unwrap()
            .needs_resolve());
        // `GEOIP,CN,DIRECT,no-resolve` is the way to say the opposite, which the flag is for.
        assert!(!Rules::parse("GEOIP,CN,DIRECT,no-resolve\n")
            .unwrap()
            .needs_resolve());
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
        rules.append(from_file).expect("the documents merge");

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
                    "  {n:>7} rules, parse+build {parse_ms:7.1} ms, walk {} of {}, source {}, {}: {}",
                    rules.index.base,
                    rules.lines.len(),
                    if rules.uses_store() { "table" } else { "map  " },
                    rules.store_steps().0,
                    cells.join("  ")
                );
            }
        }
        println!("  (each cell is looked-up|scanned, in ns per decision; the source changes at");
        println!(
            "   {} host rules - §3.1's threshold - so the rows above and below it are not",
            IN_MEMORY_HOSTS
        );
        println!("   the same lookup plan)");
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

    /// Neither source may change a single answer.
    ///
    /// Random rules and random requests, because the case that breaks a lookup plan is the one nobody
    /// thought to write down: an earlier rule it cannot reach, or a later one it thinks is earlier.
    /// The list is long enough to be looked up and each pass asserts that, so it cannot quietly become
    /// a comparison of a scan with a scan.
    ///
    /// Run on both sides of the threshold - the map and the table - because they are two ways of
    /// answering one question, and a source that answers differently is not a source but a second
    /// meaning. The pass that means to be the table pads the document past the threshold and says so,
    /// so a run that silently took the other path cannot pass as coverage.
    #[test]
    fn both_sources_answer_what_the_scan_answers() {
        answers_are_unchanged(false);
        answers_are_unchanged(true);
    }

    /// One pass of the comparison above, on the source it names.
    fn answers_are_unchanged(want_store: bool) {
        let source = if want_store { "the table" } else { "the map" };
        let mut seeded = Seeded::new(0x5EED);
        for round in 0..40 {
            let mut text = String::new();
            for _ in 0..300 {
                text.push_str(&a_line(&mut seeded));
            }
            // Host rules the probe alphabet never asks about: they move the source and leave the
            // answers that are being compared alone.
            if want_store {
                for k in 0..IN_MEMORY_HOSTS {
                    text.push_str(&format!("DOMAIN-SUFFIX,pad{k}.example,PROXY\n"));
                }
            }
            let rules = Rules::parse(&text).unwrap_or_else(|e| panic!("round {round}: {e}"));
            assert_eq!(
                rules.uses_store(),
                want_store,
                "round {round}: this pass is about {source}"
            );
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
                    "round {round}: {source} disagreed with the scan for {request:?}"
                );
            }
        }
    }

    /// `n` host rules, each named after its number, with the policy the caller gives them: two
    /// documents can then carry the same names under different policies, which is what makes a merge's
    /// order visible in the answer rather than only in the list.
    fn hosts_named(n: usize, policy: &str) -> String {
        let mut text = String::new();
        for k in 0..n {
            text.push_str(&format!("DOMAIN-SUFFIX,host{k}.example,{policy}\n"));
        }
        text
    }

    fn hosts(n: usize) -> String {
        hosts_named(n, "DIRECT")
    }

    /// A decision asked the way the tunnel asks it.
    fn asked(rules: &Rules, name: &str) -> Option<String> {
        let request = request(Some(name), None);
        rules.decide(&request).map(|rule| rule.line.clone())
    }

    /// The source is the spec's threshold and nothing else: at 1023 host rules the map answers, at
    /// 1024 the table does - and only the second of those leaves a file behind.
    ///
    /// Both sides are asked the same questions, because the interesting claim is not which source is
    /// chosen but that the answer does not change with it.
    #[test]
    fn the_source_is_chosen_by_the_size_of_the_host_set() {
        assert_eq!(IN_MEMORY_HOSTS, 1023, "the spec's own threshold");

        let small = Rules::parse(&hosts(IN_MEMORY_HOSTS)).expect("parses");
        assert!(!small.uses_store(), "at the threshold the map answers");
        assert!(small.store_path().is_none(), "and there is no file");

        let large = Rules::parse(&hosts(IN_MEMORY_HOSTS + 1)).expect("parses");
        assert!(large.uses_store(), "one past it the table does");
        let path = large.store_path().expect("a store has a file");
        assert!(path.exists(), "the set is on disk: {}", path.display());

        let last = format!("host{}.example", IN_MEMORY_HOSTS - 1);
        let newest = format!("host{}.example", IN_MEMORY_HOSTS);
        // A name, and the line that should answer it: `d.host3.example` is answered by its ancestor's
        // suffix rule, which is what a suffix rule is for and what the walk is for.
        let cases = [
            ("host0.example", "DOMAIN-SUFFIX,host0.example,DIRECT"),
            ("d.host3.example", "DOMAIN-SUFFIX,host3.example,DIRECT"),
        ];
        for (name, expected) in cases {
            assert_eq!(
                asked(&small, name),
                Some(expected.to_string()),
                "the map answered {name}"
            );
            assert_eq!(
                asked(&large, name),
                Some(expected.to_string()),
                "the table answered {name}"
            );
        }
        // The far end of the set too, so "it only knows the first few" cannot pass.
        assert_eq!(
            asked(&large, &newest),
            Some(format!("DOMAIN-SUFFIX,{newest},DIRECT")),
            "the table answered the last row"
        );
        assert_eq!(
            asked(&small, &last),
            Some(format!("DOMAIN-SUFFIX,{last},DIRECT")),
            "the map answered the last row"
        );
        assert_eq!(asked(&large, "nowhere.example"), None);
    }

    /// The store is a file, and the file is this kernel's: it goes when the last holder of the rules
    /// does, rather than leaving one behind per config load.
    #[test]
    fn the_stores_file_goes_away_with_the_rules() {
        let path = {
            let rules = Rules::parse(&hosts(IN_MEMORY_HOSTS + 1)).expect("parses");
            let path = rules.store_path().expect("a file");
            assert!(path.exists());
            // A clone shares the one database rather than opening a second.
            let twin = rules.clone();
            assert_eq!(twin.store_path().as_deref(), Some(path.as_path()));
            assert!(path.exists(), "still there while both hold it");
            path
        };
        assert!(!path.exists(), "and gone once the last one does");
    }

    /// The lookup is bounded by the name's labels and not by the set's size - which is the whole
    /// reason the spec has a threshold at all - and the step count is what makes that checkable
    /// rather than asserted.
    #[test]
    fn the_store_answers_a_label_at_a_time() {
        let rules = Rules::parse(&hosts(IN_MEMORY_HOSTS + 1)).expect("parses");
        assert!(rules.uses_store());
        assert_eq!(
            asked(&rules, "a.b.host1.example"),
            Some("DOMAIN-SUFFIX,host1.example,DIRECT".to_string())
        );
        let (steps, errors) = rules.store_steps();
        assert_eq!(errors, 0, "nothing failed");
        assert_eq!(
            steps, 4,
            "the name and its three ancestors, and not the {IN_MEMORY_HOSTS} rows around them"
        );
        // A name with no dot at all is one step, and a name that matches nothing is still four.
        assert_eq!(asked(&rules, "localhost"), None);
        assert_eq!(rules.store_steps().0, steps + 1, "one label, one query");
    }

    /// A store that cannot answer changes the cost and not the answer, and the failure is counted:
    /// a lookup that quietly stopped consulting the store is a lookup whose tests prove nothing.
    #[test]
    fn a_store_that_cannot_answer_still_gives_the_right_one() {
        let rules = Rules::parse(&hosts(IN_MEMORY_HOSTS + 1)).expect("parses");
        rules.break_store();
        let request = request(Some("a.b.host7.example"), None);
        assert_eq!(
            rules.decide(&request).map(|rule| rule.line.clone()),
            rules
                .scan(&Probe::new(&request))
                .map(|rule| rule.line.clone()),
            "the scan needs no store, so the answer cannot depend on one"
        );
        let (steps, errors) = rules.store_steps();
        assert!(steps > 0, "the store was tried");
        assert!(errors > 0, "and its failure was counted, not swallowed");
    }

    /// Two documents that are each small enough for a map add up to one that is not: the merge has to
    /// re-decide the source, and the answer has to stay the first document's where they overlap.
    #[test]
    fn appending_can_move_the_host_set_into_the_store() {
        let half = IN_MEMORY_HOSTS / 2 + 1;
        let mut rules = Rules::parse(&hosts_named(half, "DIRECT")).expect("the config's");
        assert!(!rules.uses_store(), "half a set is a map");

        // The second document repeats every name the first carries, under another policy, and adds one
        // of its own - so both the merge's order and the store's reach show up in the answers.
        let mut text = hosts_named(half, "REJECT");
        text.push_str("DOMAIN-SUFFIX,late.example,REJECT\n");
        rules
            .append(Rules::parse(&text).expect("the file's"))
            .expect("the documents merge");

        assert_eq!(rules.len(), half * 2 + 1);
        assert!(rules.uses_store(), "{} host rules is past it", half * 2 + 1);
        assert_eq!(
            asked(&rules, "d.host0.example"),
            Some("DOMAIN-SUFFIX,host0.example,DIRECT".to_string()),
            "the first document's rule is the earlier one, across the merge and through the store"
        );
        assert_eq!(
            asked(&rules, "d.late.example"),
            Some("DOMAIN-SUFFIX,late.example,REJECT".to_string()),
            "and the second document's own name is the second document's"
        );
    }

    /// An exact rule is about its own name and no other: an ancestor's exact rule must not answer a
    /// longer name. That is the one thing a bare `host = ?` per ancestor gets wrong, which is why the
    /// map keeps two buckets and the store's rows carry their kind.
    ///
    /// Both sources are asked, because the claim is about the pair of them, not about the table.
    #[test]
    fn an_exact_rule_does_not_answer_a_longer_name() {
        let mut text = "DOMAIN,other.test,DIRECT\n".to_string();
        text.push_str(&hosts(IN_MEMORY_HOSTS));
        let stored = Rules::parse(&text).expect("parses");
        assert!(stored.uses_store());

        let mut small = "DOMAIN,other.test,DIRECT\n".to_string();
        small.push_str(&hosts(IN_MEMORY_HOSTS - 1));
        let mapped = Rules::parse(&small).expect("parses");
        assert!(!mapped.uses_store());

        for (what, rules) in [("the table", &stored), ("the map", &mapped)] {
            assert_eq!(
                asked(rules, "other.test"),
                Some("DOMAIN,other.test,DIRECT".to_string()),
                "{what} answers the name the rule names"
            );
            assert_eq!(
                asked(rules, "host.other.test"),
                None,
                "{what} answered a longer name with an exact rule"
            );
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

    /// `DOMAIN-SET`: the mapping recovered from the engine (`analysis/FORMATS_RECOVERED.md` §3).
    #[test]
    fn a_domain_set_expands_the_way_the_engine_reads_it() {
        let mut read = |_p: &str| {
            Ok(
                ".example.com\nplain.test\n; comment\n# comment\n// comment\n\n.deep.test\n"
                    .to_string(),
            )
        };
        let out = Rules::expand_sets("DOMAIN-SET,sets/domains.txt,PROXY\n", &mut read).unwrap();
        assert_eq!(
            out,
            "DOMAIN-SUFFIX,example.com,PROXY\nDOMAIN,plain.test,PROXY\nDOMAIN-SUFFIX,deep.test,PROXY\n"
        );
    }

    /// `RULE-SET`: `payload:` marks the bare-value section; before it a line is a rule already.
    #[test]
    fn a_rule_set_payload_section_is_classified_by_shape() {
        let mut read =
            |_p: &str| Ok("payload:\n+.suffix.test\nplain.test\n10.0.0.0/8\n".to_string());
        let out = Rules::expand_sets("RULE-SET,list.txt,DIRECT\n", &mut read).unwrap();
        assert_eq!(
            out,
            "DOMAIN-SUFFIX,suffix.test,DIRECT\nDOMAIN,plain.test,DIRECT\nIP-CIDR,10.0.0.0/8,DIRECT\n"
        );

        // Before the marker: a rule that names its own policy keeps it; one that does not gets the
        // set line's.
        let mut read2 = |_p: &str| {
            Ok("DOMAIN,own.test,REJECT\nGEOIP,CN\npayload:\nfrom.payload.test\n".to_string())
        };
        let out2 = Rules::expand_sets("RULE-SET,list2.txt,PROXY\n", &mut read2).unwrap();
        assert_eq!(
            out2,
            "DOMAIN,own.test,REJECT\nGEOIP,CN,PROXY\nDOMAIN,from.payload.test,PROXY\n"
        );
    }

    /// The order is the semantics, so a set's rules land where the line that named it was.
    #[test]
    fn a_set_takes_the_position_of_the_line_that_named_it() {
        let mut read = |_p: &str| Ok("payload:\nfrom.set.test\n".to_string());
        let doc = "DOMAIN,before.test,DIRECT\nRULE-SET,set.txt,PROXY\nDOMAIN,after.test,DIRECT\n";
        let out = Rules::expand_sets(doc, &mut read).unwrap();
        assert_eq!(
            out,
            "DOMAIN,before.test,DIRECT\nDOMAIN,from.set.test,PROXY\nDOMAIN,after.test,DIRECT\n"
        );
        // And it parses, with the set's rule in the middle where it was written.
        let parsed = Rules::parse(&out).expect("the expanded document parses");
        assert_eq!(parsed.len(), 3);
        assert!(
            parsed.unsupported().is_empty(),
            "nothing is unsupported once the set is expanded"
        );
    }

    /// A set that cannot be read stops the load and says which line and which path.
    #[test]
    fn a_set_file_that_cannot_be_read_names_the_line_and_the_path() {
        let mut read = |p: &str| Err(format!("{p}: no such file"));
        let e = Rules::expand_sets(
            "DOMAIN,a.test,DIRECT\nRULE-SET,missing.txt,PROXY\n",
            &mut read,
        )
        .expect_err("refused");
        assert!(e.contains("line 2"), "got: {e}");
        assert!(e.contains("missing.txt"), "got: {e}");
    }
}
