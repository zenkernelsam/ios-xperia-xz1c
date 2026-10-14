//! Native socket I/O and readiness, with the socket width and event bits chosen by the OS.
//! A Windows SOCKET is pointer-sized; treating it as a Unix fd truncates it.

use std::io;
use std::time::{Duration, Instant};

#[cfg(unix)]
pub type Socket = std::os::fd::RawFd;
#[cfg(windows)]
pub type Socket = windows_sys::Win32::Networking::WinSock::SOCKET;

#[cfg(unix)]
pub use libc::{POLLIN, POLLNVAL, POLLOUT};
#[cfg(windows)]
pub use windows_sys::Win32::Networking::WinSock::{POLLIN, POLLNVAL, POLLOUT};

#[cfg(unix)]
pub const INVALID_SOCKET: Socket = -1;
#[cfg(windows)]
pub const INVALID_SOCKET: Socket = windows_sys::Win32::Networking::WinSock::INVALID_SOCKET;

/// ABI-compatible with pollfd on Unix and WSAPOLLFD on Windows.
#[repr(C)]
#[derive(Clone, Copy, Debug)]
pub struct PollFd {
    pub fd: Socket,
    pub events: i16,
    pub revents: i16,
}

impl PollFd {
    pub fn new(fd: Socket, events: i16) -> Self {
        Self {
            // A completed read half must not wake the loop forever on HUP.
            fd: if events == 0 { INVALID_SOCKET } else { fd },
            events,
            revents: 0,
        }
    }
}

#[cfg(unix)]
pub fn socket(s: &impl std::os::fd::AsRawFd) -> Socket {
    s.as_raw_fd()
}

#[cfg(windows)]
pub fn socket(s: &impl std::os::windows::io::AsRawSocket) -> Socket {
    s.as_raw_socket() as Socket
}

/// Configure a borrowed TCP transport without taking ownership of its handle.
/// A virtual stream can expose a UDP wake socket or a non-socket descriptor;
/// those do not accept TCP options and are left alone.
pub(crate) fn enable_tcp_nodelay(fd: Socket) -> io::Result<bool> {
    // Winsock reports WSAEINVAL, not an unsupported-option error, when
    // TCP_NODELAY is attempted on a connected UDP wake socket. Classify the
    // descriptor first rather than suppressing genuine TCP configuration errors.
    let mut kind: i32 = 0;
    #[cfg(windows)]
    let result = unsafe {
        let mut len = std::mem::size_of_val(&kind) as i32;
        windows_sys::Win32::Networking::WinSock::getsockopt(
            fd,
            windows_sys::Win32::Networking::WinSock::SOL_SOCKET,
            windows_sys::Win32::Networking::WinSock::SO_TYPE,
            (&mut kind as *mut i32).cast(),
            &mut len,
        )
    };
    #[cfg(unix)]
    let result = unsafe {
        let mut len = std::mem::size_of_val(&kind) as libc::socklen_t;
        libc::getsockopt(
            fd,
            libc::SOL_SOCKET,
            libc::SO_TYPE,
            (&mut kind as *mut i32).cast(),
            &mut len,
        )
    };
    if result != 0 {
        #[cfg(windows)]
        let code = unsafe { windows_sys::Win32::Networking::WinSock::WSAGetLastError() };
        #[cfg(windows)]
        if code == windows_sys::Win32::Networking::WinSock::WSAENOTSOCK {
            return Ok(false);
        }
        #[cfg(windows)]
        return Err(io::Error::from_raw_os_error(code));
        #[cfg(unix)]
        {
            let error = io::Error::last_os_error();
            return if error.raw_os_error() == Some(libc::ENOTSOCK) {
                Ok(false)
            } else {
                Err(error)
            };
        }
    }
    #[cfg(windows)]
    let stream = windows_sys::Win32::Networking::WinSock::SOCK_STREAM;
    #[cfg(unix)]
    let stream = libc::SOCK_STREAM;
    if kind != stream {
        return Ok(false);
    }
    let enabled: i32 = 1;
    #[cfg(windows)]
    let result = unsafe {
        // The option buffer is an initialized four-byte TCP_NODELAY value;
        // setsockopt neither stores this pointer nor consumes the descriptor.
        windows_sys::Win32::Networking::WinSock::setsockopt(
            fd,
            windows_sys::Win32::Networking::WinSock::IPPROTO_TCP,
            windows_sys::Win32::Networking::WinSock::TCP_NODELAY,
            (&enabled as *const i32).cast(),
            std::mem::size_of_val(&enabled) as i32,
        )
    };
    #[cfg(unix)]
    let result = unsafe {
        // The live caller retains the descriptor; this call only borrows the
        // integer option buffer for the duration of setsockopt.
        libc::setsockopt(
            fd,
            libc::IPPROTO_TCP,
            libc::TCP_NODELAY,
            (&enabled as *const i32).cast(),
            std::mem::size_of_val(&enabled) as libc::socklen_t,
        )
    };
    if result == 0 {
        return Ok(true);
    }
    #[cfg(windows)]
    let error = {
        use windows_sys::Win32::Networking::WinSock::*;
        let code = unsafe { WSAGetLastError() };
        if matches!(code, WSAENOPROTOOPT | WSAEOPNOTSUPP | WSAENOTSOCK) {
            return Ok(false);
        }
        io::Error::from_raw_os_error(code)
    };
    #[cfg(unix)]
    let error = {
        let error = io::Error::last_os_error();
        if matches!(
            error.raw_os_error(),
            Some(libc::ENOPROTOOPT | libc::EOPNOTSUPP | libc::ENOTSOCK)
        ) {
            return Ok(false);
        }
        error
    };
    Err(error)
}

/// Receive into uninitialized storage. Only the returned prefix is initialized;
/// no `&mut [u8]` is formed over the spare region. This is the stable-toolchain
/// equivalent of TCP's still-unstable `Read::read_buf` primitive.
pub(crate) fn recv_tcp_uninit(
    fd: Socket,
    out: &mut [std::mem::MaybeUninit<u8>],
) -> io::Result<usize> {
    if out.is_empty() {
        return Ok(0);
    }
    #[cfg(windows)]
    let n = unsafe {
        // recv writes at most `len` bytes and reports exactly that initialized
        // prefix. The exclusive spare slice remains alive throughout the call.
        windows_sys::Win32::Networking::WinSock::recv(
            fd,
            out.as_mut_ptr().cast(),
            out.len().min(i32::MAX as usize) as i32,
            0,
        )
    } as isize;
    #[cfg(unix)]
    let n = unsafe { libc::recv(fd, out.as_mut_ptr().cast(), out.len(), 0) };
    if n >= 0 {
        Ok(n as usize)
    } else {
        #[cfg(windows)]
        let error = io::Error::from_raw_os_error(unsafe {
            windows_sys::Win32::Networking::WinSock::WSAGetLastError()
        });
        #[cfg(unix)]
        let error = io::Error::last_os_error();
        Err(error)
    }
}

/// Bytes already queued on a TCP socket, without waiting for a future packet.
/// A framing reader must own the read direction while using this hint before
/// a blocking recv; another concurrent reader could otherwise consume them.
#[cfg(all(windows, test))]
pub fn queued_tcp_bytes(fd: Socket) -> io::Result<usize> {
    use windows_sys::Win32::Networking::WinSock::{ioctlsocket, WSAGetLastError, FIONREAD};
    let mut bytes = 0u32;
    if unsafe { ioctlsocket(fd, FIONREAD, &mut bytes) } == 0 {
        Ok(bytes as usize)
    } else {
        Err(io::Error::from_raw_os_error(unsafe { WSAGetLastError() }))
    }
}

#[cfg(all(unix, test))]
pub fn queued_tcp_bytes(fd: Socket) -> io::Result<usize> {
    let mut bytes: libc::c_int = 0;
    if unsafe { libc::ioctl(fd, libc::FIONREAD as libc::Ioctl, &mut bytes) } == 0 {
        Ok(bytes.max(0) as usize)
    } else {
        Err(io::Error::last_os_error())
    }
}

/// Windows turns an ICMP port-unreachable against an earlier send into a
/// WSAECONNRESET on the next recv of a connected UDP socket — a transient
/// read as a fatal "recv error" by every caller. `SIO_UDP_CONNRESET` opts
/// out; an unreachable peer stays a timeout, matching the reference stack's
/// semantics where no such socket state exists.
#[cfg(windows)]
pub fn udp_no_connreset(sock: &std::net::UdpSocket) {
    use windows_sys::Win32::Networking::WinSock::{WSAIoctl, SIO_UDP_CONNRESET};
    let off: u32 = 0;
    let mut bytes: u32 = 0;
    unsafe {
        WSAIoctl(
            socket(sock),
            SIO_UDP_CONNRESET,
            &off as *const u32 as *const _,
            4,
            std::ptr::null_mut(),
            0,
            &mut bytes,
            std::ptr::null_mut(),
            None,
        );
    }
}

#[cfg(unix)]
pub fn udp_no_connreset(_sock: &std::net::UdpSocket) {}

/// Single-socket readiness wait for the hot park path. Windows `WSAPoll`
/// wakes through an internal helper thread and costs ~0.1-0.5 ms per call
/// even when the socket is already ready — for a flow-control-paced loop
/// that wakes once per window grant that latency IS the throughput limit
/// (bench: hy2 upload ~52 MB/s ≈ one 128 KiB window per WSAPoll round).
/// `select` on a single socket is a plain kernel call and wakes in µs;
/// on unix this is just `poll` with one fd.
#[cfg(unix)]
pub fn poll_one(fd: Socket, events: i16, timeout_ms: i32) -> io::Result<usize> {
    let mut fds = [PollFd {
        fd,
        events,
        revents: 0,
    }];
    poll(&mut fds, timeout_ms)
}

/// The Windows `select` fast path: single fd, `fd_set` built on the stack,
/// µs-scale wake latency. `nfds` is ignored on Windows. EINTR-safe via the
/// same deadline accounting as `poll`.
#[cfg(windows)]
pub fn poll_one(fd: Socket, events: i16, timeout_ms: i32) -> io::Result<usize> {
    use windows_sys::Win32::Networking::WinSock::{select, FD_SET, TIMEVAL};
    let start = Instant::now();
    let mut remaining = timeout_ms;
    loop {
        let mut rset = FD_SET::default();
        let mut wset = FD_SET::default();
        if events & POLLIN != 0 {
            rset.fd_count = 1;
            rset.fd_array[0] = fd;
        }
        if events & POLLOUT != 0 {
            wset.fd_count = 1;
            wset.fd_array[0] = fd;
        }
        let mut tv = TIMEVAL {
            tv_sec: (remaining.max(0) / 1000) as _,
            tv_usec: ((remaining.max(0) % 1000) * 1000) as _,
        };
        let n = unsafe {
            select(
                0,
                if rset.fd_count > 0 {
                    &mut rset
                } else {
                    std::ptr::null_mut()
                },
                if wset.fd_count > 0 {
                    &mut wset
                } else {
                    std::ptr::null_mut()
                },
                std::ptr::null_mut(),
                &mut tv,
            )
        };
        if n >= 0 {
            return Ok(n as usize);
        }
        let err = io::Error::from_raw_os_error(unsafe {
            windows_sys::Win32::Networking::WinSock::WSAGetLastError()
        });
        if err.kind() != io::ErrorKind::Interrupted {
            return Err(err);
        }
        if timeout_ms >= 0 {
            remaining =
                timeout_ms.saturating_sub(start.elapsed().as_millis().min(i32::MAX as u128) as i32);
            if remaining == 0 {
                return Ok(0);
            }
        }
    }
}

/// Wait without allocating. EINTR retries against the original deadline.
pub fn poll(fds: &mut [PollFd], timeout_ms: i32) -> io::Result<usize> {
    if fds.is_empty() {
        if timeout_ms < 0 {
            return Err(io::ErrorKind::InvalidInput.into());
        }
        std::thread::sleep(Duration::from_millis(timeout_ms as u64));
        return Ok(0);
    }
    let start = Instant::now();
    let mut remaining = timeout_ms;
    loop {
        #[cfg(unix)]
        let n = unsafe {
            libc::poll(
                fds.as_mut_ptr().cast(),
                fds.len() as libc::nfds_t,
                remaining,
            )
        };
        #[cfg(windows)]
        let n = unsafe {
            windows_sys::Win32::Networking::WinSock::WSAPoll(
                fds.as_mut_ptr().cast(),
                fds.len()
                    .try_into()
                    .map_err(|_| io::ErrorKind::InvalidInput)?,
                remaining,
            )
        };
        if n >= 0 {
            // A slot with no interest is a placeholder (PollFd::new stores
            // INVALID_SOCKET in it). WSAPoll reports POLLNVAL on that handle
            // where poll() skips a negative fd and reports nothing; keep the
            // disabled slot quiet on both, or the caller's error scan would
            // read it as a dead socket.
            for fd in fds.iter_mut() {
                if fd.events == 0 {
                    fd.revents = 0;
                }
            }
            return Ok(n as usize);
        }
        #[cfg(unix)]
        let err = io::Error::last_os_error();
        #[cfg(windows)]
        let err = io::Error::from_raw_os_error(unsafe {
            windows_sys::Win32::Networking::WinSock::WSAGetLastError()
        });
        if err.kind() != io::ErrorKind::Interrupted {
            return Err(err);
        }
        if timeout_ms >= 0 {
            remaining =
                timeout_ms.saturating_sub(start.elapsed().as_millis().min(i32::MAX as u128) as i32);
            if remaining == 0 {
                return Ok(0);
            }
        }
    }
}

/// Winsock sockets and Wintun's read event are different kernel objects.
/// A shared Winsock notification event lets one wait cover both, without a
/// timer polling the driver or a thread per socket. The event is reused.
#[cfg(windows)]
#[derive(Default)]
pub struct DeviceWait {
    event: std::cell::RefCell<Option<std::os::windows::io::OwnedHandle>>,
}

#[cfg(windows)]
impl DeviceWait {
    pub fn wait(
        &self,
        sockets: &mut [PollFd],
        device: std::os::windows::io::RawHandle,
        timeout_ms: i32,
    ) -> io::Result<()> {
        self.wait_after_probe(sockets, device, timeout_ms, || {})
    }

    fn wait_after_probe(
        &self,
        sockets: &mut [PollFd],
        device: std::os::windows::io::RawHandle,
        timeout_ms: i32,
        after_probe: impl FnOnce(),
    ) -> io::Result<()> {
        use std::os::windows::io::{AsRawHandle, FromRawHandle, OwnedHandle};
        use windows_sys::Win32::Foundation::{WAIT_FAILED, WAIT_OBJECT_0};
        use windows_sys::Win32::Networking::WinSock::{
            WSAEventSelect, WSAGetLastError, FD_CLOSE, FD_READ, FD_WRITE,
        };
        use windows_sys::Win32::System::Threading::{
            CreateEventW, ResetEvent, WaitForMultipleObjects, WaitForSingleObject,
        };

        if poll(sockets, 0)? > 0 || unsafe { WaitForSingleObject(device, 0) } == WAIT_OBJECT_0 {
            return Ok(());
        }
        if sockets.is_empty() {
            let status = unsafe { WaitForSingleObject(device, timeout_ms.max(0) as u32) };
            return if status == WAIT_FAILED {
                Err(io::Error::last_os_error())
            } else {
                Ok(())
            };
        }
        // The no-op production callback is optimized away. Tests use this
        // boundary to make arrivals after the initial probe deterministic.
        after_probe();
        let mut cached = self.event.borrow_mut();
        if cached.is_none() {
            let event = unsafe { CreateEventW(std::ptr::null(), 1, 0, std::ptr::null()) };
            if event.is_null() {
                return Err(io::Error::last_os_error());
            }
            *cached = Some(unsafe { OwnedHandle::from_raw_handle(event) });
        }
        let event = cached.as_ref().unwrap().as_raw_handle();
        if unsafe { ResetEvent(event) } == 0 {
            return Err(io::Error::last_os_error());
        }
        // Reset before registering. WSAEventSelect reports already-ready
        // sockets on registration, so arrival between the probe and this wait
        // is not lost. All these sockets are already non-blocking.
        for (index, fd) in sockets.iter().enumerate() {
            let mut events = FD_CLOSE;
            if fd.events & POLLIN != 0 {
                events |= FD_READ;
            }
            if fd.events & POLLOUT != 0 {
                events |= FD_WRITE;
            }
            if unsafe { WSAEventSelect(fd.fd, event as _, events as i32) } != 0 {
                let error = io::Error::from_raw_os_error(unsafe { WSAGetLastError() });
                for prior in &sockets[..index] {
                    unsafe {
                        WSAEventSelect(prior.fd, 0 as _, 0);
                    }
                }
                return Err(error);
            }
        }
        let events = [device, event];
        let status =
            unsafe { WaitForMultipleObjects(2, events.as_ptr(), 0, timeout_ms.max(0) as u32) };
        let error = if status == WAIT_FAILED {
            Some(io::Error::last_os_error())
        } else {
            None
        };
        for fd in sockets.iter() {
            // Removing the event does not change the socket's non-blocking
            // mode, and lets the next pass change the interest mask freely.
            unsafe {
                WSAEventSelect(fd.fd, 0 as _, 0);
            }
        }
        match error {
            Some(e) => Err(e),
            // Consumers dispatch control events from revents. Readiness may
            // have arrived while parked, including alongside a device event;
            // return that observation now instead of needing another loop.
            None => poll(sockets, 0).map(|_| ()),
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::Write;
    use std::net::{TcpListener, TcpStream};

    #[test]
    fn tcp_nodelay_configures_a_borrowed_socket_without_closing_it() {
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let mut sender = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
        let (mut receiver, _) = listener.accept().unwrap();
        receiver
            .set_read_timeout(Some(crate::testscale::dur_secs(1)))
            .unwrap();
        sender.set_nodelay(false).unwrap();
        assert!(enable_tcp_nodelay(socket(&sender)).unwrap());
        assert!(sender.nodelay().unwrap());
        assert!(enable_tcp_nodelay(socket(&sender)).unwrap());
        sender.write_all(b"x").unwrap();
        let mut byte = [0];
        std::io::Read::read_exact(&mut receiver, &mut byte).unwrap();
        assert_eq!(&byte, b"x");
    }

    #[test]
    fn tcp_nodelay_leaves_virtual_udp_notifications_usable() {
        let (reader, writer) = crate::mux_cool::wake_pair().unwrap();
        assert!(!enable_tcp_nodelay(socket(&reader)).unwrap());
        assert!(!enable_tcp_nodelay(socket(&writer)).unwrap());
        writer.send(&[7]).unwrap();
        poll_one(socket(&reader), POLLIN, 1000).unwrap();
        let mut byte = [0];
        assert_eq!(reader.recv(&mut byte).unwrap(), 1);
        assert_eq!(byte, [7]);
    }

    #[cfg(windows)]
    #[test]
    fn device_wait_returns_events_arriving_after_its_initial_probe() {
        use std::os::windows::io::{AsRawHandle, FromRawHandle, OwnedHandle};
        use windows_sys::Win32::System::Threading::{CreateEventW, SetEvent};
        for (fin, device_ready) in [(false, false), (true, false), (false, true)] {
            let raw = unsafe { CreateEventW(std::ptr::null(), 1, 0, std::ptr::null()) };
            assert!(!raw.is_null());
            let device = unsafe { OwnedHandle::from_raw_handle(raw) };
            let listener = TcpListener::bind("127.0.0.1:0").unwrap();
            let mut peer = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
            let (mut local, _) = listener.accept().unwrap();
            local.set_nonblocking(true).unwrap();
            let mut fds = [PollFd::new(socket(&local), POLLIN)];
            let waiter = DeviceWait::default();
            waiter
                .wait_after_probe(&mut fds, device.as_raw_handle(), 1000, || {
                    if fin {
                        peer.shutdown(std::net::Shutdown::Write).unwrap();
                    } else {
                        peer.write_all(b"x").unwrap();
                    }
                    if device_ready {
                        // send() only queues output. Establish that the socket
                        // is readable before making both wake sources ready.
                        assert_ne!(poll_one(socket(&local), POLLIN, 1000).unwrap(), 0);
                        assert_ne!(unsafe { SetEvent(device.as_raw_handle()) }, 0);
                    }
                })
                .unwrap();
            assert_ne!(
                fds[0].revents, 0,
                "lost socket event: fin={fin}, device={device_ready}"
            );
            let mut byte = [0];
            let n = std::io::Read::read(&mut local, &mut byte).unwrap();
            assert_eq!(n, if fin { 0 } else { 1 });
            if !fin {
                assert_eq!(byte, [b'x']);
            }
        }
    }

    #[test]
    fn native_poll_observes_readability_and_ignores_disabled_slots() {
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let mut peer = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
        let (conn, _) = listener.accept().unwrap();
        let mut fds = [
            PollFd::new(socket(&conn), POLLIN),
            PollFd::new(socket(&peer), 0),
        ];
        assert_eq!(poll(&mut fds, 0).unwrap(), 0);
        peer.write_all(b"ready").unwrap();
        assert_eq!(poll(&mut fds, 2000).unwrap(), 1);
        assert_ne!(fds[0].revents & POLLIN, 0);
        assert_eq!(fds[1].revents, 0);
    }

    #[test]
    fn poll_layout_matches_the_native_abi() {
        #[cfg(unix)]
        type Native = libc::pollfd;
        #[cfg(windows)]
        type Native = windows_sys::Win32::Networking::WinSock::WSAPOLLFD;
        assert_eq!(std::mem::size_of::<PollFd>(), std::mem::size_of::<Native>());
        assert_eq!(
            std::mem::align_of::<PollFd>(),
            std::mem::align_of::<Native>()
        );
        assert_eq!(
            std::mem::offset_of!(PollFd, events),
            std::mem::offset_of!(Native, events)
        );
        assert_eq!(
            std::mem::offset_of!(PollFd, revents),
            std::mem::offset_of!(Native, revents)
        );
    }

    #[cfg(windows)]
    #[test]
    fn device_wait_wakes_for_either_a_socket_or_the_tun_event() {
        use std::os::windows::io::{AsRawHandle, FromRawHandle, OwnedHandle};
        use std::sync::Arc;
        use windows_sys::Win32::System::Threading::{CreateEventW, ResetEvent, SetEvent};
        let raw = unsafe { CreateEventW(std::ptr::null(), 1, 0, std::ptr::null()) };
        assert!(!raw.is_null());
        let event = Arc::new(unsafe { OwnedHandle::from_raw_handle(raw) });
        let waiter = DeviceWait::default();
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let mut peer = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
        let (mut conn, _) = listener.accept().unwrap();
        conn.set_nonblocking(true).unwrap();
        let mut fds = [PollFd::new(socket(&conn), POLLIN)];
        let writer = std::thread::spawn(move || {
            std::thread::sleep(Duration::from_millis(20));
            peer.write_all(b"x").unwrap();
            peer
        });
        let start = Instant::now();
        waiter.wait(&mut fds, event.as_raw_handle(), 3000).unwrap();
        assert!(
            start.elapsed() < crate::testscale::dur_secs(2),
            "socket was missed"
        );
        let _peer = writer.join().unwrap();
        let mut byte = [0];
        std::io::Read::read_exact(&mut conn, &mut byte).unwrap();
        assert_eq!(byte, [b'x']);

        let signal = Arc::clone(&event);
        let sender = std::thread::spawn(move || {
            std::thread::sleep(Duration::from_millis(20));
            assert_ne!(unsafe { SetEvent(signal.as_raw_handle()) }, 0);
        });
        let start = Instant::now();
        waiter.wait(&mut fds, event.as_raw_handle(), 3000).unwrap();
        assert!(
            start.elapsed() < crate::testscale::dur_secs(2),
            "TUN event was missed"
        );
        sender.join().unwrap();
        assert_ne!(unsafe { ResetEvent(event.as_raw_handle()) }, 0);
    }

    #[cfg(windows)]
    #[test]
    fn device_wait_honors_the_timeout_when_nothing_is_ready() {
        use std::os::windows::io::{AsRawHandle, FromRawHandle, OwnedHandle};
        use windows_sys::Win32::System::Threading::CreateEventW;
        let raw = unsafe { CreateEventW(std::ptr::null(), 1, 0, std::ptr::null()) };
        let event = unsafe { OwnedHandle::from_raw_handle(raw) };
        let waiter = DeviceWait::default();
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let peer = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
        let (conn, _) = listener.accept().unwrap();
        conn.set_nonblocking(true).unwrap();
        let mut fds = [PollFd::new(socket(&conn), POLLIN)];
        let start = Instant::now();
        waiter.wait(&mut fds, event.as_raw_handle(), 200).unwrap();
        let elapsed = start.elapsed();
        assert!(
            elapsed >= Duration::from_millis(100),
            "returned too early ({elapsed:?}): a phantom readiness would spin the loop"
        );
        assert!(
            elapsed < Duration::from_secs(2),
            "timeout ignored ({elapsed:?})"
        );
        let _peer = peer;
    }

    #[cfg(windows)]
    #[test]
    fn device_wait_reports_a_bad_device_handle() {
        use windows_sys::Win32::Foundation::INVALID_HANDLE_VALUE;
        let waiter = DeviceWait::default();
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let _peer = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
        let (conn, _) = listener.accept().unwrap();
        conn.set_nonblocking(true).unwrap();
        let mut fds = [PollFd::new(socket(&conn), POLLIN)];
        // An unusable handle must surface as an error, not a silent dead wait.
        let err = waiter
            .wait(&mut fds, INVALID_HANDLE_VALUE as _, 10)
            .unwrap_err();
        assert!(err.raw_os_error().is_some());
    }

    #[cfg(windows)]
    #[test]
    fn device_wait_sees_a_graceful_close_as_readable() {
        use std::os::windows::io::{AsRawHandle, FromRawHandle, OwnedHandle};
        use windows_sys::Win32::System::Threading::CreateEventW;
        let raw = unsafe { CreateEventW(std::ptr::null(), 1, 0, std::ptr::null()) };
        let event = unsafe { OwnedHandle::from_raw_handle(raw) };
        let waiter = DeviceWait::default();
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let peer = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
        let (conn, _) = listener.accept().unwrap();
        conn.set_nonblocking(true).unwrap();
        let mut fds = [PollFd::new(socket(&conn), POLLIN)];
        let mut conn = conn;
        drop(peer); // FIN: FD_CLOSE must wake the wait, not poll forever.
        let start = Instant::now();
        waiter.wait(&mut fds, event.as_raw_handle(), 3000).unwrap();
        assert!(
            start.elapsed() < crate::testscale::dur_secs(2),
            "FD_CLOSE was not reported"
        );
        // The readable close reads as EOF.
        let mut byte = [0u8; 1];
        let n = std::io::Read::read(&mut conn, &mut byte).unwrap();
        assert_eq!(n, 0);
    }

    #[cfg(windows)]
    #[test]
    fn device_wait_wakes_on_write_readiness() {
        use std::os::windows::io::{AsRawHandle, FromRawHandle, OwnedHandle};
        use windows_sys::Win32::System::Threading::CreateEventW;
        let raw = unsafe { CreateEventW(std::ptr::null(), 1, 0, std::ptr::null()) };
        let event = unsafe { OwnedHandle::from_raw_handle(raw) };
        let waiter = DeviceWait::default();
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let _peer = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
        let (conn, _) = listener.accept().unwrap();
        conn.set_nonblocking(true).unwrap();
        // POLLOUT must map to FD_WRITE: a connected socket with send-room
        // wakes the wait instead of letting the loop spin on timeout.
        let mut fds = [PollFd::new(socket(&conn), POLLOUT)];
        let start = Instant::now();
        waiter.wait(&mut fds, event.as_raw_handle(), 3000).unwrap();
        assert!(
            start.elapsed() < crate::testscale::dur_secs(2),
            "FD_WRITE was not reported"
        );
    }

    #[cfg(windows)]
    #[test]
    fn device_wait_an_unselectable_socket_errors_and_unwinds_the_registration() {
        use std::os::windows::io::{AsRawHandle, FromRawHandle, OwnedHandle};
        use windows_sys::Win32::System::Threading::CreateEventW;
        let raw = unsafe { CreateEventW(std::ptr::null(), 1, 0, std::ptr::null()) };
        let event = unsafe { OwnedHandle::from_raw_handle(raw) };
        let waiter = DeviceWait::default();
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let mut peer = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
        let (mut conn, _) = listener.accept().unwrap();
        conn.set_nonblocking(true).unwrap();
        // A value that was never a SOCKET makes WSAEventSelect fail; the
        // already-registered sockets must be unwound, not left claimed.
        let mut fds = [
            PollFd::new(socket(&conn), POLLIN),
            PollFd::new(!0 as Socket, POLLIN),
        ];
        let err = waiter
            .wait(&mut fds, event.as_raw_handle(), 10)
            .unwrap_err();
        assert!(err.raw_os_error().is_some());
        // The rollback left the valid socket free: the next pass registers
        // cleanly and still wakes on real data.
        let mut fds = [fds[0]];
        peer.write_all(b"x").unwrap();
        let start = Instant::now();
        waiter.wait(&mut fds, event.as_raw_handle(), 3000).unwrap();
        assert!(
            start.elapsed() < crate::testscale::dur_secs(2),
            "the failed pass wedged the socket"
        );
        let mut byte = [0];
        std::io::Read::read_exact(&mut conn, &mut byte).unwrap();
        assert_eq!(byte, [b'x']);
    }

    #[cfg(windows)]
    #[test]
    fn device_wait_reregisters_cleanly_across_passes() {
        use std::os::windows::io::{AsRawHandle, FromRawHandle, OwnedHandle};
        use windows_sys::Win32::System::Threading::CreateEventW;
        let raw = unsafe { CreateEventW(std::ptr::null(), 1, 0, std::ptr::null()) };
        let event = unsafe { OwnedHandle::from_raw_handle(raw) };
        let waiter = DeviceWait::default();
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let mut peer = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
        let (mut conn, _) = listener.accept().unwrap();
        conn.set_nonblocking(true).unwrap();
        let mut fds = [PollFd::new(socket(&conn), POLLIN)];
        // Pass 1: data arrives, wait returns, we drain it.
        peer.write_all(b"first").unwrap();
        waiter.wait(&mut fds, event.as_raw_handle(), 3000).unwrap();
        let mut buf = [0u8; 5];
        std::io::Read::read_exact(&mut conn, &mut buf).unwrap();
        assert_eq!(&buf, b"first");
        // Pass 2: a stale registration would fire without new data; give the
        // kernel a beat, confirm silence, then new data must wake again.
        std::thread::sleep(Duration::from_millis(30));
        waiter.wait(&mut fds, event.as_raw_handle(), 50).unwrap();
        peer.write_all(b"again").unwrap();
        let start = Instant::now();
        waiter.wait(&mut fds, event.as_raw_handle(), 3000).unwrap();
        assert!(
            start.elapsed() < crate::testscale::dur_secs(2),
            "re-registration lost the wakeup"
        );
        std::io::Read::read_exact(&mut conn, &mut buf).unwrap();
        assert_eq!(&buf, b"again");
        // The socket stays non-blocking the whole time.
        assert_eq!(
            std::io::Read::read(&mut conn, &mut buf).unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
    }

    #[cfg(windows)]
    #[test]
    fn poll_reports_nval_or_silence_on_a_dead_socket_never_phantom_readiness() {
        // A SOCKET value is only reliably dead if nothing can recycle it: all
        // other sockets are created first, then the victim closes, then the
        // poll runs with no socket() call in between.
        let listener2 = TcpListener::bind("127.0.0.1:0").unwrap();
        let peer2 = TcpStream::connect(listener2.local_addr().unwrap()).unwrap();
        let (conn2, _) = listener2.accept().unwrap();
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let _peer = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
        let (conn, _) = listener.accept().unwrap();
        let dead = socket(&conn);
        drop(conn);
        let mut fds = [
            PollFd::new(dead, POLLIN),
            PollFd::new(socket(&conn2), POLLIN),
        ];
        let start = Instant::now();
        let n = poll(&mut fds, 500).unwrap();
        assert!(start.elapsed() < crate::testscale::dur_secs(2));
        // The documented answer is POLLNVAL; this Windows build's WSAPoll may
        // instead skip the dead handle silently. Either is acceptable - what
        // must never happen is phantom readability on a dead socket, or the
        // wait erroring out.
        assert_eq!(
            fds[0].revents & POLLIN,
            0,
            "dead socket claimed to be readable"
        );
        if n == 1 {
            assert_ne!(fds[0].revents & POLLNVAL, 0, "the one report must be NVAL");
        } else {
            assert_eq!(n, 0, "only NVAL or silence is acceptable, got n={n}");
        }
        assert_eq!(fds[1].revents, 0, "quiet socket must stay quiet");
        drop(peer2);
        drop(conn2);
        drop(_peer);
    }

    #[cfg(windows)]
    #[test]
    fn device_wait_with_no_sockets_waits_on_the_event_alone() {
        use std::os::windows::io::{AsRawHandle, FromRawHandle, OwnedHandle};
        use std::sync::Arc;
        use windows_sys::Win32::System::Threading::{CreateEventW, SetEvent};
        let raw = unsafe { CreateEventW(std::ptr::null(), 1, 0, std::ptr::null()) };
        let event = Arc::new(unsafe { OwnedHandle::from_raw_handle(raw) });
        let waiter = DeviceWait::default();
        let mut fds: [PollFd; 0] = [];
        // Unsignalled: returns on timeout.
        let start = Instant::now();
        waiter.wait(&mut fds, event.as_raw_handle(), 100).unwrap();
        assert!(start.elapsed() < crate::testscale::dur_secs(2));
        // Signalled from a thread: returns promptly.
        let signal = Arc::clone(&event);
        let sender = std::thread::spawn(move || {
            std::thread::sleep(Duration::from_millis(20));
            unsafe {
                SetEvent(signal.as_raw_handle());
            }
        });
        let start = Instant::now();
        waiter.wait(&mut fds, event.as_raw_handle(), 3000).unwrap();
        assert!(start.elapsed() < crate::testscale::dur_secs(2));
        sender.join().unwrap();
    }
}
