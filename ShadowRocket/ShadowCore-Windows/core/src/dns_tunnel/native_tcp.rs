//! Nonblocking DNS/TCP framing. A channel retains partial input across queries.

use crate::poller::{self, PollFd, POLLIN, POLLOUT};
use std::collections::VecDeque;
use std::io::{self, IoSlice, Read, Write};
use std::net::{SocketAddr, TcpStream};
use std::sync::Arc;
use std::time::Instant;

struct PendingWrite {
    wire: Arc<[u8]>,
    offset: usize,
}

#[derive(Default)]
struct Frame {
    header: [u8; 2],
    header_used: usize,
    body: Vec<u8>,
    body_used: usize,
}

impl Frame {
    fn read(&mut self, sock: &mut TcpStream) -> io::Result<Option<Vec<u8>>> {
        while self.header_used < 2 {
            match sock.read(&mut self.header[self.header_used..]) {
                Ok(0) => return Err(io::ErrorKind::UnexpectedEof.into()),
                Ok(n) => self.header_used += n,
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => return Ok(None),
                Err(e) if e.kind() == io::ErrorKind::Interrupted => continue,
                Err(e) => return Err(e),
            }
        }
        let size = u16::from_be_bytes(self.header) as usize;
        if self.body.is_empty() && size != 0 {
            self.body.resize(size, 0);
        }
        while self.body_used < size {
            match sock.read(&mut self.body[self.body_used..]) {
                Ok(0) => return Err(io::ErrorKind::UnexpectedEof.into()),
                Ok(n) => self.body_used += n,
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => return Ok(None),
                Err(e) if e.kind() == io::ErrorKind::Interrupted => continue,
                Err(e) => return Err(e),
            }
        }
        self.header_used = 0;
        self.body_used = 0;
        Ok(Some(std::mem::take(&mut self.body)))
    }
}

pub(super) struct TcpChannel {
    sock: TcpStream,
    connecting: bool,
    writes: VecDeque<PendingWrite>,
    frame: Frame,
}

impl TcpChannel {
    pub(super) fn from_stream(sock: TcpStream) -> io::Result<Self> {
        sock.set_nonblocking(true)?;
        Ok(Self {
            sock,
            connecting: false,
            writes: VecDeque::new(),
            frame: Frame::default(),
        })
    }

    pub(super) fn connect(addr: SocketAddr) -> io::Result<Self> {
        let (sock, connecting) = connect_nonblocking(addr)?;
        Ok(Self {
            sock,
            connecting,
            writes: VecDeque::new(),
            frame: Frame::default(),
        })
    }

    pub(super) fn socket(&self) -> poller::Socket {
        poller::socket(&self.sock)
    }

    pub(super) fn wants_write(&self) -> bool {
        self.connecting || !self.writes.is_empty()
    }

    pub(super) fn is_connecting(&self) -> bool {
        self.connecting
    }

    pub(super) fn queue(&mut self, wire: Arc<[u8]>) -> io::Result<()> {
        if wire.len() > u16::MAX as usize {
            return Err(io::Error::new(
                io::ErrorKind::InvalidInput,
                "DNS frame exceeds u16",
            ));
        }
        self.writes.push_back(PendingWrite { wire, offset: 0 });
        Ok(())
    }

    /// An unsent frame can be withdrawn. A partial write must retire the
    /// channel: removing just its tail would corrupt the next DNS frame.
    pub(super) fn cancel_writes(&mut self) -> bool {
        let reusable = !self.connecting && self.writes.front().is_none_or(|w| w.offset == 0);
        self.writes.clear();
        reusable
    }

    pub(super) fn flush(&mut self, ready: bool) -> io::Result<()> {
        if self.connecting {
            if !ready {
                return Ok(());
            }
            if let Some(error) = self.sock.take_error()? {
                return Err(error);
            }
            // SO_ERROR is zero even before a connection completed. Only a
            // readiness event plus an actual peer permits queued writes.
            self.sock.peer_addr()?;
            self.connecting = false;
        }
        while let Some(write) = self.writes.front_mut() {
            let prefix = (write.wire.len() as u16).to_be_bytes();
            let n = if write.offset < 2 {
                self.sock.write_vectored(&[
                    IoSlice::new(&prefix[write.offset..]),
                    IoSlice::new(&write.wire),
                ])
            } else {
                self.sock.write(&write.wire[write.offset - 2..])
            };
            match n {
                Ok(0) => return Err(io::ErrorKind::WriteZero.into()),
                Ok(n) => write.offset += n,
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => return Ok(()),
                Err(e) if e.kind() == io::ErrorKind::Interrupted => continue,
                Err(e) => return Err(e),
            }
            if write.offset == write.wire.len() + 2 {
                self.writes.pop_front();
            }
        }
        Ok(())
    }

    pub(super) fn read(&mut self) -> io::Result<Option<Vec<u8>>> {
        if self.connecting {
            return Ok(None);
        }
        self.frame.read(&mut self.sock)
    }

    /// Compatibility entry for callers outside the native fanout. Uses the
    /// same frame owner so a late/partial losing response cannot desync it.
    pub(super) fn exchange(&mut self, query: &[u8], deadline: Instant) -> io::Result<Vec<u8>> {
        self.queue(Arc::from(query))?;
        let result = (|| loop {
            if Instant::now() >= deadline {
                return Err(io::ErrorKind::TimedOut.into());
            }
            self.flush(false)?;
            for _ in 0..32 {
                let Some(answer) = self.read()? else {
                    break;
                };
                if answer.len() >= 2 && answer[..2] == query[..2] {
                    return Ok(answer);
                }
            }
            let left = deadline.saturating_duration_since(Instant::now());
            if left.is_zero() {
                return Err(io::ErrorKind::TimedOut.into());
            }
            let mut fds = [PollFd::new(
                self.socket(),
                POLLIN | if self.wants_write() { POLLOUT } else { 0 },
            )];
            poller::poll(&mut fds, wait_ms(deadline))?;
            self.flush(fds[0].revents != 0)?;
        })();
        if result.is_err() && !self.cancel_writes() {
            let _ = self.sock.shutdown(std::net::Shutdown::Both);
        }
        result
    }
}

pub(super) fn wait_ms(deadline: Instant) -> i32 {
    let left = deadline.saturating_duration_since(Instant::now());
    // Ceiling avoids a sub-millisecond deadline turning into a busy poll.
    left.as_millis()
        .saturating_add(u128::from(left.subsec_nanos() % 1_000_000 != 0))
        .min(i32::MAX as u128) as i32
}

#[cfg(windows)]
fn connect_nonblocking(addr: SocketAddr) -> io::Result<(TcpStream, bool)> {
    use std::os::windows::io::{FromRawSocket, RawSocket};
    use std::sync::OnceLock;
    use windows_sys::Win32::Networking::WinSock::*;
    static STARTED: OnceLock<i32> = OnceLock::new();
    let started = *STARTED.get_or_init(|| unsafe {
        let mut data = std::mem::zeroed();
        WSAStartup(0x0202, &mut data)
    });
    if started != 0 {
        return Err(io::Error::from_raw_os_error(started));
    }
    let fd = unsafe {
        WSASocketW(
            if addr.is_ipv4() { AF_INET } else { AF_INET6 } as i32,
            SOCK_STREAM,
            IPPROTO_TCP,
            std::ptr::null(),
            0,
            WSA_FLAG_OVERLAPPED | WSA_FLAG_NO_HANDLE_INHERIT,
        )
    };
    if fd == INVALID_SOCKET {
        return Err(io::Error::from_raw_os_error(unsafe { WSAGetLastError() }));
    }
    // Take sole ownership before any fallible operation, including connect.
    let sock = unsafe { TcpStream::from_raw_socket(fd as RawSocket) };
    sock.set_nonblocking(true)?;
    let mut storage = SOCKADDR_STORAGE::default();
    let len = unsafe {
        match addr {
            SocketAddr::V4(v4) => {
                let sin = &mut *std::ptr::addr_of_mut!(storage).cast::<SOCKADDR_IN>();
                sin.sin_family = AF_INET;
                sin.sin_port = v4.port().to_be();
                sin.sin_addr.S_un.S_addr = u32::from_ne_bytes(v4.ip().octets());
                std::mem::size_of::<SOCKADDR_IN>()
            }
            SocketAddr::V6(v6) => {
                let sin = &mut *std::ptr::addr_of_mut!(storage).cast::<SOCKADDR_IN6>();
                sin.sin6_family = AF_INET6;
                sin.sin6_port = v6.port().to_be();
                sin.sin6_flowinfo = v6.flowinfo().to_be();
                sin.Anonymous.sin6_scope_id = v6.scope_id();
                sin.sin6_addr.u.Byte = v6.ip().octets();
                std::mem::size_of::<SOCKADDR_IN6>()
            }
        }
    };
    if unsafe { connect(fd, std::ptr::addr_of!(storage).cast(), len as i32) } == 0 {
        return Ok((sock, false));
    }
    let error = unsafe { WSAGetLastError() };
    if error == WSAEWOULDBLOCK || error == WSAEINPROGRESS || error == WSAEALREADY {
        Ok((sock, true))
    } else {
        Err(io::Error::from_raw_os_error(error))
    }
}

#[cfg(unix)]
fn connect_nonblocking(addr: SocketAddr) -> io::Result<(TcpStream, bool)> {
    use std::os::fd::FromRawFd;
    let fd = unsafe {
        libc::socket(
            if addr.is_ipv4() {
                libc::AF_INET
            } else {
                libc::AF_INET6
            },
            libc::SOCK_STREAM,
            libc::IPPROTO_TCP,
        )
    };
    if fd < 0 {
        return Err(io::Error::last_os_error());
    }
    let sock = unsafe { TcpStream::from_raw_fd(fd) };
    if unsafe { libc::fcntl(fd, libc::F_SETFD, libc::FD_CLOEXEC) } < 0 {
        return Err(io::Error::last_os_error());
    }
    sock.set_nonblocking(true)?;
    let mut storage: libc::sockaddr_storage = unsafe { std::mem::zeroed() };
    let len = unsafe {
        match addr {
            SocketAddr::V4(v4) => {
                let sin = &mut *std::ptr::addr_of_mut!(storage).cast::<libc::sockaddr_in>();
                sin.sin_family = libc::AF_INET as _;
                sin.sin_port = v4.port().to_be();
                sin.sin_addr.s_addr = u32::from_ne_bytes(v4.ip().octets());
                #[cfg(any(target_os = "macos", target_os = "ios"))]
                {
                    sin.sin_len = std::mem::size_of::<libc::sockaddr_in>() as _;
                }
                std::mem::size_of::<libc::sockaddr_in>()
            }
            SocketAddr::V6(v6) => {
                let sin = &mut *std::ptr::addr_of_mut!(storage).cast::<libc::sockaddr_in6>();
                sin.sin6_family = libc::AF_INET6 as _;
                sin.sin6_port = v6.port().to_be();
                sin.sin6_flowinfo = v6.flowinfo().to_be();
                sin.sin6_scope_id = v6.scope_id();
                sin.sin6_addr.s6_addr = v6.ip().octets();
                #[cfg(any(target_os = "macos", target_os = "ios"))]
                {
                    sin.sin6_len = std::mem::size_of::<libc::sockaddr_in6>() as _;
                }
                std::mem::size_of::<libc::sockaddr_in6>()
            }
        }
    };
    if unsafe {
        libc::connect(
            fd,
            std::ptr::addr_of!(storage).cast(),
            len as libc::socklen_t,
        )
    } == 0
    {
        return Ok((sock, false));
    }
    let error = io::Error::last_os_error();
    if matches!(
        error.raw_os_error(),
        Some(libc::EINPROGRESS | libc::EALREADY | libc::EINTR)
    ) {
        Ok((sock, true))
    } else {
        Err(error)
    }
}
