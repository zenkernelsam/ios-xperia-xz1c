//! F3: userspace TCP/IP.
//!
//! smoltcp terminates TCP and ICMP in our own process, so a forwarded flow
//! never makes the round trip through the host stack: the TUN device is the
//! interface's link and everything above it belongs to ShadowCore. That is
//! where the speed comes from - the kernel only ever sees bare IP datagrams,
//! and the pretend-TCP state machine lives here (F5 replaces smoltcp's with
//! the bitmask FSM once the data path is measured).

use crate::tun::TunDevice;
use smoltcp::iface::{Config as IfaceConfig, Interface, PollResult, SocketHandle, SocketSet};
use smoltcp::phy::{Device, DeviceCapabilities, Medium, RxToken, TxToken};
use smoltcp::socket::tcp::{self, SocketBuffer};
use smoltcp::time::Instant;
use smoltcp::wire::{HardwareAddress, IpAddress, IpCidr, IpEndpoint, IpListenEndpoint};
use std::net::{Ipv4Addr, SocketAddr};

/// Advertised link MTU; TCP MSS is derived from it.
pub const MTU: usize = 1500;

/// Per-socket TCP buffers. Deep enough that a single flow is not
/// window-limited before the relay's own buffering kicks in.
const TCP_RX: usize = 256 * 1024;
const TCP_TX: usize = 256 * 1024;

/// Lets a `TunDevice` act as smoltcp's link layer.
///
/// Ingress copies the packet out of the device because smoltcp may ask for
/// another one before it has finished with the first; egress hands smoltcp
/// the buffer to fill in place and writes it out without an extra copy.
pub struct TunLink<D: TunDevice> {
    dev: D,
    rx: Vec<u8>,
    tx: Vec<u8>,
}

impl<D: TunDevice> TunLink<D> {
    pub fn new(mut dev: D) -> Self {
        // The stack is polled, never parked on a blocking read.
        let _ = dev.set_nonblocking(true);
        TunLink {
            dev,
            rx: Vec::new(),
            tx: vec![0; MTU],
        }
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
        match self.dev.recv() {
            Ok(pkt) => {
                self.rx.clear();
                self.rx.extend_from_slice(pkt);
            }
            // WouldBlock is the normal "nothing queued right now".
            Err(_) => return None,
        }
        if self.rx.is_empty() {
            return None;
        }
        let TunLink { rx, tx, dev } = self;
        Some((
            Rx { buf: rx },
            Tx {
                dev,
                buf: tx,
            },
        ))
    }

    fn transmit(&mut self, _timestamp: Instant) -> Option<Self::TxToken<'_>> {
        let TunLink { tx, dev, .. } = self;
        Some(Tx { dev, buf: tx })
    }

    fn capabilities(&self) -> DeviceCapabilities {
        let mut caps = DeviceCapabilities::default();
        caps.medium = Medium::Ip;
        caps.max_transmission_unit = MTU;
        caps
    }
}

pub struct Rx<'a> {
    buf: &'a mut Vec<u8>,
}

impl<'a> RxToken for Rx<'a> {
    fn consume<R, F>(self, f: F) -> R
    where
        F: FnOnce(&[u8]) -> R,
    {
        f(&self.buf[..])
    }
}

/// Holds the device as a trait object so the token does not need to name the
/// device type (which would force `D: 'a` bounds on every associated type).
pub struct Tx<'a> {
    dev: &'a mut dyn TunDevice,
    buf: &'a mut Vec<u8>,
}

impl<'a> TxToken for Tx<'a> {
    fn consume<R, F>(self, len: usize, f: F) -> R
    where
        F: FnOnce(&mut [u8]) -> R,
    {
        let n = len.min(self.buf.len());
        let r = f(&mut self.buf[..n]);
        let _ = self.dev.send(&self.buf[..n]);
        r
    }
}

/// A userspace IP stack on top of one TUN device.
pub struct Net<D: TunDevice> {
    link: TunLink<D>,
    iface: Interface,
    sockets: SocketSet<'static>,
}

impl<D: TunDevice> Net<D> {
    /// `ip/prefix_len` is the address the stack answers on.
    pub fn new(dev: D, ip: Ipv4Addr, prefix_len: u8) -> Self {
        let mut link = TunLink::new(dev);
        let mut cfg = IfaceConfig::new(HardwareAddress::Ip);
        // Fixed seed: the stack must behave identically across runs (ISN,
        // ephemeral port choice) so benchmarks and packet traces are
        // comparable.
        cfg.random_seed = 0x5c0f_ff1c_ea5e_ed01;
        let mut iface = Interface::new(cfg, &mut link, Instant::now());
        iface.update_ip_addrs(|addrs| {
            let _ = addrs.push(IpCidr::new(IpAddress::Ipv4(ip), prefix_len));
        });
        Net {
            link,
            iface,
            sockets: SocketSet::new(Vec::new()),
        }
    }

    /// Run one ingress/egress pass. Cheap when idle: returns false if there
    /// was nothing to do, so callers can park until the device is readable.
    pub fn poll(&mut self) -> bool {
        !matches!(
            self.iface
                .poll(Instant::now(), &mut self.link, &mut self.sockets),
            PollResult::None
        )
    }

    /// Accept TCP connections on `port`.
    pub fn listen(&mut self, port: u16) -> SocketHandle {
        let mut s = tcp::Socket::new(
            SocketBuffer::new(vec![0; TCP_RX]),
            SocketBuffer::new(vec![0; TCP_TX]),
        );
        s.listen(port).expect("listen on a free port");
        self.sockets.add(s)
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

    /// `None` when the device has no descriptor (the in-memory pair).
    pub fn raw_fd(&self) -> Option<std::os::fd::RawFd> {
        self.link.dev.raw_fd()
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::tun::loopback;
    use smoltcp::phy::ChecksumCapabilities;
    use smoltcp::wire::{
        Icmpv4Packet, Icmpv4Repr, Ipv4Address, Ipv4Packet, IpProtocol,
    };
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
        let mut host = Net::new(host_dev, Ipv4Addr::new(HOST[0], HOST[1], HOST[2], HOST[3]), 24);
        let mut fire = Net::new(fire_dev, Ipv4Addr::new(FIRE[0], FIRE[1], FIRE[2], FIRE[3]), 24);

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
        assert_eq!(host.tcp(cli).send_slice(b"GET / HTTP/1.0\r\n\r\n").unwrap(), 18);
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
}
