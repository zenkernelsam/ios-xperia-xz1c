use super::{Backend, Datagrams, Server};
use crate::io_util::{Stream, TcpStreamBox};
use std::io;
use std::net::UdpSocket;
use std::time::Duration;

pub struct Direct;

pub fn new(_s: &Server) -> Result<Box<dyn Backend>, String> {
    Ok(Box::new(Direct))
}

impl Backend for Direct {
    fn name(&self) -> &str {
        "direct"
    }
    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        // `connectToAddress:`'s `type != 2` gate — a direct target always
        // chains when the chain proxy is armed.
        let stream = crate::chain_proxy::connect_target(target)?;
        stream.set_nodelay(true).ok();
        stream.set_read_timeout(Some(Duration::from_secs(300))).ok();
        Ok(Box::new(TcpStreamBox(stream)))
    }

    /// A `direct` node emits no handshake — the forward hop's pipe is the
    /// connection as-is.
    fn dial_over(&self, transport: Box<dyn Stream>, _target: &str) -> io::Result<Box<dyn Stream>> {
        Ok(transport)
    }

    fn udp_capable(&self) -> bool {
        true
    }

    fn dial_udp(
        &self,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic_matched: bool,
    ) -> io::Result<Box<dyn Datagrams>> {
        // Direct carries no address: the destination is resolved and
        // connected here, which is also where a bad name surfaces.
        let addr = crate::dns_tunnel::resolve_dial(host, port)?.into_iter().next().ok_or_else(|| {
            io::Error::new(
                io::ErrorKind::NotFound,
                format!("{host} resolved to nothing"),
            )
        })?;
        let bind: &str = if addr.is_ipv4() {
            "0.0.0.0:0"
        } else {
            "[::]:0"
        };
        let udp = UdpSocket::bind(bind)?;
        udp.connect(addr)?;
        udp.set_nonblocking(true)?;
        Ok(Box::new(DirectUdp(udp)))
    }
}

/// A connected UDP socket: `send`/`recv` move bare payload because the
/// destination was bound at open time.
struct DirectUdp(UdpSocket);

impl Datagrams for DirectUdp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        self.0.send(data).map(|_| ())
    }
    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        self.0.recv(buf)
    }
    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        Some(crate::poller::socket(&self.0))
    }
}
