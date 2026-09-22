/// Darwin utun: a PF_SYSTEM control socket bound to `com.apple.net.utun_control`.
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

    fn handle(&self) -> Option<super::Handle> {
        Some(self.fd)
    }

    fn set_nonblocking(&mut self, on: bool) -> io::Result<()> {
        set_nonblocking(self.fd, on)
    }
}
