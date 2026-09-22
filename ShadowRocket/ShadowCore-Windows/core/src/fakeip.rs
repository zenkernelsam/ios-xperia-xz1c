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
//! A hit is `(mask & addr) == base`, and the reverse direction is a name-to-address
//! map with a TTL: the engine stores it when it hijacks a DNS answer and reads it
//! back when a connection arrives for a fake address.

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

/// One allocated name.
#[derive(Clone, Debug)]
struct Entry {
    name: String,
    /// When this mapping stops being usable, on the caller's clock.
    expires: u64,
}

/// A fake-IP range, its allocator and the two directions of the mapping.
pub struct FakeIp {
    base: u32,
    mask: u32,
    prefix_len: u8,
    /// The first address that may be handed out: base + 5, because the four after
    /// the base are spoken for.
    first: u32,
    /// The last address in the range.
    last: u32,
    /// Where the next allocation looks, so a pool with room in it is not scanned
    /// from the start every time.
    cursor: u32,
    by_name: HashMap<String, Ipv4Addr>,
    by_addr: HashMap<u32, Entry>,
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

    /// Hand a name an address, or hand back the one it already has.
    ///
    /// Idempotent on purpose: a domain asked for twice must not take two addresses,
    /// or the reverse lookup could only answer for one of them. A live mapping's TTL
    /// is refreshed instead of replaced.
    pub fn assign(&mut self, name: &str, ttl: u64, now: u64) -> Result<Ipv4Addr, String> {
        if let Some(existing) = self.by_name.get(name).copied() {
            self.by_addr.insert(
                u32::from(existing),
                Entry {
                    name: name.to_string(),
                    expires: now.saturating_add(ttl),
                },
            );
            return Ok(existing);
        }
        let slot = self.free_slot(now)?;
        let addr = Ipv4Addr::from(slot);
        self.by_name.insert(name.to_string(), addr);
        self.by_addr.insert(
            slot,
            Entry {
                name: name.to_string(),
                expires: now.saturating_add(ttl),
            },
        );
        Ok(addr)
    }

    /// Find a slot that is free, dropping entries whose TTL has passed as it goes.
    fn free_slot(&mut self, now: u64) -> Result<u32, String> {
        let span = (self.last - self.first) as u64 + 1;
        let mut candidate = self.cursor;
        for _ in 0..span {
            if let Some(entry) = self.by_addr.get(&candidate) {
                if entry.expires <= now {
                    let expired = self.by_addr.remove(&candidate).expect("just read");
                    self.by_name.remove(&expired.name);
                } else {
                    candidate = self.step(candidate);
                    continue;
                }
            }
            self.cursor = self.step(candidate);
            return Ok(candidate);
        }
        // Refusing beats evicting: the alternative is silently breaking a mapping a
        // connection may be using right now, and a pool this size only gets here
        // under a workload that has other problems.
        Err(format!(
            "the fake-IP pool is full: {} addresses are all live",
            span
        ))
    }

    fn step(&self, from: u32) -> u32 {
        if from >= self.last {
            self.first
        } else {
            from + 1
        }
    }

    /// The name a fake address stands for, if it still stands for one.
    pub fn domain_of(&self, addr: Ipv4Addr, now: u64) -> Option<&str> {
        let entry = self.by_addr.get(&u32::from(addr))?;
        if entry.expires <= now {
            return None;
        }
        Some(entry.name.as_str())
    }

    /// Drop every mapping whose TTL has passed, so the addresses come back.
    pub fn expire(&mut self, now: u64) -> usize {
        let dead: Vec<u32> = self
            .by_addr
            .iter()
            .filter(|(_, e)| e.expires <= now)
            .map(|(a, _)| *a)
            .collect();
        for addr in &dead {
            if let Some(entry) = self.by_addr.remove(addr) {
                self.by_name.remove(&entry.name);
            }
        }
        dead.len()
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
            let got = pool
                .assign(&format!("host{i}.test"), 60, 0)
                .expect("assign");
            assert_eq!(pool.derived(got), None, "{got} is a reserved address");
        }
    }

    /// Idempotence is the property the reverse lookup depends on: a domain asked for
    /// twice must hold one address, or `domain_of` could only answer for one of the
    /// two.
    #[test]
    fn assigning_the_same_name_twice_is_the_same_address_and_is_idempotent() {
        let mut pool = FakeIp::default_range().expect("default");
        let first = pool.assign("example.test", 60, 100).expect("assign");
        let again = pool.assign("example.test", 60, 200).expect("assign");
        assert_eq!(first, again);
        assert_eq!(pool.live(), 1, "one name, one mapping");

        // The second call refreshed the TTL rather than ignoring it: the mapping runs
        // out sixty seconds after the second call, not the first.
        assert!(pool.domain_of(first, 259).is_some());
        assert!(pool.domain_of(first, 260).is_none());
    }

    /// The two directions agree, and an address nobody handed out answers nothing.
    #[test]
    fn the_reverse_lookup_agrees_with_the_forward_one() {
        let mut pool = FakeIp::default_range().expect("default");
        for (i, name) in ["a.test", "b.test", "c.test"].iter().enumerate() {
            let addr = pool.assign(name, 300, 0).expect("assign");
            assert_eq!(pool.domain_of(addr, 0), Some(*name));
            assert_eq!(u32::from(addr), u32::from(pool.base()) + 5 + i as u32);
        }
        assert_eq!(
            pool.domain_of(ip("198.18.9.9"), 0),
            None,
            "never handed out"
        );
        assert_eq!(
            pool.domain_of(ip("203.0.113.1"), 0),
            None,
            "not ours at all"
        );
    }

    /// Recycling: a TTL that has passed stops answering, and the slot comes back -
    /// including without being asked to, because an allocation that has to scan for a
    /// A pool smaller than the parser would accept: the binary never ships a /29,
    /// but the allocator's mechanics are the same at any size, and a pool of three
    /// makes reuse observable instead of needing 131 000 names.
    fn for_test(range: &str) -> FakeIp {
        let (addr, bits) = range.split_once('/').expect("a.b.c.d/n");
        let base: Ipv4Addr = addr.parse().expect("address");
        let prefix_len: u8 = bits.parse().expect("prefix");
        let mask = u32::MAX << (32 - prefix_len);
        FakeIp::from_parts(u32::from(base) & mask, mask, prefix_len)
    }

    /// free slot may as well take one that has run out rather than give up. The
    /// assertions are about addresses being reusable rather than about which slot a
    /// cursor happens to reach next.
    #[test]
    fn an_expired_mapping_stops_answering_and_its_address_comes_back() {
        let mut pool = for_test("198.18.0.0/29");
        for i in 0..3 {
            pool.assign(&format!("h{i}.test"), 10, 0).expect("assign");
        }
        assert_eq!(pool.live(), 3, "three slots, all taken");

        let first = pool.assign("h0.test", 10, 0).expect("assign");
        assert_eq!(pool.domain_of(first, 11), None, "past its TTL");

        // The next allocation reclaims that slot on its own.
        let taken = pool.assign("fresh.test", 10, 11).expect("assign");
        assert!(pool.contains(taken), "{taken} came from the pool");
        assert_eq!(pool.derived(taken), None, "and not from the reserved four");
        assert_eq!(pool.domain_of(taken, 11), Some("fresh.test"));
        assert_eq!(pool.live(), 3, "one gone, one added");

        // Reaping on demand reports only what is left over.
        assert_eq!(pool.expire(11), 2, "the other two had run out too");
        assert_eq!(pool.live(), 1, "fresh.test is still inside its TTL");
        assert_eq!(pool.expire(11), 0, "and expiring again is a no-op");
    }

    /// A pool with no room refuses instead of evicting a mapping that a connection
    /// may be using. A /28 holds eleven addresses past the four derived ones.
    #[test]
    fn a_full_pool_is_refused_rather_than_evicting_a_live_mapping() {
        let mut pool = for_test("198.18.0.0/28");
        let mut handed = Vec::new();
        for i in 0..11 {
            handed.push(pool.assign(&format!("h{i}.test"), 600, 0).expect("assign"));
        }
        let refused = pool.assign("one.too.many", 600, 0).err().expect("refused");
        assert!(refused.contains("full"), "got: {refused}");
        for addr in handed {
            assert!(pool.domain_of(addr, 0).is_some(), "nothing was evicted");
        }

        // Once a mapping runs out, the same call succeeds again.
        assert_eq!(pool.expire(601), 11);
        assert!(pool.assign("now.there.is.room", 600, 601).is_ok());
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
