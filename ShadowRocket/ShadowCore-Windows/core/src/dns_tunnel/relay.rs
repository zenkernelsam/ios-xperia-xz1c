//! Plain DNS payloads over the selected node's datagram backend. The backend
//! owns its protocol framing; DNS must not add DoT framing or bypass the node.

use super::{DnsServer, Pooled, Resolver};
use crate::poller::{self, PollFd, POLLIN, POLLOUT};
use std::io;
use std::net::SocketAddr;
use std::time::Instant;

impl Pooled {
    pub(super) fn is_packet_channel(&self) -> bool {
        matches!(self, Self::Udp { .. } | Self::Mdns(_) | Self::Relay(_))
    }

    pub(super) fn is_relay(&self) -> bool {
        matches!(self, Self::Relay(_))
    }

    pub(super) fn packet_poll_set(&self, out: &mut Vec<PollFd>, write: bool) {
        match self {
            Self::Udp { sock, .. } | Self::Mdns(sock) => out.push(PollFd::new(
                poller::socket(sock),
                POLLIN | if write { POLLOUT } else { 0 },
            )),
            Self::Relay(channel) => channel.poll_set(out, write),
            _ => {}
        }
    }

    pub(super) fn packet_on_ready(&mut self, event: &PollFd) -> io::Result<()> {
        match self {
            Self::Relay(channel) => channel.on_ready(event),
            _ => Ok(()),
        }
    }

    pub(super) fn recv_packet(&mut self, out: &mut [u8]) -> io::Result<usize> {
        match self {
            Self::Udp { sock, .. } | Self::Mdns(sock) => sock.recv(out),
            Self::Relay(channel) => channel.recv(out),
            _ => Err(io::ErrorKind::Unsupported.into()),
        }
    }

    pub(super) fn send_packet(&mut self, server: &DnsServer, wire: &[u8]) -> io::Result<()> {
        let n = match self {
            Self::Udp { sock, .. } => sock.send(wire)?,
            Self::Mdns(sock) => {
                let target =
                    SocketAddr::new(server.host.parse().map_err(io::Error::other)?, server.port);
                sock.send_to(wire, target)?
            }
            Self::Relay(channel) => return channel.send(wire),
            _ => return Err(io::ErrorKind::Unsupported.into()),
        };
        if n == wire.len() {
            Ok(())
        } else {
            Err(io::ErrorKind::WriteZero.into())
        }
    }
}

impl Resolver {
    pub(super) fn idle_relay_usable(&mut self, pooled: &mut Pooled) -> bool {
        self.native_poll.clear();
        pooled.packet_poll_set(&mut self.native_poll, false);
        !self.native_poll.is_empty()
            && poller::poll(&mut self.native_poll, 0).is_ok()
            && self
                .native_poll
                .iter()
                .filter(|event| event.revents != 0)
                .all(|event| pooled.packet_on_ready(event).is_ok())
    }

    pub(super) fn take_query_socket(&mut self, server: &DnsServer) -> io::Result<Pooled> {
        if let Some(mut pooled) = self.sockets.remove(server.address()) {
            // Idle pooled sockets are not owned by an active query loop. Before
            // reusing a relay, consume an already-reported control FIN/error;
            // no new DNS payload may go to that expired association. Reuse the
            // poll vector, and do no extra socket call on ordinary UDP/TCP.
            let healthy = if pooled.is_relay() {
                self.idle_relay_usable(&mut pooled)
            } else {
                true
            };
            if healthy {
                return Ok(pooled);
            }
        }
        self.dial_query_socket(server)
    }
}

/// Compatibility exchange for a plan whose other transports are not yet
/// event driven. Relay requests are never re-sent as plain UDP or raw TCP.
pub(super) fn exchange(
    channel: &mut dyn crate::backend::Datagrams,
    query: &[u8],
    deadline: Instant,
) -> io::Result<Vec<u8>> {
    let mut sent = false;
    let mut buffer = vec![0u8; 65535];
    let mut fds = Vec::new();
    channel.poll_set(&mut fds, false);
    if fds.is_empty() {
        return Err(io::Error::new(
            io::ErrorKind::Unsupported,
            "DNS relay backend has no readiness source",
        ));
    }
    // This compatibility path can also borrow a retained association.
    poller::poll(&mut fds, 0)?;
    for event in fds.iter().filter(|event| event.revents != 0) {
        channel.on_ready(event)?;
    }
    loop {
        if Instant::now() >= deadline {
            return Err(io::ErrorKind::TimedOut.into());
        }
        if !sent {
            match channel.send(query) {
                Ok(()) => sent = true,
                Err(e)
                    if matches!(
                        e.kind(),
                        io::ErrorKind::WouldBlock | io::ErrorKind::Interrupted
                    ) => {}
                Err(e) => return Err(e),
            }
        }
        for _ in 0..32 {
            match channel.recv(&mut buffer) {
                Ok(n) if sent && n >= 12 && buffer[..2] == query[..2] => {
                    return Ok(buffer[..n].to_vec())
                }
                Ok(_) => {}
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => break,
                Err(e) if e.kind() == io::ErrorKind::Interrupted => continue,
                Err(e) => return Err(e),
            }
        }
        fds.clear();
        channel.poll_set(&mut fds, !sent);
        poller::poll(&mut fds, super::native_tcp::wait_ms(deadline))?;
        for event in fds.iter().filter(|event| event.revents != 0) {
            channel.on_ready(event)?;
        }
    }
}
