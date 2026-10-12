//! A cancellable Windows readiness wait with no periodic polling.
//!
//! A zero-byte receive avoids keeping a large idle payload buffer resident.
//! It never consumes data: the caller uses ordinary recv after notification.
//! The stack OVERLAPPED stays alive until completion, including on timeout,
//! cancellation and unwinding. Each facade owns its event; the socket handle
//! is shared with its cancel handle.

use std::io;
use std::net::TcpStream;
use std::os::windows::io::{AsRawHandle, FromRawHandle, OwnedHandle};
use std::sync::atomic::{AtomicBool, Ordering};
use std::time::Instant;
use windows_sys::Win32::Foundation::{
    ERROR_OPERATION_ABORTED, WAIT_FAILED, WAIT_OBJECT_0, WAIT_TIMEOUT,
};
use windows_sys::Win32::Networking::WinSock::{
    WSAGetLastError, WSAGetOverlappedResult, WSARecv, SOCKET, SOCKET_ERROR, WSABUF,
    WSA_IO_INCOMPLETE, WSA_IO_PENDING,
};
use windows_sys::Win32::System::Threading::{CreateEventW, ResetEvent, WaitForSingleObject};
use windows_sys::Win32::System::IO::{CancelIoEx, OVERLAPPED};

pub(super) fn event() -> io::Result<OwnedHandle> {
    let handle = unsafe { CreateEventW(std::ptr::null(), 1, 0, std::ptr::null()) };
    if handle.is_null() {
        return Err(io::Error::last_os_error());
    }
    // SAFETY: CreateEventW returned a new, valid owned handle.
    Ok(unsafe { OwnedHandle::from_raw_handle(handle) })
}

pub(super) fn cancel_all(socket: &TcpStream) {
    // No outstanding request is a normal case. Shutdown still runs in the
    // caller; receivers handle their own completion and release their buffers.
    unsafe { CancelIoEx(crate::poller::socket(socket) as _, std::ptr::null()) };
}

struct Pending<'a> {
    socket: SOCKET,
    overlapped: &'a mut OVERLAPPED,
    active: bool,
}

impl Pending<'_> {
    fn cancel(&mut self) {
        unsafe { CancelIoEx(self.socket as _, self.overlapped) };
    }

    fn complete(&mut self, wait: bool) -> io::Result<usize> {
        let mut count = 0;
        let mut flags = 0;
        let ok = unsafe {
            WSAGetOverlappedResult(
                self.socket,
                self.overlapped,
                &mut count,
                i32::from(wait),
                &mut flags,
            )
        };
        if ok != 0 {
            self.active = false;
            return Ok(count as usize);
        }
        let code = unsafe { WSAGetLastError() };
        // Every error except IO_INCOMPLETE is a completed operation. The
        // socket and event cannot be closed while this receive borrows them.
        if code != WSA_IO_INCOMPLETE {
            self.active = false;
        }
        Err(io::Error::from_raw_os_error(code))
    }

    fn cancel_and_drain(&mut self) -> io::Result<usize> {
        self.cancel();
        loop {
            let result = self.complete(true);
            if !self.active {
                return result;
            }
        }
    }
}

impl Drop for Pending<'_> {
    fn drop(&mut self) {
        if self.active {
            let _ = self.cancel_and_drain();
        }
    }
}

pub(super) fn wait_readable(
    socket: &TcpStream,
    event: &OwnedHandle,
    deadline: Option<Instant>,
    cancelled: &AtomicBool,
) -> io::Result<()> {
    if unsafe { ResetEvent(event.as_raw_handle()) } == 0 {
        return Err(io::Error::last_os_error());
    }
    let mut overlapped = OVERLAPPED {
        hEvent: event.as_raw_handle(),
        ..OVERLAPPED::default()
    };
    let mut pending = Pending {
        socket: crate::poller::socket(socket),
        overlapped: &mut overlapped,
        active: false,
    };
    let mut dummy = 0u8;
    let buffer = WSABUF {
        len: 0,
        buf: &mut dummy,
    };
    let mut flags = 0;
    // SAFETY: a zero-byte request does not read or write payload storage.
    // The OVERLAPPED/event remain alive through Pending's cancel/drain. The
    // service provider captures WSABUF before WSARecv returns.
    let status = unsafe {
        WSARecv(
            pending.socket,
            &buffer,
            1,
            std::ptr::null_mut(),
            &mut flags,
            pending.overlapped,
            None,
        )
    };
    if status == SOCKET_ERROR {
        let code = unsafe { WSAGetLastError() };
        if code != WSA_IO_PENDING {
            return Err(io::Error::from_raw_os_error(code));
        }
    }
    pending.active = true;
    // kill can race between the caller's initial check and WSARecv. If its
    // first CancelIoEx ran before submission, this second check cancels the
    // newly submitted operation instead of leaving it parked forever.
    if cancelled.load(Ordering::Acquire) {
        pending.cancel();
    }
    if status == 0 || deadline.is_none() {
        return pending.complete(true).map(|_| ());
    }
    let deadline = deadline.expect("finite wait deadline");
    loop {
        let left = deadline.saturating_duration_since(Instant::now());
        if left.is_zero() {
            // Readiness may win the timeout race. No bytes were consumed;
            // let the caller perform recv and resolve data/EOF itself.
            return match pending.cancel_and_drain() {
                Ok(_) => Ok(()),
                Err(_) if cancelled.load(Ordering::Acquire) => {
                    Err(io::ErrorKind::ConnectionAborted.into())
                }
                Err(error) if error.raw_os_error() == Some(ERROR_OPERATION_ABORTED as i32) => {
                    Err(io::ErrorKind::TimedOut.into())
                }
                Err(error) => Err(error),
            };
        }
        // u32::MAX is INFINITE, so a finite timeout uses bounded chunks.
        let wait_ms = left.as_millis().max(1).min((u32::MAX - 1) as u128) as u32;
        match unsafe { WaitForSingleObject(event.as_raw_handle(), wait_ms) } {
            WAIT_OBJECT_0 => return pending.complete(true).map(|_| ()),
            WAIT_TIMEOUT => continue,
            WAIT_FAILED => return Err(io::Error::last_os_error()),
            _ => return Err(io::Error::other("unexpected receive event wait result")),
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::{Read, Write};

    #[test]
    fn cancellation_between_initial_check_and_submission_is_observed() {
        let listener = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let socket = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
        let (_peer, _) = listener.accept().unwrap();
        socket.set_nonblocking(true).unwrap();
        let event = event().unwrap();
        // TcpStreamBox has already checked false, then kill races before
        // WSARecv. The helper must observe that state AFTER submission.
        let cancelled = AtomicBool::new(true);
        let deadline = Some(Instant::now() + crate::testscale::dur_ms(100));
        let error = wait_readable(&socket, &event, deadline, &cancelled).unwrap_err();
        assert_eq!(error.raw_os_error(), Some(ERROR_OPERATION_ABORTED as i32));
    }

    #[test]
    fn readiness_does_not_consume_payload_or_hide_fin() {
        let listener = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let mut socket = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
        let (mut peer, _) = listener.accept().unwrap();
        socket.set_nonblocking(true).unwrap();
        let event = event().unwrap();
        let cancelled = AtomicBool::new(false);
        peer.write_all(b"ready").unwrap();
        peer.shutdown(std::net::Shutdown::Write).unwrap();

        let deadline = Some(Instant::now() + crate::testscale::dur_secs(2));
        wait_readable(&socket, &event, deadline, &cancelled).unwrap();
        socket.set_nonblocking(false).unwrap();
        socket
            .set_read_timeout(Some(crate::testscale::dur_secs(2)))
            .unwrap();
        let mut payload = [0u8; 5];
        socket.read_exact(&mut payload).unwrap();
        assert_eq!(&payload, b"ready", "readiness must leave all bytes queued");

        socket.set_nonblocking(true).unwrap();
        wait_readable(&socket, &event, deadline, &cancelled).unwrap();
        assert_eq!(socket.read(&mut payload).unwrap(), 0);
    }
}
