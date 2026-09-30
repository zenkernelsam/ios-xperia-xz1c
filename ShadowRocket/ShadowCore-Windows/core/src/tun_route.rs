//! `-[NEPacketTunnelNetworkSettings setupIPSettings]` — the included/excluded
//! route lists the packet tunnel installs on its virtual interface, mapped to
//! Windows `netsh` route commands for the Wintun adapter.
//!
//! The binary composes four lists:
//! - `parseTunRoutes:included:` on `tunIncludedRoutes` and
//!   `tunExcludedRoutes` — `"addr/prefix"` entries, v4 and v6 mixed.
//! - When no IPv4 included route exists it synthesises a default route
//!   (`compatibilityMode == 5` suppresses it) plus the eight subnets
//!   `1.0.0.0/8 … 128.0.0.0/1` that cover all of IPv4 outside `0.0.0.0/8`.
//! - The fake-IP pool route is always appended to the included set so the
//!   DNS hijack's answers route into the tunnel.
//! - `hide-vpn-icon` adds `0.0.0.0/31` and `::ffff:0.0.0.0/31` to the
//!   excluded set (the OS hides the VPN badge when the excluded set is
//!   non-trivial).
//! - An empty IPv6 included set gets `::/0` — included when the host
//!   reports IPv6, excluded otherwise — and the marker route
//!   `5368:6164:6f77:726f:636b:6574:f000:0/104` is always included.
//!
//! `parseTunRoutes:included:` filters *excluded* entries: `0.0.0.0` (unless
//! `/31`), the interface subnet itself, `127.x`, `::1`, and — when the
//! Tailscale default is on — `100.64.0.0/10` and `fd7a:115c:a1e0::/48`.

use crate::rules::Rules;
use std::net::{Ipv4Addr, Ipv6Addr};

/// One `DLWIPRoute` entry: destination network + prefix length.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct V4Route {
    pub addr: Ipv4Addr,
    pub prefix: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct V6Route {
    pub addr: Ipv6Addr,
    pub prefix: u8,
}

/// What `setupIPSettings` would hand `NEIPv4Settings`/`NEIPv6Settings`,
/// expressed for the Wintun adapter.
#[derive(Debug)]
pub struct RoutePlan {
    pub v4_included: Vec<V4Route>,
    pub v4_excluded: Vec<V4Route>,
    pub v6_included: Vec<V6Route>,
    pub v6_excluded: Vec<V6Route>,
    /// `initWithAddresses:subnetMasks:` — the interface address, fake-IP
    /// pool base + 1 under a /24.
    pub ipv4_address: Ipv4Addr,
    /// `setIPv6Settings:` — `fd00:1234:ffff::10` with a 64/128/(96+pool)
    /// prefix; `None` when `ipv6-vif` is `off`.
    pub ipv6: Option<(Ipv6Addr, u8)>,
}

/// `parseTunRoutes:included:` — split `"addr/prefix"`, validate by
/// `inet_pton`, apply the excluded-mode filters.
fn parse_routes(
    list: &[String],
    included: bool,
    tailscale: bool,
    pool: (Ipv4Addr, u8),
    v4: &mut Vec<V4Route>,
    v6: &mut Vec<V6Route>,
) {
    for entry in list {
        let parts: Vec<&str> = entry.split('/').collect();
        if parts.len() != 2 {
            continue;
        }
        let addr = parts[0].trim();
        // `intValue` — leading digits, 0 when nothing parses.
        let prefix: u8 = parts[1]
            .trim()
            .split(|c: char| !c.is_ascii_digit())
            .next()
            .unwrap_or("")
            .parse()
            .unwrap_or(0);
        if let Ok(a) = addr.parse::<Ipv4Addr>() {
            // Excluded-mode filters: all-zero address without a /31, the
            // pool's own subnet, and loopback first-octet never leave the
            // tunnel. With Tailscale on, `100.64.0.0/10` stays out too.
            let o = a.octets();
            let tailscale_range = tailscale && prefix == 10 && o[0] == 100 && (o[1] & 0xC0) == 0x40;
            // `(pool_mask & route_addr) != pool_net` — the *pool's* mask,
            // not the entry's prefix, decides "inside the fake range".
            let pool_mask = if pool.1 == 0 {
                0
            } else {
                u32::MAX << (32 - pool.1.min(32))
            };
            let is_pool = u32::from(a) & pool_mask == u32::from(pool.0) & pool_mask;
            if !included
                && (tailscale_range
                    || (a == Ipv4Addr::UNSPECIFIED && prefix != 31)
                    || is_pool
                    || o[0] == 127)
            {
                continue;
            }
            v4.push(V4Route { addr: a, prefix });
        } else if let Ok(a) = addr.parse::<Ipv6Addr>() {
            let o = a.octets();
            // `vuzp1`-packed dword == 0x5C1B9EFD && byte[5] == 0xa1 —
            // the Tailscale v6 prefix bytes as the binary compares them.
            let tailscale6 = tailscale
                && prefix == 48
                && o[0] == 0xfd
                && o[1] == 0x9e
                && o[2] == 0x1b
                && o[3] == 0x5c
                && o[5] == 0xa1;
            let loopback6 = o[..15] == [0; 15] && o[15] == 1;
            if !included && (tailscale6 || loopback6) {
                continue;
            }
            v6.push(V6Route { addr: a, prefix });
        }
    }
}

/// Compose the route plan `setupIPSettings` builds. `supports_ipv6` is the
/// host capability (`DLWInterfaceManager supportsIPv6`); `tailscale` is the
/// `DLWTailscaleEnable` default; `pool` is the fake-IP range
/// (`198.18.0.0/15` default).
pub fn plan(
    rules: &Rules,
    pool: (Ipv4Addr, u8),
    supports_ipv6: bool,
    tailscale: bool,
) -> RoutePlan {
    let mut p = RoutePlan {
        ipv4_address: Ipv4Addr::from(u32::from(pool.0).wrapping_add(1)),
        v4_included: Vec::new(),
        v4_excluded: Vec::new(),
        v6_included: Vec::new(),
        v6_excluded: Vec::new(),
        ipv6: None,
    };
    parse_routes(
        &rules.tun_included_routes,
        true,
        tailscale,
        pool,
        &mut p.v4_included,
        &mut p.v6_included,
    );
    parse_routes(
        &rules.tun_excluded_routes,
        false,
        tailscale,
        pool,
        &mut p.v4_excluded,
        &mut p.v6_excluded,
    );
    if p.v4_included.is_empty() {
        if rules.compatibility_mode != 5 {
            p.v4_included.push(V4Route {
                addr: Ipv4Addr::UNSPECIFIED,
                prefix: 0,
            });
        }
        // `1.0.0.0/8, 2.0.0.0/7, … 128.0.0.0/1` — every address but 0/8.
        for i in 0..8u8 {
            p.v4_included.push(V4Route {
                addr: Ipv4Addr::from((1u32 << i) << 24),
                prefix: 8 - i,
            });
        }
    }
    // The pool route itself is always included — fake answers resolve there.
    p.v4_included.push(V4Route {
        addr: pool.0,
        prefix: pool.1,
    });
    if rules.hide_vpn_icon {
        p.v4_excluded.push(V4Route {
            addr: Ipv4Addr::UNSPECIFIED,
            prefix: 31,
        });
        p.v6_excluded.push(V6Route {
            addr: Ipv6Addr::new(0, 0, 0, 0, 0, 0xffff, 0, 0),
            prefix: 31,
        });
    }
    if p.v6_included.is_empty() {
        let d = V6Route {
            addr: Ipv6Addr::UNSPECIFIED,
            prefix: 0,
        };
        if supports_ipv6 {
            p.v6_included.push(d);
        } else {
            p.v6_excluded.push(d);
        }
    }
    // The "shadowrocket" marker route.
    p.v6_included.push(V6Route {
        addr: "5368:6164:6f77:726f:636b:6574:f000:0".parse().unwrap(),
        prefix: 104,
    });
    if rules.ipv6_vif != "off" {
        let len = if supports_ipv6 {
            // `::ffff:0:<pool hi>:<pool lo>/<96+pool prefix>` rides the
            // included set.
            let b = u32::from(pool.0);
            p.v6_included.push(V6Route {
                addr: Ipv6Addr::new(0, 0, 0, 0, 0xffff, 0, (b >> 16) as u16, (b & 0xffff) as u16),
                prefix: 96 + pool.1,
            });
            64
        } else {
            // Only the marker rode the set → host has no v6: /64 only when
            // `ipv6-vif = always`, else the single /128 address.
            if p.v6_included.len() <= 1 && rules.ipv6_vif == "always" {
                64
            } else {
                128
            }
        };
        p.ipv6 = Some(("fd00:1234:ffff::10".parse().unwrap(), len));
    }
    p
}

/// The `netsh`/`route` command lines applying the plan to `ifname`
/// (Windows). Excluded routes need the physical next hop — `gateway` is the
/// pre-existing default gateway read before the tunnel route lands.
#[cfg(windows)]
pub fn apply_commands(
    plan: &RoutePlan,
    ifname: &str,
    gateway: Option<Ipv4Addr>,
) -> Vec<Vec<String>> {
    let mut cmds = Vec::new();
    let mut route = |pfx: String, via: Option<Ipv4Addr>| {
        let mut c: Vec<String> = ["netsh", "interface", "ipv4", "add", "route", &pfx, ifname]
            .iter()
            .map(|s| s.to_string())
            .collect();
        // An excluded route goes through the physical gateway so it wins
        // over the tunnel's default.
        if let Some(g) = via {
            c.push(g.to_string());
        }
        // `store=active` — nothing survives a reboot or the adapter's
        // removal, so the tunnel leaves no persistent route table drift.
        c.push("store=active".to_string());
        cmds.push(c);
    };
    let mut cmds_v6 = Vec::new();
    let mut route6 = |pfx: String, ifname: &str| {
        cmds_v6.push(vec![
            "netsh".into(),
            "interface".into(),
            "ipv6".into(),
            "add".into(),
            "route".into(),
            pfx,
            ifname.into(),
            "store=active".into(),
        ]);
    };
    for r in &plan.v4_included {
        route(format!("{}/{}", r.addr, r.prefix), None);
    }
    for r in &plan.v4_excluded {
        route(format!("{}/{}", r.addr, r.prefix), gateway);
    }
    for r in &plan.v6_included {
        route6(format!("{}/{}", r.addr, r.prefix), ifname);
    }
    for r in &plan.v6_excluded {
        route6(format!("{}/{}", r.addr, r.prefix), ifname);
    }
    cmds.extend(cmds_v6);
    cmds
}

#[cfg(test)]
mod tests {
    use super::*;

    fn rules(text: &str) -> Rules {
        crate::rules::load(text).unwrap()
    }

    /// `setupIPSettings` default composition: empty included → defaultRoute
    /// plus the eight covering subnets, then the pool route.
    #[test]
    fn empty_included_synthesises_the_default_and_covering_set() {
        let p = plan(
            &rules("[General]\n"),
            (Ipv4Addr::new(198, 18, 0, 0), 15),
            true,
            false,
        );
        assert_eq!(p.v4_included[0].addr, Ipv4Addr::UNSPECIFIED);
        assert_eq!(p.v4_included[0].prefix, 0);
        let subs: Vec<(u8, u8)> = p.v4_included[1..9]
            .iter()
            .map(|r| (r.addr.octets()[0], r.prefix))
            .collect();
        assert_eq!(
            subs,
            vec![
                (1, 8),
                (2, 7),
                (4, 6),
                (8, 5),
                (16, 4),
                (32, 3),
                (64, 2),
                (128, 1)
            ]
        );
        // The pool route rides last.
        let last = p.v4_included.last().unwrap();
        assert_eq!((last.addr, last.prefix), (Ipv4Addr::new(198, 18, 0, 0), 15));
        // Interface address = pool base + 1.
        assert_eq!(p.ipv4_address, Ipv4Addr::new(198, 18, 0, 1));
        // Marker route and IPv6 interface are present.
        assert!(p
            .v6_included
            .iter()
            .any(|r| r.prefix == 104 && r.addr.segments()[0] == 0x5368));
        assert_eq!(
            p.ipv6.unwrap().0,
            "fd00:1234:ffff::10".parse::<Ipv6Addr>().unwrap()
        );
        assert_eq!(p.ipv6.unwrap().1, 64);
    }

    /// `compatibility-mode = 5` suppresses the default route but the eight
    /// subnets still land.
    #[test]
    fn compatibility_mode_5_drops_the_default_route() {
        let p = plan(
            &rules("[General]\ncompatibility-mode = 5\n"),
            (Ipv4Addr::new(198, 18, 0, 0), 15),
            true,
            false,
        );
        assert!(!p
            .v4_included
            .iter()
            .any(|r| r.addr == Ipv4Addr::UNSPECIFIED && r.prefix == 0));
        assert_eq!(p.v4_included[0].addr, Ipv4Addr::new(1, 0, 0, 0));
    }

    /// Configured routes suppress the synthetic set entirely.
    #[test]
    fn configured_included_replaces_the_synthetic_set() {
        let p = plan(
            &rules("[General]\ntun-included-routes = 10.0.0.0/8, ::1/128\n"),
            (Ipv4Addr::new(198, 18, 0, 0), 15),
            true,
            false,
        );
        assert_eq!(p.v4_included.len(), 2); // entry + pool route
        assert_eq!(p.v4_included[0].addr, Ipv4Addr::new(10, 0, 0, 0));
        // `::1` counts as an IPv6 included route, so no defaultRoute lands…
        assert!(!p
            .v6_included
            .iter()
            .any(|r| r.addr == Ipv6Addr::UNSPECIFIED));
        // …and `ipv6-vif` without host v6 keeps the /64 arm off.
        let r = rules("[General]\ntun-included-routes = ::1/128\nipv6-vif = off\n");
        assert!(plan(&r, (Ipv4Addr::new(198, 18, 0, 0), 15), false, false)
            .ipv6
            .is_none());
    }

    /// `parseTunRoutes:included:` — the excluded filters: `0.0.0.0` without
    /// /31, the pool subnet, `127.x`, `::1`, and malformed entries drop;
    /// `hide-vpn-icon` appends its two exclusions.
    #[test]
    fn excluded_filters_match_the_binary() {
        let p = plan(
            &rules(
                "[General]\n\
                 tun-excluded-routes = 0.0.0.0/0, 0.0.0.0/31, 198.18.0.0/15, 127.0.0.0/8, 8.8.8.8/32, bad, ::1/128, 8.8.4.4/32\n\
                 bypass-tun = 198.18.55.5/32\n\
                 hide-vpn-icon = true\n",
            ),
            (Ipv4Addr::new(198, 18, 0, 0), 15),
            true,
            false,
        );
        // Kept: 0.0.0.0/31, 8.8.8.8/32, 8.8.4.4/32 + hide-vpn-icon's /31.
        let addrs: Vec<String> = p
            .v4_excluded
            .iter()
            .map(|r| format!("{}/{}", r.addr, r.prefix))
            .collect();
        assert_eq!(
            addrs,
            ["0.0.0.0/31", "8.8.4.4/32", "8.8.8.8/32", "0.0.0.0/31"]
        );
        // `198.18.55.5/32` (in-pool host route) and ::1 filtered.
        assert!(p
            .v4_excluded
            .iter()
            .all(|r| r.addr != Ipv4Addr::new(198, 18, 55, 5)));
        assert!(p
            .v6_excluded
            .iter()
            .all(|r| !(r.addr.octets()[..15] == [0; 15] && r.addr.octets()[15] == 1)));
    }

    /// `ipv6-vif = always` on a host without IPv6 still gets /64.
    #[test]
    fn ipv6_vif_always_on_a_v4_host_keeps_64() {
        let p = plan(
            &rules("[General]\nipv6-vif = always\n"),
            (Ipv4Addr::new(198, 18, 0, 0), 15),
            false,
            false,
        );
        assert_eq!(p.ipv6.unwrap().1, 64);
        // No host v6 → the defaultRoute went to *excluded*.
        assert!(p
            .v6_excluded
            .iter()
            .any(|r| r.addr == Ipv6Addr::UNSPECIFIED && r.prefix == 0));
    }
}
