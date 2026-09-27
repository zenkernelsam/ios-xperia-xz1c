//! U6: one UDP socket per flow (§2.5's `sockets` table).
//!
//! The engine keeps a dictionary of `relayKey -> DLWUdpRuleMeta` and hands each flow
//! its own socket: `prepareRelayPacket:` looks the key up, and if there is a socket it
//! writes the packet into it, otherwise it matches rules and opens one. These are the
//! sockets, one connected and non-blocking datagram socket per flow.
//!
//! Two properties are deliberate rather than incidental. The sockets are *connected*,
//! so the kernel drops datagrams from anyone but the destination - a UDP flow has no
//! handshake to tell it otherwise, and this is the only filter it gets for free. And
//! they are non-blocking with a descriptor to hand out, so the same poll loop that
//! drives a flow's TCP side can drive this side too instead of blocking on one flow
//! while the rest of the tunnel waits.
//!
//! What is not here: the relay framing. A flow that goes out through a proxy needs its
//! datagrams wrapped by the backend (`backendXUDPPacket` in the engine, which the port
//! spec lists as its own layer), and that layer does not exist yet.

use crate::udp::Destination;
use crate::udp_packet::udp_header_length;
use std::collections::HashMap;
use std::io;
use std::net::SocketAddr;
use std::net::UdpSocket;

/// One flow's socket.
struct Flow {
    socket: UdpSocket,
    destination: Destination,
    /// Where the datagrams actually go. The destination's `host` is what the flow is
    /// keyed on and may be a name; this is what it resolved to.
    at: SocketAddr,
    last_active: u64,
    /// `udpPacketHeader` — the packet that opened the flow, kept so a close that
    /// was not the client's own ICMP can answer it with `rejectPacket:type:1`.
    packet: Vec<u8>,
}

/// The table of live flows.
pub struct Relay {
    flows: HashMap<String, Flow>,
    active_timeout: u64,
}

impl Relay {
    pub fn new(active_timeout: u64) -> Relay {
        Relay {
            flows: HashMap::new(),
            active_timeout,
        }
    }

    /// `setTimeout:` → `activeTimeout` — the setter the options pass applies.
    pub fn set_active_timeout(&mut self, timeout: u64) {
        self.active_timeout = timeout;
    }

    /// Send one datagram, opening a flow on first use.
    ///
    /// `packet` is the whole datagram the client sent, stored on a new flow the way
    /// `initWithDestination:port:sport:isDomain:packet:` files it - the header a
    /// later close quotes in its ICMP answer. Existing flows keep their first one.
    ///
    /// Returns whether a socket was opened, which is the caller's signal that this
    /// destination is new - the point at which the engine matches rules and the point
    /// at which a caller might want to account for a socket.
    pub fn send_to(
        &mut self,
        destination: Destination,
        at: SocketAddr,
        payload: &[u8],
        packet: &[u8],
        now: u64,
    ) -> Result<bool, String> {
        let key = destination.key();
        let opened = !self.flows.contains_key(&key);
        if opened {
            let socket =
                bind_for(&at).map_err(|e| format!("cannot open a UDP flow to {at}: {e}"))?;
            // Connected, so only the destination's datagrams are ever delivered here.
            socket
                .connect(at)
                .map_err(|e| format!("cannot connect a UDP flow to {at}: {e}"))?;
            socket.set_nonblocking(true).map_err(|e| e.to_string())?;
            self.flows.insert(
                key.clone(),
                Flow {
                    socket,
                    destination,
                    at,
                    last_active: now,
                    packet: packet.to_vec(),
                },
            );
        }
        let flow = self.flows.get_mut(&key).expect("just inserted");
        flow.last_active = now;
        flow.socket
            .send(payload)
            .map_err(|e| format!("cannot send to {at}: {e}"))?;
        Ok(opened)
    }

    /// Read one datagram for a flow.
    ///
    /// `WouldBlock` is passed through rather than swallowed: the flow has nothing to
    /// read *yet*, and a poll loop has to be able to tell that from a flow that has
    /// ended.
    pub fn recv_from(&mut self, key: &str, buf: &mut [u8], now: u64) -> io::Result<Option<usize>> {
        let Some(flow) = self.flows.get_mut(key) else {
            return Ok(None);
        };
        let n = flow.socket.recv(buf)?;
        flow.last_active = now;
        Ok(Some(n))
    }

    pub fn get(&self, key: &str) -> Option<&Destination> {
        self.flows.get(key).map(|f| &f.destination)
    }

    /// Where a flow's datagrams go, which a reply path needs in order to say which
    /// destination a datagram came from.
    pub fn destination_of(&self, key: &str) -> Option<SocketAddr> {
        self.flows.get(key).map(|f| f.at)
    }

    /// A descriptor a poll loop can wait on, so a tunnel waits on its UDP flows and
    /// its TCP flows the same way.
    pub fn poll_socket(&self, key: &str) -> Option<crate::poller::Socket> {
        self.flows
            .get(key)
            .map(|f| crate::poller::socket(&f.socket))
    }

    pub fn poll_set(&self, out: &mut Vec<crate::poller::PollFd>) {
        for flow in self.flows.values() {
            out.push(crate::poller::PollFd::new(
                crate::poller::socket(&flow.socket),
                crate::poller::POLLIN,
            ));
        }
    }

    /// Every live flow, so a poll loop can wait on all of them at once rather than
    /// asking again.
    pub fn keys(&self) -> Vec<String> {
        self.flows.keys().cloned().collect()
    }

    /// The flow's `udpPacketHeader` — the opening packet's header bytes,
    /// which `packetWithHeader:data:` patches into every reply. Nothing
    /// returns for a key with no flow, the `nil`-header drop the delegate
    /// path logs.
    pub fn header_of(&self, key: &str) -> Option<Vec<u8>> {
        let flow = self.flows.get(key)?;
        let hdr = &flow.packet[..udp_header_length(&flow.packet).min(flow.packet.len())];
        Some(hdr.to_vec())
    }

    /// One flow's last-activity stamp — `lastActive` on the relay socket, read for
    /// the oldest-first eviction `closeAnySockets` runs.
    pub fn last_active(&self, key: &str) -> Option<u64> {
        self.flows.get(key).map(|f| f.last_active)
    }

    /// All live keys ordered oldest-activity first — the order
    /// `keysSortedByValueUsingComparator:` produces for `closeAnySockets`.
    pub fn keys_oldest_first(&self) -> Vec<String> {
        let mut aged: Vec<(String, u64)> = self
            .flows
            .iter()
            .map(|(k, f)| (k.clone(), f.last_active))
            .collect();
        aged.sort_by_key(|(_, at)| *at);
        aged.into_iter().map(|(k, _)| k).collect()
    }

    /// Close one flow by key, the way an ICMP unreachable asks for it.
    ///
    /// Returns the flow's stored opening packet when anything lived under the key:
    /// an unreachable can name a flow that is already gone, and that is not an
    /// error. `closeSocketForKey:timeout:` only answers the packet when the close
    /// is a timeout or a remote end - the ICMP-teardown caller discards it.
    pub fn remove(&mut self, key: &str) -> Option<Vec<u8>> {
        self.flows.remove(key).map(|f| f.packet)
    }

    /// Close flows that have been idle for longer than the timeout.
    ///
    /// Nothing else closes a UDP flow - there is no FIN to wait for - so this is what
    /// bounds the number of sockets a client can make the device hold open.
    ///
    /// Returns the opening packets of the closed flows. `closeIdleSockets` calls
    /// `closeSocketForKey:timeout:` with `timeout = YES`, and that path answers each
    /// closed flow's stored header with `rejectPacket:type:1` - an ICMP
    /// time-exceeded, not a refusal.
    pub fn reap(&mut self, now: u64) -> Vec<Vec<u8>> {
        let timeout = self.active_timeout;
        let mut closed = Vec::new();
        self.flows.retain(|_, flow| {
            let keep = now.saturating_sub(flow.last_active) < timeout;
            if !keep {
                closed.push(std::mem::take(&mut flow.packet));
            }
            keep
        });
        closed
    }

    pub fn len(&self) -> usize {
        self.flows.len()
    }

    pub fn is_empty(&self) -> bool {
        self.flows.is_empty()
    }
}

/// Bind the local side of a flow: the same address family as its destination, on any
/// port the kernel will give.
fn bind_for(at: &SocketAddr) -> io::Result<UdpSocket> {
    let local: SocketAddr = if at.is_ipv4() {
        "0.0.0.0:0".parse().expect("v4 bind")
    } else {
        "[::]:0".parse().expect("v6 bind")
    };
    UdpSocket::bind(local)
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::thread;
    use std::time::{Duration, Instant};

    /// A UDP server that echoes what it is sent, for a bounded number of datagrams - so
    /// a test ends when its work is done rather than when a read timeout expires, and so
    /// the count it returns means something.
    fn echo(serves: usize) -> (SocketAddr, thread::JoinHandle<usize>) {
        let sock = UdpSocket::bind("127.0.0.1:0").expect("bind echo");
        let at = sock.local_addr().expect("addr");
        let handle = thread::spawn(move || {
            let mut buf = [0u8; 2048];
            let mut seen = 0;
            while seen < serves {
                let Ok((n, from)) = sock.recv_from(&mut buf) else {
                    return seen;
                };
                seen += 1;
                let _ = sock.send_to(&buf[..n], from);
            }
            seen
        });
        (at, handle)
    }

    fn dest(host: &str, port: u16, sport: u16) -> Destination {
        Destination {
            host: host.into(),
            port,
            sport,
            is_domain: false,
            dst_ip: host
                .parse()
                .unwrap_or(std::net::Ipv4Addr::UNSPECIFIED)
                .into(),
        }
    }

    /// A datagram goes out, comes back, and the flow it travelled on is the one the key
    /// names.
    #[test]
    fn a_datagram_goes_out_and_comes_back_on_one_flow() {
        let (server, handle) = echo(1);
        let mut relay = Relay::new(30);
        let d = dest("127.0.0.1", server.port(), 40000);
        let key = d.key();

        assert!(
            relay.send_to(d, server, b"ping", b"pk", 0).expect("send"),
            "the first datagram opens the flow"
        );
        assert_eq!(relay.len(), 1);

        let mut buf = [0u8; 64];
        let n = wait_for(&mut relay, &key, &mut buf, 500).expect("the echo came back");
        assert_eq!(&buf[..n], b"ping");
        assert_eq!(relay.destination_of(&key), Some(server));
        drop(relay);
        let seen = handle.join().expect("echo");
        assert_eq!(seen, 1);
    }

    /// A second datagram to the same place reuses the socket: a flow is per destination
    /// and client port, not per datagram.
    #[test]
    fn one_flow_per_destination_and_client_port() {
        // Three datagrams go out: two on the first flow and one on the second.
        let (server, handle) = echo(3);
        let mut relay = Relay::new(30);
        let d = dest("127.0.0.1", server.port(), 40000);
        let key = d.key();

        assert!(relay
            .send_to(d.clone(), server, b"one", b"pk", 0)
            .expect("send"));
        assert!(
            !relay.send_to(d, server, b"two", b"pk", 1).expect("send"),
            "the second datagram uses the flow that exists"
        );
        assert_eq!(relay.len(), 1);

        // And a different client port is a different flow, even to the same place.
        let other = dest("127.0.0.1", server.port(), 40001);
        let other_key = other.key();
        assert!(relay
            .send_to(other, server, b"three", b"pk", 1)
            .expect("send"));
        assert_eq!(relay.len(), 2, "two keys, two sockets");
        assert!(relay.poll_socket(&key).is_some());

        // Each flow reads its own reply, which is what proves the two sockets are
        // separate rather than one socket with two keys on it.
        let mut buf = [0u8; 64];
        let n = wait_for(&mut relay, &key, &mut buf, 500).expect("the first flow's echo");
        assert_eq!(&buf[..n], b"one");
        let n = wait_for(&mut relay, &other_key, &mut buf, 500).expect("the second flow's echo");
        assert_eq!(&buf[..n], b"three");
        drop(relay);
        let _ = handle.join();
    }

    /// A flow with nothing to read reports would-block rather than blocking: that is
    /// what lets one thread drive many flows. Whether the echo has landed yet is a
    /// race, and a connected socket that gets an ICMP refusal reports that instead, so
    /// the outcome is not asserted - only that the call came back at once.
    #[test]
    fn a_flow_with_nothing_to_read_does_not_block() {
        let (server, handle) = echo(1);
        let mut relay = Relay::new(30);
        let d = dest("127.0.0.1", server.port(), 40000);
        let key = d.key();
        relay
            .send_to(d, server, b"request", b"pk", 0)
            .expect("send");

        let mut buf = [0u8; 64];
        let started = Instant::now();
        let _ = relay.recv_from(&key, &mut buf, 0);
        assert!(
            started.elapsed() < Duration::from_millis(200),
            "recv must not wait"
        );

        // A key nobody opened is not an error, it is an answer of "no such flow".
        assert!(relay
            .recv_from("nobody:1:2", &mut buf, 0)
            .expect("no flow")
            .is_none());
        drop(relay);
        let _ = handle.join();
    }

    /// Idle flows are closed by the table, because nothing else will close them.
    #[test]
    fn an_idle_flow_is_closed_by_the_table() {
        let (server, handle) = echo(2);
        let mut relay = Relay::new(10);
        let d = dest("127.0.0.1", server.port(), 40000);
        let key = d.key();
        relay
            .send_to(d.clone(), server, b"x", b"pk", 0)
            .expect("send");

        assert!(relay.reap(9).is_empty(), "still inside the timeout");
        relay.send_to(d, server, b"y", b"pk", 8).expect("send");
        assert!(
            relay.reap(17).is_empty(),
            "nine seconds after the last datagram"
        );
        assert_eq!(relay.reap(18).len(), 1, "ten seconds after it");
        assert!(relay.is_empty());
        assert!(relay.poll_socket(&key).is_none());

        drop(relay);
        let _ = handle.join();
    }

    /// Poll a flow until a datagram arrives or the deadline passes. The loop is the
    /// point: a reply from a real socket is not there the instant the request leaves.
    fn wait_for(relay: &mut Relay, key: &str, buf: &mut [u8], millis: u64) -> Option<usize> {
        let deadline = Instant::now() + Duration::from_millis(millis.max(1));
        while Instant::now() < deadline {
            match relay.recv_from(key, buf, 0) {
                Ok(Some(n)) => return Some(n),
                Ok(None) => return None,
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    thread::sleep(Duration::from_millis(2));
                }
                Err(e) => panic!("recv: {e}"),
            }
        }
        None
    }
}
