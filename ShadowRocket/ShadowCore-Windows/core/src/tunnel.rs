//! The assembly: one userspace stack, one TUN device, one outbound backend.
//!
//! F1's inbound model meets F3's stack here. Packets arrive on the TUN, smoltcp
//! terminates TCP, and every accepted flow is relayed to the backend through
//! the F5 stream state machine, moving F4 pool blocks instead of copies.
//!
//! Nothing blocks: the stack is polled, the backend stream is switched to
//! non-blocking, and every partially completed step is retained - the socket's
//! send window, the stream's `pendingLength`, the flow's client-bound tail - so
//! a slow peer shows up as backpressure rather than a stalled thread.
//!
//! Known gaps, listed rather than implied:
//! - `Backend::dial` is a blocking call, so a slow node stalls the poll loop
//!   while connecting. Running dial on the F6 queue is the fix.
//! - The tunnel intercepts the port it is told to listen on. A real transparent
//!   proxy has to answer a SYN for *any* port, which smoltcp cannot express as a
//!   listening socket; it needs either a listener per port or a packet-level SYN
//!   handler that creates the flow itself.
//! - One smoltcp socket serves one connection, so the listener is replaced as
//!   soon as it is taken. A connection arriving in the same ingress batch as
//!   another is therefore refused: the replacement cannot be bound while the
//!   previous socket is mid-handshake, and a pool of listeners on the same port
//!   does not work either (measured: the sockets stay in SynReceived, so the
//!   handshake never completes). lwIP, which the author uses, clones the
//!   listening PCB and so has a real backlog; smoltcp's socket model cannot
//!   express that.

use crate::backend::Backend;
use crate::buf::Buf;
use crate::dns_tunnel::{Pool, Resolver, Upstreams};
use crate::fakeip::FakeIp;
use crate::io_util::Stream;
use crate::net::Net;
use crate::poller::{self, PollFd};
use crate::stream::Stream as StreamFsm;
use crate::tun::TunDevice;
use crate::udp_entry::{Entry, SharedEntry};
use smoltcp::iface::SocketHandle;
use smoltcp::socket::tcp;
use std::io::{self, Read};
use std::net::Ipv4Addr;
use std::sync::Arc;
use std::time::{Duration, Instant};

/// Bytes moved per poll, per direction.
const CHUNK: usize = 16 * 1024;

/// How long a span may wait for more before it is read anyway.
///
/// The stream's threshold coalesces acknowledgements during a burst, but on its
/// own it would hold a small request back forever waiting for company that is
/// never coming. The author's engine pairs the threshold with a timer for
/// exactly this reason (its `cancelTimer`/coalescing timer flushes the deferred
/// ACK), so the tunnel carries the timer half.
const ACK_DELAY: Duration = Duration::from_millis(2);

/// One relayed flow: a terminated client connection on one side, the backend
/// stream on the other.
struct Flow {
    handle: SocketHandle,
    /// The F5 state machine: bitmask flags, write tags, ACK policy.
    fsm: StreamFsm,
    /// The far side, set non-blocking.
    remote: Box<dyn Stream>,
    /// Read from the client into a pool block, so whatever encrypts next sees
    /// pooled memory rather than a local buffer.
    rx: Buf,
    /// Set when `rx` holds data the stream refused because it was busy. The
    /// block is offered again before anything newer is drained, or bytes would
    /// be lost.
    rx_holds: bool,
    /// Bytes destined for the client that its socket would not take yet.
    to_client: Vec<u8>,
    to_client_off: usize,
    /// When the oldest unread byte arrived, so the timer half of delayed ACK
    /// knows when a span has waited long enough.
    held_since: Option<Instant>,
    remote_eof: bool,
    client_eof: bool,
    done: bool,
}

pub struct Tunnel<D: TunDevice> {
    net: Net<D>,
    backend: Arc<dyn Backend>,
    listen_port: u16,
    /// The socket waiting for the next connection. One smoltcp socket serves
    /// one connection, so taking it consumes it and a fresh listener replaces
    /// it for the next one.
    listener: SocketHandle,
    flows: Vec<Flow>,
    accepted: usize,
    finished: usize,
    /// The UDP side, when one is configured.
    ///
    /// Installed only when an upstream resolver is known, because fake-IP mode without one
    /// answers every name with an address it cannot then reach - which turns a working
    /// device into one that resolves nothing, worse than not touching UDP at all.
    udp: Option<std::sync::Arc<std::sync::Mutex<Entry>>>,
    #[cfg(windows)]
    device_wait: poller::DeviceWait,
}

impl<D: TunDevice> Tunnel<D> {
    pub fn new(
        dev: D,
        ip: Ipv4Addr,
        prefix_len: u8,
        backend: Arc<dyn Backend>,
        listen_port: u16,
    ) -> Self {
        let mut net = Net::new(dev, ip, prefix_len);
        let listener = net.listen(listen_port);
        Tunnel {
            net,
            backend,
            listen_port,
            listener,
            flows: Vec::new(),
            accepted: 0,
            finished: 0,
            udp: None,
            #[cfg(windows)]
            device_wait: poller::DeviceWait::default(),
        }
    }

    /// Let UDP be intercepted, with `upstream` as the resolver that turns a name back into
    /// an address.
    ///
    /// Without this the tunnel does not touch UDP at all, which is the behaviour every
    /// other test here was written against: a datagram goes to the stack the way it always
    /// did.
    pub fn intercept_udp(&mut self, upstream: std::net::SocketAddr, dns_port: u16) {
        let mut upstreams = Upstreams::new();
        upstreams.push(Pool::System, upstream);
        // The engine's own default range. A range that cannot be parsed would be a
        // compile-time constant changing, not a runtime condition.
        let pool = FakeIp::default_range().expect("the default fake-IP range parses");
        let entry = Entry::new(pool, dns_port, Some(Resolver::new(upstreams)));
        let shared = std::sync::Arc::new(std::sync::Mutex::new(entry));
        self.net
            .set_claim(Box::new(SharedEntry(std::sync::Arc::clone(&shared))));
        self.udp = Some(shared);
    }

    /// The UDP side, once it is installed.
    pub fn udp(&self) -> Option<&std::sync::Arc<std::sync::Mutex<Entry>>> {
        self.udp.as_ref()
    }

    /// The stack underneath, for tests.
    pub fn net(&mut self) -> &mut Net<D> {
        &mut self.net
    }

    /// The TUN device's descriptor, so the caller can block on it instead of
    /// polling in a spin. `None` for the in-memory devices tests use.
    #[cfg(unix)]
    pub fn raw_fd(&self) -> Option<std::os::fd::RawFd> {
        self.net.raw_fd()
    }

    /// Everything one turn of the loop should wait on: the device, plus each
    /// flow's far side.
    ///
    /// Waiting on the device alone would leave every flow event to be found by
    /// the timeout, which puts a floor under latency equal to that timeout. The
    /// author's engine keeps one poll set per component, and this is the same
    /// idea: the descriptor is ready exactly when a flow has something to move.
    pub fn poll_set(&self) -> Vec<PollFd> {
        let mut fds = Vec::with_capacity(1 + self.flows.len());
        #[cfg(unix)]
        if let Some(fd) = self.net.raw_fd() {
            fds.push(PollFd::new(fd, poller::POLLIN));
        }
        for flow in &self.flows {
            if let Some(fd) = flow.remote.poll_socket() {
                let mut events = 0;
                if !flow.remote_eof && flow.to_client.is_empty() {
                    events |= poller::POLLIN;
                }
                // Writable is worth waiting for only when we owe the far side
                // bytes; otherwise a nearly always-writable socket spins.
                if flow.rx_holds || flow.fsm.pending_len() > 0 || flow.remote.wants_write() {
                    events |= poller::POLLOUT;
                }
                if events != 0 {
                    fds.push(PollFd::new(fd, events));
                }
            }
        }
        if let Some(udp) = &self.udp {
            if let Ok(entry) = udp.lock() {
                entry.poll_set(&mut fds);
            }
        }
        fds
    }

    /// Block until the device or a flow has work, or `max_ms` passes.
    ///
    /// `max_ms` is a bound for the timers, not the mechanism: readiness is what
    /// normally ends the wait.
    pub fn wait(&self, max_ms: i32) {
        let mut fds = self.poll_set();
        #[cfg(windows)]
        if let Some(event) = self.net.read_event() {
            let _ = self.device_wait.wait(&mut fds, event, max_ms.max(0));
            return;
        }
        let _ = poller::poll(&mut fds, max_ms.max(0));
    }

    /// Flows currently being relayed.
    pub fn flows(&self) -> usize {
        self.flows.len()
    }

    /// Flows accepted since startup.
    pub fn accepted(&self) -> usize {
        self.accepted
    }

    /// The listening socket's state. Diagnostics: a handshake that never
    /// completes is either a listener that never left Listen or a peer that
    /// never got its reply.
    pub fn listener_state(&mut self) -> tcp::State {
        self.net.tcp(self.listener).state()
    }

    /// Flows that ran to completion.
    pub fn finished(&self) -> usize {
        self.finished
    }

    /// `(remote_eof, client_eof, rx_holds)` for the first flow, for diagnostics.
    pub fn flow_flags(&self) -> Option<(bool, bool, bool)> {
        self.flows
            .first()
            .map(|f| (f.remote_eof, f.client_eof, f.rx_holds))
    }

    /// The first flow's socket queues `(recv_queue, send_queue)`, so a stall
    /// can be attributed to a full buffer rather than guessed at.
    pub fn flow_queues(&mut self) -> Option<(usize, usize)> {
        let handle = self.flows.first()?.handle;
        let sock = self.net.tcp(handle);
        Some((sock.recv_queue(), sock.send_queue()))
    }

    /// Bytes still queued inside the tunnel, for diagnostics: a stall with
    /// bytes here is ours, a stall with none is downstream.
    pub fn queued_bytes(&self) -> usize {
        self.flows
            .iter()
            .map(|f| f.to_client.len() + f.fsm.pending_len())
            .sum()
    }

    /// One ingress/egress pass plus one step of every flow. Returns whether
    /// anything happened, so a caller can park when the tunnel is idle.
    pub fn poll(&mut self) -> bool {
        let mut worked = self.net.poll();

        if self.net.tcp(self.listener).state() == tcp::State::Established {
            let handle = self.listener;
            self.adopt(handle);
            // Bind the replacement straight away, so the next connection has
            // something to be accepted by.
            self.listener = self.net.listen(self.listen_port);
            worked = true;
        }

        let mut i = 0;
        while i < self.flows.len() {
            worked |= self.service(i);
            if self.flows[i].done {
                let f = self.flows.swap_remove(i);
                self.net.tcp(f.handle).close();
                self.finished += 1;
                worked = true;
            } else {
                i += 1;
            }
        }

        // The UDP side every pass: a flow's reply arrives when its upstream decides to
        // send it, which is not when the client next sends something, so waiting for
        // ingress to service it would put the client's answer behind its own next query.
        if let Some(udp) = self.udp.as_ref() {
            if let Ok(mut entry) = udp.lock() {
                worked |= entry.service();
            }
            self.net.flush_claim();
        }
        worked
    }

    /// Take the established connection and open the far side for it.
    fn adopt(&mut self, handle: SocketHandle) {
        // The destination the client asked for, not the client itself: our
        // stack accepts traffic for any address, so the local endpoint of the
        // accepted connection is the original destination.
        let target = match self.net.tcp(handle).local_endpoint() {
            Some(ep) => format!("{}:{}", ep.addr, ep.port),
            None => {
                self.net.tcp(handle).abort();
                return;
            }
        };
        match self.backend.dial(&target) {
            Ok(remote) => {
                let _ = remote.set_nonblocking(true);
                if let Some(rx) = self.net.pool().get(true) {
                    self.flows.push(Flow {
                        handle,
                        fsm: StreamFsm::new(),
                        remote,
                        rx,
                        rx_holds: false,
                        to_client: Vec::new(),
                        to_client_off: 0,
                        held_since: None,
                        remote_eof: false,
                        client_eof: false,
                        done: false,
                    });
                    self.accepted += 1;
                }
            }
            // A node we cannot reach is this flow's problem, not the tunnel's:
            // reset it so the client sees a refusal rather than a hang.
            Err(_) => self.net.tcp(handle).abort(),
        }
    }

    /// Move bytes for one flow. Returns whether it made progress.
    fn service(&mut self, i: usize) -> bool {
        // Destructured so the stack and this flow are borrowed separately.
        let Tunnel { net, flows, .. } = self;
        // Taken before the socket borrows the stack, so a flow can still reach
        // the pool for a fresh block.
        let pool = Arc::clone(net.pool());
        let f = &mut flows[i];
        let sock = net.tcp(f.handle);
        let mut moved = false;

        // ---- far side -> client -------------------------------------------
        if !f.remote_eof && f.to_client.is_empty() && sock.may_send() {
            // Read straight into the buffer we will send from: an intermediate
            // buffer here is a whole extra copy per byte on the client-bound
            // path, which is the direction a download spends its time in.
            let start = f.to_client.len();
            f.to_client.resize(start + CHUNK, 0);
            match f.remote.read(&mut f.to_client[start..]) {
                Ok(0) => {
                    f.to_client.truncate(start);
                    f.remote_eof = true;
                    moved = true;
                }
                Ok(n) => {
                    f.to_client.truncate(start + n);
                    moved = true;
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    f.to_client.truncate(start);
                }
                Err(_) => {
                    f.to_client.truncate(start);
                    f.remote_eof = true;
                    moved = true;
                }
            }
        }
        if !f.to_client.is_empty() {
            match sock.send_slice(&f.to_client[f.to_client_off..]) {
                Ok(n) => {
                    f.to_client_off += n;
                    moved = true;
                    if f.to_client_off >= f.to_client.len() {
                        f.to_client.clear();
                        f.to_client_off = 0;
                    }
                }
                Err(_) => {}
            }
        }

        // ---- client -> far side -------------------------------------------
        if !f.done && !f.remote_eof {
            // A block the stream refused goes first, or the peer would see the
            // newer bytes ahead of it.
            if f.rx_holds {
                match f.fsm.write_to_remote(&f.rx, &mut *f.remote) {
                    Ok(Some(_)) => {
                        f.rx_holds = false;
                        moved = true;
                    }
                    Ok(None) => {}
                    Err(_) => f.done = true,
                }
            }
            // The stream keeps a reference to any block whose write was only
            // partial (its pendingLength tail), so such a block must not be
            // written into again. Take a fresh one before touching the window.
            if !f.rx_holds && !f.done && !f.rx.exclusive() {
                match pool.get(true) {
                    Some(fresh) => f.rx = fresh,
                    None => return moved,
                }
            }
            // Track how long a span has been waiting, and read it anyway once
            // the delay is up: coalescing must not become starvation.
            let queued = sock.recv_queue();
            if queued == 0 {
                f.held_since = None;
            } else if f.held_since.is_none() {
                f.held_since = Some(Instant::now());
            }
            let waited = f.held_since.map_or(false, |t| t.elapsed() >= ACK_DELAY);
            let read = if waited {
                f.fsm.drain_client_now(sock, f.rx.window())
            } else {
                f.fsm.drain_client(sock, f.rx.window())
            };
            if !f.rx_holds && !f.done {
                match read {
                    Ok(Some(n)) => {
                        f.rx.set_len(n);
                        match f.fsm.write_to_remote(&f.rx, &mut *f.remote) {
                            Ok(Some(_)) => moved = true,
                            Ok(None) => f.rx_holds = true,
                            Err(_) => f.done = true,
                        }
                    }
                    Ok(None) => {}
                    Err(_) => f.done = true,
                }
            }
            // Whatever tail the stream still retains goes out too.
            if f.fsm.flush_pending(&mut *f.remote).unwrap_or(0) > 0 {
                moved = true;
            }
        }

        // ---- teardown -----------------------------------------------------
        if !sock.may_recv() && !f.client_eof {
            // The client is done sending: pass the half-close on, so the far
            // side can finish its reply without waiting for a close that will
            // not come (and without us dropping the read side).
            f.client_eof = true;
            let _ = f.remote.shutdown_write();
            moved = true;
        }
        if f.remote_eof && f.to_client.is_empty() && f.fsm.pending_len() == 0 {
            // Nothing left in either direction.
            f.done = true;
            moved = true;
        }
        if !sock.is_open() && f.client_eof {
            f.done = true;
            moved = true;
        }
        moved
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::backend::{Registry, Server};
    use crate::tun::loopback;
    use std::io::Write as _;
    use std::net::{SocketAddr, TcpListener};
    use std::time::{Duration, Instant};

    const FIRE: [u8; 4] = [10, 9, 0, 2];
    const HOST: [u8; 4] = [10, 9, 0, 1];

    /// An origin that answers with a fixed body and closes, standing in for the
    /// site a user asked for. Returns its address, which is also the port the
    /// tunnel must intercept.
    fn spawn_origin(body: &'static str) -> (String, u16) {
        spawn_origin_body(body.as_bytes().to_vec())
    }

    /// An origin that writes `body` and closes, with no protocol around it, so
    /// the throughput measurement can compare bytes exactly.
    fn spawn_raw_origin(body: Vec<u8>) -> (String, u16) {
        let l = TcpListener::bind("127.0.0.1:0").expect("bind origin");
        let addr = l.local_addr().expect("origin addr");
        std::thread::spawn(move || {
            for conn in l.incoming() {
                let Ok(mut s) = conn else { break };
                let body = body.clone();
                std::thread::spawn(move || {
                    let mut sink = [0u8; 1024];
                    let _ = s.read(&mut sink);
                    let _ = s.write_all(&body);
                    let _ = s.flush();
                });
            }
        });
        (addr.to_string(), addr.port())
    }

    /// An origin serving `body` as an HTTP response, for the correctness tests.
    fn spawn_origin_body(body: Vec<u8>) -> (String, u16) {
        let l = TcpListener::bind("127.0.0.1:0").expect("bind origin");
        let addr = l.local_addr().expect("origin addr");
        std::thread::spawn(move || {
            let body = body.clone();
            // Serve every connection, so a multi-flow test is not limited by
            // the harness accepting only one.
            for conn in l.incoming() {
                let Ok(mut s) = conn else { break };
                let body = body.clone();
                std::thread::spawn(move || {
                    let mut buf = [0u8; 1024];
                    let _ = s.read(&mut buf);
                    let head = format!(
                        "HTTP/1.0 200 OK\r\nContent-Length: {}\r\nConnection: close\r\n\r\n",
                        body.len()
                    );
                    let _ = s.write_all(head.as_bytes());
                    let _ = s.write_all(&body);
                    let _ = s.flush();
                });
            }
        });
        (addr.to_string(), addr.port())
    }

    /// Drive both sides until the proxy has taken `want` connections.
    ///
    /// Waiting on the proxy rather than on the client matters: the client
    /// reaches Established as soon as the SYN-ACK arrives, which is before the
    /// proxy has seen the final ACK and taken the flow.
    fn drive_until_accepted(
        tunnel: &mut Tunnel<loopback::Endpoint>,
        host: &mut Net<loopback::Endpoint>,
        want: usize,
        handle: smoltcp::iface::SocketHandle,
    ) {
        for _ in 0..2000 {
            tunnel.poll();
            host.poll();
            if tunnel.accepted() >= want {
                return;
            }
            std::thread::sleep(Duration::from_millis(1));
        }
        assert!(
            tunnel.accepted() >= want,
            "proxy took {} of {want} connections: client {:?}, listener {:?}",
            tunnel.accepted(),
            host.tcp(handle).state(),
            tunnel.listener_state()
        );
    }

    /// The assembled kernel, with no root and no external server: a peer stack
    /// talks to our stack over the in-memory TUN pair, and the flow crosses the
    /// stream state machine and the pool to a real origin socket.
    #[test]
    fn a_flow_crosses_the_stack_to_a_real_origin() {
        const BODY: &str = "SHADOWCORE_TUNNEL_OK";
        let (origin, origin_port) = spawn_origin(BODY);

        let backend: Arc<dyn Backend> = Arc::from(
            Registry::builtin()
                .build(&Server {
                    kind: "direct".into(),
                    ..Server::default()
                })
                .expect("direct backend"),
        );

        let (host_dev, kernel_dev) = loopback::pair();
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            // Intercept the port the client is actually asking for.
            origin_port,
        );
        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        // As a real client would: everything not on-link goes to the tunnel.
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        // The client asks for the origin itself; the tunnel is expected to
        // accept the destination and dial it through the backend.
        let origin_addr: SocketAddr = origin.parse().expect("origin address");
        let cli = host.connect(40000, origin_addr);

        // Handshake first.
        for _ in 0..2000 {
            tunnel.poll();
            host.poll();
            if host.tcp(cli).state() == tcp::State::Established {
                break;
            }
            std::thread::sleep(Duration::from_millis(1));
        }
        assert_eq!(
            host.tcp(cli).state(),
            tcp::State::Established,
            "handshake incomplete: client {:?}, tunnel listener {:?}",
            host.tcp(cli).state(),
            tunnel.listener_state()
        );

        let request = format!("GET / HTTP/1.0\r\nHost: {origin}\r\nConnection: close\r\n\r\n");
        assert!(host.tcp(cli).send_slice(request.as_bytes()).unwrap() > 0);

        // The wait set has to include the flow's far side, or a response could
        // only be noticed when the timeout expired - a floor under every
        // response's latency. The device has no descriptor here (in-memory), so
        // the only entries are the flows' sockets. Two turns, because the
        // tunnel adopts the connection and dials on the first one.
        for _ in 0..2 {
            tunnel.poll();
            host.poll();
        }
        let set = tunnel.poll_set();
        assert!(
            set.iter().any(|p| p.events & poller::POLLIN != 0),
            "the flow's descriptor is missing: {set:?}"
        );

        let mut received = Vec::new();
        let deadline = Instant::now() + Duration::from_secs(10);
        while Instant::now() < deadline {
            tunnel.poll();
            host.poll();
            let mut buf = [0u8; 4096];
            match host.tcp(cli).recv_slice(&mut buf) {
                Ok(0) => {}
                Ok(n) => received.extend_from_slice(&buf[..n]),
                Err(_) => {}
            }
            // Exit on the marker, never on a byte count: the response head is
            // longer than the body, so a count would stop before the body
            // arrives and report a loss that is not there.
            if String::from_utf8_lossy(&received).contains(BODY)
                || host.tcp(cli).state() == tcp::State::Closed
            {
                break;
            }
            std::thread::sleep(Duration::from_millis(1));
        }

        let text = String::from_utf8_lossy(&received);
        assert!(
            text.contains("200 OK"),
            "no response crossed the tunnel: {text:?}"
        );
        assert!(
            text.contains(BODY),
            "the origin's body did not survive the trip: {text:?}"
        );
        assert_eq!(tunnel.accepted(), 1);
    }

    /// The whole chain with encryption in it: a peer stack asks for an origin,
    /// and the flow crosses our stack, the F5 stream state machine, the SS AEAD
    /// backend, an independently implemented node, and back.
    ///
    /// Run by scripts/interop.sh, which starts that node (in relay mode) and
    /// sets SHADOWCORE_SS_INTEROP.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn the_tunnel_reaches_an_origin_through_the_go_node() {
        const BODY: &str = "SHADOWCORE_TUNNEL_SS_OK";
        let addr = std::env::var("SHADOWCORE_SS_INTEROP")
            .expect("set SHADOWCORE_SS_INTEROP=host:port (scripts/interop.sh does)");
        let (node_host, node_port) = addr.split_once(':').expect("host:port");
        let method = std::env::var("SHADOWCORE_SS_METHOD").unwrap_or_else(|_| "aes-256-gcm".into());

        let (origin, origin_port) = spawn_origin(BODY);
        let backend = Arc::from(
            Registry::builtin()
                .build(&Server {
                    kind: "Shadowsocks".into(),
                    host: node_host.into(),
                    port: node_port.parse().expect("node port"),
                    password: "shadowcore-interop".into(),
                    method,
                    forward: false,
                    tls: false,
                    sni: String::new(),
                    cert: String::new(),
                })
                .expect("Shadowsocks backend"),
        );

        let (host_dev, kernel_dev) = loopback::pair();
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            origin_port,
        );
        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let origin_addr: SocketAddr = origin.parse().expect("origin address");
        let cli = host.connect(40000, origin_addr);
        drive_until_accepted(&mut tunnel, &mut host, 1, cli);

        let request = format!("GET / HTTP/1.0\r\nHost: {origin}\r\nConnection: close\r\n\r\n");
        host.tcp(cli).send_slice(request.as_bytes()).unwrap();

        let mut received = Vec::new();
        let deadline = Instant::now() + Duration::from_secs(20);
        while Instant::now() < deadline {
            tunnel.poll();
            host.poll();
            let mut buf = [0u8; 4096];
            if let Ok(n) = host.tcp(cli).recv_slice(&mut buf) {
                received.extend_from_slice(&buf[..n]);
            }
            // Exit on the marker, never on a byte count: the response head is
            // longer than the body, so a count would stop before the body
            // arrives and report a loss that is not there.
            if String::from_utf8_lossy(&received).contains(BODY)
                || host.tcp(cli).state() == tcp::State::Closed
            {
                break;
            }
            std::thread::sleep(Duration::from_millis(1));
        }
        let text = String::from_utf8_lossy(&received);
        assert!(
            text.contains(BODY),
            "the body did not survive the encrypted path: {text:?}"
        );
    }

    /// F9's number for the path that matters: one flow through the assembled
    /// kernel - TUN, smoltcp, the F5 stream state machine, a backend (the SS
    /// AEAD one when scripts/interop.sh provides a node, otherwise direct) and
    /// the origin and back.
    ///
    /// `cargo test --release -- --ignored --nocapture bench_`
    #[test]
    #[ignore = "benchmark; run with --release --ignored"]
    fn bench_tunnel_throughput() {
        const TOTAL: usize = 16 * 1024 * 1024;
        // A body of ramp bytes, so a wrong byte would show up as well as a
        // missing one.
        let body: Vec<u8> = (0..TOTAL).map(|i| (i * 7) as u8).collect();
        let (origin, origin_port) = spawn_raw_origin(body.clone());

        // The backend is the encrypted one when the interop harness provides a
        // node, so the same test measures both paths.
        let backend: Arc<dyn Backend> = match std::env::var("SHADOWCORE_SS_INTEROP") {
            Ok(addr) => {
                let (host, port) = addr.split_once(':').expect("host:port");
                let method =
                    std::env::var("SHADOWCORE_SS_METHOD").unwrap_or_else(|_| "aes-256-gcm".into());
                Arc::from(
                    Registry::builtin()
                        .build(&Server {
                            kind: "Shadowsocks".into(),
                            host: host.into(),
                            port: port.parse().expect("node port"),
                            password: "shadowcore-interop".into(),
                            method,
                            forward: false,
                            tls: false,
                            sni: String::new(),
                            cert: String::new(),
                        })
                        .expect("Shadowsocks backend"),
                )
            }
            Err(_) => Arc::from(
                Registry::builtin()
                    .build(&Server {
                        kind: "direct".into(),
                        ..Server::default()
                    })
                    .expect("direct backend"),
            ),
        };

        let (host_dev, kernel_dev) = loopback::pair();
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            origin_port,
        );
        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let origin_addr: SocketAddr = origin.parse().expect("origin address");
        let cli = host.connect(40000, origin_addr);
        drive_until_accepted(&mut tunnel, &mut host, 1, cli);

        // The raw origin does not wait for a request before sending, so a byte
        // on the wire is enough to start it.
        host.tcp(cli).send_slice(b"\n").unwrap();

        let mut received = 0usize;
        let mut body_ok = true;
        let mut buf = vec![0u8; 64 * 1024];
        let start = Instant::now();
        let deadline = start + Duration::from_secs(120);
        while received < TOTAL {
            assert!(
                Instant::now() < deadline,
                "stalled at {received} of {TOTAL}"
            );
            tunnel.poll();
            host.poll();
            if let Ok(n) = host.tcp(cli).recv_slice(&mut buf) {
                for b in &buf[..n] {
                    if received < TOTAL {
                        if *b != body[received] {
                            body_ok = false;
                        }
                        received += 1;
                    }
                }
            }
        }
        assert_eq!(received, TOTAL, "the origin's bytes did not all arrive");
        assert!(body_ok, "a payload byte differed");
        let secs = start.elapsed().as_secs_f64();
        let mb = received as f64 / (1024.0 * 1024.0);
        let pool = tunnel.net().pool();
        eprintln!(
            "bench tunnel: {mb:.0} MiB in {secs:.3}s = {:.0} MiB/s (pool {} gets, {} grows, {} free)",
            mb / secs,
            pool.gets(),
            pool.grows(),
            pool.free_blocks()
        );
    }

    /// A sink that drains whatever it is sent and verifies it against the ramp
    /// it expects, reporting how much arrived. The upload measurement needs a
    /// receiver, not an origin.
    fn spawn_raw_sink() -> (
        String,
        u16,
        Arc<std::sync::atomic::AtomicUsize>,
        Arc<std::sync::atomic::AtomicBool>,
        Arc<std::sync::atomic::AtomicUsize>,
    ) {
        use std::sync::atomic::{AtomicBool, AtomicUsize, Ordering};
        let l = TcpListener::bind("127.0.0.1:0").expect("bind sink");
        let addr = l.local_addr().expect("sink addr");
        let seen = Arc::new(AtomicUsize::new(0));
        let intact = Arc::new(AtomicBool::new(true));
        let reads = Arc::new(AtomicUsize::new(0));
        let (seen_t, intact_t, reads_t) =
            (Arc::clone(&seen), Arc::clone(&intact), Arc::clone(&reads));
        std::thread::spawn(move || {
            for conn in l.incoming() {
                let Ok(mut s) = conn else { break };
                let (seen_t, intact_t, reads_t) = (
                    Arc::clone(&seen_t),
                    Arc::clone(&intact_t),
                    Arc::clone(&reads_t),
                );
                std::thread::spawn(move || {
                    let mut buf = vec![0u8; 64 * 1024];
                    loop {
                        match s.read(&mut buf) {
                            Ok(0) | Err(_) => break,
                            Ok(n) => {
                                reads_t.fetch_add(1, Ordering::Relaxed);
                                let at = seen_t.fetch_add(n, Ordering::Relaxed);
                                // The sender writes a ramp, so the expected byte
                                // is a function of the offset alone.
                                for (i, b) in buf[..n].iter().enumerate() {
                                    if *b != ((at + i) * 7) as u8 {
                                        intact_t.store(false, Ordering::Relaxed);
                                    }
                                }
                            }
                        }
                    }
                });
            }
        });
        (addr.to_string(), addr.port(), seen, intact, reads)
    }

    /// F9's other half: the same assembly uploading, so the seal path gets a
    /// number and the test does not pass on corruption.
    ///
    /// `cargo test --release -- --ignored --nocapture bench_tunnel`
    #[test]
    #[ignore = "benchmark; run with --release --ignored"]
    fn bench_tunnel_upload_throughput() {
        use std::sync::atomic::Ordering;
        let mib: usize = std::env::var("SHADOWCORE_BENCH_MIB")
            .ok()
            .and_then(|v| v.parse().ok())
            .unwrap_or(16);
        let total = mib * 1024 * 1024;
        let payload: Vec<u8> = (0..total).map(|i| (i * 7) as u8).collect();
        let (sink, sink_port, seen, intact, sink_reads) = spawn_raw_sink();

        let backend: Arc<dyn Backend> = match std::env::var("SHADOWCORE_SS_INTEROP") {
            Ok(addr) => {
                let (host, port) = addr.split_once(':').expect("host:port");
                let method =
                    std::env::var("SHADOWCORE_SS_METHOD").unwrap_or_else(|_| "aes-256-gcm".into());
                Arc::from(
                    Registry::builtin()
                        .build(&Server {
                            kind: "Shadowsocks".into(),
                            host: host.into(),
                            port: port.parse().expect("node port"),
                            password: "shadowcore-interop".into(),
                            method,
                            forward: false,
                            tls: false,
                            sni: String::new(),
                            cert: String::new(),
                        })
                        .expect("Shadowsocks backend"),
                )
            }
            Err(_) => Arc::from(
                Registry::builtin()
                    .build(&Server {
                        kind: "direct".into(),
                        ..Server::default()
                    })
                    .expect("direct backend"),
            ),
        };

        let (host_dev, kernel_dev) = loopback::pair();
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            sink_port,
        );
        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let sink_addr: SocketAddr = sink.parse().expect("sink address");
        let cli = host.connect(40000, sink_addr);
        drive_until_accepted(&mut tunnel, &mut host, 1, cli);

        let mut sent = 0usize;
        let start = Instant::now();
        // A stall is a failure, not something to wait out: fail fast enough to
        // be useful in a loop.
        let deadline = start + Duration::from_secs(25);
        let mut last_report = Instant::now();
        while seen.load(Ordering::Relaxed) < total {
            // Bounded diagnostics: a stall has to say what is stuck, not just
            // that it is stuck.
            if last_report.elapsed() >= Duration::from_secs(1) {
                last_report = Instant::now();
                eprintln!(
                    "  [stall-check] received {} / {total}, sent {sent}, sink reads {}, client {:?} txq {} rxq {}, tunnel sock {:?}, held {}, flags {:?}",
                    seen.load(Ordering::Relaxed),
                    sink_reads.load(Ordering::Relaxed),
                    host.tcp(cli).state(),
                    host.tcp(cli).send_queue(),
                    host.tcp(cli).recv_queue(),
                    tunnel.flow_queues(),
                    tunnel.queued_bytes(),
                    tunnel.flow_flags()
                );
            }
            assert!(
                Instant::now() < deadline,
                "stalled: {sent} queued, {} received, sink reads {}, client {:?}, flows {} finished {}, held {}",
                seen.load(Ordering::Relaxed),
                sink_reads.load(Ordering::Relaxed),
                host.tcp(cli).state(),
                tunnel.flows(),
                tunnel.finished(),
                tunnel.queued_bytes()
            );
            if sent < total {
                if let Ok(n) = host.tcp(cli).send_slice(&payload[sent..]) {
                    sent += n;
                }
            }
            tunnel.poll();
            host.poll();
        }
        let secs = start.elapsed().as_secs_f64();
        let mb = total as f64 / (1024.0 * 1024.0);
        let pool = tunnel.net().pool();
        eprintln!(
            "bench tunnel upload: {mb:.0} MiB in {secs:.3}s = {:.0} MiB/s (pool {} gets, {} grows, {} free)",
            mb / secs,
            pool.gets(),
            pool.grows(),
            pool.free_blocks()
        );
        assert!(
            intact.load(Ordering::Relaxed),
            "a payload byte differed after the encrypted path"
        );
    }

    /// The shape the one observed flake had: a small response that ends the
    /// connection, repeated, through the encrypted path. A body that goes
    /// missing here is the loss that a single run showed and three reruns did
    /// not, so this is what makes it reproducible or retires it.
    ///
    /// `cargo test --release -- --ignored --nocapture stress_small`
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn stress_small_responses_through_the_go_node() {
        let addr = std::env::var("SHADOWCORE_SS_INTEROP")
            .expect("set SHADOWCORE_SS_INTEROP=host:port (scripts/interop.sh does)");
        let (node_host, node_port) = addr.split_once(':').expect("host:port");
        let method = std::env::var("SHADOWCORE_SS_METHOD").unwrap_or_else(|_| "aes-256-gcm".into());
        let rounds: usize = std::env::var("SHADOWCORE_STRESS_ROUNDS")
            .ok()
            .and_then(|v| v.parse().ok())
            .unwrap_or(60);

        // A body of the size that went missing, with a per-round marker so a
        // mix-up between rounds cannot pass as success.
        const BODY_LEN: usize = 23;
        let (origin, origin_port) = spawn_origin("SHADOWCORE_TUNNEL_SS_OK");

        let backend = Arc::from(
            Registry::builtin()
                .build(&Server {
                    kind: "Shadowsocks".into(),
                    host: node_host.into(),
                    port: node_port.parse().expect("node port"),
                    password: "shadowcore-interop".into(),
                    method,
                    forward: false,
                    tls: false,
                    sni: String::new(),
                    cert: String::new(),
                })
                .expect("Shadowsocks backend"),
        );
        let (host_dev, kernel_dev) = loopback::pair();
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            origin_port,
        );
        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let origin_addr: SocketAddr = origin.parse().expect("origin address");

        for round in 0..rounds {
            // A fresh client port per round, so nothing is served by a socket
            // left over from the previous one.
            let cli = host.connect(41000 + round as u16, origin_addr);
            let want = tunnel.accepted() + 1;
            drive_until_accepted(&mut tunnel, &mut host, want, cli);
            let request = format!("GET / HTTP/1.0\r\nHost: {origin}\r\nConnection: close\r\n\r\n");
            host.tcp(cli).send_slice(request.as_bytes()).unwrap();

            const MARKER: &str = "SHADOWCORE_TUNNEL_SS_OK";
            let mut received = Vec::new();
            let deadline = Instant::now() + Duration::from_secs(10);
            loop {
                assert!(
                    Instant::now() < deadline,
                    "round {round}: stalled after {} bytes: {:?}",
                    received.len(),
                    String::from_utf8_lossy(&received)
                );
                tunnel.poll();
                host.poll();
                let mut buf = [0u8; 1024];
                if let Ok(n) = host.tcp(cli).recv_slice(&mut buf) {
                    received.extend_from_slice(&buf[..n]);
                }
                // Stop on the marker, not on a byte count: the response head
                // counts toward the length and would end the round early.
                if String::from_utf8_lossy(&received).contains(MARKER)
                    || host.tcp(cli).state() == tcp::State::Closed
                {
                    break;
                }
            }
            let text = String::from_utf8_lossy(&received);
            assert!(
                text.contains(MARKER),
                "round {round}: the body went missing: {text:?}"
            );
            assert!(
                text.contains(&format!("Content-Length: {BODY_LEN}")),
                "round {round}: unexpected response: {text:?}"
            );
            // Let the client go, so its flow can retire rather than linger.
            host.tcp(cli).close();
        }

        // Every flow should be retired once both sides are done; if one lingers,
        // its buffers are still held and a long run would exhaust the pool.
        for _ in 0..500 {
            tunnel.poll();
            host.poll();
            if tunnel.finished() == rounds {
                break;
            }
            std::thread::sleep(Duration::from_millis(1));
        }
        assert_eq!(
            tunnel.finished(),
            rounds,
            "flows retired: {} of {rounds}",
            tunnel.finished()
        );
    }

    /// Two flows at once, so a stray shared buffer or a mixed-up socket handle
    /// shows up rather than passing by luck.
    #[test]
    fn two_flows_do_not_share_state() {
        let (origin, origin_port) = spawn_origin("SHADOWCORE_TWO");
        let backend: Arc<dyn Backend> = Arc::from(
            Registry::builtin()
                .build(&Server {
                    kind: "direct".into(),
                    ..Server::default()
                })
                .expect("direct backend"),
        );
        let (host_dev, kernel_dev) = loopback::pair();
        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            // Intercept the port the client is actually asking for.
            origin_port,
        );
        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        assert!(host.add_default_route(Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])));
        let origin_addr: SocketAddr = origin.parse().expect("origin address");
        let a = host.connect(40001, origin_addr);
        // Establish the first flow before opening the second: the listener is
        // replaced on accept, so a simultaneous burst would be refused (see the
        // module note). The point here is two flows at once, not a burst.
        drive_until_accepted(&mut tunnel, &mut host, 1, a);
        let b = host.connect(40002, origin_addr);
        drive_until_accepted(&mut tunnel, &mut host, 2, b);

        for h in [a, b] {
            assert_eq!(host.tcp(h).state(), tcp::State::Established);
            let req = format!("GET / HTTP/1.0\r\nHost: {origin}\r\n\r\n");
            host.tcp(h).send_slice(req.as_bytes()).unwrap();
        }
        assert!(
            tunnel.accepted() >= 2,
            "both connections should have been accepted, got {}",
            tunnel.accepted()
        );

        let mut seen = [0usize; 2];
        let deadline = Instant::now() + Duration::from_secs(30);
        while seen[0] == 0 || seen[1] == 0 {
            assert!(
                Instant::now() < deadline,
                "flows stalled at {seen:?}: client a {:?}, client b {:?}, listener {:?}, finished {}",
                host.tcp(a).state(),
                host.tcp(b).state(),
                tunnel.listener_state(),
                tunnel.finished()
            );
            tunnel.poll();
            host.poll();
            for (i, h) in [a, b].into_iter().enumerate() {
                let mut buf = [0u8; 4096];
                if let Ok(n) = host.tcp(h).recv_slice(&mut buf) {
                    seen[i] += n;
                }
            }
            std::thread::sleep(Duration::from_millis(1));
        }
    }

    /// U6's data-path acceptance in one test: a datagram to the engine's own DNS address
    /// is taken before the stack sees it, answered from the fake-IP pool, and the answer
    /// comes back out of the device.
    ///
    /// Nothing talks to the upstream here - the entry is installed with one because
    /// fake-IP mode without a resolver is a device that resolves nothing, but this query
    /// is answered locally rather than forwarded.
    #[test]
    fn a_dns_query_is_answered_without_the_stack_seeing_it() {
        let backend: Arc<dyn Backend> = Arc::from(
            Registry::builtin()
                .build(&Server {
                    kind: "direct".into(),
                    ..Server::default()
                })
                .expect("direct backend"),
        );
        let (mut peer, kernel_dev) = loopback::pair();
        // The in-memory pair waits on a condition variable, so the reading side has to be
        // told not to wait for a packet that is not coming.
        peer.set_nonblocking(true).expect("non-blocking peer");

        let mut tunnel = Tunnel::new(
            kernel_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
            backend,
            // A port nothing will connect to: this test is about UDP, and the TCP listener
            // is only here because the tunnel always has one.
            1080,
        );
        tunnel.intercept_udp("127.0.0.1:9".parse().expect("an address"), 53);

        let dns_ip = tunnel
            .udp()
            .expect("the entry is installed")
            .lock()
            .expect("lock")
            .pool()
            .dns_address();

        let query = crate::dns::query_a(0x4321, "ads.example").expect("query");
        let packet = crate::udp_packet::reply(
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            40000,
            dns_ip,
            53,
            &query,
        );
        peer.send(&packet).expect("inject the query");

        let mut buf = [0u8; 2048];
        let mut answer = None;
        for _ in 0..200 {
            tunnel.poll();
            match peer.recv_into(&mut buf) {
                Ok(n) if n > 0 => {
                    answer = Some(buf[..n].to_vec());
                    break;
                }
                _ => std::thread::sleep(Duration::from_millis(2)),
            }
        }

        let answer = answer.expect("the answer came back out of the device");
        let d = crate::udp_packet::parse(&answer).expect("parse the answer");
        assert_eq!(d.src, dns_ip, "it comes from the engine's DNS address");
        assert_eq!(d.dst, Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]));
        assert_eq!(d.dport, 40000, "and goes back to the port that asked");

        let response = crate::dns::parse(d.payload).expect("the payload is a DNS answer");
        assert_eq!(response.id, 0x4321, "the query's id came back");
        assert_eq!(response.question, "ads.example");
        let addr = response.addresses()[0];
        assert!(
            tunnel
                .udp()
                .expect("installed")
                .lock()
                .expect("lock")
                .pool()
                .contains(addr),
            "the address is from the pool, so a later connection can be reversed"
        );
    }
}
