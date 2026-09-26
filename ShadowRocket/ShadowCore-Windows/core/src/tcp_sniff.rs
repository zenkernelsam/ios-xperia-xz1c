//! The first-payload sniffers `DLWTcpStream` feeds every inbound TCP
//! stream's held bytes: `DLWTLSSniffer` (a byte-at-a-time TLS ClientHello
//! machine that lifts the SNI) and the `DLWHTTPParser` llhttp head pass
//! (which raises the stream's request-complete flag and captures the
//! tracked header values).
//!
//! Evidence (PacketTunnel):
//!
//!   - `-[DLWTLSSniffer parseBytes:length:]` (0x10014cec8): the record
//!     machine below is an exact port — same state order, same bounds,
//!     same `-N` failure reasons; the recovered name is NUL-terminated,
//!     a trailing `.` stripped, and the first `server_name` entry wins
//!     (the list length and `name_type` are read but never checked).
//!   - `-[DLWHTTPParser initWithStream:]` (0x100019b20): `llhttp_init`
//!     in REQUEST mode with `lenient_version`,
//!     `lenient_optional_lf_after_cr`, and
//!     `lenient_optional_cr_before_lf` all on.
//!   - `-[DLWHTTPParser parseData:]` (0x100019cb0): returns
//!     `llhttp_get_error_pos` relative to this call's buffer on error,
//!     else the full input length — the caller compares `consumed ==
//!     len` to tell "incomplete head" from "not HTTP".
//!   - The llhttp callbacks (`sub_10001B088`/`sub_10001B270`/
//!     `sub_10001B4E0`/`sub_10001B5A4`/`sub_10001B6B0`,
//!     `sub_10001D104`/`sub_10001CE4C`): `on_url` accumulates the request
//!     target into the stream's `url`; a 13-state header-name machine
//!     tracks `proxy-authorization`, `host`, `user-agent`,
//!     `x-surge-*` prefixes and `x-surge-skip-scripting`; completing a
//!     tracked value dispatches it to the stream (host → `setHost:`,
//!     user-agent → `setUserAgent:`); `on_headers_complete` sets stream
//!     flag 0x4, which is what `tcpClientDidReceiveData:` tests.
//!   - `-[DLWTcpStream startTimer]`/`resumeTimer` (0x10017fa38/
//!     0x10017f954): the match window is `asc_10055FDBE[matchType] *
//!     1_000_000` nanoseconds — {10ms, 1s, 2s, 10s} for
//!     {default, mitm, http-port, forced-http-host}.

/// `asc_10055FDBE` — the sniff window per `matchType`, in milliseconds:
/// 0 (any other port) gets 10ms, 1 (mitm) 1s, 2 (port 80/8080) 2s,
/// 3 (`force-http-engine-hosts` hit) 10s.
pub const MATCH_DELAY_MS: [u64; 4] = [10, 1000, 2000, 10000];

/// `-[DLWTcpStream startWithDomain:]` (0x10017fac0) — the `matchType`
/// written for a stream that arrived with a domain, in the binary's
/// check order: `mitmDecryptWithHost:port:` → 1,
/// `httpMatchWithHost:port:` → 3, ports 80/8080 → 2, otherwise the ivar
/// keeps its default 0. A nil domain skips the write entirely, and
/// flag 0x400 (reject-drop) skips `startTimer` — the caller owns both.
pub fn match_type(mitm: bool, http_hit: bool, port: u16) -> u8 {
    if mitm {
        1
    } else if http_hit {
        3
    } else if port == 80 || port == 8080 {
        2
    } else {
        0
    }
}

/// The sniff window the match timer arms — `asc_10055FDBE[matchType]`.
pub fn match_delay(match_type: u8) -> std::time::Duration {
    std::time::Duration::from_millis(MATCH_DELAY_MS[match_type.min(3) as usize])
}

// ---------------------------------------------------------------------------
// DLWDomainTrie + force-http-engine-hosts
// ---------------------------------------------------------------------------
//
// `-[DLWDomainTrie insertDomain:data:head:]` (0x1001d98ec) stores:
//
//   * `*` and `.*` in a single root slot,
//   * exact names (lower-cased, after prefix normalization) in a
//     CFDictionary — the "trie" name is aspirational, it is a hash map,
//   * patterns containing `*`/`?` in an insertion-ordered array —
//     `head` inserts at the front, otherwise appended — plus a
//     `tmpWildcards` dedup map so a repeated pattern rewrites the
//     existing node's value without moving it.
//
//   Prefix normalization before the wildcard test:
//   `+x` keeps only the first byte and becomes the literal pattern
//   `*+` (substringToIndex:1 quirk — the domain is dropped); `.x`
//   becomes `*.x`.
//
// `searchDomain:` (0x1001d9b7c): empty query → nil; exact dict hit →
// its value; else, when wildcards exist, the array is scanned in order
// and the *first* `wildmatch` hit wins — when no wildcard matches the
// result falls through to the root slot (an LRU memo engages once the
// wildcard count reaches 0x11; it is a cache, not a semantic).
//
// `parseHttpHosts:` (0x10008d694): comma-split, whitespace-trim; `*` /
// `.*` insert the root with the packed value 0x00500001 (enabled, port
// 80). Entries with length ≥ 3 and no `/`: `-`/`—`/`–` prefix marks the
// entry disabled and front-inserts it (`head` = LOWORD==0); the first
// `:` splits the port via NSString `intValue` (u16-truncated, default
// 80). Entries failing the length/`/` gate are dropped.
//
// `httpMatchWithHost:port:` (0x100091cd8): `LOWORD(v)==1 &&
// (v < 0x10000 || HIWORD(v) == port)` — a stored port of 0 matches any
// port; a disabled entry never matches.

use std::collections::HashMap;

/// The packed `NSNumber` the trie stores: LOWORD = enabled flag,
/// HIWORD = port.
fn pack_value(enabled: bool, port: u16) -> u32 {
    (enabled as u32) | ((port as u32) << 16)
}

/// `-[DLWDomainTrie ...]` — exact names in a map, `*`/`?` patterns in
/// scan order, `*`/`.*` in the root slot.
#[derive(Default)]
pub struct DomainTrie {
    exact: HashMap<String, u32>,
    /// (pattern, value) in the binary's array order — `head` entries
    /// occupy the front.
    wild: Vec<(String, u32)>,
    /// dedup index into `wild` — `tmpWildcards`
    wild_index: HashMap<String, usize>,
    /// the `*`/`.*` slot — None until set.
    root: Option<u32>,
    /// memo for `wildcardCount >= 0x11` — the binary's GCDLRUCache.
    /// Interior mutability keeps the lookup callable through a shared
    /// `Rules` (the binary's trie is one shared instance too).
    lru: std::sync::Mutex<HashMap<String, Option<u32>>>,
}

impl DomainTrie {
    pub fn new() -> Self {
        DomainTrie::default()
    }

    /// `insertDomain:data:head:` — `data` is the packed u32. Returns
    /// false on an empty pattern (the binary returns `v10 != 0`).
    pub fn insert(&mut self, domain: &str, data: u32, head: bool) -> bool {
        if domain.is_empty() {
            return false;
        }
        if domain == "*" || domain == ".*" {
            self.root = Some(data);
            return true;
        }
        // prefix normalization — before lowercasing
        let mut s = domain.to_owned();
        if s.starts_with('+') {
            // substringToIndex:1 keeps "+", then "*%@" → "*+"
            s = "*+".to_string();
        } else if s.starts_with('.') {
            s = format!("*{}", s);
        }
        let s = s.to_lowercase();
        if s.contains('*') || s.contains('?') {
            if let Some(&idx) = self.wild_index.get(&s) {
                // tmpWildcards hit — rewrite the node's value in place
                self.wild[idx].1 = data;
            } else {
                let idx = if head {
                    self.wild.insert(0, (s.clone(), data));
                    // shift existing indices
                    for v in self.wild_index.values_mut() {
                        *v += 1;
                    }
                    0
                } else {
                    self.wild.push((s.clone(), data));
                    self.wild.len() - 1
                };
                self.wild_index.insert(s, idx);
            }
        } else {
            self.exact.insert(s, data);
        }
        self.lru.lock().unwrap().clear();
        true
    }

    /// `cleanup` — drops the dedup map. Called once after parsing;
    /// later inserts re-populate it, matching the binary.
    pub fn cleanup(&mut self) {
        self.wild_index.clear();
    }

    /// `searchDomain:` — exact → first wildcard in scan order → root.
    /// Returns the packed value.
    pub fn search(&self, domain: &str) -> Option<u32> {
        if domain.is_empty() {
            return None;
        }
        if let Some(&v) = self.exact.get(domain) {
            return Some(v);
        }
        if self.wild.is_empty() {
            return self.root;
        }
        let cached = if self.wild.len() >= 0x11 {
            self.lru.lock().unwrap().get(domain).copied()
        } else {
            None
        };
        let hit = match cached {
            Some(v) => v,
            None => {
                let mut found = None;
                for (pat, v) in &self.wild {
                    if wildmatch(pat, domain) {
                        found = Some(*v);
                        break;
                    }
                }
                if self.wild.len() >= 0x11 {
                    self.lru.lock().unwrap().insert(domain.to_owned(), found);
                }
                found
            }
        };
        hit.or(self.root)
    }

    /// `httpMatchWithHost:port:` — enabled and port-compatible.
    pub fn http_match(&self, host: &str, port: u16) -> bool {
        match self.search(host) {
            Some(v) => (v as u16) == 1 && (v < 0x10000 || (v >> 16) as u16 == port),
            None => false,
        }
    }
}

/// `-[DLWRuleManager parseHttpHosts:]`.
pub fn parse_http_hosts(input: &str) -> DomainTrie {
    let mut trie = DomainTrie::new();
    for raw in input.split(',') {
        let entry = raw.trim_matches(|c: char| c.is_whitespace());
        if entry == "*" || entry == ".*" {
            // the binary wraps 0x00500001 in NSData here — the same
            // packed value the number path produces.
            trie.insert(entry, 0x0050_0001, false);
            continue;
        }
        // NSString `length` counts UTF-16 units; chars() tracks it for
        // any BMP input.
        if entry.chars().count() < 3 || entry.contains('/') {
            continue;
        }
        let mut port: u16 = 80;
        let mut enabled = true;
        let mut host = entry;
        for dash in ['-', '—', '–'] {
            if let Some(rest) = host.strip_prefix(dash) {
                enabled = false;
                host = rest;
                break;
            }
        }
        if let Some(colon) = host.find(':') {
            port = ns_int_value(&host[colon + 1..]);
            host = &host[..colon];
        }
        trie.insert(host, pack_value(enabled, port), !enabled);
    }
    trie.cleanup();
    trie
}

/// NSString `intValue` — skips leading whitespace, takes an optional
/// sign, then decimal digits; 0 when no digits parse. The binary
/// truncates the result to u16 for the port.
fn ns_int_value(s: &str) -> u16 {
    let t = s.trim_start_matches(|c: char| c.is_whitespace());
    let (neg, digits) = match t.as_bytes().first() {
        Some(b'+') => (false, &t[1..]),
        Some(b'-') => (true, &t[1..]),
        _ => (false, t),
    };
    let mut v: i64 = 0;
    for &b in digits.as_bytes() {
        if !b.is_ascii_digit() {
            break;
        }
        v = v.saturating_mul(10).saturating_add((b - b'0') as i64);
        if v > i32::MAX as i64 {
            return if neg { 0 } else { u16::MAX }; // clamp like intValue
        }
    }
    let v = if neg { -(v as i32) } else { v as i32 };
    v as u16
}

/// `sub_100090B50` — the case-insensitive `*`/`?` glob with last-star
/// backtracking, ported literally: `at(s, i)` models the C's NUL
/// terminator (index == len reads 0), `__toupper` is ASCII-only.
fn wildmatch(pat: &str, query: &str) -> bool {
    let p = pat.as_bytes();
    let q = query.as_bytes();
    let at = |s: &[u8], i: usize| -> u8 { s.get(i).copied().unwrap_or(0) };
    let up = |b: u8| b.to_ascii_uppercase();
    // LABEL_11 — the tail rule the binary reaches both on an empty
    // query and when the query runs out mid-pattern: the pattern's
    // remainder must be empty or all '*'.
    fn tail_all_stars(p: &[u8], mut a1: usize, at: &dyn Fn(&[u8], usize) -> u8) -> bool {
        let mut v = at(p, a1);
        if v == 0 {
            return true;
        }
        loop {
            let result_is = v == b'*';
            if v != b'*' {
                return result_is;
            }
            a1 += 1;
            v = at(p, a1);
            if v == 0 {
                return result_is;
            }
        }
    }
    let mut a1 = 0usize;
    let mut i = 0usize;
    if at(q, 0) == 0 {
        return tail_all_stars(p, a1, &at);
    }
    // MAIN — literal/'?' prefix until the first '*'
    loop {
        let v6 = at(p, a1);
        if v6 == b'*' {
            break;
        }
        if v6 != b'?' && up(v6) != up(at(q, i)) {
            return false;
        }
        a1 += 1;
        i += 1;
        if at(q, i) == 0 {
            return tail_all_stars(p, a1, &at);
        }
    }
    // STAR — skip the '*' run
    loop {
        a1 += 1;
        if at(p, a1) != b'*' {
            break;
        }
    }
    if at(p, a1) == 0 {
        return true;
    }
    if at(p, a1) != b'?' {
        // anchor-scan the query for the post-star literal
        while up(at(p, a1)) != up(at(q, i)) {
            i += 1;
            if at(q, i) == 0 {
                return false;
            }
        }
    }
    // v18/v19 — the saved post-star pattern pos / anchor query pos
    let mut v18 = a1;
    let mut v19 = i;
    loop {
        let v20 = at(p, a1);
        if v20 == b'*' {
            // STAR2 — a fresh star inside the inner match
            loop {
                a1 += 1;
                if at(p, a1) != b'*' {
                    break;
                }
            }
            if at(p, a1) == 0 {
                return true;
            }
            if at(q, i) == 0 {
                return false;
            }
            if at(p, a1) == b'?' {
                v19 = i;
                v18 = a1;
                a1 += 1;
                i += 1;
                continue;
            }
            while up(at(p, a1)) != up(at(q, i)) {
                i += 1;
                if at(q, i) == 0 {
                    return false;
                }
            }
            v18 = a1;
            v19 = i;
            a1 += 1;
            i += 1;
            continue;
        }
        if v20 != b'?' && up(v20) != up(at(q, i)) {
            if at(q, i) == 0 {
                return false;
            }
            // backtrack — '?'s after the star each consume a query
            // byte permanently; rescan from one past the anchor
            while at(p, v18) == b'?' {
                v18 += 1;
                v19 += 1;
            }
            i = v19 + 1;
            loop {
                if up(at(p, v18)) == up(at(q, i)) {
                    break;
                }
                if at(q, i) == 0 {
                    return false;
                }
                i += 1;
            }
            a1 = v18;
            v19 = i;
        }
        if at(q, i) == 0 {
            return at(p, a1) == 0;
        }
        a1 += 1;
        i += 1;
    }
}

/// The `tls_record_s` scratch the original keeps between calls. The
/// binary reuses fields across phases; the names below track each
/// field's *current* role (the C field is named in the comments).
#[derive(Default)]
struct TlsRecord {
    /// `var0` — the state index.
    state: u8,
    /// `var4` — bytes of the TLS record body not yet consumed.
    rec_left: u32,
    /// `var6` — the u24/u16 field being assembled, then the skip budget
    /// (handshake len, cipher-suite len, compression len).
    field24: u32,
    /// `var5` — the 32-byte version+random skip, then the name fill
    /// counter inside the server_name entry.
    skip: u32,
    /// `var3` — session_id length.
    sid: u32,
    /// `var7` — extension-list length.
    ext_list: u16,
    /// `var8` — extension type.
    ext_type: u16,
    /// `var9` — extension length.
    ext_len: u16,
    /// `var10` — `host_name` length; the buffer allocation size.
    name_len: u16,
    /// `var11` — `server_name_list` length (read, never checked).
    _sni_list: u16,
    /// `var12` — `name_type` (read, never checked).
    _name_type: u8,
    /// `var13` — the `calloc(len + 1)` name buffer.
    name: Vec<u8>,
}

/// `DLWTLSSniffer`. Feed bytes with [`TlsSniffer::parse`]; a `1` return
/// means [`TlsSniffer::domain`] holds the recovered server name, `0`
/// asks for more bytes, and a negative value is the binary's `-N`
/// failure reason for a stream that is not a TLS ClientHello.
#[derive(Default)]
pub struct TlsSniffer {
    record: TlsRecord,
    domain: Option<String>,
}

impl TlsSniffer {
    pub fn new() -> Self {
        TlsSniffer::default()
    }

    /// `-[DLWTLSSniffer domain]` — the NUL-terminated, trailing-dot-
    /// stripped name once `parse` returned 1.
    pub fn domain(&self) -> Option<&str> {
        self.domain.as_deref()
    }

    /// `-[DLWTLSSniffer parseBytes:length:]` — consume `buf`, returning
    /// 1 when the server_name extension produced a domain, 0 when more
    /// bytes are needed, and `-N` on the binary's failure arms.
    ///
    /// Skips are budgeted across calls exactly like the original: the
    /// state carries a byte count and `parse` debits it by however much
    /// of the current buffer it can take.
    pub fn parse(&mut self, buf: &[u8]) -> i32 {
        let r = &mut self.record;
        let mut i = 0usize;
        while i < buf.len() {
            let b = buf[i];
            match r.state {
                // record header: content type must be handshake(22)
                0 => {
                    r.state = 1;
                    i += 1;
                    if b == 22 {
                        continue;
                    }
                    return -1;
                }
                // version major must be 3
                1 => {
                    if b != 3 {
                        return -2;
                    }
                    r.state = 2;
                    i += 1;
                    continue;
                }
                // version minor <= 4
                2 => {
                    if b > 4 {
                        return -3;
                    }
                    r.state = 3;
                    i += 1;
                    continue;
                }
                // record length, high then low
                3 => {
                    r.rec_left = (b as u32) << 8;
                    r.state = 4;
                    i += 1;
                    continue;
                }
                4 => {
                    r.rec_left |= b as u32;
                    r.state = 5;
                    i += 1;
                    if r.rec_left >= 0x2A {
                        continue;
                    }
                    return -4;
                }
                // handshake type must be ClientHello(1)
                5 => {
                    if b != 1 {
                        return -5;
                    }
                    r.state = 6;
                    i += 1;
                    continue;
                }
                // handshake length, u24 big-endian (var6)
                6 => {
                    r.field24 = 0;
                    r.state = 7;
                    i += 1;
                    continue;
                }
                7 => {
                    r.field24 |= (b as u32) << 8;
                    r.state = 8;
                    i += 1;
                    continue;
                }
                8 => {
                    r.field24 |= b as u32;
                    r.state = 9;
                    i += 1;
                    continue;
                }
                // one byte of client_version, then the 32-byte skip
                // (version low + 31 random bytes; the 32nd random byte
                // is state 13's session_id-length read).
                9 => {
                    r.state = 10;
                    i += 1;
                    continue;
                }
                10 => {
                    r.state = 11;
                    r.skip = 32;
                    i += 1;
                    continue;
                }
                11 => {
                    let take = (buf.len() - i).min(r.skip as usize);
                    i += take;
                    r.skip -= take as u32;
                    if r.skip != 0 {
                        break;
                    }
                    r.state = 13;
                    continue;
                }
                // session_id length: <= 32 and the record must still
                // hold len + 39 bytes of fixed tail
                13 => {
                    r.sid = b as u32;
                    if b > 0x20 || r.rec_left < b as u32 + 39 {
                        return -6;
                    }
                    r.rec_left -= b as u32 + 39;
                    r.state = 14;
                    i += 1;
                    continue;
                }
                14 => {
                    let take = (buf.len() - i).min(r.sid as usize);
                    i += take;
                    r.sid -= take as u32;
                    if r.sid != 0 {
                        break;
                    }
                    r.state = 15;
                    continue;
                }
                // cipher_suites length, u16, even and inside the record
                15 => {
                    r.field24 = (b as u32) << 8;
                    r.state = 16;
                    i += 1;
                    continue;
                }
                16 => {
                    r.field24 |= b as u32;
                    if r.field24 & 1 != 0 {
                        return -7;
                    }
                    let need = r.field24 + 2;
                    if need > r.rec_left {
                        return -7;
                    }
                    r.rec_left -= need;
                    r.state = 17;
                    i += 1;
                    continue;
                }
                17 => {
                    let take = (buf.len() - i).min(r.field24 as usize);
                    i += take;
                    r.field24 -= take as u32;
                    if r.field24 != 0 {
                        break;
                    }
                    r.state = 18;
                    continue;
                }
                // compression_methods length, u8 — must leave the
                // two-byte extension-list length
                18 => {
                    r.field24 = b as u32;
                    if r.rec_left <= b as u32 {
                        return -8;
                    }
                    r.rec_left -= b as u32 + 1;
                    if r.rec_left == 0 {
                        return -9;
                    }
                    if r.rec_left == 1 {
                        return -10;
                    }
                    r.state = if b != 0 { 19 } else { 20 };
                    i += 1;
                    continue;
                }
                19 => {
                    let take = (buf.len() - i).min(r.field24 as usize);
                    i += take;
                    r.field24 -= take as u32;
                    if r.field24 != 0 {
                        break;
                    }
                    r.state = 20;
                    continue;
                }
                // extension-list length must equal the record's
                // remaining bytes exactly
                20 => {
                    r.ext_list = (b as u16) << 8;
                    r.state = 21;
                    i += 1;
                    continue;
                }
                21 => {
                    r.ext_list |= b as u16;
                    let left = (r.rec_left - 2) as u16;
                    r.rec_left -= 2;
                    if left != r.ext_list {
                        return -11;
                    }
                    r.state = 22;
                    i += 1;
                    continue;
                }
                // extension header: type u16, length u16
                22 => {
                    r.ext_type = (b as u16) << 8;
                    r.state = 23;
                    i += 1;
                    continue;
                }
                23 => {
                    r.ext_type |= b as u16;
                    r.state = 24;
                    i += 1;
                    continue;
                }
                24 => {
                    r.ext_len = (b as u16) << 8;
                    r.state = 25;
                    i += 1;
                    continue;
                }
                25 => {
                    r.ext_len |= b as u16;
                    r.rec_left -= 4;
                    if r.rec_left < r.ext_len as u32 {
                        return -12;
                    }
                    if r.ext_type != 0 {
                        r.rec_left -= r.ext_len as u32;
                        r.state = 26;
                    } else {
                        r.state = 27;
                    }
                    i += 1;
                    continue;
                }
                26 => {
                    let take = (buf.len() - i).min(r.ext_len as usize);
                    i += take;
                    r.ext_len -= take as u16;
                    if r.ext_len != 0 {
                        break;
                    }
                    r.state = 22;
                    continue;
                }
                // server_name_list length — read and ignored
                27 => {
                    r._sni_list = (b as u16) << 8;
                    r.state = 28;
                    i += 1;
                    continue;
                }
                28 => {
                    r._sni_list |= b as u16;
                    r.state = 30;
                    i += 1;
                    continue;
                }
                // name_type — read and ignored
                30 => {
                    r._name_type = b;
                    r.state = 31;
                    i += 1;
                    continue;
                }
                // host_name length — zero is its own failure
                31 => {
                    r.name_len = (b as u16) << 8;
                    r.state = 32;
                    i += 1;
                    continue;
                }
                32 => {
                    r.name_len |= b as u16;
                    r.state = 29;
                    r.skip = 0;
                    if r.name_len == 0 {
                        return -14;
                    }
                    r.name = vec![0; r.name_len as usize + 1];
                    i += 1;
                    continue;
                }
                // accumulate the host_name; the first entry wins
                29 => {
                    let want = (r.name_len as u32) - r.skip;
                    let take = (buf.len() - i).min(want as usize);
                    let at = r.skip as usize;
                    r.name[at..at + take].copy_from_slice(&buf[i..i + take]);
                    i += take;
                    r.skip += take as u32;
                    if r.skip == r.name_len as u32 {
                        let mut n = r.name_len as usize;
                        if r.name[n - 1] == b'.' {
                            r.name[n - 1] = 0;
                            n -= 1;
                        }
                        self.domain = Some(String::from_utf8_lossy(&r.name[..n]).into_owned());
                        return 1;
                    }
                    continue;
                }
                _ => break,
            }
        }
        // Input exhausted: record bytes still owed means "need more",
        // a fully consumed record without a name is -13.
        if r.rec_left != 0 {
            0
        } else {
            -13
        }
    }
}

// ---------------------------------------------------------------------------
// DLWHTTPParser — llhttp REQUEST-mode head machine
// ---------------------------------------------------------------------------

/// llhttp's registered request methods — the binary's REQUEST-mode
/// parser accepts only these (`lenient_methods` is not set, so an
/// unknown token fails at its first divergent byte).
const METHODS: &[&str] = &[
    "ACL",
    "BIND",
    "CHECKOUT",
    "CONNECT",
    "COPY",
    "DELETE",
    "GET",
    "HEAD",
    "LINK",
    "LOCK",
    "M-SEARCH",
    "MERGE",
    "MKACTIVITY",
    "MKCALENDAR",
    "MKCOL",
    "MOVE",
    "NOTIFY",
    "OPTIONS",
    "PATCH",
    "POST",
    "PRI",
    "PROPFIND",
    "PROPPATCH",
    "PURGE",
    "PUT",
    "QUERY",
    "REBIND",
    "REPORT",
    "SEARCH",
    "SOURCE",
    "SUBSCRIBE",
    "TRACE",
    "UNBIND",
    "UNLINK",
    "UNLOCK",
    "UNSUBSCRIBE",
];

/// The token set (tchar) llhttp accepts in a header field name.
fn is_tchar(b: u8) -> bool {
    matches!(b,
        b'0'..=b'9' | b'a'..=b'z' | b'A'..=b'Z' |
        b'!' | b'#' | b'$' | b'%' | b'&' | b'\'' | b'*' | b'+' |
        b'-' | b'.' | b'^' | b'_' | b'`' | b'|' | b'~')
}

/// request-target bytes llhttp accepts — visible or obs-text; SP and
/// the controls terminate it.
fn is_url_char(b: u8) -> bool {
    (0x21..=0x7E).contains(&b) || b >= 0x80
}

/// header field-value bytes — SP, HTAB, visible, obs-text.
fn is_value_char(b: u8) -> bool {
    b == 0x20 || b == 0x09 || (0x21..=0x7E).contains(&b) || b >= 0x80
}

/// `sub_10001D104` — the header-name matcher, a 13-state machine fed
/// one lowercased byte at a time. Completed states land on the even
/// numbers the capture mask `0x1454` reads: 2 proxy-authorization,
/// 4 host, 6 user-agent, 8 `x-surge-` prefix, 10
/// x-surge-skip-scripting; 11 is the dead `x-surge-p` arm and 12 is
/// unreachable, exactly like the original.
#[derive(Default)]
struct NameMatch {
    /// the C machine's `*v5` — the in-progress/completed state.
    state: u8,
    /// `v5[1]` — bytes fed since the line began.
    pos: u16,
}

impl NameMatch {
    /// One lowercased field-name byte. The `seen` bits gate the repeat
    /// arms the C reads off `v5[2]` — a tracked name that already
    /// committed a value can never match again (`v5[2] & 4/0x10/0x40`).
    fn feed(&mut self, b: u8, seen: u16) {
        let c = b.to_ascii_lowercase();
        self.pos = self.pos.wrapping_add(1);
        // `v6 > limit || table[v6] != c` — the C indexes one past the
        // name onto its NUL terminator, which `.get` maps to None.
        let check = |table: &'static [u8], limit: u16| -> bool {
            self.pos <= limit && table.get(self.pos as usize).is_some_and(|&t| t == c)
        };
        match self.state {
            0 => {
                self.pos = 0;
                self.state = match c {
                    b'u' => 5,
                    b'x' => 7,
                    b'h' => 3,
                    b'p' => 1,
                    _ => 13,
                };
            }
            // "proxy-authorization" — full at pos 18 -> 2
            1 => {
                if seen & (1 << 2) != 0 || !check(b"proxy-authorization", 0x13) {
                    self.state = 13;
                } else if self.pos == 18 {
                    self.state = 2;
                }
            }
            // "host" — full at pos 3 -> 4
            3 => {
                if seen & (1 << 4) != 0 || !check(b"host", 4) {
                    self.state = 13;
                } else if self.pos == 3 {
                    self.state = 4;
                }
            }
            // "user-agent" — full at pos 9 -> 6
            5 => {
                if seen & (1 << 6) != 0 || !check(b"user-agent", 0x0A) {
                    self.state = 13;
                } else if self.pos == 9 {
                    self.state = 6;
                }
            }
            // "x-surge-" — prefix done at pos 7 -> 8
            7 => {
                if self.pos > 8 || !check(b"x-surge-", 8) {
                    self.state = 13;
                } else if self.pos == 7 {
                    self.state = 8;
                }
            }
            // after the prefix: 's' continues, 'p' reaches the dead 11
            8 => {
                self.state = match c {
                    b's' => 9,
                    b'p' => 11,
                    _ => 13,
                };
            }
            // "x-surge-skip-scripting" — full at pos 21 -> 10
            9 => {
                if seen & (1 << 10) != 0 || !check(b"x-surge-skip-scripting", 0x16) {
                    self.state = 13;
                } else if self.pos == 21 {
                    self.state = 10;
                }
            }
            _ => self.state = 13,
        }
    }

    /// `(1 << state) & 0x1454` — whether the value of the header whose
    /// name ended in this state gets captured.
    fn captures(&self) -> bool {
        self.state <= 0x0C && (1u32 << self.state) & 0x1454 != 0
    }
}

/// Head state. Each phase consumes a byte at a time — the returned
/// error offset is this call's index, matching llhttp's error_pos.
enum Head {
    /// request-line method token
    Method,
    /// the SP run ahead of the target
    BeforeUrl,
    /// inside the request-target
    Url,
    /// the SP run ahead of `HTTP/`
    BeforeVersion,
    /// the literal `HTTP/` — `sub` counts matched bytes
    VersionLiteral,
    /// major digits — `sub` counts them
    VersionMajor,
    /// minor digits — `sub` counts them
    VersionMinor,
    /// header field name
    FieldName,
    /// field name closed; leading OWS before the value
    FieldOws,
    /// field value
    FieldValue,
    /// a `\r` ended the line; the lenient LF is optional — `done`
    /// marks the empty line that finishes the head
    LfAfterCr { done: bool },
}

/// What a completed request head yields — the stream fields the
/// llhttp callbacks populate.
#[derive(Default)]
pub struct HttpHead {
    /// `on_url`'s accumulation — the request-target verbatim.
    pub url: String,
    /// the method token.
    pub method: String,
    /// `Host:` — the `setHost:` payload.
    pub host: Option<String>,
    /// `User-Agent:` — the `setUserAgent:` payload feeding UA rules.
    pub user_agent: Option<String>,
    /// `Proxy-Authorization:` — the `setProxyAuthorization:` payload.
    pub proxy_authorization: Option<String>,
    /// `x-surge-skip-scripting` verbatim (the "true" compare is the
    /// consumer's). The `x-surge-` prefix's state 8 is *not* in the
    /// capture mask — `0x1454` is exactly bits {2,4,6,10,12} — so other
    /// x-surge headers are never accumulated.
    pub x_surge_skip_scripting: Option<String>,
    /// `flags & 4` — `on_headers_complete` fired.
    pub complete: bool,
}

/// The `DLWHTTPParser` head pass. `parse` mirrors `parseData:`: a
/// protocol violation returns the offending byte's offset *inside this
/// call's slice*; clean input returns the full length — including a
/// head still incomplete.
pub struct HttpSniffer {
    st: Head,
    sub: usize,
    /// method candidates still alive at `method_pos`
    method_alive: u64,
    method_pos: usize,
    name: NameMatch,
    /// the `v5[2]` dedupe bits — one per completed tracked state
    seen: u16,
    /// the captured value in progress
    value: String,
    /// the current message's accumulators — published to `head` at
    /// `on_headers_complete`, matching when the binary dispatches
    /// url/method onto the stream
    cur_url: String,
    cur_method: String,
    head: HttpHead,
}

impl HttpSniffer {
    pub fn new() -> Self {
        HttpSniffer {
            st: Head::Method,
            sub: 0,
            method_alive: (1u64 << METHODS.len()) - 1,
            method_pos: 0,
            name: NameMatch::default(),
            seen: 0,
            value: String::new(),
            cur_url: String::new(),
            cur_method: String::new(),
            head: HttpHead::default(),
        }
    }

    pub fn head(&self) -> &HttpHead {
        &self.head
    }

    /// the stream flag-4 equivalent — `on_headers_complete` fired.
    pub fn is_complete(&self) -> bool {
        self.head.complete
    }

    /// `sub_10001CE4C` — commit the completed value into its slot.
    /// The C flushes `currentValue` only when it is non-nil, so an
    /// empty value neither stores nor raises the dedupe bit; the seen
    /// bit (`|= 1 << state`) sets only on the dispatched states —
    /// 2/4/6/10/12 — which is what lets an `x-surge-*` name match again.
    fn commit_value(&mut self) {
        if self.name.captures() && !self.value.is_empty() {
            let v = std::mem::take(&mut self.value);
            match self.name.state {
                2 => self.head.proxy_authorization = Some(v),
                4 => self.head.host = Some(v),
                6 => self.head.user_agent = Some(v),
                10 => self.head.x_surge_skip_scripting = Some(v),
                _ => {} // 12 — `setPolicy:`, unreachable via the matcher
            }
            // the dispatch's `|= 1 << state` runs for each handled arm
            self.seen |= 1 << self.name.state;
        }
        self.value.clear();
    }

    /// `parseBytes`/`parseData:` — returns the failing byte's offset in
    /// `buf`, or `buf.len()` when every byte parsed clean.
    pub fn parse(&mut self, buf: &[u8]) -> usize {
        let mut i = 0usize;
        while i < buf.len() {
            let b = buf[i];
            match self.st {
                Head::Method => {
                    if b == b' ' {
                        // the token must be a whole known method
                        match self.method_text() {
                            Some(m) => {
                                self.cur_method = m;
                                self.st = Head::BeforeUrl;
                                i += 1;
                            }
                            None => return i,
                        }
                        continue;
                    }
                    if !self.method_feed(b) {
                        return i;
                    }
                    i += 1;
                }
                Head::BeforeUrl => {
                    if b == b' ' {
                        i += 1;
                        continue;
                    }
                    if !is_url_char(b) {
                        return i;
                    }
                    self.cur_url.push(b as char);
                    self.st = Head::Url;
                    i += 1;
                }
                Head::Url => {
                    if b == b' ' {
                        self.st = Head::BeforeVersion;
                        i += 1;
                        continue;
                    }
                    if !is_url_char(b) {
                        return i;
                    }
                    self.cur_url.push(b as char);
                    i += 1;
                }
                Head::BeforeVersion => {
                    if b == b' ' {
                        i += 1;
                        continue;
                    }
                    self.st = Head::VersionLiteral;
                    self.sub = 0;
                }
                Head::VersionLiteral => {
                    if b != b"HTTP/"[self.sub] {
                        return i;
                    }
                    self.sub += 1;
                    i += 1;
                    if self.sub == 5 {
                        self.st = Head::VersionMajor;
                        self.sub = 0;
                    }
                }
                Head::VersionMajor => {
                    if b.is_ascii_digit() {
                        self.sub += 1;
                        i += 1;
                        continue;
                    }
                    if b == b'.' && self.sub > 0 {
                        self.st = Head::VersionMinor;
                        self.sub = 0;
                        i += 1;
                        continue;
                    }
                    return i;
                }
                Head::VersionMinor => {
                    if b.is_ascii_digit() {
                        self.sub += 1;
                        i += 1;
                        continue;
                    }
                    if self.sub == 0 {
                        return i;
                    }
                    // the request line ends
                    match b {
                        b'\r' => {
                            self.st = Head::LfAfterCr { done: false };
                            i += 1;
                        }
                        b'\n' => {
                            self.begin_field();
                            i += 1;
                        }
                        _ => return i,
                    }
                }
                Head::FieldName => {
                    // an empty line — CR or LF at a fresh name position —
                    // terminates the head (llhttp's headers_complete);
                    // anything else feeds the name matcher
                    if self.name.pos == 0 && self.name.state == 0 {
                        match b {
                            b'\r' => {
                                self.st = Head::LfAfterCr { done: true };
                                i += 1;
                                continue;
                            }
                            b'\n' => {
                                self.publish_head();
                                self.reset_head();
                                i += 1;
                                continue;
                            }
                            _ => {}
                        }
                    }
                    if is_tchar(b) {
                        self.name.feed(b, self.seen);
                        i += 1;
                        continue;
                    }
                    // ':' is required after a name — an empty name errors
                    // (pos==0/state==0 is the fresh-line marker — one fed
                    // char leaves state != 0 even though pos restarts at 0)
                    if b == b':' && !(self.name.pos == 0 && self.name.state == 0) {
                        self.st = Head::FieldOws;
                        i += 1;
                        continue;
                    }
                    return i;
                }
                Head::FieldOws => {
                    if b == b' ' || b == b'\t' {
                        i += 1;
                        continue;
                    }
                    self.st = Head::FieldValue;
                }
                Head::FieldValue => match b {
                    b'\r' => {
                        self.commit_value();
                        self.st = Head::LfAfterCr { done: false };
                        i += 1;
                    }
                    b'\n' => {
                        self.commit_value();
                        self.begin_field();
                        i += 1;
                    }
                    _ if is_value_char(b) => {
                        if self.name.captures() {
                            self.value.push(b as char);
                        }
                        i += 1;
                    }
                    _ => return i,
                },
                Head::LfAfterCr { done } => {
                    // lenient_optional_lf_after_cr — the CR already
                    // terminated the line; a following LF is consumed,
                    // anything else belongs to the next line.
                    if b == b'\n' {
                        i += 1;
                    }
                    if done {
                        self.publish_head();
                        self.reset_head();
                        continue;
                    }
                    self.begin_field();
                }
            }
        }
        i
    }

    /// `on_headers_complete` — publish the accumulated message parts
    /// onto the head the way the binary dispatches them to the stream,
    /// then raise the flag-4 equivalent.
    fn publish_head(&mut self) {
        self.head.url = std::mem::take(&mut self.cur_url);
        self.head.method = std::mem::take(&mut self.cur_method);
        self.head.complete = true;
    }

    /// reset the name machine for a fresh field line
    fn begin_field(&mut self) {
        self.name = NameMatch::default();
        self.st = Head::FieldName;
    }

    /// llhttp's `on_message_begin` — a pipelined next request resets
    /// the parser flags and the dedupe bits; already-dispatched head
    /// fields keep the earlier value until the new head commits.
    fn reset_head(&mut self) {
        self.st = Head::Method;
        self.sub = 0;
        self.method_alive = (1u64 << METHODS.len()) - 1;
        self.method_pos = 0;
        self.name = NameMatch::default();
        self.seen = 0;
        self.value.clear();
        self.cur_url.clear();
        self.cur_method.clear();
        // `head` keeps the last completed message's values — the
        // binary only overwrites the stream fields on dispatch.
    }

    /// one method byte against the surviving candidates
    fn method_feed(&mut self, b: u8) -> bool {
        let mut alive = 0u64;
        for (idx, m) in METHODS.iter().enumerate() {
            if self.method_alive & (1 << idx) != 0 && m.as_bytes().get(self.method_pos) == Some(&b)
            {
                alive |= 1 << idx;
            }
        }
        if alive == 0 {
            return false;
        }
        self.method_alive = alive;
        self.method_pos += 1;
        true
    }

    /// a surviving method whose whole name matched — llhttp accepts
    /// only complete tokens (`GE ` fails at the SP).
    fn method_text(&self) -> Option<String> {
        METHODS
            .iter()
            .enumerate()
            .find(|(idx, m)| self.method_alive & (1 << idx) != 0 && m.len() == self.method_pos)
            .map(|(_, m)| m.to_string())
    }
}

// ---------------------------------------------------------------------------
// on_headers_complete — the host/port/url resolution
// ---------------------------------------------------------------------------
//
// `-[DLWHTTPParser splitNetLocation:host:port:]` (0x10001a640): scans
// the string once, remembering the last `[`, the last `]`, the last
// `:` and the colon count. A last-colon after the last `]` means the
// text after it is a port — NSString `intValue` (u16-truncated); the
// host is then the bracket interior when brackets were seen, else the
// text before the colon. A last-colon inside or absent after `]`
// leaves the bracket interior (or the whole string) as the host and
// no port. Returns 2 for a bracketed multi-colon name (the caller's
// `[%@]` reformat trigger), 3 for a bare multi-colon name, else 0 —
// raw IPv6 text loses its last segment to the "port" the same way.
fn split_net_location(s: &str) -> (String, u16, u8) {
    let b = s.as_bytes();
    // C keeps 0-initialised positions, so a `[` at index 0 is
    // indistinguishable from no bracket — mirror that exactly.
    let (mut lbr, mut rbr, mut colon, mut ncolons) = (0usize, 0usize, 0usize, 0usize);
    for (i, &c) in b.iter().enumerate() {
        match c {
            b'[' => lbr = i,
            b']' => rbr = i,
            b':' => {
                ncolons += 1;
                colon = i;
            }
            _ => {}
        }
    }
    // `v9 > 1` — more than one colon marks an IPv6-ish name.
    let multi = ncolons > 1;
    if colon <= rbr {
        // no colon, or the last colon sits inside/before the last `]`:
        // the host is the bracket interior when a pair was seen, else
        // the whole string; the port arm is unreachable (`!v8` →
        // LABEL_29, or `intValue(":…")` parses 0 and the guard drops it).
        let host = if rbr > lbr {
            s.get(lbr + 1..rbr).unwrap_or(s).to_string()
        } else {
            s.to_string()
        };
        (
            host,
            0,
            if multi {
                if rbr != 0 {
                    2
                } else {
                    3
                }
            } else {
                0
            },
        )
    } else {
        // `v8 > v11` — a colon after the last `]` (or no `]` at all):
        // port = intValue of the tail, host = bracket interior or the
        // text before the colon.
        let port = int_value(&s[colon + 1..]) as u16;
        let host = if rbr > lbr {
            s.get(lbr + 1..rbr).unwrap_or(s).to_string()
        } else {
            s.get(..colon).unwrap_or(s).to_string()
        };
        (
            host,
            port,
            if multi {
                if rbr != 0 {
                    2
                } else {
                    3
                }
            } else {
                0
            },
        )
    }
}

/// NSString `intValue`: leading whitespace skipped, optional sign,
/// then decimal digits; anything else parses to 0.
fn int_value(s: &str) -> i64 {
    let t = s.trim_start();
    let (sign, t) = match t.strip_prefix('-') {
        Some(r) => (-1i64, r),
        None => match t.strip_prefix('+') {
            Some(r) => (1i64, r),
            None => (1i64, t),
        },
    };
    let mut v: i64 = 0;
    let mut any = false;
    for c in t.bytes() {
        if !c.is_ascii_digit() {
            break;
        }
        any = true;
        v = v.saturating_mul(10).saturating_add((c - b'0') as i64);
    }
    if any {
        sign * v
    } else {
        0
    }
}

/// `-[DLWHTTPParser splitUrlHost:port:]` (0x100019d34), `v9 < 3` arm:
/// the url is handed to urlparse; when it yields a host field the host
/// wins and the port is the url's — or 80 when the url carries none.
/// The `v9 >= 3` fast path (raw `//`-authority spanning a v6 literal)
/// lands the same authority slice in the host, so both arms reduce to
/// "authority's host:port".
fn split_url_host_port(url: &str) -> Option<(String, u16)> {
    let after = url.find("//")?;
    let authority = &url[after + 2..];
    let end = authority
        .find(|c| c == '/' || c == '?' || c == '#')
        .unwrap_or(authority.len());
    let authority = &authority[..end];
    if authority.is_empty() {
        return None;
    }
    // userinfo is not part of UF_HOST — the last `@` splits it away.
    let hostport = authority.rsplit('@').next().unwrap_or(authority);
    let (host, port, _) = split_net_location(hostport);
    if host.is_empty() {
        return None;
    }
    // `v60 = WORD1; if (!v60) v60 = 80` — a url host always answers a
    // port: the explicit one, else 80.
    Some((host, if port != 0 { port } else { 80 }))
}

/// What `on_headers_complete` (0x10001b6b0) leaves on the stream for
/// the match: the resolved host and port plus the (possibly
/// synthesized) absolute url.
pub struct HttpResolve {
    /// `stream.host` after the fixups — `finalHost`'s `host` arm.
    pub host: Option<String>,
    /// `stream.port` after the fixups.
    pub port: u16,
    /// `stream.url` — synthesized `http://host[:port]/path` for an
    /// origin-form target, `h:p`/`[v6]:p` for CONNECT, else verbatim.
    pub url: String,
    /// `stream.userAgent` — the `ruleOfUrl:userAgent:host:port:` arg.
    pub ua: Option<String>,
    /// `httpParser.method` — `redirect:` reads it: GET/HEAD (llhttp 1/2)
    /// answer 302, everything else 307.
    pub method: String,
}

impl HttpSniffer {
    /// `on_headers_complete` in consult terms. `dst_port` is the flow's
    /// own port (`stream.port` is never 0 for a TUN flow, so the
    /// Host-header's port never lands — the binary's `if (!port)` arm).
    ///
    /// Order is the binary's: the `Host:` value is port-split first —
    /// unless it ends `.in-addr.arpa` — then an authority-form target
    /// (CONNECT) overrides host *and* port, and an absolute-form target
    /// overrides host *and* port (absent port → 80). An origin-form
    /// target is finally rewritten to `http://host[:port]/path`.
    pub fn resolve(&self, dst_port: u16) -> HttpResolve {
        let head = self.head();
        let mut port = dst_port;
        let mut url = head.url.clone();
        let mut host = head.host.clone();
        if let Some(h) = &host {
            if !h.ends_with(".in-addr.arpa") {
                let (h2, _, _) = split_net_location(h);
                host = Some(h2);
            }
        }
        // `v8 == 5` — the parser marks authority-form targets; llhttp
        // only produces that for CONNECT.
        if head.method == "CONNECT" {
            let (h, p, ret) = split_net_location(&url);
            if ret & 1 != 0 {
                url = format!("[{h}]:{p}");
            }
            host = Some(h);
            if p != 0 {
                port = p;
            }
        } else if let Some((h, p)) = split_url_host_port(&url) {
            host = Some(h);
            port = p;
        }
        if url.starts_with('/') {
            url = if port == 80 {
                format!("http://{}{}", host.as_deref().unwrap_or(""), url)
            } else {
                format!("http://{}:{}{}", host.as_deref().unwrap_or(""), port, url)
            };
        }
        HttpResolve {
            host,
            port,
            url,
            ua: head.user_agent.clone(),
            method: head.method.clone(),
        }
    }
}

// ---------------------------------------------------------------------------
// DLWHTTPParserContext — rewriteRequestWithHost:path:hop:
// ---------------------------------------------------------------------------
//
// `-[DLWScriptStream rewriteRequestWithUrl:block:]` (0x10011ab00) parses
// the result's url: host field → the block's host arg (nil when it
// case-insensitively equals stream.host), path-off → the path tail, port
// field or 443/80 by an `https` prefix. The block calls
// `replaceRequestWithHost:path:hop:` on `pendingData`, which runs a
// second llhttp pass (`unk_100718D28`) collecting `DLWDataModification`s
// and applies them in reverse:
//
//   on_protocol: scheme "RTSP" (4 chars) → skip=1 (hop deletes off), and
//                clears pending mods when no rewrite url was handed in.
//   on_url     : target[0]=='/' → skip=1. ctx.url set → replace the whole
//                target span with it. Else urlparse the target: path bit
//                → delete scheme+authority (keep "/path..."); host bit →
//                replace [0, host_end-1) with "/" (bug-for-bug: the last
//                authority char survives); port bit → same on the port
//                field's end.
//   on_header_field : name-length+strncasecmp token table.
//   on_header_value : token 0 (host) → replace the value with ctx.host
//                when different; tokens {connection,upgrade} → delete-mod
//                flagged preserveForUpgrade; {keep-alive,te,trailer} →
//                delete-mod unflagged; the rest are left alone.
//   apply      : mods spliced right-to-left; preserve-flagged mods are
//                skipped when the request is an upgrade && method !=
//                CONNECT — a websocket handshake keeps Connection/Upgrade.
//
// The delete-mod's range (sub_10001DC10) covers name..value-end extended
// backward over the preceding line's CRLF and whitespace runes — the
// whole header line vanishes, head terminator intact.

/// The header-name tokens the rewrite pass recognizes (sub_10001D6B0).
fn header_token(name: &[u8]) -> u8 {
    match name.len() {
        4 if name.eq_ignore_ascii_case(b"host") => 0,
        10 if name.eq_ignore_ascii_case(b"connection") => 1,
        10 if name.eq_ignore_ascii_case(b"keep-alive") => 2,
        18 if name.eq_ignore_ascii_case(b"proxy-authenticate") => 3,
        19 if name.eq_ignore_ascii_case(b"proxy-authorization") => 4,
        16 if name.eq_ignore_ascii_case(b"proxy-connection") => 5,
        2 if name.eq_ignore_ascii_case(b"te") => 6,
        // `trailers` — the binary's 8-byte name ends 's'; a real
        // `Trailer:` header misses the table entirely and survives.
        8 if name.eq_ignore_ascii_case(b"trailers") => 7,
        17 if name.eq_ignore_ascii_case(b"transfer-encoding") => 8,
        7 if name.eq_ignore_ascii_case(b"upgrade") => 9,
        22 if name.eq_ignore_ascii_case(b"x-surge-skip-scripting") => 10,
        14 if name.eq_ignore_ascii_case(b"x-surge-policy") => 11,
        _ => 12,
    }
}

/// urlparse's field view — just what `rewriteRequestWithUrl:` and the
/// on_url arm read: authority host/port spans + value, path span.
/// Field offsets are relative to the url start, like the C's
/// `field_data[i].off`.
#[derive(Default)]
struct UrlFields {
    host: Option<(usize, usize)>,
    port_span: Option<(usize, usize)>,
    path: Option<(usize, usize)>,
    port: u16,
}

/// `urlparse_parse_url` reduced to the fields the rewrite path touches.
/// Scheme requires `://`; authority ends at '/', '?', '#' or the end;
/// the port field's span + u16 value come off the last `:` outside
/// brackets; the path runs to '?'/'#'.
fn url_fields(u: &[u8]) -> UrlFields {
    let mut f = UrlFields::default();
    let mut i = 0usize;
    // schema — the binary's charset is strictly `[A-Za-z]+` (the
    // 0x3FFFFFF03FFFFFF bitmask has no digit/`+.-` bits) and `://` is
    // mandatory; an alpha-start that fails either gate fails the parse
    // entirely, leaving every field empty.
    if u.first().is_some_and(|c| c.is_ascii_alphabetic()) {
        let mut j = 1usize;
        while j < u.len() && u[j].is_ascii_alphabetic() {
            j += 1;
        }
        if j == u.len() || u[j] != b':' {
            return f;
        }
        if j + 3 > u.len() || u[j + 1] != b'/' || u[j + 2] != b'/' {
            return f;
        }
        i = j + 3;
    }
    // authority: to the first '/', '?' or '#'.
    let astart = i;
    while i < u.len() && !matches!(u[i], b'/' | b'?' | b'#') {
        i += 1;
    }
    let authority = &u[astart..i];
    if !authority.is_empty() {
        // userinfo splits at the last '@'; then last '['/']'/':' inside
        // the host:port part decide the bracket interior and the port
        // field — same rules as splitNetLocation.
        let hp_off = authority
            .iter()
            .rposition(|&c| c == b'@')
            .map_or(0, |p| p + 1);
        let hp = &authority[hp_off..];
        let mut lbr = 0usize;
        let mut rbr = 0usize;
        let mut colon = 0usize;
        for (k, &c) in hp.iter().enumerate() {
            match c {
                b'[' => lbr = k,
                b']' => rbr = k,
                b':' => colon = k,
                _ => {}
            }
        }
        let base = astart + hp_off;
        f.host = Some(if colon > rbr {
            f.port_span = Some((base + colon + 1, hp.len() - colon - 1));
            f.port = int_value(std::str::from_utf8(&hp[colon + 1..]).unwrap_or(""))
                .clamp(0, u16::MAX as i64) as u16;
            if rbr > lbr {
                (base + lbr + 1, rbr - lbr - 1)
            } else {
                (base, colon)
            }
        } else if rbr > lbr {
            (base + lbr + 1, rbr - lbr - 1)
        } else {
            (base, hp.len())
        });
    }
    if i < u.len() && u[i] == b'/' {
        let s = i;
        while i < u.len() && !matches!(u[i], b'?' | b'#') {
            i += 1;
        }
        f.path = Some((s, i - s));
    }
    f
}

/// `rewriteRequestWithUrl:`'s decomposition of the rewrite url:
/// (host-when-changed, path tail, port). `substringWithRange` over a
/// failed parse yields `""` — the host arg is then the empty string,
/// which still counts as "changed" and still empties the Host header
/// value. The tail is `substringFromIndex(path.off)` — path.off is 0 on
/// a path-less/failed parse, so the tail degenerates to the whole url.
/// The port is the url's own else 443 under `hasPrefix:"https"`
/// (case-sensitive), else 80.
pub fn rewrite_target(url: &str, cur_host: Option<&str>) -> (Option<String>, Option<String>, u16) {
    let f = url_fields(url.as_bytes());
    let host = f
        .host
        .map_or(String::new(), |(o, l)| url[o..o + l].to_string());
    let path_off = f.path.map_or(0usize, |(o, _)| o);
    let tail = (url.len() > path_off).then(|| url[path_off..].to_string());
    let port = if f.port != 0 {
        f.port
    } else if url.starts_with("https") {
        443
    } else {
        80
    };
    // `caseInsensitiveCompare` — nil current host compares equal (0).
    let changed = match cur_host {
        Some(c) if !c.eq_ignore_ascii_case(&host) => Some(host),
        _ => None,
    };
    (changed, tail, port)
}

/// `-[NSMutableData rewriteRequestWithHost:path:hop:]` on the held head:
/// `host` is the changed host arg (None = unchanged), `path` the new
/// url's path tail (None = rewrite url carried no path). The binary's
/// `hop:` arg — `hasHopRequest`, the first parser's `flags & 0x1405` —
/// only decides whether a host-less/path-less parse runs at all; the
/// same flag set is re-derived here from the header walk (a Connection
/// header or a chunked Transfer-Encoding), so the caller passes neither.
pub fn rewrite_head(data: &[u8], host: Option<&[u8]>, path: Option<&[u8]>) -> Vec<u8> {
    if data.is_empty() {
        return data.to_vec();
    }
    // The nil-nil case parses only under hop; detect it during the walk
    // and discard the collected mods when it never materialized.
    let nil_nil = host.is_none() && path.is_none();
    let mut hop_seen = false;
    // The second-pass head walk: request line, then `Name: v` lines up to
    // the head terminator. The first sniff already validated the shape —
    // this pass only needs spans.
    struct Mod {
        loc: usize,
        len: usize,
        repl: Option<Vec<u8>>,
        preserve: bool,
    }
    let mut mods: Vec<Mod> = Vec::new();
    let mut skip = false;
    let mut upgrade = false;

    // Request line: `METHOD SP target SP HTTP/x.y`.
    let line_end = data.iter().position(|&c| c == b'\n').unwrap_or(data.len());
    let req = &data[..line_end.saturating_sub(usize::from(
        line_end > 0 && data.get(line_end.wrapping_sub(1)) == Some(&b'\r'),
    ))];
    let mut spans = req.split(|&c| c == b' ');
    let method = spans.next().unwrap_or(&[]);
    let connect = method == b"CONNECT";
    let mlen = method.len();
    let target_rel = mlen + 1;
    let target_len = spans
        .next()
        .map(|t| t.len())
        .unwrap_or(0)
        .min(req.len().saturating_sub(target_rel));

    // on_protocol's RTSP check: a "rtsp" scheme marks the head skip-only.
    let target = &req[target_rel..target_rel + target_len];
    if target.len() >= 4 && target[..4].eq_ignore_ascii_case(b"rtsp") {
        skip = true;
    }
    if target.first() == Some(&b'/') {
        skip = true;
    }
    if let Some(p) = path {
        mods.push(Mod {
            loc: target_rel,
            len: target_len,
            repl: Some(p.to_vec()),
            preserve: false,
        });
    } else if target.first() != Some(&b'/') {
        // The urlparse arms gate on the raw byte, not `skip` — an
        // RTSP-scheme target still normalizes even though the hop
        // deletes stay off.
        let uf = url_fields(target);
        if let Some((po, _)) = uf.path {
            mods.push(Mod {
                loc: target_rel,
                len: po,
                repl: None,
                preserve: false,
            });
        } else {
            let arm = uf.host.or(uf.port_span);
            if let Some((o, l)) = arm {
                mods.push(Mod {
                    loc: target_rel,
                    len: o + l - 1,
                    repl: Some(b"/".to_vec()),
                    preserve: false,
                });
            }
        }
    }

    // Header lines.
    let mut i = line_end + usize::from(line_end < data.len());
    loop {
        if i >= data.len() {
            break;
        }
        let e = data[i..]
            .iter()
            .position(|&c| c == b'\n')
            .map(|p| i + p)
            .unwrap_or(data.len());
        let line = &data[i..e];
        let line = &line[..line
            .len()
            .saturating_sub(usize::from(line.last() == Some(&b'\r')))];
        if line.is_empty() {
            break;
        }
        let colon = match line.iter().position(|&c| c == b':') {
            Some(c) => c,
            // A token-less line can't be a header — end the walk.
            None => break,
        };
        let tok = header_token(&line[..colon]);
        let mut v0 = colon + 1;
        while v0 < line.len() && matches!(line[v0], b' ' | b'\t') {
            v0 += 1;
        }
        let mut v1 = line.len();
        while v1 > v0 && matches!(line[v1 - 1], b' ' | b'\t') {
            v1 -= 1;
        }
        let val = &line[v0..v1];
        let push_delete = |mods: &mut Vec<Mod>, preserve: bool| {
            let (loc, len) = delete_range(data, i, i + v1);
            mods.push(Mod {
                loc,
                len,
                repl: None,
                preserve,
            });
        };
        match tok {
            // host — replace the value only when a different ctx.host was
            // handed in (length + strncasecmp gate, ungated by skip).
            0 => {
                if let Some(h) = host {
                    if !(val.len() == h.len() && val.eq_ignore_ascii_case(h)) {
                        mods.push(Mod {
                            loc: i + v0,
                            len: v1 - v0,
                            repl: Some(h.to_vec()),
                            preserve: false,
                        });
                    }
                }
            }
            // connection / upgrade — delete, preserveForUpgrade=1.
            // Connection also proves hop (F_CONNECTION = 0x1000).
            1 | 9 => {
                if tok == 9 {
                    upgrade = true;
                } else {
                    hop_seen = true;
                }
                if !skip {
                    push_delete(&mut mods, true);
                }
            }
            // keep-alive / te / trailer — delete, unflagged.
            2 | 6 | 7 => {
                if !skip {
                    push_delete(&mut mods, false);
                }
            }
            // proxy-authenticate, proxy-authorization, proxy-connection,
            // transfer-encoding, x-surge-skip-scripting, x-surge-policy —
            // delete unconditionally (LABEL_9 → LABEL_14 has no skip
            // check). A chunked TE also proves hop (F_CHUNKED 0x1 /
            // F_TRANSFER_ENCODING_CHUNKED 0x400).
            _ if tok != 12 => {
                if tok == 8 && val.windows(7).any(|w| w.eq_ignore_ascii_case(b"chunked")) {
                    hop_seen = true;
                }
                push_delete(&mut mods, false);
            }
            _ => {}
        }
        i = e + 1;
    }

    if mods.is_empty() || (nil_nil && !hop_seen) {
        return data.to_vec();
    }
    // applyModificationsToData: right-to-left so offsets survive.
    let upgrade_gate = upgrade && !connect;
    let mut out = data.to_vec();
    for m in mods.into_iter().rev() {
        if upgrade_gate && m.preserve {
            continue;
        }
        let repl: &[u8] = m.repl.as_deref().unwrap_or(&[]);
        out.splice(m.loc..m.loc + m.len, repl.iter().copied());
    }
    out
}

/// `sub_10001DC10`'s range math: the mod spans [name_start .. value_end]
/// walked backward over the previous line's CRLF and space-class bytes
/// (`__runetype & 0x4000` — ASCII whitespace only; the entry gate is
/// name_start >= 3 and the walk halts at offset 1). Returns (loc, len).
fn delete_range(data: &[u8], name_start: usize, val_end: usize) -> (usize, usize) {
    let mut loc = name_start;
    if loc >= 3 {
        while loc != 1 {
            match data[loc - 1] {
                b' ' | b'\t' | b'\n' | 0x0b | 0x0c | b'\r' => loc -= 1,
                // >= 0x80 → __maskrune(c, 0x4000) is false in the C locale
                _ => break,
            }
        }
    }
    (loc, val_end - loc)
}

// ---------------------------------------------------------------------------
// tests
// ---------------------------------------------------------------------------

#[cfg(test)]
mod tests {
    use super::*;

    /// A minimal TLS 1.2 ClientHello carrying `server_name` = `name`.
    fn client_hello(name: &str) -> Vec<u8> {
        let name = name.as_bytes();
        let sni_list = 1u16 + 2 + name.len() as u16;
        let ext_body = sni_list + 2; // list len field + list
        let mut v = vec![0x16, 0x03, 0x01, 0x00, 0x00];
        let mut hs = vec![
            0x01, 0x00, 0x00, 0x00, // type + len24 (patched)
            0x03, 0x03, // version
        ];
        hs.extend_from_slice(&[0x11; 32]); // random
        hs.push(0x00); // session_id len
        hs.extend_from_slice(&[0x00, 0x02, 0x13, 0x01]); // cipher_suites
        hs.extend_from_slice(&[0x01, 0x00]); // compression
        let mut ext = vec![0x00, 0x00]; // server_name
        ext.extend_from_slice(&ext_body.to_be_bytes());
        ext.extend_from_slice(&sni_list.to_be_bytes());
        ext.push(0x00); // name_type
        ext.extend_from_slice(&(name.len() as u16).to_be_bytes());
        ext.extend_from_slice(name);
        hs.extend_from_slice(&(ext.len() as u16).to_be_bytes());
        hs.extend_from_slice(&ext);
        let hl = (hs.len() - 4) as u32;
        hs[1..4].copy_from_slice(&hl.to_be_bytes()[1..]);
        let rl = hs.len() as u16;
        v[3..5].copy_from_slice(&rl.to_be_bytes());
        v.extend_from_slice(&hs);
        v
    }

    #[test]
    fn tls_sni_whole() {
        let mut s = TlsSniffer::new();
        let h = client_hello("example.com");
        assert_eq!(s.parse(&h), 1);
        assert_eq!(s.domain(), Some("example.com"));
    }

    #[test]
    fn tls_sni_byte_at_a_time() {
        let mut s = TlsSniffer::new();
        let h = client_hello("a.bc.example.org");
        for (i, b) in h.iter().enumerate() {
            let r = s.parse(&[*b]);
            if i + 1 == h.len() {
                assert_eq!(r, 1);
            } else if i < 4 {
                // rec_left still 0 → the binary's -13 "stream ended
                // before a record was even framed" — not a stall
                assert_eq!(r, -13, "byte {}", i);
            } else {
                assert_eq!(r, 0, "byte {} finished early", i);
            }
        }
        assert_eq!(s.domain(), Some("a.bc.example.org"));
    }

    #[test]
    fn tls_sni_split_inside_name() {
        let mut s = TlsSniffer::new();
        let h = client_hello("split.me.example");
        let cut = h.len() - 7; // inside the name
        assert_eq!(s.parse(&h[..cut]), 0);
        assert_eq!(s.parse(&h[cut..]), 1);
        assert_eq!(s.domain(), Some("split.me.example"));
    }

    #[test]
    fn tls_trailing_dot_stripped() {
        let mut s = TlsSniffer::new();
        let h = client_hello("trailing.example.");
        assert_eq!(s.parse(&h), 1);
        assert_eq!(s.domain(), Some("trailing.example"));
    }

    #[test]
    fn tls_rejects_non_handshake() {
        let mut s = TlsSniffer::new();
        assert_eq!(s.parse(&[0x17, 0x03, 0x01]), -1);
        let mut s = TlsSniffer::new();
        assert_eq!(s.parse(&[0x16, 0x02]), -2);
        let mut s = TlsSniffer::new();
        assert_eq!(s.parse(&[0x16, 0x03, 0x09]), -3);
    }

    #[test]
    fn tls_short_record_fails() {
        let mut s = TlsSniffer::new();
        // rec_len 0x20 < 0x2A
        assert_eq!(s.parse(&[0x16, 0x03, 0x03, 0x00, 0x20]), -4);
    }

    #[test]
    fn tls_non_clienthello_fails() {
        let mut s = TlsSniffer::new();
        // ServerHello type 2
        assert_eq!(s.parse(&[0x16, 0x03, 0x03, 0x01, 0x00, 0x02]), -5);
    }

    #[test]
    fn tls_record_without_sni_is_negative_13() {
        // minimal ClientHello with a non-SNI extension only
        let mut hs = vec![0x01, 0, 0, 0, 0x03, 0x03];
        hs.extend_from_slice(&[0x11; 32]);
        hs.push(0x00);
        hs.extend_from_slice(&[0x00, 0x02, 0x13, 0x01]);
        hs.extend_from_slice(&[0x01, 0x00]);
        let ext = [0x00, 0x17, 0x00, 0x00]; // ext_type 0x17, len 0
        hs.extend_from_slice(&(ext.len() as u16).to_be_bytes());
        hs.extend_from_slice(&ext);
        let hl = (hs.len() - 4) as u32;
        hs[1..4].copy_from_slice(&hl.to_be_bytes()[1..]);
        let mut v = vec![0x16, 0x03, 0x01];
        v.extend_from_slice(&(hs.len() as u16).to_be_bytes());
        v.extend_from_slice(&hs);
        let mut s = TlsSniffer::new();
        assert_eq!(s.parse(&v), -13);
    }

    // ---- HTTP head machine -----------------------------------------

    #[test]
    fn http_get_head_complete() {
        let mut s = HttpSniffer::new();
        let req = b"GET /path?q=1 HTTP/1.1\r\nHost: www.example.com\r\nUser-Agent: UA/9\r\n\r\n";
        let n = s.parse(req);
        assert!(s.is_complete(), "head parsed");
        assert_eq!(n, req.len(), "consumed past the empty line");
        assert_eq!(s.head().method, "GET");
        assert_eq!(s.head().url, "/path?q=1");
        assert_eq!(s.head().host.as_deref(), Some("www.example.com"));
        assert_eq!(s.head().user_agent.as_deref(), Some("UA/9"));
    }

    #[test]
    fn http_head_fragmented() {
        let req = b"POST /up HTTP/1.1\r\nHost: frag.test\r\nContent-Length: 3\r\n\r\nxyz";
        let mut s = HttpSniffer::new();
        for (i, b) in req.iter().enumerate() {
            let n = s.parse(&[*b]);
            if !s.is_complete() {
                assert_eq!(n, 1, "byte {} consumed", i);
            }
        }
        assert!(s.is_complete());
        assert_eq!(s.head().method, "POST");
        assert_eq!(s.head().host.as_deref(), Some("frag.test"));
    }

    #[test]
    fn http_lenient_bare_lf() {
        let mut s = HttpSniffer::new();
        let req = b"HEAD / HTTP/1.0\nHost: a.b\n\n";
        s.parse(req);
        assert!(s.is_complete());
        assert_eq!(s.head().method, "HEAD");
        assert_eq!(s.head().host.as_deref(), Some("a.b"));
    }

    #[test]
    fn http_lenient_bare_cr_then_text() {
        // CR line-end without LF — lenient_optional_lf_after_cr.
        // A trailing CR leaves llhttp parked on the optional LF: the
        // value committed, but the head is still open until the next
        // byte arrives.
        let mut s = HttpSniffer::new();
        let req = b"GET / HTTP/1.1\rHost: x\r\r";
        s.parse(req);
        assert!(!s.is_complete());
        assert_eq!(s.head().host.as_deref(), Some("x"));
        // the next byte (any) resolves the pending CR → complete
        let n = s.parse(b"Z");
        assert_eq!(n, 0, "Z belongs to the body — not consumed");
        assert!(s.is_complete());
    }

    #[test]
    fn http_rejects_binary_first_byte() {
        let mut s = HttpSniffer::new();
        // TLS record start — no method begins with 0x16
        assert_eq!(s.parse(&[0x16, 0x03, 0x01]), 0);
        assert!(!s.is_complete());
    }

    #[test]
    fn http_rejects_mid_method() {
        let mut s = HttpSniffer::new();
        // 'SS' — no method has that prefix; error at byte 1
        assert_eq!(s.parse(b"SSH-2.0-x\r\n"), 1);
    }

    #[test]
    fn http_incomplete_head_consumes_all() {
        let mut s = HttpSniffer::new();
        let part = b"GET /ver";
        assert_eq!(s.parse(part), part.len());
        assert!(!s.is_complete());
    }

    #[test]
    fn http_host_case_insensitive_name() {
        let mut s = HttpSniffer::new();
        let req = b"GET / HTTP/1.1\r\nhOsT: MiXeD.Example\r\n\r\n";
        s.parse(req);
        assert_eq!(s.head().host.as_deref(), Some("MiXeD.Example"));
    }

    #[test]
    fn http_second_host_loses() {
        // the dedupe bit — a repeated tracked name stops matching
        let mut s = HttpSniffer::new();
        let req = b"GET / HTTP/1.1\r\nHost: first.example\r\nHost: second.example\r\n\r\n";
        s.parse(req);
        assert_eq!(s.head().host.as_deref(), Some("first.example"));
    }

    #[test]
    fn http_x_surge_captured() {
        let mut s = HttpSniffer::new();
        // X-Surge-Opt dies at 'o' (state 8 -> 13); the bare `x-surge-`
        // name reaches state 8 but that bit is outside the 0x1454
        // capture mask — only skip-scripting lands
        let req = b"GET / HTTP/1.1\r\nX-Surge-Skip-Scripting: true\r\nX-Surge-Opt: v\r\nX-Surge-: bare\r\n\r\n";
        s.parse(req);
        assert_eq!(s.head().x_surge_skip_scripting.as_deref(), Some("true"));
    }

    #[test]
    fn http_proxy_authorization_captured() {
        let mut s = HttpSniffer::new();
        let req = b"CONNECT h:443 HTTP/1.1\r\nProxy-Authorization: Basic zz\r\n\r\n";
        s.parse(req);
        assert_eq!(s.head().proxy_authorization.as_deref(), Some("Basic zz"));
        assert_eq!(s.head().method, "CONNECT");
    }

    // ---- DomainTrie / parseHttpHosts / httpMatch --------------------

    #[test]
    fn trie_exact_and_port() {
        let t = parse_http_hosts("example.com,other.com:8443");
        assert!(t.http_match("example.com", 80));
        assert!(!t.http_match("example.com", 443));
        assert!(t.http_match("other.com", 8443));
        assert!(!t.http_match("other.com", 80));
        assert!(!t.http_match("nomatch.com", 80));
    }

    #[test]
    fn trie_wildcard_and_root() {
        let t = parse_http_hosts("*.wild.com,*");
        assert!(t.http_match("a.wild.com", 80));
        assert!(t.http_match("deep.a.wild.com", 80));
        // root '*' — any host on port 80
        assert!(t.http_match("nothing.else", 80));
        // ...but not port 443 — root packs port 80
        assert!(!t.http_match("nothing.else", 443));
    }

    #[test]
    fn trie_disabled_shadows() {
        let t = parse_http_hosts("*.a.com,-*.b.a.com");
        // the disabled entry front-inserts and wins the scan first
        assert!(t.http_match("c.a.com", 80));
        assert!(!t.http_match("x.b.a.com", 80));
        assert!(!t.http_match("y.b.a.com", 80));
    }

    #[test]
    fn trie_disabled_exact() {
        let t = parse_http_hosts("-off.com");
        assert!(!t.http_match("off.com", 80));
    }

    #[test]
    fn trie_dot_prefix_becomes_star() {
        let t = parse_http_hosts(".sub.example.org");
        assert!(t.http_match("x.sub.example.org", 80));
        // the '*.x' glob needs a literal '.' — the apex does NOT match
        // (PacketTunnel glob, not domain-suffix, semantics)
        assert!(!t.http_match("sub.example.org", 80));
        assert!(!t.http_match("example.org", 80));
    }

    #[test]
    fn trie_plus_quirk_drops_domain() {
        let t = parse_http_hosts("+quirk.com");
        // '+x' -> literal '*+' — matches names ending in '+'
        assert!(!t.http_match("quirk.com", 80));
        assert!(!t.http_match("a.quirk.com", 80));
    }

    #[test]
    fn trie_port_zero_matches_any() {
        let t = parse_http_hosts("anyport.com:0");
        assert!(t.http_match("anyport.com", 443));
        assert!(t.http_match("anyport.com", 1234));
    }

    #[test]
    fn trie_bad_port_text_is_zero() {
        // NSString intValue of "abc" -> 0 -> any port (quirk)
        let t = parse_http_hosts("weird.com:abc");
        assert!(t.http_match("weird.com", 9999));
    }

    #[test]
    fn trie_too_short_or_slash_dropped() {
        let t = parse_http_hosts("ab,a/b.com,ok.com");
        assert!(!t.http_match("ab", 80));
        assert!(!t.http_match("a/b.com", 80));
        assert!(t.http_match("ok.com", 80));
    }

    #[test]
    fn trie_wildcard_glob_semantics() {
        assert!(wildmatch("*.com", "a.com"));
        assert!(wildmatch("*", "anything"));
        assert!(wildmatch("a?c", "abc"));
        assert!(!wildmatch("a?c", "ac"));
        assert!(!wildmatch("a?c", "abbc"));
        assert!(wildmatch("a*", "a"));
        assert!(wildmatch("A*.COM", "a.B.com")); // case-insensitive
        assert!(!wildmatch("a", "ab"));
        assert!(!wildmatch("ab", "a"));
        assert!(wildmatch("", ""));
        assert!(wildmatch("***", "x"));
        assert!(!wildmatch("a*b", "ac"));
        assert!(wildmatch("a*b*c", "axbyc"));
        assert!(!wildmatch("a*b", "ba"));
    }

    #[test]
    fn trie_search_exact_beats_wildcard() {
        let t = parse_http_hosts("a.com,-*.com");
        // exact dict is consulted before the wildcard array
        assert!(t.http_match("a.com", 80));
        assert!(!t.http_match("b.com", 80));
    }

    #[test]
    fn trie_lru_threshold_semantics() {
        // >0x10 wildcards — same results, memoized path
        let entries: Vec<String> = (0..20).map(|i| format!("*.w{}.net", i)).collect();
        let t = parse_http_hosts(&entries.join(","));
        assert!(t.http_match("x.w7.net", 80));
        assert!(!t.http_match("x.other.net", 80));
        // repeat — exercises the memo hit
        assert!(t.http_match("x.w7.net", 80));
    }

    // ---- rewriteRequestWithUrl / rewriteRequestWithHost:path:hop: ----

    #[test]
    fn rewrite_target_splits_host_tail_port() {
        // WORD4/5 = host field, WORD1(v22) = path off, WORD1(v21) = port.
        assert_eq!(
            rewrite_target("http://b.test/x?q#f", Some("a.test")),
            (Some("b.test".into()), Some("/x?q#f".into()), 80)
        );
        // explicit port wins; no path → the tail is the whole url.
        assert_eq!(
            rewrite_target("https://b.test:8443", Some("a.test")),
            (
                Some("b.test".into()),
                Some("https://b.test:8443".into()),
                8443
            )
        );
        // `hasPrefix:@"https"` is case-sensitive → HTTPS gets 80.
        assert_eq!(rewrite_target("HTTPS://b.test/x", Some("a.test")).2, 80);
        // caseInsensitiveCompare — equal names keep the host arg nil.
        assert_eq!(
            rewrite_target("http://A.Test/x", Some("a.test")),
            (None, Some("/x".into()), 80)
        );
        // a nil stream.host compares equal too — no host arm fires.
        assert_eq!(
            rewrite_target("http://b.test/x", None),
            (None, Some("/x".into()), 80)
        );
        // a failed parse leaves all fields zeroed: host "" (still
        // "changed"), the whole url as the tail.
        assert_eq!(
            rewrite_target("b.test", Some("a.test")),
            (Some(String::new()), Some("b.test".into()), 80)
        );
    }

    #[test]
    fn rewrite_head_replaces_target_and_host() {
        // `ctx.url` set → the whole target span is replaced; `ctx.host`
        // differs → the Host value is replaced.
        let head = b"GET /p HTTP/1.1\r\nHost: a.test\r\n\r\n";
        let out = rewrite_head(head, Some(b"b.test"), Some(b"/n?q"));
        assert_eq!(out, b"GET /n?q HTTP/1.1\r\nHost: b.test\r\n\r\n".as_slice());
    }

    #[test]
    fn rewrite_head_same_host_keeps_header() {
        // ctx.host == value (case-insensitive) → no mod on the Host line.
        let head = b"GET /p HTTP/1.1\r\nHost: a.test\r\n\r\n";
        let out = rewrite_head(head, Some(b"A.TEST"), Some(b"/n"));
        assert_eq!(out, b"GET /n HTTP/1.1\r\nHost: a.test\r\n\r\n".as_slice());
    }

    #[test]
    fn rewrite_head_absolute_target_normalizes() {
        // A host arg makes the parse run; no ctx.url → the path bit
        // deletes scheme+authority, and the Host line picks up the new
        // name.
        let head = b"GET http://a.test/x HTTP/1.1\r\nHost: a.test\r\n\r\n";
        let out = rewrite_head(head, Some(b"b.test"), None);
        assert_eq!(out, b"GET /x HTTP/1.1\r\nHost: b.test\r\n\r\n".as_slice());
    }

    #[test]
    fn rewrite_head_absolute_no_path_survives_last_host_char() {
        // The `&2` arm replaces [0, host_end-1) with "/" — the last
        // authority char survives (faithful off-by-one).
        let head = b"GET http://a.test HTTP/1.1\r\nHost: a.test\r\n\r\n";
        let out = rewrite_head(head, Some(b"b.test"), None);
        assert_eq!(out, b"GET /t HTTP/1.1\r\nHost: b.test\r\n\r\n".as_slice());
    }

    #[test]
    fn rewrite_head_hop_headers_deleted() {
        // connection/keep-alive/te/trailers — the {1,9} and {2,6,7} sets
        // — delete on an absolute target (skip stays off). Note the real
        // `Trailer:` name is NOT in the table (the binary lists
        // `trailers`); it would survive — this head carries the spelled
        // `Trailers:` the token actually binds.
        let head = b"GET http://a.test/x HTTP/1.1\r\nHost: a.test\r\nConnection: keep-alive\r\nKeep-Alive: t=5\r\nTE: trailers\r\nTrailers: x\r\n\r\n";
        let out = rewrite_head(head, None, None);
        assert_eq!(out, b"GET /x HTTP/1.1\r\nHost: a.test\r\n\r\n".as_slice());
    }

    #[test]
    fn rewrite_head_real_trailer_header_survives() {
        // `Trailer:` (7 chars) hits no table entry → token 12 → kept.
        let head = b"GET http://a.test/x HTTP/1.1\r\nHost: a.test\r\nTrailer: x\r\nConnection: close\r\n\r\n";
        let out = rewrite_head(head, None, None);
        assert_eq!(
            out,
            b"GET /x HTTP/1.1\r\nHost: a.test\r\nTrailer: x\r\n\r\n".as_slice()
        );
    }

    #[test]
    fn rewrite_head_proxy_headers_always_die() {
        // {3,4,5,8,10,11} — the LABEL_14 fallthrough has no skip check:
        // proxy-* and transfer-encoding lines die even on origin-form.
        let head = b"GET /x HTTP/1.1\r\nHost: a.test\r\nProxy-Connection: k\r\nTransfer-Encoding: chunked\r\n\r\n";
        let out = rewrite_head(head, None, None);
        assert_eq!(out, b"GET /x HTTP/1.1\r\nHost: a.test\r\n\r\n".as_slice());
    }

    #[test]
    fn rewrite_head_origin_form_keeps_hop_lines() {
        // skip=1 for `/x` — Connection/Upgrade survive; only the proxy
        // token family still dies.
        let head =
            b"GET /x HTTP/1.1\r\nHost: a.test\r\nConnection: keep-alive\r\nKeep-Alive: t=5\r\n\r\n";
        let out = rewrite_head(head, None, None);
        assert_eq!(out, head.as_slice());
    }

    #[test]
    fn rewrite_head_upgrade_preserves_connection_upgrade() {
        // `Upgrade:` + not-CONNECT → the preserve-flagged Connection and
        // Upgrade deletes are skipped, keep-alive still dies.
        let head = b"GET http://a.test/c HTTP/1.1\r\nHost: a.test\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nKeep-Alive: t=5\r\n\r\n";
        let out = rewrite_head(head, None, None);
        assert_eq!(
            out,
            b"GET /c HTTP/1.1\r\nHost: a.test\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n\r\n"
                .as_slice()
        );
    }

    #[test]
    fn rewrite_head_connect_strips_upgrade_line() {
        // CONNECT → method == 5 → upgrade gate off: everything deletes.
        let head = b"CONNECT h.test:443 HTTP/1.1\r\nHost: h.test\r\nUpgrade: ws\r\nConnection: Upgrade\r\n\r\n";
        let out = rewrite_head(head, None, None);
        assert_eq!(
            out,
            b"CONNECT h.test:443 HTTP/1.1\r\nHost: h.test\r\n\r\n".as_slice()
        );
    }

    #[test]
    fn rewrite_head_nil_nil_without_hop_is_identity() {
        // len && (host || path || hop): no rewrite args and no hop
        // markers → the head is untouched.
        let head = b"GET http://a.test/x HTTP/1.1\r\nHost: a.test\r\n\r\n";
        // …wait — the urlparse arm still fires (hop only gates the
        // *parse* running at all in the binary's callers, which check
        // `host || path || hop`). An absolute target DOES have a path
        // field, so normalization applies only when the parse runs.
        let out = rewrite_head(head, None, None);
        // nil-nil with no Connection/chunked → hop stays false →
        // identity. This is the nil-nil-noop arm.
        assert_eq!(out, head.as_slice());
    }

    #[test]
    fn rewrite_head_nil_nil_with_hop_normalizes() {
        // A Connection header proves hop → the parse runs → the absolute
        // target still normalizes to origin form.
        let head =
            b"GET http://a.test/x HTTP/1.1\r\nHost: a.test\r\nConnection: keep-alive\r\n\r\n";
        let out = rewrite_head(head, None, None);
        assert_eq!(out, b"GET /x HTTP/1.1\r\nHost: a.test\r\n\r\n".as_slice());
    }

    #[test]
    fn rewrite_head_delete_walks_the_crlf_back() {
        // nil-nil needs hop — the Connection header proves it; both hop
        // lines vanish whole, the backward walk eating each previous
        // CRLF, so the head still ends in the bare terminator.
        let head = b"GET http://a.test/x HTTP/1.1\r\nHost: a.test\r\nTE: trailers\r\nConnection: close\r\n\r\n";
        let out = rewrite_head(head, None, None);
        assert_eq!(out, b"GET /x HTTP/1.1\r\nHost: a.test\r\n\r\n".as_slice());
    }
}
