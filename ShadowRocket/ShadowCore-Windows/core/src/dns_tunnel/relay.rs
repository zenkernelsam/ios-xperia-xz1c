//! Plain DNS payloads over the selected node's datagram backend. The backend
//! owns its protocol framing; DNS must not add DoT framing or bypass the node.

use super::{DnsServer, Pooled};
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

    pub(super) fn packet_socket(&self) -> Option<poller::Socket> {
        match self {
            Self::Udp { sock, .. } | Self::Mdns(sock) => Some(poller::socket(sock)),
            Self::Relay(channel) => channel.poll_socket(),
            _ => None,
        }
    }

    pub(super) fn packet_wants_write(&self) -> bool {
        matches!(self, Self::Relay(channel) if channel.wants_write())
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

/// Compatibility exchange for a plan whose other transports are not yet
/// event driven. Relay requests are never re-sent as plain UDP or raw TCP.
pub(super) fn exchange(
    channel: &mut dyn crate::backend::Datagrams,
    query: &[u8],
    deadline: Instant,
) -> io::Result<Vec<u8>> {
    let mut sent = false;
    let mut buffer = vec![0u8; 65535];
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
        let fd = channel.poll_socket().ok_or_else(|| {
            io::Error::new(
                io::ErrorKind::Unsupported,
                "DNS relay backend has no readiness source",
            )
        })?;
        let mut fds = [PollFd::new(
            fd,
            POLLIN
                | if !sent || channel.wants_write() {
                    POLLOUT
                } else {
                    0
                },
        )];
        poller::poll(&mut fds, super::native_tcp::wait_ms(deadline))?;
    }
}
