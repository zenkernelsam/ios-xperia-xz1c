//! F3: userspace TCP/IP.
//!
//! smoltcp terminates TCP and ICMP in our own process, so a forwarded flow
//! never makes the round trip through the host stack: the TUN device is the
//! interface's link and everything above it belongs to ShadowCore. That is
//! where the speed comes from - the kernel only ever sees bare IP datagrams,
//! and the pretend-TCP state machine lives here (F5 replaces smoltcp's with
//! the bitmask FSM once the data path is measured).

use crate::buf::{Buf, Pool, DEFAULT_BLOCK};
use crate::tun::TunDevice;
use smoltcp::iface::{Config as IfaceConfig, Interface, PollResult, SocketHandle, SocketSet};
use smoltcp::phy::{Device, DeviceCapabilities, Medium, RxToken, TxToken};
use smoltcp::socket::tcp::{self, SocketBuffer};
use smoltcp::socket::udp;
use smoltcp::socket::Socket;
use smoltcp::time::Instant;
use smoltcp::wire::{HardwareAddress, IpAddress, IpCidr, IpEndpoint, IpListenEndpoint};
use std::net::{Ipv4Addr, SocketAddr};
use std::sync::Arc;

/// Advertised link MTU; TCP MSS is derived from it.
pub const MTU: usize = 1500;

/// Blocks reserved per stack. Enough that the data path never has to reach
/// the system allocator while traffic is flowing.
const POOL_BLOCKS: usize = 64;

/// Per-socket TCP buffers. Deep enough that a single flow is not
/// window-limited before the relay's own buffering kicks in.
const TCP_RX: usize = 256 * 1024;
const TCP_TX: usize = 256 * 1024;

/// Lets a `TunDevice` act as smoltcp's link layer.
///
/// Every packet lives in a pooled block: ingress reads the datagram straight
/// into it, smoltcp parses it in place, and egress fills another block and
/// hands it to the device. No layer copies the bytes and, once warm, no layer
/// allocates either (see `steady_state_pipeline_allocates_nothing`).
pub struct TunLink<D: TunDevice> {
    dev: D,
    pool: Arc<Pool>,
    /// Advertised link MTU; TCP MSS is derived from it. Defaults to `MTU`.
    mtu: usize,
    /// Receive block, kept between polls unless a later stage still holds it.
    rx: Option<Buf>,
    tx: Buf,
    /// A packet the device would not take. It is kept, not dropped: losing it
    /// would look like a network fault to TCP, which then has to wait for a
    /// retransmission instead of simply being told to try later.
    staged_tx: Vec<u8>,
    /// Packets the device refused, so a test can tell backpressure from loss.
    refused: usize,
    /// A layer that sees each packet before the stack does.
    ///
    /// The author's dispatcher works this way: `handlePacket:` decides what a packet is
    /// before lwIP's own handling gets a chance at it, which is what lets UDP be a
    /// packet-level mapping instead of a second socket API. The hook is optional so a
    /// stack with nobody listening behaves exactly as it did.
    claim: Option<Box<dyn Claim>>,
    /// `netif_set_pretend_tcp(&tunif, 1)` — a transparent proxy answers a SYN
    /// to *any* destination port. smoltcp's listener is port-bound, so the
    /// link holds a pure SYN whose port has no free listener (`held`),
    /// records the port for the stack to bind (`wanted`), and re-offers it
    /// once the socket exists. `free` counts Listen sockets per port as of
    /// the last post-poll recount; each fed SYN decrements it so the count
    /// tracks sockets consumed mid-poll too.
    accept_all_tcp: bool,
    held: std::collections::VecDeque<Vec<u8>>,
    wanted: std::collections::HashSet<u16>,
    free: std::collections::HashMap<u16, u8>,
}

/// A layer that may take a packet before the stack sees it.
///
/// `Send` because the stack — and so the hook inside it — can be shared
/// across threads by transports like WireGuard, where many flows pump one
/// device.
pub trait Claim: Send {
    /// Return true if the packet is this layer's. A claimed packet never reaches the
    /// stack, so a hook that claims too much silently breaks TCP.
    fn claim(&mut self, packet: &[u8]) -> bool;

    /// Whatever the hook wants sent back, drained by the link.
    ///
    /// The hook cannot send it itself: the device is borrowed by the read it is in the
    /// middle of. Draining upwards keeps every write to the device in one place, which
    /// is also where backpressure is handled.
    fn take_replies(&mut self) -> Vec<Vec<u8>>;
}

impl<D: TunDevice> TunLink<D> {
    pub fn new(mut dev: D, pool: Arc<Pool>) -> Self {
        // The stack is polled, never parked on a blocking read.
        let _ = dev.set_nonblocking(true);
        let tx = pool.get(true).expect("pool has a block for tx");
        TunLink {
            dev,
            pool,
            mtu: MTU,
            rx: None,
            tx,
            staged_tx: Vec::new(),
            refused: 0,
            claim: None,
            accept_all_tcp: false,
            held: std::collections::VecDeque::new(),
            wanted: std::collections::HashSet::new(),
            free: std::collections::HashMap::new(),
        }
    }

    /// Let a layer see each packet before the stack does.
    pub fn set_claim(&mut self, claim: Box<dyn Claim>) {
        self.claim = Some(claim);
    }

    /// Turn on the `pretend_tcp` accept model: SYNs to ports without a
    /// free listener are held for re-offer instead of handed to a stack
    /// that would RST them.
    pub fn set_accept_all_tcp(&mut self, on: bool) {
        self.accept_all_tcp = on;
        if !on {
            self.held.clear();
            self.wanted.clear();
            self.free.clear();
        }
    }

    /// Ports whose held SYNs need a listener, drained by the stack after
    /// each poll.
    pub fn take_wanted(&mut self) -> std::collections::HashSet<u16> {
        std::mem::take(&mut self.wanted)
    }

    /// The post-poll spare recount — `free[port]` = sockets still in
    /// Listen for that port.
    pub fn set_free(&mut self, free: std::collections::HashMap<u16, u8>) {
        self.free = free;
    }

    /// Packets the device refused and that were kept for a later attempt.
    pub fn refused(&self) -> usize {
        self.refused
    }

    /// The device's descriptor, so a caller can wait on it rather than spin.
    #[cfg(unix)]
    pub fn raw_fd(&self) -> Option<std::os::fd::RawFd> {
        self.dev.raw_fd()
    }
}

impl<D: TunDevice> Device for TunLink<D> {
    type RxToken<'a>
        = Rx<'a>
    where
        Self: 'a;
    type TxToken<'a>
        = Tx<'a>
    where
        Self: 'a;

    fn receive(&mut self, _timestamp: Instant) -> Option<(Self::RxToken<'_>, Self::TxToken<'_>)> {
        let TunLink {
            dev,
            pool,
            mtu: _,
            rx,
            tx,
            staged_tx,
            refused,
            claim,
            accept_all_tcp,
            held,
            wanted,
            free,
        } = self;
        // A block that a downstream stage still references cannot be written
        // in place, so take a fresh one from the pool instead.
        if rx.as_ref().map_or(true, |b| !b.exclusive()) {
            *rx = Some(pool.get(true)?);
        }
        // Flush a staged packet before taking anything new. The token returned
        // below can be used for a reply (an ACK, say), and that would overwrite
        // a staged packet - a silent loss. If the device is still full, take no
        // packet at all: the queue keeps it, so nothing is dropped either way.
        if !staged_tx.is_empty() {
            if dev.send(staged_tx).is_err() {
                *refused += 1;
                return None;
            }
            staged_tx.clear();
        }
        let cur = rx.as_mut()?;
        // Held SYNs go first — but only once their port actually has a
        // free listener again, else the stack would RST them just the
        // same.
        if *accept_all_tcp {
            while let Some(front) = held.front() {
                let Some(port) = tcp_syn_port(front) else {
                    held.pop_front();
                    continue;
                };
                match free.get_mut(&port) {
                    Some(spare) if *spare > 0 => *spare -= 1,
                    _ => break,
                }
                let pkt = held.pop_front().expect("front was there");
                let n = pkt.len().min(cur.window().len());
                cur.window()[..n].copy_from_slice(&pkt[..n]);
                cur.set_len(n);
                return Some((
                    Rx { buf: cur },
                    Tx {
                        dev,
                        buf: tx,
                        staged_tx,
                        refused,
                    },
                ));
            }
        }
        loop {
            let n = match dev.recv_into(cur.window()) {
                Ok(0) | Err(_) => return None,
                Ok(n) => n,
            };
            cur.set_len(n);
            // The hook sees the packet first, and a hook that takes it means the stack
            // must never see it. Read on, because this pass still owes the stack a
            // packet if there is one behind it.
            let claimed = match claim.as_mut() {
                Some(hook) => hook.claim(cur.as_slice()),
                None => false,
            };
            if claimed {
                flush_replies(dev, claim, refused);
                continue;
            }
            // `pretend_tcp` — a fresh SYN needs a listening socket on its
            // exact port; hold it one poll while the stack binds one
            // rather than let smoltcp RST the connection.
            if *accept_all_tcp {
                if let Some(port) = tcp_syn_port(cur.as_slice()) {
                    match free.get_mut(&port) {
                        Some(spare) if *spare > 0 => *spare -= 1,
                        _ => {
                            wanted.insert(port);
                            held.push_back(cur.as_slice().to_vec());
                            continue;
                        }
                    }
                }
            }
            break;
        }
        Some((
            Rx { buf: cur },
            Tx {
                dev,
                buf: tx,
                staged_tx,
                refused,
            },
        ))
    }

    fn transmit(&mut self, _timestamp: Instant) -> Option<Self::TxToken<'_>> {
        let TunLink {
            dev,
            tx,
            staged_tx,
            refused,
            claim,
            ..
        } = self;
        // Retry anything the device refused before offering the stack a fresh
        // buffer; if it is still refused, hand back no token at all, so the
        // stack keeps the data instead of writing a packet that would be lost.
        if !staged_tx.is_empty() {
            if dev.send(staged_tx).is_err() {
                *refused += 1;
                return None;
            }
            staged_tx.clear();
        }
        // And anything the hook built, in case egress is asked for before ingress is.
        flush_replies(dev, claim, refused);
        Some(Tx {
            dev,
            buf: tx,
            staged_tx,
            refused,
        })
    }

    fn capabilities(&self) -> DeviceCapabilities {
        let mut caps = DeviceCapabilities::default();
        caps.medium = Medium::Ip;
        caps.max_transmission_unit = self.mtu;
        caps
    }
}

/// The destination port of a *pure* SYN (SYN set, ACK and RST clear) —
/// the one packet that asks for a listener. Anything else (ACK-only,
/// RST, SYN-ACK, non-TCP) returns `None`: it either belongs to a live
/// flow the stack already routes by 4-tuple, or is not ours to delay.
fn tcp_syn_port(packet: &[u8]) -> Option<u16> {
    if packet.len() < 20 {
        return None;
    }
    let tcp = match packet[0] >> 4 {
        4 => {
            let ihl = (packet[0] as usize & 0x0F) * 4;
            if ihl < 20 || packet.len() < ihl + 20 || packet[9] != 6 {
                return None;
            }
            // Not-first fragments carry no ports and are never SYNs.
            let frag = u16::from_be_bytes([packet[6], packet[7]]);
            if frag & 0x1FFF != 0 {
                return None;
            }
            &packet[ihl..]
        }
        6 => {
            if packet.len() < 40 {
                return None;
            }
            // Walk hop-by-hop/routing/dest-opts/fragment headers to the
            // TCP header — lwIP's pretend_tcp sees them, so we should too.
            let mut nh = packet[6];
            let mut off = 40usize;
            for _ in 0..8 {
                match nh {
                    0 | 43 | 60 => {
                        if packet.len() < off + 2 {
                            return None;
                        }
                        let next = packet[off];
                        off += (packet[off + 1] as usize + 1) * 8;
                        nh = next;
                    }
                    // A fragment header: only the first fragment carries
                    // ports; others are never pure SYNs worth holding.
                    44 => {
                        if packet.len() < off + 8 {
                            return None;
                        }
                        let f = u16::from_be_bytes([packet[off + 2], packet[off + 3]]);
                        if f & 0xFFF8 != 0 {
                            return None;
                        }
                        nh = packet[off];
                        off += 8;
                    }
                    _ => break,
                }
            }
            if nh != 6 || packet.len() < off + 20 {
                return None;
            }
            &packet[off..]
        }
        _ => return None,
    };
    let flags = tcp[13];
    if flags & 0x02 != 0 && flags & 0x14 == 0 {
        Some(u16::from_be_bytes([tcp[2], tcp[3]]))
    } else {
        None
    }
}

pub struct Rx<'a> {
    buf: &'a Buf,
}

/// Send whatever the claim hook built while it was reading.
///
/// A reply the device will not take is dropped rather than queued, which is a
/// deliberate difference from the staged-packet rule for the stack's own traffic: the
/// engine built this datagram itself and knows it did not go out, the queue would grow
/// with every retry a client makes, and UDP's own answer to a lost datagram is the
/// client sending it again.
fn flush_replies<D: TunDevice>(
    dev: &mut D,
    claim: &mut Option<Box<dyn Claim>>,
    refused: &mut usize,
) {
    let Some(hook) = claim.as_mut() else {
        return;
    };
    for packet in hook.take_replies() {
        if dev.send(&packet).is_err() {
            *refused += 1;
        }
    }
}

impl<'a> RxToken for Rx<'a> {
    fn consume<R, F>(self, f: F) -> R
    where
        F: FnOnce(&[u8]) -> R,
    {
        f(self.buf.as_slice())
    }
}

/// Holds the device as a trait object so the token does not need to name the
/// device type (which would force `D: 'a` bounds on every associated type).
pub struct Tx<'a> {
    dev: &'a mut dyn TunDevice,
    buf: &'a mut Buf,
    /// Where a refused packet is parked for the next `transmit`.
    staged_tx: &'a mut Vec<u8>,
    refused: &'a mut usize,
}

impl<'a> TxToken for Tx<'a> {
    fn consume<R, F>(self, len: usize, f: F) -> R
    where
        F: FnOnce(&mut [u8]) -> R,
    {
        let block = self.buf.window();
        let n = len.min(block.len());
        let r = f(&mut block[..n]);
        // A device that cannot take the packet now must not lose it: park it so
        // `transmit` retries before the next one is built.
        if self.dev.send(&block[..n]).is_err() {
            *self.refused += 1;
            self.staged_tx.clear();
            self.staged_tx.extend_from_slice(&block[..n]);
        }
        r
    }
}

/// A userspace IP stack on top of one TUN device.
pub struct Net<D: TunDevice> {
    link: TunLink<D>,
    iface: Interface,
    sockets: SocketSet<'static>,
    /// Every port that has ever had a listener under `accept_all_tcp` —
    /// the refill keeps a spare bound so follow-up SYNs are never held.
    known_ports: std::collections::HashSet<u16>,
}

impl<D: TunDevice> Net<D> {
    /// `ip/prefix_len` is the address the stack answers on.
    pub fn new(dev: D, ip: Ipv4Addr, prefix_len: u8) -> Self {
        Self::with_pool(dev, Pool::new(POOL_BLOCKS, DEFAULT_BLOCK), ip, prefix_len)
    }

    /// Same, with a caller-owned pool so its recycling can be observed.
    pub fn with_pool(dev: D, pool: Arc<Pool>, ip: Ipv4Addr, prefix_len: u8) -> Self {
        Self::with_addrs_pool(dev, &[(IpAddress::Ipv4(ip.into()), prefix_len)], MTU, pool)
    }

    /// `with_pool` plus an explicit link MTU and arbitrary addresses — tunnel
    /// transports like WireGuard carry IP datagrams smaller than the stack's
    /// 1500 default (WG's own overhead eats 80 bytes, so 1420 is the usual
    /// figure, and the original lets the server description pin `mtu`), and
    /// a tunnel interface may own a v4, a v6, or both.
    pub fn with_addrs(dev: D, addrs: &[(IpAddress, u8)], mtu: usize) -> Self {
        Self::with_addrs_pool(dev, addrs, mtu, Pool::new(POOL_BLOCKS, DEFAULT_BLOCK))
    }

    fn with_addrs_pool(dev: D, addrs: &[(IpAddress, u8)], mtu: usize, pool: Arc<Pool>) -> Self {
        let mut link = TunLink::new(dev, pool);
        link.mtu = mtu;
        let mut cfg = IfaceConfig::new(HardwareAddress::Ip);
        // Fixed seed: the stack must behave identically across runs (ISN,
        // ephemeral port choice) so benchmarks and packet traces are
        // comparable.
        cfg.random_seed = 0x5c0f_ff1c_ea5e_ed01;
        let mut iface = Interface::new(cfg, &mut link, Instant::now());
        iface.update_ip_addrs(|list| {
            for &(addr, prefix) in addrs {
                let _ = list.push(IpCidr::new(addr, prefix));
            }
        });
        // A transparent proxy is handed traffic for addresses it does not own:
        // the client asked for some site, not for us. Accepting any destination
        // is what lets the original destination become the proxy target, which
        // is how the author's tunnel works too (`pretend_tcp` plus the netif
        // accepting the packets the provider gives it).
        iface.set_any_ip(true);
        Net {
            link,
            iface,
            sockets: SocketSet::new(Vec::new()),
            known_ports: std::collections::HashSet::new(),
        }
    }

    /// The packet-buffer pool backing this stack.
    pub fn pool(&self) -> &Arc<Pool> {
        &self.link.pool
    }

    /// Send everything the stack has no explicit route for to `gateway`.
    ///
    /// A peer stack that is meant to reach arbitrary destinations through this
    /// one needs it, and it is also what a real client has: a default route
    /// pointing at the tunnel.
    pub fn add_default_route(&mut self, gateway: Ipv4Addr) -> bool {
        let o = gateway.octets();
        self.iface
            .routes_mut()
            .add_default_ipv4_route(smoltcp::wire::Ipv4Address::new(o[0], o[1], o[2], o[3]))
            .is_ok()
    }

    /// The v6 half of `add_default_route` — a test peer that emits v6
    /// packets (v4-mapped `::ffff:` destinations included) needs its
    /// default v6 route pointed at the tunnel.
    pub fn add_default_route_v6(&mut self, gateway: std::net::Ipv6Addr) -> bool {
        self.iface
            .routes_mut()
            .add_default_ipv6_route(smoltcp::wire::Ipv6Address::from(gateway))
            .is_ok()
    }

    /// Let a layer see each packet before the stack does.
    pub fn set_claim(&mut self, claim: Box<dyn Claim>) {
        self.link.set_claim(claim);
    }

    /// Send whatever the claim hook has built since the last time.
    ///
    /// The hook's answers are normally flushed as the ingress path runs, but a flow's
    /// reply arrives whenever its upstream decides to send it - which is not when a
    /// packet arrives - so a caller that drives the hook outside ingress needs a way to
    /// push that reply out.
    pub fn flush_claim(&mut self) {
        let TunLink {
            dev,
            claim,
            refused,
            ..
        } = &mut self.link;
        flush_replies(dev, claim, refused);
    }

    /// Run one ingress/egress pass. Cheap when idle: returns false if there
    /// was nothing to do, so callers can park until the device is readable.
    pub fn poll(&mut self) -> bool {
        let r = !matches!(
            self.iface
                .poll(Instant::now(), &mut self.link, &mut self.sockets),
            PollResult::None
        );
        if self.link.accept_all_tcp {
            self.refill_listeners();
        }
        r
    }

    /// `netif_set_pretend_tcp` — the tunnel answers a SYN to any port.
    /// smoltcp binds listeners per-port, so the link holds a SYN whose
    /// port is unbound and this stack binds it before the packet comes
    /// back around — lwIP's cloned-PCB backlog, expressed as spare
    /// listeners plus a one-poll delay on first contact with a port.
    pub fn set_accept_all_tcp(&mut self, on: bool) {
        self.link.set_accept_all_tcp(on);
    }

    /// Bind listeners for ports the link held SYNs for, keep a spare on
    /// every known port (an accept consumes the socket, and smoltcp has
    /// no cloned-PCB backlog), then recount the spares the link gates on.
    fn refill_listeners(&mut self) {
        for port in self.link.take_wanted() {
            self.known_ports.insert(port);
            self.listen(port);
            self.listen(port);
        }
        let mut free: std::collections::HashMap<u16, u8> = std::collections::HashMap::new();
        for (_h, sock) in self.sockets.iter() {
            if let Socket::Tcp(t) = sock {
                if t.state() == tcp::State::Listen {
                    *free.entry(t.listen_endpoint().port).or_default() += 1;
                }
            }
        }
        let empty: Vec<u16> = self
            .known_ports
            .iter()
            .copied()
            .filter(|p| free.get(p).copied().unwrap_or(0) == 0)
            .collect();
        for p in empty {
            self.listen(p);
            free.insert(p, 1);
        }
        self.link.set_free(free);
    }

    /// TCP sockets that finished their handshake — the `acceptTcp:`
    /// set: every socket that reached Established is a fresh flow,
    /// whatever port it was bound for.
    pub fn established_tcp(&self) -> Vec<SocketHandle> {
        self.sockets
            .iter()
            .filter_map(|(h, s)| match s {
                Socket::Tcp(t) if t.state() == tcp::State::Established => Some(h),
                _ => None,
            })
            .collect()
    }

    /// Any socket still listening on `port`, for diagnostics.
    pub fn find_listener(&self, port: u16) -> Option<SocketHandle> {
        self.sockets.iter().find_map(|(h, s)| match s {
            Socket::Tcp(t)
                if t.state() == tcp::State::Listen && t.listen_endpoint().port == port =>
            {
                Some(h)
            }
            _ => None,
        })
    }

    /// Accept TCP connections on `port`.
    pub fn listen(&mut self, port: u16) -> SocketHandle {
        let mut s = tcp::Socket::new(
            SocketBuffer::new(vec![0; TCP_RX]),
            SocketBuffer::new(vec![0; TCP_TX]),
        );
        s.listen(port).expect("listen on a free port");
        let handle = self.sockets.add(s);
        // Keep the link's spare map honest for listeners bound between
        // recounts (the constructor's eager bind, say) — a SYN to a port
        // that already has a free listener must not be held.
        if self.link.accept_all_tcp {
            *self.link.free.entry(port).or_insert(0) += 1;
        }
        handle
    }

    /// Open a client socket from `local_port` to `remote`.
    pub fn connect(&mut self, local_port: u16, remote: SocketAddr) -> SocketHandle {
        let mut s = tcp::Socket::new(
            SocketBuffer::new(vec![0; TCP_RX]),
            SocketBuffer::new(vec![0; TCP_TX]),
        );
        let remote_ep = IpEndpoint::new(IpAddress::from(remote.ip()), remote.port());
        let local_ep = IpListenEndpoint {
            addr: None,
            port: local_port,
        };
        s.connect(self.iface.context(), remote_ep, local_ep)
            .expect("connect from a free port");
        self.sockets.add(s)
    }

    /// The TCP socket behind a handle.
    pub fn tcp(&mut self, handle: SocketHandle) -> &mut tcp::Socket<'static> {
        self.sockets.get_mut::<tcp::Socket>(handle)
    }

    /// Drop a socket — TCP `Drop` on our side aborts, matching the original's
    /// per-flow pcb teardown.
    pub fn remove(&mut self, handle: SocketHandle) {
        self.sockets.remove(handle);
    }

    /// Open a UDP socket bound to `local_port` on the stack's address.
    pub fn udp_bind(&mut self, local_port: u16) -> SocketHandle {
        let mut s = udp::Socket::new(
            udp::PacketBuffer::new(vec![udp::PacketMetadata::EMPTY; 16], vec![0; 16 * 2048]),
            udp::PacketBuffer::new(vec![udp::PacketMetadata::EMPTY; 16], vec![0; 16 * 2048]),
        );
        s.bind(IpListenEndpoint {
            addr: None,
            port: local_port,
        })
        .expect("bind on a free port");
        self.sockets.add(s)
    }

    /// The UDP socket behind a handle.
    pub fn udp(&mut self, handle: SocketHandle) -> &mut udp::Socket<'static> {
        self.sockets.get_mut::<udp::Socket>(handle)
    }

    /// A DNS resolver socket whose queries leave through this stack's device —
    /// the original sends `DLWDNSQuery` packets into the tunnel the same way.
    pub fn dns_open(&mut self, servers: &[IpAddress]) -> SocketHandle {
        use smoltcp::socket::dns;
        let s = dns::Socket::new(servers, vec![None, None, None, None]);
        self.sockets.add(s)
    }

    /// The DNS socket behind a handle.
    pub fn dns(&mut self, handle: SocketHandle) -> &mut smoltcp::socket::dns::Socket<'static> {
        self.sockets.get_mut::<smoltcp::socket::dns::Socket>(handle)
    }

    /// Start an A/AAAA query on a DNS socket opened with `dns_open`. Both the
    /// socket and the interface context live in this struct, so the borrow has
    /// to happen here.
    pub fn dns_query(
        &mut self,
        handle: SocketHandle,
        name: &str,
    ) -> Result<smoltcp::socket::dns::QueryHandle, smoltcp::socket::dns::StartQueryError> {
        // A first, like a v4-capable client; AAAA only when the interface
        // has no v4 address to answer for at all.
        let use_v6 = !self
            .iface
            .ip_addrs()
            .iter()
            .any(|c| matches!(c.address(), IpAddress::Ipv4(_)));
        let qtype = if use_v6 {
            smoltcp::wire::DnsQueryType::Aaaa
        } else {
            smoltcp::wire::DnsQueryType::A
        };
        let cx = self.iface.context();
        self.sockets
            .get_mut::<smoltcp::socket::dns::Socket>(handle)
            .start_query(cx, name, qtype)
    }

    /// The interface context sockets need for queries and connects.
    pub fn context(&mut self) -> &mut smoltcp::iface::Context {
        self.iface.context()
    }

    /// The underlying device — timer-driven transports (WireGuard handshake
    /// retries, keepalives) are pumped from the stream's drive loop.
    pub fn dev_mut(&mut self) -> &mut D {
        &mut self.link.dev
    }

    /// `None` when the device has no descriptor (the in-memory pair).
    #[cfg(unix)]
    pub fn raw_fd(&self) -> Option<std::os::fd::RawFd> {
        self.link.dev.raw_fd()
    }

    #[cfg(windows)]
    pub fn read_event(&self) -> Option<std::os::windows::io::RawHandle> {
        self.link.dev.read_event()
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::tun::loopback;
    use smoltcp::phy::ChecksumCapabilities;
    use smoltcp::wire::{Icmpv4Packet, Icmpv4Repr, IpProtocol, Ipv4Address, Ipv4Packet};
    use std::io;
    use std::sync::atomic::{AtomicBool, Ordering};
    use std::time::Duration;

    const HOST: [u8; 4] = [10, 9, 0, 1];
    const FIRE: [u8; 4] = [10, 9, 0, 2];

    /// Build a 28-byte ICMP echo request, as the OS would hand it to the tun.
    fn icmp_echo_request(buf: &mut [u8]) {
        let caps = ChecksumCapabilities::default();
        {
            let mut icmp = Icmpv4Packet::new_unchecked(&mut buf[20..28]);
            Icmpv4Repr::EchoRequest {
                ident: 0x1234,
                seq_no: 1,
                data: &[],
            }
            .emit(&mut icmp, &caps);
        }
        let mut ip = Ipv4Packet::new_unchecked(&mut buf[..28]);
        ip.set_version(4);
        ip.set_header_len(20);
        ip.set_total_len(28);
        ip.set_hop_limit(64);
        ip.set_next_header(IpProtocol::Icmp);
        ip.set_src_addr(Ipv4Address::new(HOST[0], HOST[1], HOST[2], HOST[3]));
        ip.set_dst_addr(Ipv4Address::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]));
        ip.fill_checksum();
    }

    /// Poll the stack and the peer until a packet shows up on the peer.
    fn pump(
        net: &mut Net<loopback::Endpoint>,
        host: &mut loopback::Endpoint,
        iters: usize,
    ) -> Option<Vec<u8>> {
        for _ in 0..iters {
            net.poll();
            if let Ok(p) = host.recv() {
                return Some(p.to_vec());
            }
            std::thread::sleep(Duration::from_millis(1));
        }
        None
    }

    fn drive(a: &mut Net<loopback::Endpoint>, b: &mut Net<loopback::Endpoint>, iters: usize) {
        for _ in 0..iters {
            a.poll();
            b.poll();
            std::thread::sleep(Duration::from_millis(1));
        }
    }

    /// A device that refuses to send until told otherwise, so the link's
    /// backpressure can be tested without depending on timing.
    struct Refusing {
        accept: bool,
        /// Packets the device actually took.
        sent: Vec<Vec<u8>>,
        /// How many packets it still has to hand out on receive.
        packets_left: usize,
    }

    impl TunDevice for Refusing {
        fn name(&self) -> &str {
            "refusing0"
        }
        fn recv(&mut self) -> io::Result<&[u8]> {
            Err(io::ErrorKind::WouldBlock.into())
        }
        fn recv_into(&mut self, dst: &mut [u8]) -> io::Result<usize> {
            if self.packets_left == 0 || dst.len() < 20 {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            self.packets_left -= 1;
            dst[..20].fill(0);
            dst[0] = 0x45;
            Ok(20)
        }
        fn send(&mut self, pkt: &[u8]) -> io::Result<()> {
            if !self.accept {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            self.sent.push(pkt.to_vec());
            Ok(())
        }
    }

    /// Regression: `Device::receive` hands out a TxToken that smoltcp will use
    /// for a reply. If a packet is already staged because the device refused it,
    /// that reply must not overwrite it - which is what silently lost a packet
    /// whenever the device was briefly full.
    #[test]
    fn a_refusing_device_gets_backpressure_not_silent_loss() {
        use smoltcp::phy::{Device, TxToken};

        let pool = Pool::new(4, 2048);
        let mut link = TunLink::new(
            Refusing {
                accept: false,
                sent: Vec::new(),
                packets_left: 2,
            },
            pool,
        );

        let (_rx, tx) = link
            .receive(Instant::now())
            .expect("the device has one packet to hand out");
        // The reply path writes a packet, and the device refuses it.
        tx.consume(4, |b| b.copy_from_slice(&[1, 2, 3, 4]));
        assert!(link.dev.sent.is_empty(), "a refused packet was not dropped");
        assert_eq!(link.refused(), 1, "the refusal was counted");

        // With a packet staged, no further token may be handed out: that is
        // exactly the overwrite that used to happen.
        assert!(
            link.transmit(Instant::now()).is_none(),
            "a token was offered while a packet was waiting"
        );

        // Once the device accepts, the staged packet goes out first and the
        // link works normally again.
        link.dev.accept = true;
        assert!(link.transmit(Instant::now()).is_some());
        assert_eq!(link.dev.sent, vec![vec![1u8, 2, 3, 4]]);
        // The receive side was never starved into losing its packet.
        assert!(
            link.receive(Instant::now()).is_some(),
            "the pending packet was consumed while refusing"
        );
    }

    /// F3 gate part 1: the stack answers ping.
    #[test]
    fn answers_icmp_echo() {
        let (mut host, dev) = loopback::pair();
        let mut net = Net::new(dev, Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]), 24);

        let mut req = [0u8; 28];
        icmp_echo_request(&mut req);
        host.send(&req).unwrap();

        let reply = pump(&mut net, &mut host, 200).expect("no reply to the echo request");
        let ip = Ipv4Packet::new_checked(&reply[..]).unwrap();
        assert_eq!(ip.next_header(), IpProtocol::Icmp);
        assert_eq!(
            ip.src_addr(),
            Ipv4Address::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3])
        );
        let icmp = Icmpv4Packet::new_checked(ip.payload()).unwrap();
        match Icmpv4Repr::parse(&icmp, &ChecksumCapabilities::default()).unwrap() {
            Icmpv4Repr::EchoReply { ident, seq_no, .. } => {
                assert_eq!(ident, 0x1234);
                assert_eq!(seq_no, 1);
            }
            other => panic!("expected an echo reply, got {other:?}"),
        }
    }

    /// F3 gate part 2: the stack completes a TCP handshake and carries data
    /// both ways. Two stacks over the in-memory link, so this exercises the
    /// real smoltcp path end to end without root.
    #[test]
    fn tcp_handshake_and_bidirectional_data() {
        let (host_dev, fire_dev) = loopback::pair();
        let mut host = Net::new(
            host_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        let mut fire = Net::new(
            fire_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
        );

        let srv = fire.listen(80);
        let cli = host.connect(40000, SocketAddr::from((FIRE, 80)));

        for _ in 0..200 {
            host.poll();
            fire.poll();
            if host.tcp(cli).state() == tcp::State::Established
                && fire.tcp(srv).state() == tcp::State::Established
            {
                break;
            }
            std::thread::sleep(Duration::from_millis(1));
        }
        assert_eq!(
            host.tcp(cli).state(),
            tcp::State::Established,
            "client did not reach Established"
        );
        assert_eq!(
            fire.tcp(srv).state(),
            tcp::State::Established,
            "server did not answer the SYN"
        );

        // client -> server
        assert_eq!(
            host.tcp(cli).send_slice(b"GET / HTTP/1.0\r\n\r\n").unwrap(),
            18
        );
        drive(&mut host, &mut fire, 100);
        let mut buf = [0u8; 64];
        let n = fire.tcp(srv).recv_slice(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"GET / HTTP/1.0\r\n\r\n");

        // server -> client
        assert_eq!(fire.tcp(srv).send_slice(b"SHADOWCORE_OK").unwrap(), 13);
        drive(&mut host, &mut fire, 100);
        let n = host.tcp(cli).recv_slice(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"SHADOWCORE_OK");
    }

    /// A device with preallocated storage, so anything the allocator counter
    /// sees during the measured loop came from our own data path rather than
    /// from the test double.
    ///
    /// It only reports a packet while armed: `Interface::poll` drains ingress
    /// until the device says "nothing left", so an always-ready device would
    /// spin forever.
    struct CountedDev {
        pkt: Vec<u8>,
        armed: Arc<AtomicBool>,
        sent: usize,
    }

    impl TunDevice for CountedDev {
        fn name(&self) -> &str {
            "counted0"
        }

        fn recv(&mut self) -> io::Result<&[u8]> {
            if !self.armed.swap(false, Ordering::Relaxed) {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            Ok(&self.pkt)
        }

        fn recv_into(&mut self, dst: &mut [u8]) -> io::Result<usize> {
            if !self.armed.swap(false, Ordering::Relaxed) {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            let n = self.pkt.len().min(dst.len());
            dst[..n].copy_from_slice(&self.pkt[..n]);
            Ok(n)
        }

        fn send(&mut self, pkt: &[u8]) -> io::Result<()> {
            self.sent += pkt.len();
            Ok(())
        }
    }

    /// F9: throughput of the userspace path this crate actually owns - the
    /// data moves through our pooled buffers and smoltcp's TCP, over the
    /// in-memory TUN pair, with no kernel stack and no root involved.
    ///
    /// `cargo test --release -- --ignored --nocapture bench_`
    #[test]
    #[ignore = "benchmark; run with --release --ignored"]
    fn bench_userspace_stack_throughput() {
        const TOTAL: usize = 16 * 1024 * 1024;
        let payload: Vec<u8> = (0..TOTAL).map(|i| (i % 251) as u8).collect();

        let (client_dev, server_dev) = loopback::pair();
        let mut host = Net::new(
            client_dev,
            Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]),
            24,
        );
        let mut server = Net::new(
            server_dev,
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
        );
        let srv = server.listen(80);
        let cli = host.connect(40000, SocketAddr::from((FIRE, 80)));
        for _ in 0..2000 {
            host.poll();
            server.poll();
            if host.tcp(cli).state() == tcp::State::Established
                && server.tcp(srv).state() == tcp::State::Established
            {
                break;
            }
            std::thread::sleep(Duration::from_millis(1));
        }
        assert_eq!(host.tcp(cli).state(), tcp::State::Established);

        let mut buf = vec![0u8; 64 * 1024];
        let mut received = 0usize;
        let mut sent = 0usize;
        let start = std::time::Instant::now();
        while received < TOTAL {
            if sent < TOTAL {
                if let Ok(n) = host.tcp(cli).send_slice(&payload[sent..]) {
                    sent += n;
                }
            }
            if let Ok(n) = server.tcp(srv).recv_slice(&mut buf) {
                received += n;
            }
            host.poll();
            server.poll();
        }
        let elapsed = start.elapsed();
        let mb = TOTAL as f64 / (1024.0 * 1024.0);
        let secs = elapsed.as_secs_f64();
        // Also report the pooled-buffer side, which is what F4 optimised.
        let pool = server.pool();
        eprintln!(
            "bench: {mb:.0} MiB through the userspace stack in {secs:.3}s = {:.0} MiB/s \
             (pool: {} gets, {} grows, {} free)",
            mb / secs,
            pool.gets(),
            pool.grows(),
            pool.free_blocks()
        );
        assert_eq!(received, TOTAL);
    }

    /// F4 gate: with the pool warm, pumping packets through ingress and
    /// egress must not reach the system allocator, and the pool must not have
    /// to grow. Both are counted, not asserted by inspection.
    #[test]
    fn steady_state_pipeline_allocates_nothing() {
        let mut req = vec![0u8; 28];
        icmp_echo_request(&mut req);
        let pool = Pool::new(8, 2048);
        let armed = Arc::new(AtomicBool::new(false));
        let dev = CountedDev {
            pkt: req,
            armed: Arc::clone(&armed),
            sent: 0,
        };
        let mut net = Net::with_pool(
            dev,
            Arc::clone(&pool),
            Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]),
            24,
        );

        // Warm up: address list, routes, socket set, first few polls.
        for _ in 0..64 {
            armed.store(true, Ordering::Relaxed);
            net.poll();
        }
        let grows_before = pool.grows();

        let before = crate::alloc_count::count();
        for _ in 0..256 {
            armed.store(true, Ordering::Relaxed);
            net.poll();
        }
        let used = crate::alloc_count::count() - before;

        assert_eq!(used, 0, "steady-state polling allocated {used} times");
        assert_eq!(
            pool.grows(),
            grows_before,
            "pool reached the allocator after warmup"
        );
        assert_eq!(pool.free_blocks(), 6, "pool blocks were not returned");
    }

    /// A hook that takes one kind of packet and answers it, the way the engine's
    /// dispatcher does for UDP.
    struct Answers {
        expect_port: u16,
        reply: Vec<u8>,
        out: Vec<Vec<u8>>,
    }

    impl Claim for Answers {
        fn claim(&mut self, packet: &[u8]) -> bool {
            match crate::udp_packet::parse(packet) {
                Ok(d) if d.dport == self.expect_port => {
                    self.out.push(self.reply.clone());
                    true
                }
                _ => false,
            }
        }

        fn take_replies(&mut self) -> Vec<Vec<u8>> {
            std::mem::take(&mut self.out)
        }
    }

    /// The hook sees a packet before the stack does, and what it answers with leaves
    /// through the same device. That combination is what makes the engine's UDP path a
    /// packet-level mapping rather than a second socket API.
    #[test]
    fn a_claimed_packet_never_reaches_the_stack_and_its_answer_goes_out() {
        let (mut far, dev) = loopback::pair();
        // The far side has to be non-blocking before it is read: the in-memory pair
        // waits on a condition variable, so a read with nothing left to read would
        // wait for a packet that is never coming.
        far.set_nonblocking(true).expect("non-blocking far side");
        let mut net = Net::new(dev, Ipv4Addr::new(10, 0, 0, 1), 24);

        // A datagram to the address the engine keeps for DNS, which is what a client
        // sends when it has been handed a fake address to ask.
        let query = crate::udp_packet::reply(
            Ipv4Addr::new(10, 0, 0, 2),
            40000,
            Ipv4Addr::new(198, 18, 0, 2),
            53,
            b"query",
        );
        let answer = crate::udp_packet::reply(
            Ipv4Addr::new(198, 18, 0, 2),
            53,
            Ipv4Addr::new(10, 0, 0, 2),
            40000,
            b"answer",
        );
        net.set_claim(Box::new(Answers {
            expect_port: 53,
            reply: answer.clone(),
            out: Vec::new(),
        }));

        far.send(&query).expect("inject the query");
        for _ in 0..8 {
            net.poll();
            std::thread::sleep(Duration::from_millis(1));
        }

        // The far side sees the hook's answer and nothing else. The stack never replied,
        // because it never saw the query: a stack that had seen a UDP datagram for an
        // address it accepts but has no socket for would have had something to say about
        // it, and there is exactly one packet here.
        let mut got = Vec::new();
        let mut buf = [0u8; 2048];
        loop {
            match far.recv_into(&mut buf) {
                Ok(0) => break,
                Ok(n) => got.push(buf[..n].to_vec()),
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                Err(e) => panic!("read from the far side: {e}"),
            }
        }
        assert_eq!(got.len(), 1, "one packet came back: {got:?}");
        assert_eq!(
            got[0], answer,
            "and it is the hook's answer, not the stack's"
        );
    }

    /// A claimed packet is answered, and the answer goes out through the device.
    #[test]
    fn a_claimed_packet_is_answered_through_the_device() {
        let (mut far, dev) = loopback::pair();
        far.set_nonblocking(true).expect("non-blocking far side");
        let mut net = Net::new(dev, Ipv4Addr::new(10, 0, 0, 1), 24);
        net.set_claim(Box::new(Answers {
            expect_port: 53,
            reply: crate::udp_packet::reply(
                Ipv4Addr::new(198, 18, 0, 2),
                53,
                Ipv4Addr::new(10, 0, 0, 2),
                40000,
                b"answer",
            ),
            out: Vec::new(),
        }));

        far.send(&crate::udp_packet::reply(
            Ipv4Addr::new(10, 0, 0, 2),
            40000,
            Ipv4Addr::new(198, 18, 0, 2),
            53,
            b"query",
        ))
        .expect("inject the query");
        net.poll();
        net.flush_claim();

        let mut buf = [0u8; 2048];
        let n = far.recv_into(&mut buf).expect("the answer came back");
        assert_eq!(
            crate::udp_packet::parse(&buf[..n]).expect("parse").payload,
            b"answer"
        );
    }

    /// A hook that declines a packet has to leave it for the stack. An ICMP echo is not
    /// one of the hook's packets, and the stack's own answer to it is what proves the
    /// packet was not swallowed - a hook that claimed too much would break every
    /// protocol it does not know about.
    #[test]
    fn a_hook_that_declines_leaves_the_packet_to_the_stack() {
        let (mut host, dev) = loopback::pair();
        let mut net = Net::new(dev, Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]), 24);
        net.set_claim(Box::new(Answers {
            expect_port: 53,
            reply: Vec::new(),
            out: Vec::new(),
        }));

        let mut req = [0u8; 28];
        icmp_echo_request(&mut req);
        host.send(&req).unwrap();

        let reply = pump(&mut net, &mut host, 200).expect("the stack still answered the echo");
        let ip = Ipv4Packet::new_checked(&reply[..]).unwrap();
        assert_eq!(ip.next_header(), IpProtocol::Icmp);
    }
}
