//! F2: TUN/收发包抽象 — one trait, three platform backends.
//!
//! The rest of the kernel only ever sees bare IPv4/IPv6 datagrams. Each
//! backend hides its own framing: Darwin's utun prefixes every datagram with a
//! 4-byte big-endian address family, Linux/Android tun devices get
//! `IFF_NO_PI` so they hand us the packet untouched.
//!
//! Delivery note: `recv` returns a slice into a buffer the device owns, so the
//! stack can hand it to the cipher/relay path without a copy (the F4 buffer
//! pool replaces the backing storage later, not this contract).

use std::io;
#[cfg(unix)]
use std::os::fd::RawFd;

#[cfg(windows)]
mod wintun;

/// Upper bound for one L3 datagram (largest possible IPv4/IPv6 packet).
pub const MAX_PACKET: usize = 65_535;

pub trait TunDevice: Send {
    /// Interface name the OS assigned ("utun4", "tun0").
    fn name(&self) -> &str;

    /// Receive one IP packet. The returned slice stays valid until the next
    /// call, so callers must finish with it before receiving again.
    fn recv(&mut self) -> io::Result<&[u8]>;

    /// Zero-copy receive: read the datagram straight into `dst` and return its
    /// length. This is the primitive the data path uses, so the kernel's bytes
    /// land in the destination buffer (a pool block) with no bounce copy.
    /// The default falls back to `recv` + copy for devices that cannot.
    fn recv_into(&mut self, dst: &mut [u8]) -> io::Result<usize> {
        let pkt = self.recv()?;
        let n = pkt.len().min(dst.len());
        dst[..n].copy_from_slice(&pkt[..n]);
        Ok(n)
    }

    /// Send one IP packet.
    fn send(&mut self, pkt: &[u8]) -> io::Result<()>;

    /// Descriptor for the event loop (F6); `None` for in-memory devices.
    #[cfg(unix)]
    fn raw_fd(&self) -> Option<RawFd> {
        None
    }

    /// Wintun exposes an event HANDLE, distinct from a Winsock SOCKET.
    #[cfg(windows)]
    fn read_event(&self) -> Option<std::os::windows::io::RawHandle> {
        None
    }

    /// Switch between blocking and pollable operation.
    fn set_nonblocking(&mut self, on: bool) -> io::Result<()> {
        let _ = on;
        Ok(())
    }
}

/// Map an IP packet's version nibble to the address family utun expects.
/// Shared by the Darwin path so the logic is testable without a device.
#[cfg(any(target_os = "macos", target_os = "ios"))]
fn af_for(pkt: &[u8]) -> io::Result<u32> {
    match pkt.first().map(|b| b >> 4) {
        Some(4) => Ok(libc::AF_INET as u32),
        Some(6) => Ok(libc::AF_INET6 as u32),
        _ => Err(io::Error::new(
            io::ErrorKind::InvalidInput,
            "not an IPv4/IPv6 packet",
        )),
    }
}

/// Validate the address-family word utun prefixes each datagram with.
#[cfg(any(target_os = "macos", target_os = "ios"))]
fn check_af(af: u32) -> io::Result<()> {
    if af == libc::AF_INET as u32 || af == libc::AF_INET6 as u32 {
        Ok(())
    } else {
        Err(io::Error::new(
            io::ErrorKind::InvalidData,
            format!("unexpected address family {af}"),
        ))
    }
}

/// Open a TUN device. `unit` 0 lets the OS pick the next free interface.
#[cfg(any(target_os = "macos", target_os = "ios"))]
pub fn open(unit: u32) -> io::Result<Box<dyn TunDevice>> {
    Ok(Box::new(utun::Utun::open(unit)?))
}

/// Adopt a descriptor the host app already owns (Android `VpnService`,
/// iOS `NEPacketTunnelProvider`).
#[cfg(any(target_os = "macos", target_os = "ios"))]
pub fn from_fd(fd: RawFd, name: String) -> Box<dyn TunDevice> {
    Box::new(utun::Utun::from_fd(fd, name))
}

#[cfg(any(target_os = "linux", target_os = "android"))]
pub fn open(unit: u32) -> io::Result<Box<dyn TunDevice>> {
    Ok(Box::new(linux::Tun::open(unit)?))
}

#[cfg(any(target_os = "linux", target_os = "android"))]
pub fn from_fd(fd: RawFd, name: String) -> Box<dyn TunDevice> {
    Box::new(linux::Tun::from_fd(fd, name))
}

#[cfg(windows)]
pub fn open(unit: u32) -> io::Result<Box<dyn TunDevice>> {
    Ok(Box::new(wintun::Wintun::open(unit)?))
}

#[cfg(not(any(
    windows,
    target_os = "macos",
    target_os = "ios",
    target_os = "linux",
    target_os = "android"
)))]
pub fn open(_unit: u32) -> io::Result<Box<dyn TunDevice>> {
    Err(io::Error::new(
        io::ErrorKind::Unsupported,
        "no TUN backend for this platform",
    ))
}

/// A boxed device is still a device: the platform is chosen at runtime, so the
/// caller has a `Box<dyn TunDevice>` to hand to the stack.
impl TunDevice for Box<dyn TunDevice> {
    fn name(&self) -> &str {
        (**self).name()
    }
    fn recv(&mut self) -> io::Result<&[u8]> {
        (**self).recv()
    }
    fn recv_into(&mut self, dst: &mut [u8]) -> io::Result<usize> {
        (**self).recv_into(dst)
    }
    fn send(&mut self, pkt: &[u8]) -> io::Result<()> {
        (**self).send(pkt)
    }
    #[cfg(unix)]
    fn raw_fd(&self) -> Option<RawFd> {
        (**self).raw_fd()
    }
    #[cfg(windows)]
    fn read_event(&self) -> Option<std::os::windows::io::RawHandle> {
        (**self).read_event()
    }
    fn set_nonblocking(&mut self, on: bool) -> io::Result<()> {
        (**self).set_nonblocking(on)
    }
}

/// Darwin utun: a PF_SYSTEM control socket bound to `com.apple.net.utun_control`.
#[cfg(any(target_os = "macos", target_os = "ios"))]
mod utun {
    use super::{af_for, check_af, set_nonblocking, TunDevice, MAX_PACKET};
    use std::ffi::CStr;
    use std::io;
    use std::os::fd::RawFd;

    const UTUN_CONTROL_NAME: &[u8] = b"com.apple.net.utun_control";
    /// `SYSPROTO_CONTROL` option that reports the connected interface name.
    const UTUN_OPT_IFNAME: libc::c_int = 2;

    pub struct Utun {
        fd: RawFd,
        name: String,
        rx: Vec<u8>,
    }

    impl Utun {
        pub fn open(unit: u32) -> io::Result<Utun> {
            unsafe {
                let fd = libc::socket(libc::PF_SYSTEM, libc::SOCK_DGRAM, libc::SYSPROTO_CONTROL);
                if fd < 0 {
                    return Err(io::Error::last_os_error());
                }
                match Self::bind(fd, unit) {
                    Ok(name) => Ok(Utun {
                        fd,
                        name,
                        rx: Vec::new(),
                    }),
                    Err(e) => {
                        libc::close(fd);
                        Err(e)
                    }
                }
            }
        }

        pub fn from_fd(fd: RawFd, name: String) -> Utun {
            Utun {
                fd,
                name,
                rx: Vec::new(),
            }
        }

        /// Resolve the control id, connect (this is the step that needs root)
        /// and read back the interface name the kernel assigned.
        unsafe fn bind(fd: RawFd, unit: u32) -> io::Result<String> {
            let mut info: libc::ctl_info = std::mem::zeroed();
            for (i, b) in UTUN_CONTROL_NAME.iter().enumerate() {
                info.ctl_name[i] = *b as libc::c_char;
            }
            if libc::ioctl(fd, libc::CTLIOCGINFO, &mut info) < 0 {
                return Err(io::Error::last_os_error());
            }
            let mut sa: libc::sockaddr_ctl = std::mem::zeroed();
            sa.sc_len = std::mem::size_of::<libc::sockaddr_ctl>() as u8;
            sa.sc_family = libc::AF_SYSTEM as u8;
            sa.ss_sysaddr = libc::AF_SYS_CONTROL as u16;
            sa.sc_id = info.ctl_id;
            sa.sc_unit = unit;
            let len = std::mem::size_of::<libc::sockaddr_ctl>() as libc::socklen_t;
            if libc::connect(fd, &sa as *const _ as *const libc::sockaddr, len) < 0 {
                return Err(io::Error::last_os_error());
            }
            let mut name = [0i8; 64];
            let mut n = name.len() as libc::socklen_t;
            if libc::getsockopt(
                fd,
                libc::SYSPROTO_CONTROL,
                UTUN_OPT_IFNAME,
                name.as_mut_ptr() as *mut libc::c_void,
                &mut n,
            ) < 0
            {
                return Err(io::Error::last_os_error());
            }
            Ok(CStr::from_ptr(name.as_ptr()).to_string_lossy().into_owned())
        }
    }

    impl TunDevice for Utun {
        fn name(&self) -> &str {
            &self.name
        }

        fn recv(&mut self) -> io::Result<&[u8]> {
            if self.rx.len() < MAX_PACKET + 4 {
                self.rx.resize(MAX_PACKET + 4, 0);
            }
            let n = unsafe {
                libc::read(
                    self.fd,
                    self.rx.as_mut_ptr() as *mut libc::c_void,
                    self.rx.len(),
                )
            };
            if n < 0 {
                return Err(io::Error::last_os_error());
            }
            let n = n as usize;
            if n < 4 {
                return Err(io::Error::new(
                    io::ErrorKind::InvalidData,
                    "short utun frame",
                ));
            }
            check_af(u32::from_be_bytes([
                self.rx[0], self.rx[1], self.rx[2], self.rx[3],
            ]))?;
            Ok(&self.rx[4..n])
        }

        fn send(&mut self, pkt: &[u8]) -> io::Result<()> {
            let hdr = af_for(pkt)?.to_be_bytes();
            // writev keeps the family word and payload in one datagram
            // without copying the packet into a scratch buffer.
            let mut iov = [
                libc::iovec {
                    iov_base: hdr.as_ptr() as *mut libc::c_void,
                    iov_len: hdr.len(),
                },
                libc::iovec {
                    iov_base: pkt.as_ptr() as *mut libc::c_void,
                    iov_len: pkt.len(),
                },
            ];
            let n = unsafe { libc::writev(self.fd, iov.as_mut_ptr(), 2) };
            if n < 0 {
                return Err(io::Error::last_os_error());
            }
            Ok(())
        }

        /// Readv splits the family word from the datagram, so the packet is
        /// delivered straight into `dst` with no intermediate buffer.
        fn recv_into(&mut self, dst: &mut [u8]) -> io::Result<usize> {
            let mut hdr = [0u8; 4];
            let mut iov = [
                libc::iovec {
                    iov_base: hdr.as_mut_ptr() as *mut libc::c_void,
                    iov_len: hdr.len(),
                },
                libc::iovec {
                    iov_base: dst.as_mut_ptr() as *mut libc::c_void,
                    iov_len: dst.len(),
                },
            ];
            let n = unsafe { libc::readv(self.fd, iov.as_mut_ptr(), 2) };
            if n < 0 {
                return Err(io::Error::last_os_error());
            }
            let n = n as usize;
            if n < 4 {
                return Err(io::Error::new(
                    io::ErrorKind::InvalidData,
                    "short utun frame",
                ));
            }
            check_af(u32::from_be_bytes(hdr))?;
            Ok(n - 4)
        }

        fn raw_fd(&self) -> Option<RawFd> {
            Some(self.fd)
        }

        fn set_nonblocking(&mut self, on: bool) -> io::Result<()> {
            set_nonblocking(self.fd, on)
        }
    }
}

/// Linux/Android tun via `/dev/net/tun`, plus adoption of a VpnService fd.
#[cfg(any(target_os = "linux", target_os = "android"))]
mod linux {
    use super::{set_nonblocking, TunDevice, MAX_PACKET};
    use std::ffi::CString;
    use std::io;
    use std::os::fd::RawFd;

    pub struct Tun {
        fd: RawFd,
        name: String,
        rx: Vec<u8>,
    }

    impl Tun {
        pub fn open(unit: u32) -> io::Result<Tun> {
            let path = CString::new("/dev/net/tun").unwrap();
            let fd = unsafe { libc::open(path.as_ptr(), libc::O_RDWR | libc::O_CLOEXEC) };
            if fd < 0 {
                return Err(io::Error::last_os_error());
            }
            let name = format!("tun{unit}");
            match Self::attach(fd, &name) {
                Ok(()) => Ok(Tun {
                    fd,
                    name,
                    rx: Vec::new(),
                }),
                Err(e) => {
                    unsafe { libc::close(fd) };
                    Err(e)
                }
            }
        }

        pub fn from_fd(fd: RawFd, name: String) -> Tun {
            Tun {
                fd,
                name,
                rx: Vec::new(),
            }
        }

        /// `struct ifreq` is a 16-byte name followed by a union whose first
        /// member is the short flags field, so the layout is fixed on both
        /// 32- and 64-bit targets and we can avoid the libc union dance.
        fn attach(fd: RawFd, name: &str) -> io::Result<()> {
            let mut ifr = [0u8; 40];
            let nb = name.as_bytes();
            if nb.len() >= 16 {
                return Err(io::Error::new(
                    io::ErrorKind::InvalidInput,
                    "interface name too long",
                ));
            }
            ifr[..nb.len()].copy_from_slice(nb);
            let flags: u16 = (libc::IFF_TUN | libc::IFF_NO_PI) as u16;
            ifr[16..18].copy_from_slice(&flags.to_ne_bytes());
            // libc::Ioctl is c_ulong on gnu but c_int on musl — the alias
            // keeps both targets compiling.
            if unsafe { libc::ioctl(fd, libc::TUNSETIFF as libc::Ioctl, ifr.as_mut_ptr()) } < 0 {
                return Err(io::Error::last_os_error());
            }
            Ok(())
        }
    }

    impl TunDevice for Tun {
        fn name(&self) -> &str {
            &self.name
        }

        fn recv(&mut self) -> io::Result<&[u8]> {
            if self.rx.len() < MAX_PACKET {
                self.rx.resize(MAX_PACKET, 0);
            }
            let n = unsafe {
                libc::read(
                    self.fd,
                    self.rx.as_mut_ptr() as *mut libc::c_void,
                    self.rx.len(),
                )
            };
            if n < 0 {
                return Err(io::Error::last_os_error());
            }
            Ok(&self.rx[..n as usize])
        }

        fn send(&mut self, pkt: &[u8]) -> io::Result<()> {
            let n = unsafe { libc::write(self.fd, pkt.as_ptr() as *const libc::c_void, pkt.len()) };
            if n < 0 {
                return Err(io::Error::last_os_error());
            }
            Ok(())
        }

        /// No framing to strip with `IFF_NO_PI`, so the kernel writes the
        /// datagram straight into the caller's block.
        fn recv_into(&mut self, dst: &mut [u8]) -> io::Result<usize> {
            let n =
                unsafe { libc::read(self.fd, dst.as_mut_ptr() as *mut libc::c_void, dst.len()) };
            if n < 0 {
                return Err(io::Error::last_os_error());
            }
            Ok(n as usize)
        }

        fn raw_fd(&self) -> Option<RawFd> {
            Some(self.fd)
        }

        fn set_nonblocking(&mut self, on: bool) -> io::Result<()> {
            set_nonblocking(self.fd, on)
        }
    }
}

#[cfg(unix)]
fn set_nonblocking(fd: RawFd, on: bool) -> io::Result<()> {
    unsafe {
        let flags = libc::fcntl(fd, libc::F_GETFL);
        if flags < 0 {
            return Err(io::Error::last_os_error());
        }
        let want = if on {
            flags | libc::O_NONBLOCK
        } else {
            flags & !libc::O_NONBLOCK
        };
        if libc::fcntl(fd, libc::F_SETFL, want) < 0 {
            return Err(io::Error::last_os_error());
        }
    }
    Ok(())
}

/// In-memory TUN pair. One end is the kernel side, the other is the stack:
/// a packet sent on one arrives on the other. Lets the userspace TCP/IP work
/// (F3/F5) and the whole data path be tested without root or a real link.
pub mod loopback {
    use super::TunDevice;
    use std::collections::VecDeque;
    use std::io;
    use std::sync::{Arc, Condvar, Mutex};

    /// Depth of each direction. Bounded so a stalled peer shows up as
    /// backpressure instead of unbounded growth.
    const QUEUE_CAP: usize = 1024;

    struct Chan {
        q: Mutex<VecDeque<Vec<u8>>>,
        cv: Condvar,
    }

    pub struct Endpoint {
        name: String,
        out: Arc<Chan>,
        inp: Arc<Chan>,
        nonblocking: bool,
        buf: Vec<u8>,
    }

    /// Two connected endpoints: `a.send` is seen by `b.recv` and vice versa.
    pub fn pair() -> (Endpoint, Endpoint) {
        let a2b = Arc::new(Chan {
            q: Mutex::new(VecDeque::new()),
            cv: Condvar::new(),
        });
        let b2a = Arc::new(Chan {
            q: Mutex::new(VecDeque::new()),
            cv: Condvar::new(),
        });
        let a = Endpoint {
            name: "lo0a".into(),
            out: Arc::clone(&a2b),
            inp: Arc::clone(&b2a),
            nonblocking: false,
            buf: Vec::new(),
        };
        let b = Endpoint {
            name: "lo0b".into(),
            out: b2a,
            inp: a2b,
            nonblocking: false,
            buf: Vec::new(),
        };
        (a, b)
    }

    impl Endpoint {
        /// Pop the next queued packet, blocking unless non-blocking.
        ///
        /// The "nothing queued" error is built from a plain kind: an
        /// `io::Error` carrying a message heap-allocates, and this sits on the
        /// per-poll path where F4 requires zero allocation.
        fn take(&mut self) -> io::Result<Vec<u8>> {
            let mut q = self.inp.q.lock().unwrap();
            while q.is_empty() {
                if self.nonblocking {
                    return Err(io::ErrorKind::WouldBlock.into());
                }
                q = self.inp.cv.wait(q).unwrap();
            }
            Ok(q.pop_front().expect("non-empty"))
        }
    }

    impl TunDevice for Endpoint {
        fn name(&self) -> &str {
            &self.name
        }

        fn recv(&mut self) -> io::Result<&[u8]> {
            let pkt = self.take()?;
            self.buf = pkt;
            Ok(&self.buf)
        }

        /// The packet was queued as owned storage, so this direction has to
        /// copy; an in-memory device cannot hand out mapped kernel memory.
        fn recv_into(&mut self, dst: &mut [u8]) -> io::Result<usize> {
            let pkt = self.take()?;
            let n = pkt.len().min(dst.len());
            dst[..n].copy_from_slice(&pkt[..n]);
            Ok(n)
        }

        fn send(&mut self, pkt: &[u8]) -> io::Result<()> {
            let mut q = self.out.q.lock().unwrap();
            if q.len() >= QUEUE_CAP {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            q.push_back(pkt.to_vec());
            self.out.cv.notify_one();
            Ok(())
        }

        fn set_nonblocking(&mut self, on: bool) -> io::Result<()> {
            self.nonblocking = on;
            Ok(())
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// A minimal IPv4 header start + payload; only the version nibble and
    /// length matter to the framing code.
    fn v4(min_len: usize) -> Vec<u8> {
        let mut p = vec![0u8; min_len];
        p[0] = 0x45;
        p[9] = 6;
        p
    }

    #[test]
    fn loopback_pair_carries_packets_both_ways() {
        let (mut a, mut b) = loopback::pair();
        let pkt = v4(28);
        a.send(&pkt).unwrap();
        assert_eq!(b.recv().unwrap(), &pkt[..]);
        b.send(b"hello").unwrap();
        assert_eq!(a.recv().unwrap(), b"hello");
    }

    #[test]
    fn loopback_nonblocking_reports_empty() {
        let (mut a, _b) = loopback::pair();
        a.set_nonblocking(true).unwrap();
        let e = a.recv().unwrap_err();
        assert_eq!(e.kind(), io::ErrorKind::WouldBlock);
    }

    #[cfg(any(target_os = "macos", target_os = "ios"))]
    #[test]
    fn af_word_matches_ip_version() {
        assert_eq!(af_for(&v4(20)).unwrap(), libc::AF_INET as u32);
        let mut v6 = vec![0u8; 40];
        v6[0] = 0x60;
        assert_eq!(af_for(&v6).unwrap(), libc::AF_INET6 as u32);
        assert!(af_for(&[0x00]).is_err());
        assert!(af_for(&[]).is_err());
    }

    /// Opening utun needs root: `connect` on the control socket returns EPERM
    /// for an unprivileged process, which proves socket() + CTLIOCGINFO
    /// resolved the control (a bad request/struct would fail earlier with a
    /// different errno). Run as root and this asserts the real device instead.
    #[cfg(any(target_os = "macos", target_os = "ios"))]
    #[test]
    fn utun_open_reports_permission_without_root() {
        if unsafe { libc::geteuid() } == 0 {
            let dev = open(0).expect("root should be able to create a utun");
            assert!(dev.name().starts_with("utun"), "got {}", dev.name());
            return;
        }
        match open(0) {
            Ok(dev) => panic!("created {} without root?", dev.name()),
            Err(e) => assert_eq!(
                e.kind(),
                io::ErrorKind::PermissionDenied,
                "expected EPERM from connect, got {e}"
            ),
        }
    }
}
