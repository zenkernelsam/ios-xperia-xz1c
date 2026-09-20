//! Native readiness, with the socket width and event bits chosen by the OS.
//! A Windows SOCKET is pointer-sized; treating it as a Unix fd truncates it.

use std::io;
use std::time::{Duration, Instant};

#[cfg(unix)]
pub type Socket = std::os::fd::RawFd;
#[cfg(windows)]
pub type Socket = windows_sys::Win32::Networking::WinSock::SOCKET;

#[cfg(unix)]
pub use libc::{POLLERR, POLLHUP, POLLIN, POLLNVAL, POLLOUT};
#[cfg(windows)]
pub use windows_sys::Win32::Networking::WinSock::{POLLERR, POLLHUP, POLLIN, POLLNVAL, POLLOUT};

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
        let n = unsafe { libc::poll(fds.as_mut_ptr().cast(), fds.len() as libc::nfds_t, remaining) };
        #[cfg(windows)]
        let n = unsafe {
            windows_sys::Win32::Networking::WinSock::WSAPoll(
                fds.as_mut_ptr().cast(),
                fds.len().try_into().map_err(|_| io::ErrorKind::InvalidInput)?,
                remaining,
            )
        };
        if n >= 0 {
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
            remaining = timeout_ms.saturating_sub(start.elapsed().as_millis().min(i32::MAX as u128) as i32);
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
    pub fn wait(&self, sockets: &mut [PollFd], device: std::os::windows::io::RawHandle, timeout_ms: i32) -> io::Result<()> {
        use std::os::windows::io::{AsRawHandle, FromRawHandle, OwnedHandle};
        use windows_sys::Win32::Foundation::{WAIT_FAILED, WAIT_OBJECT_0};
        use windows_sys::Win32::Networking::WinSock::{WSAEventSelect, WSAGetLastError, FD_CLOSE, FD_READ, FD_WRITE};
        use windows_sys::Win32::System::Threading::{CreateEventW, ResetEvent, WaitForMultipleObjects, WaitForSingleObject};

        if poll(sockets, 0)? > 0 || unsafe { WaitForSingleObject(device, 0) } == WAIT_OBJECT_0 {
            return Ok(());
        }
        if sockets.is_empty() {
            let status = unsafe { WaitForSingleObject(device, timeout_ms.max(0) as u32) };
            return if status == WAIT_FAILED { Err(io::Error::last_os_error()) } else { Ok(()) };
        }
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
            if fd.events & POLLIN != 0 { events |= FD_READ; }
            if fd.events & POLLOUT != 0 { events |= FD_WRITE; }
            if unsafe { WSAEventSelect(fd.fd, event as _, events as i32) } != 0 {
                let error = io::Error::from_raw_os_error(unsafe { WSAGetLastError() });
                for prior in &sockets[..index] {
                    unsafe { WSAEventSelect(prior.fd, 0 as _, 0); }
                }
                return Err(error);
            }
        }
        let events = [device, event];
        let status = unsafe { WaitForMultipleObjects(2, events.as_ptr(), 0, timeout_ms.max(0) as u32) };
        let error = if status == WAIT_FAILED { Some(io::Error::last_os_error()) } else { None };
        for fd in sockets.iter() {
            // Removing the event does not change the socket's non-blocking
            // mode, and lets the next pass change the interest mask freely.
            unsafe { WSAEventSelect(fd.fd, 0 as _, 0); }
        }
        match error { Some(e) => Err(e), None => Ok(()) }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::Write;
    use std::net::{TcpListener, TcpStream};

    #[test]
    fn native_poll_observes_readability_and_ignores_disabled_slots() {
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let mut peer = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
        let (conn, _) = listener.accept().unwrap();
        let mut fds = [PollFd::new(socket(&conn), POLLIN), PollFd::new(socket(&peer), 0)];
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
        assert_eq!(std::mem::align_of::<PollFd>(), std::mem::align_of::<Native>());
        assert_eq!(std::mem::offset_of!(PollFd, events), std::mem::offset_of!(Native, events));
        assert_eq!(std::mem::offset_of!(PollFd, revents), std::mem::offset_of!(Native, revents));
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
        assert!(start.elapsed() < Duration::from_secs(2), "socket was missed");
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
        assert!(start.elapsed() < Duration::from_secs(2), "TUN event was missed");
        sender.join().unwrap();
        assert_ne!(unsafe { ResetEvent(event.as_raw_handle()) }, 0);
    }
}
