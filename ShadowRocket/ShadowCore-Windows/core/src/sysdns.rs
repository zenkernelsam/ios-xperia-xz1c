//! `DLWNetworkPath.systemDNSServers` — the resolvers the OS reports for the
//! active interfaces. Every platform reads its own source and reports the
//! same shape: socket addresses on port 53, in the OS's order, deduplicated.
//!
//! - Windows: `GetAdaptersAddresses`'s per-adapter `FirstDnsServerAddress`
//!   chain — the list `ipconfig /all` shows.
//! - unix (Linux, Darwin, OHOS, musl): the `nameserver` rows of
//!   `/etc/resolv.conf`.
//! - Android: `/etc/resolv.conf` first, then `getprop net.dns1`..`net.dns4`
//!   — bionic's resolver properties, which are what a device without the
//!   file actually uses.

use std::net::{IpAddr, SocketAddr};

/// The OS-reported DNS resolvers, deduplicated with order preserved — the
/// array `mergeDNSServers:systemDNSServers:type:` expands `system` into.
pub fn system_dns_servers() -> Vec<SocketAddr> {
    let mut out: Vec<SocketAddr> = Vec::new();
    for addr in discover() {
        if !out.contains(&addr) {
            out.push(addr);
        }
    }
    out
}

/// `DLWNetworkPath` — the interface tuple `probeKeyWithHost:` and the
/// `supportsIPv4`/`supportsIPv6`/`isIPv6Enabled` flags are composed from:
/// the primary interface's name and index, the route's claimed families,
/// and the count of IPv4 resolvers the path reports.
#[derive(Clone, Debug, Default)]
pub struct NetworkPath {
    /// `interfaceName` — the primary (default-route) interface's name.
    pub name: String,
    /// `interfaceIndex`.
    pub index: u32,
    /// `supportsIPv4` — the route claims working IPv4.
    pub supports_ipv4: bool,
    /// `supportsIPv6` — the route claims working IPv6.
    pub supports_ipv6: bool,
    /// `countDNS4` — how many IPv4 resolvers the path reports.
    pub dns4: usize,
}

/// The OS's current `DLWNetworkPath`: capability flags, the primary
/// interface's name/index, and the IPv4-resolver count.
pub fn network_path() -> NetworkPath {
    let mut path = discover_path();
    path.dns4 = discover().iter().filter(|a| a.is_ipv4()).count();
    path
}

/// Every platform's own read of the interface tuple — minus `dns4`, which
/// `network_path` fills from the resolver list above.
#[cfg(windows)]
fn discover_path() -> NetworkPath {
    windows_path().unwrap_or_default()
}

/// The portable capability read: a UDP `connect` to a public resolver is the
/// route-support check `NWPath.supportsIPvX` performs — it succeeds exactly
/// when the kernel has a route of that family. The interface name/index have
/// no portable read without `getifaddrs`; they stay empty the way the binary's
/// key still flips on a capability change.
#[cfg(not(windows))]
fn discover_path() -> NetworkPath {
    let v4 = std::net::UdpSocket::bind("0.0.0.0:0")
        .and_then(|s| s.connect("8.8.8.8:53"))
        .is_ok();
    let v6 = std::net::UdpSocket::bind("[::]:0")
        .and_then(|s| s.connect("[2001:4860:4860::8888]:53"))
        .is_ok();
    NetworkPath {
        name: String::new(),
        index: 0,
        supports_ipv4: v4,
        supports_ipv6: v6,
        dns4: 0,
    }
}

/// `GetAdaptersAddresses` with unicast addresses: an up, non-loopback adapter
/// claims a family by holding a unicast address of it; the primary interface
/// is the first up adapter with a gateway — the default route's holder.
#[cfg(windows)]
fn windows_path() -> Option<NetworkPath> {
    use windows_sys::Win32::NetworkManagement::IpHelper::{
        GetAdaptersAddresses, GAA_FLAG_SKIP_ANYCAST, GAA_FLAG_SKIP_DNS_SERVER,
        GAA_FLAG_SKIP_FRIENDLY_NAME, GAA_FLAG_SKIP_MULTICAST, IP_ADAPTER_ADDRESSES_LH,
    };
    use windows_sys::Win32::Networking::WinSock::{AF_INET, AF_INET6, AF_UNSPEC};
    const ERROR_BUFFER_OVERFLOW: u32 = 111;
    const IF_OPER_STATUS_UP: i32 = 1;
    const IF_TYPE_SOFTWARE_LOOPBACK: u32 = 24;
    let flags = GAA_FLAG_SKIP_ANYCAST
        | GAA_FLAG_SKIP_MULTICAST
        | GAA_FLAG_SKIP_DNS_SERVER
        | GAA_FLAG_SKIP_FRIENDLY_NAME;
    let mut len: u32 = 0;
    let rc = unsafe {
        GetAdaptersAddresses(
            AF_UNSPEC as u32,
            flags,
            core::ptr::null(),
            core::ptr::null_mut(),
            &mut len,
        )
    };
    if rc != ERROR_BUFFER_OVERFLOW || len == 0 {
        return None;
    }
    let mut buf = vec![0u8; len as usize];
    let rc = unsafe {
        GetAdaptersAddresses(
            AF_UNSPEC as u32,
            flags,
            core::ptr::null(),
            buf.as_mut_ptr() as *mut IP_ADAPTER_ADDRESSES_LH,
            &mut len,
        )
    };
    if rc != 0 {
        return None;
    }
    let mut path = NetworkPath::default();
    let mut adapter = buf.as_ptr() as *const IP_ADAPTER_ADDRESSES_LH;
    while !adapter.is_null() {
        let a = unsafe { &*adapter };
        let up = a.OperStatus == IF_OPER_STATUS_UP && a.IfType != IF_TYPE_SOFTWARE_LOOPBACK;
        if up {
            let mut uni = a.FirstUnicastAddress;
            while !uni.is_null() {
                let u = unsafe { &*uni };
                if !u.Address.lpSockaddr.is_null() {
                    let family =
                        unsafe { core::ptr::read_unaligned(u.Address.lpSockaddr as *const u16) };
                    if family == AF_INET {
                        path.supports_ipv4 = true;
                    } else if family == AF_INET6 {
                        path.supports_ipv6 = true;
                    }
                }
                uni = u.Next;
            }
            if path.name.is_empty() && !a.FirstGatewayAddress.is_null() {
                path.name = unsafe {
                    std::ffi::CStr::from_ptr(a.AdapterName as *const i8)
                        .to_string_lossy()
                        .into_owned()
                };
                path.index = unsafe { a.Anonymous1.Anonymous.IfIndex };
            }
        }
        adapter = a.Next;
    }
    Some(path)
}

#[cfg(not(any(windows, target_os = "android")))]
fn discover() -> Vec<SocketAddr> {
    let text = std::fs::read_to_string("/etc/resolv.conf").unwrap_or_default();
    resolv_conf(&text)
}

#[cfg(target_os = "android")]
fn discover() -> Vec<SocketAddr> {
    let text = std::fs::read_to_string("/etc/resolv.conf").unwrap_or_default();
    let mut out = resolv_conf(&text);
    if out.is_empty() {
        for prop in ["net.dns1", "net.dns2", "net.dns3", "net.dns4"] {
            if let Ok(output) = std::process::Command::new("getprop").arg(prop).output() {
                if let Ok(text) = String::from_utf8(output.stdout) {
                    if let Ok(ip) = text.trim().parse::<IpAddr>() {
                        out.push(SocketAddr::new(ip, 53));
                    }
                }
            }
        }
    }
    out
}

/// The `nameserver` rows of resolv.conf(5): one address per line, `#`/`;`
/// comments, a `%zone` suffix stripped the way getaddrinfo tolerates it.
#[cfg(not(windows))]
fn resolv_conf(text: &str) -> Vec<SocketAddr> {
    text.lines()
        .filter_map(|line| {
            let line = line.split(['#', ';']).next()?.trim();
            let addr = line.strip_prefix("nameserver")?.trim();
            let ip: IpAddr = addr.split('%').next()?.parse().ok()?;
            Some(SocketAddr::new(ip, 53))
        })
        .collect()
}

#[cfg(windows)]
fn discover() -> Vec<SocketAddr> {
    use windows_sys::Win32::NetworkManagement::IpHelper::{
        GetAdaptersAddresses, GAA_FLAG_SKIP_ANYCAST, GAA_FLAG_SKIP_FRIENDLY_NAME,
        GAA_FLAG_SKIP_MULTICAST, GAA_FLAG_SKIP_UNICAST, IP_ADAPTER_ADDRESSES_LH,
    };
    use windows_sys::Win32::Networking::WinSock::AF_UNSPEC;
    const ERROR_BUFFER_OVERFLOW: u32 = 111;
    let flags = GAA_FLAG_SKIP_UNICAST
        | GAA_FLAG_SKIP_ANYCAST
        | GAA_FLAG_SKIP_MULTICAST
        | GAA_FLAG_SKIP_FRIENDLY_NAME;
    let mut len: u32 = 0;
    let rc = unsafe {
        GetAdaptersAddresses(
            AF_UNSPEC as u32,
            flags,
            core::ptr::null(),
            core::ptr::null_mut(),
            &mut len,
        )
    };
    if rc != ERROR_BUFFER_OVERFLOW || len == 0 {
        return Vec::new();
    }
    let mut buf = vec![0u8; len as usize];
    let rc = unsafe {
        GetAdaptersAddresses(
            AF_UNSPEC as u32,
            flags,
            core::ptr::null(),
            buf.as_mut_ptr() as *mut IP_ADAPTER_ADDRESSES_LH,
            &mut len,
        )
    };
    if rc != 0 {
        return Vec::new();
    }
    let mut out = Vec::new();
    let mut adapter = buf.as_ptr() as *const IP_ADAPTER_ADDRESSES_LH;
    while !adapter.is_null() {
        let mut dns = unsafe { (*adapter).FirstDnsServerAddress };
        while !dns.is_null() {
            let entry = unsafe { &*dns };
            if !entry.Address.lpSockaddr.is_null() {
                if let Some(addr) = sockaddr_to_addr(entry.Address.lpSockaddr as *const u8) {
                    out.push(addr);
                }
            }
            dns = entry.Next;
        }
        adapter = unsafe { (*adapter).Next };
    }
    out
}

/// Read a `sockaddr_in`/`sockaddr_in6` out of a `SOCKET_ADDRESS`: the family
/// word, the BE port, then the address bytes. A zero port means the system
/// never set one — DNS lives on 53.
#[cfg(windows)]
fn sockaddr_to_addr(sa: *const u8) -> Option<SocketAddr> {
    use windows_sys::Win32::Networking::WinSock::{AF_INET, AF_INET6};
    let family = unsafe { core::ptr::read_unaligned(sa as *const u16) };
    let port = u16::from_be_bytes(unsafe { [*sa.add(2), *sa.add(3)] });
    let port = if port == 0 { 53 } else { port };
    match family {
        x if x == AF_INET => {
            let ip = IpAddr::from(unsafe { [*sa.add(4), *sa.add(5), *sa.add(6), *sa.add(7)] });
            Some(SocketAddr::new(ip, port))
        }
        x if x == AF_INET6 => {
            let mut bytes = [0u8; 16];
            unsafe {
                core::ptr::copy_nonoverlapping(sa.add(8), bytes.as_mut_ptr(), 16);
            }
            Some(SocketAddr::new(IpAddr::from(bytes), port))
        }
        _ => None,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn the_os_reports_resolvers_or_an_empty_list() {
        // The discovery itself cannot fail — it reports what the OS says,
        // even when that is nothing.
        let servers = system_dns_servers();
        eprintln!("system dns servers: {servers:?}");
        for addr in servers {
            assert_eq!(addr.port(), 53);
        }
    }

    #[test]
    fn the_network_path_reports_a_capability_tuple() {
        // `networkPath` is a read, not an opinion: the tuple is whatever the
        // OS reports, and `dns4` equals the IPv4-resolver count of `discover`.
        let path = network_path();
        eprintln!("network path: {path:?}");
        assert_eq!(path.dns4, discover().iter().filter(|a| a.is_ipv4()).count());
        #[cfg(windows)]
        if !path.name.is_empty() {
            // A gatewayed adapter names itself and carries a family claim.
            assert!(path.supports_ipv4 || path.supports_ipv6);
        }
    }

    #[cfg(not(windows))]
    #[test]
    fn resolv_conf_nameserver_rows() {
        let text = "# a comment\nnameserver 8.8.8.8\nnameserver\t2001:4860:4860::8888\n; nameserver 9.9.9.9\nnameserver fe80::1%eth0\nsearch example.test\nnameserver bogus\nnameserver 1.1.1.1 # trailing\n";
        let out = resolv_conf(text);
        assert_eq!(
            out,
            vec![
                "8.8.8.8:53".parse().unwrap(),
                "[2001:4860:4860::8888]:53".parse().unwrap(),
                "[fe80::1]:53".parse().unwrap(),
                "1.1.1.1:53".parse().unwrap(),
            ]
        );
        assert!(resolv_conf("").is_empty());
        assert!(resolv_conf("search x\noptions ndots:2").is_empty());
    }
}
