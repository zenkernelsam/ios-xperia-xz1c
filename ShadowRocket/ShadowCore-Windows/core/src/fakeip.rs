//! U3: the fake-IP pool (§2.6 of the port spec).
//!
//! The engine keeps one global structure for this: a 36-byte object that holds the
//! range's base and mask, four addresses derived from the base, the last address
//! and the prefix length. `sub_100046034` fills it from the app-group default
//! `FakeIPRange`, whose default is `198.18.0.0/15`, and `sub_100045D50` parses the
//! `a.b.c.d/n` text.
//!
//! The four derived addresses are the part worth carrying over exactly: the spec's
//! offset table labels three of them - the second is the DNS address the dispatcher
//! recognises alongside UDP port 53, the third is the gateway the control channel
//! listens on, the fourth is the black hole that rejects TCP and UDP. The first is
//! left unnamed in the spec, so it is reserved here rather than guessed at. That
//! leaves the pool starting at base + 5, which is why allocation does not start at
//! the base.
//!
//! A hit is `(mask & addr) == base`, and the reverse direction is the persistent
//! bidirectional `_dummyMap`: the engine stores it when it hijacks a DNS answer
//! and reads it back when a connection arrives for a fake address. Nothing in the
//! map expires - only the incrementer wrapping the range evicts, and then only
//! the stale forward entry of the name whose address is being reused.

use std::collections::HashMap;
use std::net::Ipv4Addr;

/// The range the engine uses when nothing overrides it.
pub const DEFAULT_RANGE: &str = "198.18.0.0/15";

/// The IPv6 pseudo-address prefix the dispatcher special-cases: twelve bytes of
/// ASCII followed by `0xF0`. It is the literal name of the engine, which is what
/// makes it recognisable rather than clever.
pub const V6_PREFIX: &[u8; 12] = b"Shadowrocket";
pub const V6_PREFIX_TAIL: u8 = 0xF0;

/// What one of the addresses derived from the base is for.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Derived {
    /// base + 1. The spec's table does not name it, so neither does this.
    Unnamed,
    /// base + 2: recognised as the DNS address alongside UDP port 53.
    Dns,
    /// base + 3: the control channel's gateway, on UDP port 80.
    Gateway,
    /// base + 4: rejected, for both TCP and UDP.
    BlackHole,
}

/// A fake-IP range, its allocator and the two directions of the mapping.
///
/// `DLWDNSContext._dummyMap` + `_incrementer`: a persistent bidirectional
/// dictionary, no TTL. The incrementer walks `range_start..=range_end`
/// monotonically; reaching the end wraps to the start, sets `wrapped`,
/// and a wrap that lands on an address bound to a *different* name evicts
/// that stale name (`sub_100521C50`).
pub struct FakeIp {
    base: u32,
    mask: u32,
    prefix_len: u8,
    /// The first address that may be handed out: base + 5, because the four after
    /// the base are spoken for.
    first: u32,
    /// The last address in the range (`_incrementer.range_end`).
    last: u32,
    /// `_incrementer.current_ip` — the next candidate, handed out blindly.
    cursor: u32,
    /// `_incrementer.wrapped` — set once the cursor has wrapped the range.
    wrapped: bool,
    by_name: HashMap<String, Ipv4Addr>,
    by_addr: HashMap<u32, String>,
}

impl FakeIp {
    /// The engine's own default.
    pub fn default_range() -> Result<FakeIp, String> {
        FakeIp::parse(DEFAULT_RANGE)
    }

    /// Parse `a.b.c.d/n`, the way `sub_100045D50` does: an address, a mask, and a
    /// prefix length that has to describe a real mask.
    pub fn parse(range: &str) -> Result<FakeIp, String> {
        let (addr, bits) = range
            .split_once('/')
            .ok_or_else(|| format!("{range:?} is not a.b.c.d/n"))?;
        let base: Ipv4Addr = addr
            .trim()
            .parse()
            .map_err(|_| format!("{addr:?} is not an IPv4 address"))?;
        let prefix_len: u8 = bits
            .trim()
            .parse()
            .map_err(|_| format!("{bits:?} is not a prefix length"))?;
        // `sub_100045D50` refuses anything longer than a /16 outright.
        if prefix_len > 16 {
            return Err(format!("a prefix length of {prefix_len} is longer than 16"));
        }
        let mask = if prefix_len == 0 {
            0
        } else {
            u32::MAX << (32 - prefix_len)
        };
        let base_raw = u32::from(base) & mask;
        // ...whose first byte may not be zero,
        if base_raw >> 24 == 0 {
            return Err(format!("{range:?} starts inside 0.0.0.0/8"));
        }
        let last = base_raw | !mask;
        // ...and which may not overlap any of the six reserved ranges the parser
        // carries: the tun's own 10.7.0.1, CGNAT, loopback, multicast, class E, and
        // the broadcast address.
        const RESERVED: [(u32, u32); 6] = [
            (0x0A07_0001, 0xFFFF_FFFF), // 10.7.0.1/32
            (0x6440_0000, 0xFFC0_0000), // 100.64.0.0/10
            (0x7F00_0000, 0xFF00_0000), // 127.0.0.0/8
            (0xE000_0000, 0xF000_0000), // 224.0.0.0/4
            (0xF000_0000, 0xFF00_0000), // 240.0.0.0/8
            (0xFFFF_FFFF, 0xFFFF_FFFF), // 255.255.255.255/32
        ];
        for &(lo, m) in &RESERVED {
            if !(last < lo || (lo | !m) < base_raw) {
                return Err(format!("{range:?} overlaps a reserved range"));
            }
        }
        // +1..+4 are derived, so the pool opens at +5. A /16 always has room past
        // them, so nothing further needs checking here.
        Ok(FakeIp::from_parts(base_raw, mask, prefix_len))
    }

    /// The constructor underneath the range rules.
    fn from_parts(base: u32, mask: u32, prefix_len: u8) -> FakeIp {
        FakeIp {
            base,
            mask,
            prefix_len,
            first: base + 5,
            last: base | !mask,
            cursor: base + 5,
            wrapped: false,
            by_name: HashMap::new(),
            by_addr: HashMap::new(),
        }
    }

    pub fn prefix_len(&self) -> u8 {
        self.prefix_len
    }

    pub fn base(&self) -> Ipv4Addr {
        Ipv4Addr::from(self.base)
    }

    /// The hit test: a destination is in the range when the masked bits match.
    /// Hosts outside the range are the internet's business, not this pool's.
    pub fn contains(&self, addr: Ipv4Addr) -> bool {
        (u32::from(addr) & self.mask) == self.base
    }

    /// Which derived address this is, if it is one. These must never be handed out
    /// to a name: they are how the engine identifies the DNS, control and black-hole
    /// destinations, and a name that took one would be unreachable.
    pub fn derived(&self, addr: Ipv4Addr) -> Option<Derived> {
        let a = u32::from(addr);
        if a & self.mask != self.base {
            return None;
        }
        match a.checked_sub(self.base)? {
            1 => Some(Derived::Unnamed),
            2 => Some(Derived::Dns),
            3 => Some(Derived::Gateway),
            4 => Some(Derived::BlackHole),
            _ => None,
        }
    }

    pub fn dns_address(&self) -> Ipv4Addr {
        Ipv4Addr::from(self.base + 2)
    }

    pub fn gateway_address(&self) -> Ipv4Addr {
        Ipv4Addr::from(self.base + 3)
    }

    pub fn black_hole_address(&self) -> Ipv4Addr {
        Ipv4Addr::from(self.base + 4)
    }

    /// `-[DLWDNSContext dummyIpRecordForName:]` — hand a name an address,
    /// or hand back the one it already has. The map is persistent: an
    /// existing binding answers verbatim, and a new one takes the
    /// incrementer's current address outright. Only a wrap that reuses a
    /// live slot evicts — and only the *other* name's forward entry.
    pub fn assign(&mut self, name: &str) -> Ipv4Addr {
        if let Some(existing) = self.by_name.get(name).copied() {
            return existing;
        }
        let mut candidate = self.cursor;
        if candidate > self.last {
            candidate = self.first;
            self.wrapped = true;
        }
        self.cursor = candidate + 1;
        if self.wrapped {
            // `sub_100521C50` — a reused address still naming a different
            // name drops that stale forward mapping.
            if let Some(old) = self.by_addr.get(&candidate) {
                if old != name {
                    let old = old.clone();
                    self.by_name.remove(&old);
                }
            }
        }
        let addr = Ipv4Addr::from(candidate);
        self.by_name.insert(name.to_string(), addr);
        self.by_addr.insert(candidate, name.to_string());
        addr
    }

    /// `domainOfAddress:` — the name a fake address stands for. The map
    /// never expires, so this is a plain lookup.
    pub fn domain_of(&self, addr: Ipv4Addr) -> Option<&str> {
        self.by_addr.get(&u32::from(addr)).map(String::as_str)
    }

    /// `-[NSString isFakeIp]` — the membership test the dispatcher runs on
    /// strings: an IPv4 literal inside the range, or an IPv6 form whose first
    /// eight bytes are zero, whose bytes 8..12 are `ff ff 00 00` (the
    /// `::ffff:0:x:x` pseudo form) or `00 00 ff ff` (the ordinary mapped
    /// form), and whose last four bytes mask onto the base.
    pub fn is_fake_ip(&self, addr: std::net::IpAddr) -> bool {
        match addr {
            std::net::IpAddr::V4(v4) => self.contains(v4),
            std::net::IpAddr::V6(v6) => {
                let o = v6.octets();
                if o[..8] != [0; 8] {
                    return false;
                }
                let mid = &o[8..12];
                if mid != [0xff, 0xff, 0, 0] && mid != [0, 0, 0xff, 0xff] {
                    return false;
                }
                let tail = u32::from_be_bytes([o[12], o[13], o[14], o[15]]);
                (tail & self.mask) == self.base
            }
        }
    }

    /// `-[DLWDNSTunnel dummyIpRecordForName:type:]` — the string the packet
    /// path feeds `writePacket:ip:ttl:`: the dotted fake for an A query, and
    /// for AAAA the `fakeIPv4ToIPv6` pseudo form when IPv6 is supported or
    /// the ordinary `"::ffff:a.b.c.d"` mapped text when it is not.
    pub fn dummy_record(&mut self, name: &str, qtype: u16, supports_ipv6: bool) -> String {
        let addr = self.assign(name);
        if qtype == 28 {
            if supports_ipv6 {
                self.pseudo_v6(addr)
            } else {
                format!("::ffff:{addr}")
            }
        } else {
            addr.to_string()
        }
    }

    pub fn live(&self) -> usize {
        self.by_addr.len()
    }

    /// How the engine writes a fake address out: the IPv4 bits as two hexadecimal
    /// groups after an IPv4-mapped prefix, which is what `sub_1000461EC` produces
    /// from the format string the spec records.
    pub fn pseudo_v6(&self, addr: Ipv4Addr) -> String {
        let raw = u32::from(addr);
        format!("::ffff:0:{:x}:{:x}", raw >> 16, raw & 0xffff)
    }
}

/// Whether a destination is one of the engine's IPv6 pseudo-addresses, which the
/// dispatcher routes to the routing manager before anything else looks at it.
pub fn is_shadowrocket_v6(dst: &[u8]) -> bool {
    dst.len() >= 13 && &dst[..12] == V6_PREFIX && dst[12] == V6_PREFIX_TAIL
}

#[cfg(test)]
mod tests {
    use super::*;

    fn ip(s: &str) -> Ipv4Addr {
        s.parse().expect("address")
    }

    /// The default the engine ships with, and the hit test that decides whether an
    /// address is this pool's business at all.
    #[test]
    fn the_default_range_is_the_one_the_engine_uses() {
        let pool = FakeIp::default_range().expect("default");
        assert_eq!(pool.prefix_len(), 15);
        assert_eq!(pool.base(), ip("198.18.0.0"));
        assert!(pool.contains(ip("198.18.0.5")), "the first allocatable");
        assert!(pool.contains(ip("198.19.255.255")), "the last of a /15");
        assert!(!pool.contains(ip("198.20.0.0")), "one past the range");
        assert!(!pool.contains(ip("198.17.255.255")), "one before it");
    }

    /// The four addresses derived from the base are the reason allocation starts at
    /// base + 5, and none of them may ever be handed to a name: each is how the
    /// engine recognises a special destination, so a name that took one would be
    /// unreachable while looking allocated.
    #[test]
    fn the_four_derived_addresses_are_recognised_and_never_allocated() {
        let mut pool = FakeIp::default_range().expect("default");
        assert_eq!(pool.derived(ip("198.18.0.1")), Some(Derived::Unnamed));
        assert_eq!(pool.derived(ip("198.18.0.2")), Some(Derived::Dns));
        assert_eq!(pool.derived(ip("198.18.0.3")), Some(Derived::Gateway));
        assert_eq!(pool.derived(ip("198.18.0.4")), Some(Derived::BlackHole));
        assert_eq!(pool.derived(ip("198.18.0.5")), None, "the pool starts here");
        assert_eq!(
            pool.derived(ip("203.0.113.1")),
            None,
            "not in the range at all"
        );

        assert_eq!(pool.dns_address(), ip("198.18.0.2"));
        assert_eq!(pool.gateway_address(), ip("198.18.0.3"));
        assert_eq!(pool.black_hole_address(), ip("198.18.0.4"));

        // And the allocator walks past all four, whatever order it is asked in.
        for i in 0..40 {
            let got = pool.assign(&format!("host{i}.test"));
            assert_eq!(pool.derived(got), None, "{got} is a reserved address");
        }
    }

    /// Idempotence is the property the reverse lookup depends on: a domain asked for
    /// twice must hold one address, or `domain_of` could only answer for one of the
    /// two. `_dummyMap` is persistent - the second call answers verbatim and no
    /// time ever makes the binding lapse.
    #[test]
    fn assigning_the_same_name_twice_is_the_same_address_and_is_idempotent() {
        let mut pool = FakeIp::default_range().expect("default");
        let first = pool.assign("example.test");
        let again = pool.assign("example.test");
        assert_eq!(first, again);
        assert_eq!(pool.live(), 1, "one name, one mapping");
        assert_eq!(
            pool.domain_of(first),
            Some("example.test"),
            "nothing lapses"
        );
    }

    /// The two directions agree, and an address nobody handed out answers nothing.
    #[test]
    fn the_reverse_lookup_agrees_with_the_forward_one() {
        let mut pool = FakeIp::default_range().expect("default");
        for (i, name) in ["a.test", "b.test", "c.test"].iter().enumerate() {
            let addr = pool.assign(name);
            assert_eq!(pool.domain_of(addr), Some(*name));
            assert_eq!(u32::from(addr), u32::from(pool.base()) + 5 + i as u32);
        }
        assert_eq!(pool.domain_of(ip("198.18.9.9")), None, "never handed out");
        assert_eq!(pool.domain_of(ip("203.0.113.1")), None, "not ours at all");
    }

    /// A pool smaller than the parser would accept: the binary never ships a /29,
    /// but the allocator's mechanics are the same at any size, and a pool of three
    /// makes the wrap observable instead of needing 131 000 names.
    fn for_test(range: &str) -> FakeIp {
        let (addr, bits) = range.split_once('/').expect("a.b.c.d/n");
        let base: Ipv4Addr = addr.parse().expect("address");
        let prefix_len: u8 = bits.parse().expect("prefix");
        let mask = u32::MAX << (32 - prefix_len);
        FakeIp::from_parts(u32::from(base) & mask, mask, prefix_len)
    }

    /// `sub_100521C50`: the incrementer never refuses. Filling the range wraps the
    /// cursor to `first`, and the address a wrap reuses keeps its slot - the name
    /// it used to stand for is the only thing evicted. A /29 has three slots past
    /// the four derived addresses.
    #[test]
    fn a_full_pool_wraps_and_reuse_evicts_only_the_stale_name() {
        let mut pool = for_test("198.18.0.0/29");
        for i in 0..3 {
            pool.assign(&format!("h{i}.test"));
        }
        assert_eq!(pool.live(), 3, "three slots, all taken");
        let first = ip("198.18.0.5");
        assert_eq!(pool.domain_of(first), Some("h0.test"));

        // The next allocation wraps onto +5 and hands it to the new name outright.
        let taken = pool.assign("fresh.test");
        assert_eq!(taken, first, "the wrapped cursor reuses the first slot");
        assert_eq!(pool.domain_of(first), Some("fresh.test"));
        assert_eq!(pool.live(), 3, "the slot never emptied");

        // `h0.test` lost only its forward entry: asking again hands it the *next*
        // slot, which is `h1.test`'s - so h1 is evicted in turn.
        let rebound = pool.assign("h0.test");
        assert_eq!(rebound, ip("198.18.0.6"));
        assert_eq!(pool.domain_of(rebound), Some("h0.test"));
        assert_eq!(
            pool.domain_of(ip("198.18.0.7")),
            Some("h2.test"),
            "untouched"
        );
        assert_eq!(pool.live(), 3);
    }

    /// An address in the range that was never assigned, or one the wrap has
    /// already taken for another name, answers nothing - `domain_of` is a plain
    /// lookup with no clock.
    #[test]
    fn an_unmapped_address_in_the_range_answers_nothing() {
        let mut pool = for_test("198.18.0.0/29");
        assert_eq!(pool.domain_of(ip("198.18.0.5")), None);
        pool.assign("only.test");
        assert_eq!(pool.domain_of(ip("198.18.0.5")), Some("only.test"));
        assert_eq!(pool.domain_of(ip("198.18.0.6")), None, "not handed out yet");
    }

    /// `sub_100045D50`'s rules, all of them: a real mask, never longer than a /16,
    /// a nonzero first byte, and no overlap with the six reserved ranges.
    #[test]
    fn a_range_the_parser_would_refuse_is_refused() {
        assert!(FakeIp::parse("198.18.0.0/15").is_ok());
        assert!(FakeIp::parse("198.18.0.0/16").is_ok(), "the boundary");
        for bad in [
            "198.18.0.0/17", // longer than a /16
            "198.18.0.0/24",
            "198.18.0.0/33", // not a mask at all
            "0.18.0.0/15",   // first byte is zero
            "10.6.0.0/15",   // contains the tun's own 10.7.0.1
            "100.64.0.0/10", // CGNAT, entirely reserved
            "100.0.0.0/7",   // overlaps the CGNAT range
            "127.0.0.0/8",   // loopback
            "224.0.0.0/4",   // multicast
            "240.0.0.0/8",   // class E
            "255.0.0.0/8",   // reaches the broadcast address
        ] {
            let e = FakeIp::parse(bad)
                .err()
                .unwrap_or_else(|| panic!("{bad} accepted"));
            assert!(!e.is_empty(), "{bad}");
        }
        assert!(FakeIp::parse("198.18.0.0").is_err(), "no prefix length");
        assert!(FakeIp::parse("not-an-address/15").is_err());
        assert!(FakeIp::parse("198.18.0.0/x").is_err());
    }

    /// A base with host bits set is masked, because the hit test is on the masked
    /// bits and an unmasked base would never match anything.
    #[test]
    fn a_base_with_host_bits_is_masked() {
        let pool = FakeIp::parse("198.18.7.7/15").expect("range");
        assert_eq!(pool.base(), ip("198.18.0.0"));
        assert!(pool.contains(ip("198.19.1.1")));
    }

    #[test]
    fn the_pseudo_address_format_is_the_recorded_one() {
        let pool = FakeIp::default_range().expect("default");
        // 198.18.0.5 is c612 0005 in the two halves the format prints.
        assert_eq!(pool.pseudo_v6(ip("198.18.0.5")), "::ffff:0:c612:5");
        assert_eq!(pool.pseudo_v6(ip("198.19.255.255")), "::ffff:0:c613:ffff");
    }

    /// The IPv6 pseudo-address is the engine's own name plus one byte, which is how
    /// the dispatcher recognises it before any other rule runs.
    #[test]
    fn the_ipv6_pseudo_prefix_is_the_name_of_the_engine() {
        let mut dst = [0u8; 16];
        dst[..12].copy_from_slice(V6_PREFIX);
        dst[12] = V6_PREFIX_TAIL;
        assert!(is_shadowrocket_v6(&dst));

        dst[12] = 0xEE;
        assert!(!is_shadowrocket_v6(&dst), "the tail byte is part of it");
        dst[12] = V6_PREFIX_TAIL;
        dst[11] = b'X';
        assert!(
            !is_shadowrocket_v6(&dst),
            "so is every letter of the prefix"
        );
        assert!(!is_shadowrocket_v6(&dst[..12]), "and it needs all thirteen");
    }
}
