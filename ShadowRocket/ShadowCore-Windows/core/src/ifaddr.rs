//! Interface plumbing over iphlpapi: address assignment, routes, and the
//! physical default gateway.
//!
//! This replaced the `netsh`/`powershell` subprocess path after the first W3
//! admin-leg rerun: under elevation every netsh call failed and not a single
//! byte of its output reached the captured logs, so the failure was
//! undiagnosable (and `netsh ... set address` even exits 0 on some failures,
//! making `status().success()` useless). These calls return real Win32 error
//! codes, parse nothing, and spawn nothing - fewer instructions and a
//! diagnosable failure.
#![cfg(windows)]

use std::ffi::OsStr;
use std::io;
use std::net::{Ipv4Addr, Ipv6Addr};
use std::os::windows::ffi::OsStrExt;
use std::time::{Duration, Instant};

use windows_sys::Win32::Foundation::{ERROR_ACCESS_DENIED, ERROR_OBJECT_ALREADY_EXISTS};
use windows_sys::Win32::NetworkManagement::IpHelper::{
    ConvertInterfaceAliasToLuid, CreateIpForwardEntry2, CreateUnicastIpAddressEntry, GetBestRoute2,
    GetUnicastIpAddressEntry, InitializeIpForwardEntry, InitializeUnicastIpAddressEntry,
    MIB_IPFORWARD_ROW2, MIB_UNICASTIPADDRESS_ROW,
};

use windows_sys::Win32::NetworkManagement::Ndis::NET_LUID_LH;
use windows_sys::Win32::Networking::WinSock::{
    IpDadStatePreferred, IpPrefixOriginManual, IpSuffixOriginManual, AF_INET, AF_INET6,
    MIB_IPPROTO_NETMGMT, SOCKADDR_INET,
};

/// A fresh Wintun adapter takes a moment to register with the network stack;
/// alias lookup and address creation can legitimately fail while it settles.
/// Retry everything that is not clearly permanent until this deadline.
const SETTLE: Duration = Duration::from_secs(15);
const STEP: Duration = Duration::from_millis(250);

fn werr(rc: u32) -> io::Error {
    io::Error::from_raw_os_error(rc as i32)
}

/// `ERROR_ACCESS_DENIED` can only get worse by retrying; anything else while
/// the interface is still appearing gets another try.
fn retryable(rc: u32) -> bool {
    rc != ERROR_ACCESS_DENIED
}

fn sockaddr_v4(a: Ipv4Addr) -> SOCKADDR_INET {
    let mut s = SOCKADDR_INET::default();
    s.Ipv4.sin_family = AF_INET;
    s.Ipv4.sin_addr.S_un.S_addr = u32::from_le_bytes(a.octets());
    s
}

fn sockaddr_v6(a: Ipv6Addr) -> SOCKADDR_INET {
    let mut s = SOCKADDR_INET::default();
    s.Ipv6.sin6_family = AF_INET6;
    s.Ipv6.sin6_addr.u.Byte = a.octets();
    s
}

/// Interface alias -> LUID, waiting through the adapter's registration gap.
fn luid_for(ifname: &str) -> io::Result<NET_LUID_LH> {
    let alias: Vec<u16> = OsStr::new(ifname).encode_wide().chain(Some(0)).collect();
    let deadline = Instant::now() + SETTLE;
    let mut luid = NET_LUID_LH::default();
    loop {
        let rc = unsafe { ConvertInterfaceAliasToLuid(alias.as_ptr(), &mut luid) };
        if rc == 0 {
            return Ok(luid);
        }
        if !retryable(rc) || Instant::now() >= deadline {
            return Err(werr(rc));
        }
        std::thread::sleep(STEP);
    }
}

fn unicast_row(luid: NET_LUID_LH, addr: SOCKADDR_INET, prefix: u8) -> MIB_UNICASTIPADDRESS_ROW {
    let mut row = MIB_UNICASTIPADDRESS_ROW::default();
    unsafe { InitializeUnicastIpAddressEntry(&mut row) };
    row.InterfaceLuid = luid;
    row.Address = addr;
    row.OnLinkPrefixLength = prefix;
    row.PrefixOrigin = IpPrefixOriginManual;
    row.SuffixOrigin = IpSuffixOriginManual;
    row.ValidLifetime = u32::MAX;
    row.PreferredLifetime = u32::MAX;
    // Preferred DAD state skips the duplicate-address wait - right for a
    // point-to-point tunnel address nobody else can claim.
    row.DadState = IpDadStatePreferred;
    row
}

/// Create then confirm. The old netsh path proved an "Ok." does not mean the
/// address actually landed, so the entry is re-queried until it reads back.
fn create_verified(row: &MIB_UNICASTIPADDRESS_ROW) -> io::Result<()> {
    let deadline = Instant::now() + SETTLE;
    loop {
        let mut rc = unsafe { CreateUnicastIpAddressEntry(row) };
        if rc == 0 || rc == ERROR_OBJECT_ALREADY_EXISTS {
            let mut probe = *row;
            rc = unsafe { GetUnicastIpAddressEntry(&mut probe) };
            if rc == 0 {
                return Ok(());
            }
        }
        if !retryable(rc) || Instant::now() >= deadline {
            return Err(werr(rc));
        }
        std::thread::sleep(STEP);
    }
}

/// Static IPv4 address + on-link prefix on a named interface.
pub fn set_v4_addr(ifname: &str, addr: Ipv4Addr, prefix: u8) -> io::Result<()> {
    let luid = luid_for(ifname)?;
    create_verified(&unicast_row(luid, sockaddr_v4(addr), prefix))
}

/// Static IPv6 address; the prefix is on-link like the v4 path.
pub fn add_v6_addr(ifname: &str, addr: Ipv6Addr, prefix: u8) -> io::Result<()> {
    let luid = luid_for(ifname)?;
    create_verified(&unicast_row(luid, sockaddr_v6(addr), prefix))
}

/// One forwarding row on the interface. `via` is the next hop; `None` means
/// on-link, which is how a point-to-point tunnel receives its routes.
/// Routes added this way are active-store only - nothing persists past the
/// adapter, matching the retired `netsh ... store=active` commands.
pub fn add_route(
    ifname: &str,
    dest: std::net::IpAddr,
    prefix: u8,
    via: Option<Ipv4Addr>,
) -> io::Result<()> {
    let luid = luid_for(ifname)?;
    let mut row = MIB_IPFORWARD_ROW2::default();
    unsafe { InitializeIpForwardEntry(&mut row) };
    row.InterfaceLuid = luid;
    row.DestinationPrefix.Prefix = match dest {
        std::net::IpAddr::V4(a) => sockaddr_v4(a),
        std::net::IpAddr::V6(a) => sockaddr_v6(a),
    };
    row.DestinationPrefix.PrefixLength = prefix;
    row.NextHop = via.map(sockaddr_v4).unwrap_or_default();
    row.Protocol = MIB_IPPROTO_NETMGMT;
    row.ValidLifetime = u32::MAX;
    row.PreferredLifetime = u32::MAX;
    let deadline = Instant::now() + SETTLE;
    loop {
        let rc = unsafe { CreateIpForwardEntry2(&row) };
        if rc == 0 || rc == ERROR_OBJECT_ALREADY_EXISTS {
            return Ok(());
        }
        if !retryable(rc) || Instant::now() >= deadline {
            return Err(werr(rc));
        }
        std::thread::sleep(STEP);
    }
}

/// The physical default gateway - the next hop of the best route to an
/// arbitrary off-link destination, resolved entirely inside the kernel's
/// route table (no traffic is generated). Replaces the powershell
/// `Get-NetRoute 0.0.0.0/0` probe.
pub fn default_v4_gateway() -> Option<Ipv4Addr> {
    // Any globally reachable destination answers "which next hop owns the
    // default path"; the choice only needs to not be tunnel-assigned.
    let probe = sockaddr_v4(Ipv4Addr::new(192, 0, 2, 1)); // TEST-NET-1
    let mut row = MIB_IPFORWARD_ROW2::default();
    let mut src = SOCKADDR_INET::default();
    let rc = unsafe {
        GetBestRoute2(
            std::ptr::null(),
            0,
            std::ptr::null(),
            &probe,
            0,
            &mut row,
            &mut src,
        )
    };
    if rc != 0 {
        return None;
    }
    if unsafe { row.NextHop.si_family } != AF_INET {
        return None;
    }
    let raw = unsafe { row.NextHop.Ipv4.sin_addr.S_un.S_addr };
    let gw = Ipv4Addr::from(raw.to_le_bytes());
    if gw.is_unspecified() {
        None
    } else {
        Some(gw)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// Read-only, needs no elevation: the default route's next hop must
    /// resolve on any machine that can reach the network.
    #[test]
    fn default_gateway_resolves_offline() {
        let gw = default_v4_gateway().expect("no default route on this host");
        assert!(!gw.is_unspecified() && !gw.is_loopback(), "gw {gw}");
    }

    /// Alias -> LUID is also a plain lookup; the loopback pseudo-interface
    /// is present on every Windows build and needs no privileges.
    #[test]
    fn loopback_alias_resolves_a_luid() {
        let luid = luid_for("Loopback Pseudo-Interface 1").expect("loopback alias must resolve");
        assert_ne!(unsafe { luid.Value }, 0);
    }
}
