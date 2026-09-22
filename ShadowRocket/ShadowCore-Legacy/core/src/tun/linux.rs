/// Linux/Android tun via `/dev/net/tun`, plus adoption of a VpnService fd.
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
        if unsafe { libc::ioctl(fd, libc::TUNSETIFF as libc::c_ulong, ifr.as_mut_ptr()) } < 0 {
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
        let n = unsafe { libc::read(self.fd, dst.as_mut_ptr() as *mut libc::c_void, dst.len()) };
        if n < 0 {
            return Err(io::Error::last_os_error());
        }
        Ok(n as usize)
    }

    fn handle(&self) -> Option<super::Handle> {
        Some(self.fd)
    }

    fn set_nonblocking(&mut self, on: bool) -> io::Result<()> {
        set_nonblocking(self.fd, on)
    }
}
