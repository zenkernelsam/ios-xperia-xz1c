//! Fine QUIC deadlines without changing the system timer resolution.
//!
//! An overlapped zero-byte MSG_PEEK receive observes UDP readiness without
//! consuming a datagram or replacing another poller's WSAEventSelect event.
//! Each waiting thread reuses its own event/timer. Every pending receive is
//! completed or cancelled and drained before its stack OVERLAPPED is released.

use std::cell::OnceCell;
use std::io;
use std::net::UdpSocket;
use std::os::windows::io::{AsRawHandle, FromRawHandle, OwnedHandle};
use std::sync::atomic::{AtomicBool, Ordering};
use std::time::{Duration, Instant};
use windows_sys::Win32::Foundation::{ERROR_OPERATION_ABORTED, WAIT_FAILED, WAIT_OBJECT_0};
use windows_sys::Win32::Networking::WinSock::{
    WSAGetLastError, WSAGetOverlappedResult, WSARecv, MSG_PEEK, SOCKET_ERROR, WSABUF, WSAEMSGSIZE,
    WSA_IO_INCOMPLETE, WSA_IO_PENDING,
};
use windows_sys::Win32::System::Threading::{
    CancelWaitableTimer, CreateEventW, CreateWaitableTimerExW, ResetEvent, SetWaitableTimerEx,
    WaitForMultipleObjects, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, INFINITE, TIMER_ALL_ACCESS,
};
use windows_sys::Win32::System::IO::{CancelIoEx, OVERLAPPED};

struct Handles {
    readable: OwnedHandle,
    timer: OwnedHandle,
}

impl Handles {
    fn create() -> Option<Self> {
        let timer = unsafe {
            CreateWaitableTimerExW(
                std::ptr::null(),
                std::ptr::null(),
                CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                TIMER_ALL_ACCESS,
            )
        };
        if timer.is_null() {
            return None;
        }
        // SAFETY: both APIs return fresh kernel handles; OwnedHandle closes
        // each on thread exit, or on an unsuccessful initialization.
        let timer = unsafe { OwnedHandle::from_raw_handle(timer) };
        let readable = unsafe { CreateEventW(std::ptr::null(), 1, 0, std::ptr::null()) };
        if readable.is_null() {
            return None;
        }
        Some(Self {
            readable: unsafe { OwnedHandle::from_raw_handle(readable) },
            timer,
        })
    }
}

thread_local! {
    static HANDLES: OnceCell<Option<Handles>> = const { OnceCell::new() };
}

#[derive(Debug, PartialEq, Eq)]
pub(super) enum Wake {
    Socket,
    Timer,
}

struct Pending<'a> {
    socket: &'a UdpSocket,
    overlapped: &'a mut OVERLAPPED,
    active: bool,
}

impl Pending<'_> {
    fn complete(&mut self) -> io::Result<()> {
        let mut bytes = 0;
        let mut flags = 0;
        let ok = unsafe {
            WSAGetOverlappedResult(
                crate::poller::socket(self.socket),
                self.overlapped,
                &mut bytes,
                1,
                &mut flags,
            )
        };
        if ok != 0 {
            self.active = false;
            return Ok(());
        }
        let error = unsafe { WSAGetLastError() };
        if error != WSA_IO_INCOMPLETE {
            self.active = false;
        }
        // A nonempty UDP packet does not fit the zero-byte peek. It is
        // still queued, and EMSGSIZE is exactly the readiness indication.
        if error == WSAEMSGSIZE {
            Ok(())
        } else {
            Err(io::Error::from_raw_os_error(error))
        }
    }

    fn cancel_and_drain(&mut self) -> io::Result<()> {
        unsafe { CancelIoEx(crate::poller::socket(self.socket) as _, self.overlapped) };
        loop {
            let result = self.complete();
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

struct ArmedTimer<'a>(&'a OwnedHandle);
impl Drop for ArmedTimer<'_> {
    fn drop(&mut self) {
        unsafe { CancelWaitableTimer(self.0.as_raw_handle()) };
    }
}

struct PeekGuard<'a>(&'a AtomicBool);
impl Drop for PeekGuard<'_> {
    fn drop(&mut self) {
        self.0.store(false, Ordering::Release);
    }
}

fn relative_due(wait: Duration) -> i64 {
    -(wait.as_nanos().div_ceil(100).max(1).min(i64::MAX as u128) as i64)
}

pub(super) fn wait_readable(
    socket: &UdpSocket,
    peek_active: &AtomicBool,
    timeout: Duration,
) -> io::Result<Wake> {
    if timeout.is_zero() {
        return Ok(Wake::Timer);
    }
    let deadline = Instant::now() + timeout;
    // Winsock completes only one outstanding peek for a received datagram.
    // A sibling uses level-triggered poll instead of reserving another
    // receive; the active peeker still services the precise QUIC deadline.
    // This gate is per socket and only touched when an operation parks.
    if peek_active
        .compare_exchange(false, true, Ordering::Acquire, Ordering::Relaxed)
        .is_err()
    {
        return crate::poller::poll_one(
            crate::poller::socket(socket),
            crate::poller::POLLIN,
            super::poll_millis(timeout),
        )
        .map(|events| {
            if events != 0 {
                Wake::Socket
            } else {
                Wake::Timer
            }
        });
    }
    let _peek = PeekGuard(peek_active);
    HANDLES.with(|slot| {
        let handles = slot
            .get_or_init(Handles::create)
            .as_ref()
            .ok_or_else(|| io::Error::from(io::ErrorKind::Unsupported))?;
        if unsafe { ResetEvent(handles.readable.as_raw_handle()) } == 0 {
            return Err(io::Error::last_os_error());
        }
        let mut overlapped = OVERLAPPED {
            hEvent: handles.readable.as_raw_handle(),
            ..OVERLAPPED::default()
        };
        let mut pending = Pending {
            socket,
            overlapped: &mut overlapped,
            active: false,
        };
        let mut dummy = 0u8;
        let buffer = WSABUF {
            len: 0,
            buf: &mut dummy,
        };
        let mut flags = MSG_PEEK as u32;
        // SAFETY: no payload storage is accessed. The borrowed socket,
        // event and OVERLAPPED outlive Pending's completion/cancellation.
        let status = unsafe {
            WSARecv(
                crate::poller::socket(socket),
                &buffer,
                1,
                std::ptr::null_mut(),
                &mut flags,
                pending.overlapped,
                None,
            )
        };
        if status == SOCKET_ERROR {
            let error = unsafe { WSAGetLastError() };
            if error == WSAEMSGSIZE {
                return Ok(Wake::Socket);
            }
            if error != WSA_IO_PENDING {
                return Err(io::Error::from_raw_os_error(error));
            }
        }
        pending.active = true;
        if status == 0 {
            return pending.complete().map(|_| Wake::Socket);
        }
        let due = relative_due(deadline.saturating_duration_since(Instant::now()));
        if unsafe {
            SetWaitableTimerEx(
                handles.timer.as_raw_handle(),
                &due,
                0,
                None,
                std::ptr::null(),
                std::ptr::null(),
                0,
            )
        } == 0
        {
            return Err(io::Error::last_os_error());
        }
        let _timer = ArmedTimer(&handles.timer);
        let events = [
            handles.readable.as_raw_handle(),
            handles.timer.as_raw_handle(),
        ];
        match unsafe { WaitForMultipleObjects(2, events.as_ptr(), 0, INFINITE) } {
            WAIT_OBJECT_0 => pending.complete().map(|_| Wake::Socket),
            value if value == WAIT_OBJECT_0 + 1 => match pending.cancel_and_drain() {
                Ok(()) => Ok(Wake::Socket), // arrival won the timeout race
                Err(e) if e.raw_os_error() == Some(ERROR_OPERATION_ABORTED as i32) => {
                    Ok(Wake::Timer)
                }
                Err(e) => Err(e),
            },
            WAIT_FAILED => Err(io::Error::last_os_error()),
            _ => Err(io::Error::other("unexpected QUIC wait result")),
        }
    })
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::sync::{Arc, Barrier};

    #[test]
    fn relative_deadline_rounds_up_and_never_becomes_absolute() {
        assert_eq!(relative_due(Duration::ZERO), -1);
        assert_eq!(relative_due(Duration::from_nanos(101)), -2);
        assert_eq!(relative_due(Duration::from_millis(1)), -10_000);
        assert_eq!(relative_due(Duration::MAX), -i64::MAX);
    }

    #[test]
    fn timed_out_peeks_do_not_consume_later_datagrams() {
        check_timed_out_peeks(false);
    }

    #[test]
    fn connected_peeks_preserve_the_peer_datagram() {
        check_timed_out_peeks(true);
    }

    fn check_timed_out_peeks(connected: bool) {
        let receiver = UdpSocket::bind("127.0.0.1:0").unwrap();
        receiver.set_nonblocking(true).unwrap();
        let active = AtomicBool::new(false);
        let sender = UdpSocket::bind("127.0.0.1:0").unwrap();
        if connected {
            receiver.connect(sender.local_addr().unwrap()).unwrap();
        }
        for size in [0, 1, 1200, 8192] {
            assert_eq!(
                wait_readable(&receiver, &active, Duration::from_millis(1)).unwrap(),
                Wake::Timer
            );
            let payload = vec![0x5a; size];
            sender
                .send_to(&payload, receiver.local_addr().unwrap())
                .unwrap();
            assert_eq!(
                wait_readable(&receiver, &active, crate::testscale::dur_secs(2)).unwrap(),
                Wake::Socket
            );
            let mut buf = [0u8; 8192];
            let n = receiver.recv(&mut buf).unwrap();
            assert_eq!(&buf[..n], payload);
            assert_eq!(
                receiver.recv(&mut buf).unwrap_err().kind(),
                io::ErrorKind::WouldBlock
            );
        }
    }

    #[test]
    fn concurrent_peeks_leave_the_same_packet_for_the_driver() {
        let receiver = Arc::new(UdpSocket::bind("127.0.0.1:0").unwrap());
        receiver.set_nonblocking(true).unwrap();
        let active = Arc::new(AtomicBool::new(false));
        let barrier = Arc::new(Barrier::new(3));
        let workers: Vec<_> = (0..2)
            .map(|_| {
                let socket = receiver.clone();
                let ready = barrier.clone();
                let active = active.clone();
                std::thread::spawn(move || {
                    ready.wait();
                    let start = Instant::now();
                    let wake =
                        wait_readable(&socket, &active, crate::testscale::dur_secs(2)).unwrap();
                    assert!(start.elapsed() < crate::testscale::dur_secs(1));
                    wake
                })
            })
            .collect();
        let sender = UdpSocket::bind("127.0.0.1:0").unwrap();
        barrier.wait();
        sender
            .send_to(b"both-waiters", receiver.local_addr().unwrap())
            .unwrap();
        for worker in workers {
            assert_eq!(worker.join().unwrap(), Wake::Socket);
        }
        let mut buf = [0u8; 64];
        let n = receiver.recv(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"both-waiters");
        assert!(!active.load(Ordering::Acquire));
    }

    #[test]
    fn a_sibling_poll_does_not_release_the_active_peek() {
        let receiver = UdpSocket::bind("127.0.0.1:0").unwrap();
        receiver.set_nonblocking(true).unwrap();
        let sender = UdpSocket::bind("127.0.0.1:0").unwrap();
        let active = AtomicBool::new(true);
        sender
            .send_to(b"queued", receiver.local_addr().unwrap())
            .unwrap();
        assert_eq!(
            wait_readable(&receiver, &active, crate::testscale::dur_secs(2)).unwrap(),
            Wake::Socket
        );
        assert!(active.load(Ordering::Acquire));
        let mut buf = [0u8; 16];
        let n = receiver.recv(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"queued");
    }

    #[test]
    #[ignore = "timing probe; run alone with --ignored --nocapture"]
    fn high_resolution_wait_probe() {
        let receiver = UdpSocket::bind("127.0.0.1:0").unwrap();
        receiver.set_nonblocking(true).unwrap();
        let active = AtomicBool::new(false);
        let mut samples = Vec::new();
        for _ in 0..20 {
            let started = Instant::now();
            assert_eq!(
                wait_readable(&receiver, &active, Duration::from_millis(1)).unwrap(),
                Wake::Timer
            );
            samples.push(started.elapsed().as_secs_f64() * 1000.0);
        }
        eprintln!("QUIC_HIGH_RES_WAIT_MS {}", serde_json::json!(samples));
    }
}
