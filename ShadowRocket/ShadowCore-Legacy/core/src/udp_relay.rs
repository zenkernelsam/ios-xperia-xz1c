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
//! What is not here: nothing about the framings themselves - both of the engine's answers to "UDP to a
//! node" are carried here. A flow whose rule sends it to a proxy carries framed datagrams over a
//! *stream* instead of a socket: the UoT framings that SS, AnyTLS and HTTP2 use, or XUDP, which VMess
//! and VLESS use (`analysis/FORMATS_RECOVERED.md` §8). They differ in every byte and in nothing this
//! file does, which is why `Carrier::Framed` holds a [`Framer`] rather than a version.

use crate::io_util::Stream;
use crate::udp::Destination;
use std::collections::HashMap;
use std::io;
use std::net::SocketAddr;
use std::net::UdpSocket;
#[cfg(unix)]
use std::os::fd::AsRawFd;

/// What carries one flow's datagrams.
///
/// Two shapes, because a datagram can leave this device two ways. The direct way is a connected UDP
/// socket: one send, one datagram, no buffering to think about. The proxied way is a **stream** that
/// carries framed datagrams, which is what a node asked for UDP over TCP gives back (§2.5, and the
/// framings in `FORMATS_RECOVERED.md` §8) - and a stream needs three things a socket does not: a
/// queue for what it would not take yet, a buffer for what has been read and not parsed, and the
/// writer that remembers whether version two's odd first frame has gone out.
/// Which framing a framed carrier speaks.
///
/// Two, because the engine has two answers to "UDP to a node": the UoT framings, and XUDP. They differ
/// in every byte and in nothing the flow table cares about, which is why the carrier holds a framer
/// rather than a version.
pub enum Framer {
    Uot {
        version: crate::uot::Version,
        writer: crate::uot::Writer,
    },
    Xudp {
        writer: crate::xudp::Writer,
    },
}

impl Framer {
    /// One datagram, framed. `target` is the UoT arm's - every frame there carries the address - while
    /// the XUDP arm's writer already holds it, because that framing names a destination once.
    fn frame(&mut self, target: &crate::uot::Target, payload: &[u8]) -> Result<Vec<u8>, String> {
        match self {
            Framer::Uot { writer, .. } => writer.frame(target, payload),
            Framer::Xudp { writer } => writer.frame(payload),
        }
    }

    /// Every whole datagram in `bytes`, and how many bytes they took.
    fn parse(&mut self, bytes: &[u8]) -> Result<(Vec<Vec<u8>>, usize), String> {
        match self {
            Framer::Uot { version, .. } => {
                let mut datagrams = Vec::new();
                let mut at = 0usize;
                loop {
                    let parsed = match version {
                        crate::uot::Version::V1 => crate::uot::parse_v1(&bytes[at..]),
                        crate::uot::Version::V2 => crate::uot::parse_v2(&bytes[at..]),
                    }?;
                    match parsed {
                        crate::uot::Parsed::NeedMore => return Ok((datagrams, at)),
                        crate::uot::Parsed::Frame(datagram, used) => {
                            datagrams.push(datagram.payload);
                            at += used;
                        }
                    }
                }
            }
            Framer::Xudp { .. } => {
                let (frames, used) = crate::xudp::parse_all(bytes)?;
                Ok((
                    frames.into_iter().map(|frame| frame.payload).collect(),
                    used,
                ))
            }
        }
    }
}

enum Carrier {
    Socket(UdpSocket),
    Framed {
        stream: Box<dyn Stream>,
        framer: Framer,
        /// Framed bytes the stream has not taken yet.
        out: Vec<u8>,
        out_off: usize,
        /// Bytes read but not yet a whole frame.
        inbox: Vec<u8>,
        /// Datagrams parsed out of the inbox and waiting to be handed over, because one read can hold
        /// several of them and `recv_from` hands over one at a time.
        ready: std::collections::VecDeque<Vec<u8>>,
    },
}

/// One flow's carrier, destination and clock.
struct Flow {
    carrier: Carrier,
    destination: Destination,
    /// Where the datagrams actually go. The destination's `host` is what the flow is
    /// keyed on and may be a name; this is what it resolved to. Unused by a UoT flow, whose
    /// destination travels in its frames.
    at: SocketAddr,
    last_active: u64,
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

    /// Send one datagram, opening a flow on first use.
    ///
    /// Returns whether a socket was opened, which is the caller's signal that this
    /// destination is new - the point at which the engine matches rules and the point
    /// at which a caller might want to account for a socket.
    pub fn send_to(
        &mut self,
        destination: Destination,
        at: SocketAddr,
        payload: &[u8],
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
                    carrier: Carrier::Socket(socket),
                    destination,
                    at,
                    last_active: now,
                },
            );
        }
        let flow = self.flows.get_mut(&key).expect("just inserted");
        flow.last_active = now;
        match &mut flow.carrier {
            Carrier::Socket(socket) => {
                socket
                    .send(payload)
                    .map_err(|e| format!("cannot send to {at}: {e}"))?;
            }
            // A datagram to a framed flow that has not opened one is a caller error rather than
            // something to guess at: the stream is what decides the framing and the destination.
            Carrier::Framed { .. } => {
                return Err(format!(
                    "the flow to {at} carries framed datagrams; send through its stream"
                ))
            }
        }
        Ok(opened)
    }

    /// Send one datagram through a **stream** that carries framed datagrams, opening the flow on first
    /// use with the framing the node expects.
    ///
    /// The stream is the caller's: it is the backend that knows how to dial a node and which name asks
    /// it for UDP over TCP (`uot::Version::address`). What this does is the part that belongs to the
    /// flow table - the key, the writer's first-frame state, and the queue for a stream that is not
    /// ready to take bytes.
    pub fn send_through(
        &mut self,
        destination: Destination,
        framer: Framer,
        stream: Box<dyn Stream>,
        payload: &[u8],
        now: u64,
    ) -> Result<bool, String> {
        let key = destination.key();
        let opened = !self.flows.contains_key(&key);
        if opened {
            stream
                .set_nonblocking(true)
                .map_err(|e| format!("cannot make the flow's stream non-blocking: {e}"))?;
            self.flows.insert(
                key.clone(),
                Flow {
                    carrier: Carrier::Framed {
                        stream,
                        framer,
                        out: Vec::new(),
                        out_off: 0,
                        inbox: Vec::new(),
                        ready: std::collections::VecDeque::new(),
                    },
                    destination,
                    at: SocketAddr::from(([0, 0, 0, 0], 0)),
                    last_active: now,
                },
            );
        }
        let flow = self.flows.get_mut(&key).expect("just inserted");
        flow.last_active = now;
        let host = flow.destination.host.clone();
        let port = flow.destination.port;
        let target = crate::uot::Target::new(&host, port);
        let frame = {
            let Carrier::Framed { framer, .. } = &mut flow.carrier else {
                return Err(format!("the flow to {key} is not a framed flow"));
            };
            framer.frame(&target, payload)?
        };
        if let Carrier::Framed { out, .. } = &mut flow.carrier {
            out.extend_from_slice(&frame);
        }
        Self::flush_framed(&mut flow.carrier)?;
        Ok(opened)
    }

    /// Frame one more datagram into a flow that is already open.
    ///
    /// The same work as the tail of `send_through`, without a stream to open: a caller that keeps a
    /// proxied flow alive dials once and then says datagrams to it.
    pub fn send_frame(&mut self, key: &str, payload: &[u8], now: u64) -> Result<(), String> {
        let Some(flow) = self.flows.get_mut(key) else {
            return Err(format!("{key} is not an open flow"));
        };
        flow.last_active = now;
        let host = flow.destination.host.clone();
        let port = flow.destination.port;
        let target = crate::uot::Target::new(&host, port);
        let frame = {
            let Carrier::Framed { framer, .. } = &mut flow.carrier else {
                return Err(format!("the flow to {key} is not a framed flow"));
            };
            framer.frame(&target, payload)?
        };
        if let Carrier::Framed { out, .. } = &mut flow.carrier {
            out.extend_from_slice(&frame);
        }
        Self::flush_framed(&mut flow.carrier)
    }

    /// Push whatever the stream would not take last time.
    fn flush_framed(carrier: &mut Carrier) -> Result<(), String> {
        let Carrier::Framed {
            stream,
            out,
            out_off,
            ..
        } = carrier
        else {
            return Ok(());
        };
        while *out_off < out.len() {
            match stream.write(&out[*out_off..]) {
                Ok(0) => return Err("the flow's stream accepted nothing".into()),
                Ok(n) => *out_off += n,
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => return Ok(()),
                Err(e) => return Err(format!("cannot write to the flow's stream: {e}")),
            }
        }
        out.clear();
        *out_off = 0;
        Ok(())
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
        match &mut flow.carrier {
            Carrier::Socket(socket) => {
                let n = socket.recv(buf)?;
                flow.last_active = now;
                Ok(Some(n))
            }
            Carrier::Framed { .. } => {
                let datagram = Self::next_framed(&mut flow.carrier)?;
                let Some(datagram) = datagram else {
                    // Nothing whole yet: the caller's poll loop waits for more, which is what
                    // `WouldBlock` means here - the same answer a socket with an empty queue gives.
                    return Err(io::ErrorKind::WouldBlock.into());
                };
                if datagram.len() > buf.len() {
                    return Err(io::Error::new(
                        io::ErrorKind::InvalidData,
                        format!(
                            "a {} byte datagram does not fit the caller's {} byte buffer",
                            datagram.len(),
                            buf.len()
                        ),
                    ));
                }
                buf[..datagram.len()].copy_from_slice(&datagram);
                flow.last_active = now;
                Ok(Some(datagram.len()))
            }
        }
    }

    /// The next whole datagram out of a framed flow, reading more from the stream when the inbox has no
    /// whole frame in it.
    fn next_framed(carrier: &mut Carrier) -> io::Result<Option<Vec<u8>>> {
        Self::flush_framed(carrier).map_err(io::Error::other)?;
        let Carrier::Framed {
            stream,
            framer,
            inbox,
            ready,
            ..
        } = carrier
        else {
            return Ok(None);
        };
        loop {
            if let Some(datagram) = ready.pop_front() {
                return Ok(Some(datagram));
            }
            // Parse everything the buffer already holds before asking the stream for more: one read can
            // carry several datagrams, and they all belong to this flow.
            let (datagrams, used) = framer
                .parse(inbox)
                .map_err(|e| io::Error::new(io::ErrorKind::InvalidData, e))?;
            if used > 0 {
                inbox.drain(..used);
            }
            ready.extend(datagrams);
            if let Some(datagram) = ready.pop_front() {
                return Ok(Some(datagram));
            }
            let mut chunk = [0u8; 8192];
            match stream.read(&mut chunk) {
                Ok(0) => return Err(io::Error::from(io::ErrorKind::UnexpectedEof)),
                Ok(n) => inbox.extend_from_slice(&chunk[..n]),
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => return Ok(None),
                Err(e) => return Err(e),
            }
        }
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
    #[cfg(unix)]
    pub fn socket(&self, key: &str) -> Option<crate::poller::Socket> {
        let flow = self.flows.get(key)?;
        match &flow.carrier {
            Carrier::Socket(socket) => Some(socket.as_raw_fd()),
            Carrier::Framed { stream, .. } => stream.socket(),
        }
    }

    /// Every live flow, so a poll loop can wait on all of them at once rather than
    /// asking again.
    pub fn keys(&self) -> Vec<String> {
        self.flows.keys().cloned().collect()
    }

    /// Close flows that have been idle for longer than the timeout.
    ///
    /// Nothing else closes a UDP flow - there is no FIN to wait for - so this is what
    /// bounds the number of sockets a client can make the device hold open.
    pub fn reap(&mut self, now: u64) -> usize {
        let timeout = self.active_timeout;
        let before = self.flows.len();
        self.flows
            .retain(|_, flow| now.saturating_sub(flow.last_active) < timeout);
        before - self.flows.len()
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
            relay.send_to(d, server, b"ping", 0).expect("send"),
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

        assert!(relay.send_to(d.clone(), server, b"one", 0).expect("send"));
        assert!(
            !relay.send_to(d, server, b"two", 1).expect("send"),
            "the second datagram uses the flow that exists"
        );
        assert_eq!(relay.len(), 1);

        // And a different client port is a different flow, even to the same place.
        let other = dest("127.0.0.1", server.port(), 40001);
        let other_key = other.key();
        assert!(relay.send_to(other, server, b"three", 1).expect("send"));
        assert_eq!(relay.len(), 2, "two keys, two sockets");
        assert!(relay.socket(&key).is_some());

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
        relay.send_to(d, server, b"request", 0).expect("send");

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

    /// A flow that carries framed datagrams - the proxied shape - round trips, and version two's
    /// first frame is the only one with an address in it.
    ///
    /// This is the relay's half of the UoT layer: the framing itself is `crate::uot`'s and is tested
    /// there, so what is asserted here is the part that belongs to a flow - the frame that goes out on
    /// the first send, the absence of an address on the next, and a single read handing back several
    /// datagrams one at a time.
    #[test]
    fn a_flow_that_carries_framed_datagrams_reads_them_back() {
        use std::io::{Read as _, Write as _};

        let listener = std::net::TcpListener::bind("127.0.0.1:0").expect("bind");
        let at = listener.local_addr().expect("addr");
        let client = std::net::TcpStream::connect(at).expect("connect");
        let (mut node, _) = listener.accept().expect("accept");
        node.set_read_timeout(Some(std::time::Duration::from_secs(5)))
            .expect("timeout");

        let mut relay = Relay::new(10);
        let d = dest("dns.example", 53, 41000);
        let key = d.key();
        assert!(
            relay
                .send_through(
                    d.clone(),
                    crate::udp_relay::Framer::Uot {
                        version: crate::uot::Version::V2,
                        writer: crate::uot::Writer::new(
                            crate::uot::Version::V2,
                            crate::uot::Target::new("dns.example", 53),
                        ),
                    },
                    Box::new(crate::io_util::TcpStreamBox(client)),
                    b"one",
                    0,
                )
                .expect("the flow opens"),
            "a flow that was not there is opened"
        );

        // The first frame: the version-two marker, the SOCKS5 address form, then the length and the
        // payload - which is how a node is asked for UDP over TCP.
        let mut first = [0u8; 32];
        let n = node.read(&mut first).expect("the first frame");
        let first = &first[..n];
        assert_eq!(first[0], 0x01, "the version-two marker");
        assert_eq!(&first[1..3], &[0x03, 11], "a name of eleven bytes");
        assert_eq!(&first[3..14], b"dns.example");
        assert_eq!(&first[14..16], &53u16.to_be_bytes(), "its port");
        assert_eq!(
            &first[16..],
            &[0x00, 0x03, b'o', b'n', b'e'],
            "then the datagram"
        );

        // A second send on the same flow: no address again.
        assert!(
            !relay
                .send_through(
                    d.clone(),
                    crate::udp_relay::Framer::Uot {
                        version: crate::uot::Version::V2,
                        writer: crate::uot::Writer::new(
                            crate::uot::Version::V2,
                            crate::uot::Target::new("dns.example", 53),
                        ),
                    },
                    Box::new(crate::io_util::TcpStreamBox(
                        std::net::TcpStream::connect(at).expect("connect")
                    )),
                    b"two",
                    1,
                )
                .expect("the flow is already open"),
            "the second send does not open a flow"
        );
        let mut second = [0u8; 16];
        let n = node.read(&mut second).expect("the second frame");
        assert_eq!(
            &second[..n],
            &[0x00, 0x03, b't', b'w', b'o'],
            "a bare length and the payload, nothing else"
        );

        // Two datagrams written back in one go, and the flow hands them over one at a time.
        node.write_all(&[0x00, 0x03, b'a', b'a', b'a', 0x00, 0x03, b'b', b'b', b'b'])
            .expect("write");
        node.flush().expect("flush");
        let mut buf = [0u8; 64];
        let mut got = Vec::new();
        for _ in 0..2 {
            match wait_for(&mut relay, &key, &mut buf, 2000) {
                Some(n) => got.push(buf[..n].to_vec()),
                None => panic!("the datagrams never came back: {got:?}"),
            }
        }
        assert_eq!(got, vec![b"aaa".to_vec(), b"bbb".to_vec()]);
        assert_eq!(relay.len(), 1, "and it is still one flow");
    }

    /// Idle flows are closed by the table, because nothing else will close them.
    #[test]
    fn an_idle_flow_is_closed_by_the_table() {
        let (server, handle) = echo(2);
        let mut relay = Relay::new(10);
        let d = dest("127.0.0.1", server.port(), 40000);
        let key = d.key();
        relay.send_to(d.clone(), server, b"x", 0).expect("send");

        assert_eq!(relay.reap(9), 0, "still inside the timeout");
        relay.send_to(d, server, b"y", 8).expect("send");
        assert_eq!(relay.reap(17), 0, "nine seconds after the last datagram");
        assert_eq!(relay.reap(18), 1, "ten seconds after it");
        assert!(relay.is_empty());
        assert!(relay.socket(&key).is_none());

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
