//! A query stop flag with an event-driven wakeup for native socket waits.

use crate::poller;
use std::io;
use std::net::UdpSocket;
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::Arc;

struct State {
    stopped: AtomicBool,
    receive: UdpSocket,
    send: UdpSocket,
}

#[derive(Clone)]
pub(super) struct Cancel(Arc<State>);

impl Cancel {
    pub(super) fn new() -> io::Result<Self> {
        let receive = UdpSocket::bind("127.0.0.1:0")?;
        let send = UdpSocket::bind("127.0.0.1:0")?;
        receive.connect(send.local_addr()?)?;
        send.connect(receive.local_addr()?)?;
        receive.set_nonblocking(true)?;
        send.set_nonblocking(true)?;
        Ok(Self(Arc::new(State {
            stopped: AtomicBool::new(false),
            receive,
            send,
        })))
    }

    pub(super) fn stop(&self) {
        if !self.0.stopped.swap(true, Ordering::AcqRel) {
            // A full send queue already has a wakeup pending. The flag is
            // authoritative, including a stop racing with poll registration.
            let _ = self.0.send.send(&[1]);
        }
    }

    pub(super) fn stopped(&self) -> bool {
        self.0.stopped.load(Ordering::Acquire)
    }

    pub(super) fn socket(&self) -> poller::Socket {
        poller::socket(&self.0.receive)
    }
}
