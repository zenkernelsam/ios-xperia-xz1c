use super::*;
use crate::io_util::TcpStreamBox;
use crate::poller::{self, PollFd, POLLIN, POLLOUT};
use std::io::{Read, Write};
use std::net::{Shutdown, TcpListener, TcpStream};
use std::sync::atomic::{AtomicBool, AtomicUsize, Ordering};
use std::time::Instant;

fn control_pair() -> (Box<dyn Stream>, TcpStream) {
    let listener = TcpListener::bind("127.0.0.1:0").unwrap();
    let local = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
    let (remote, _) = listener.accept().unwrap();
    remote
        .set_read_timeout(Some(crate::testscale::dur_secs(2)))
        .unwrap();
    (Box::new(TcpStreamBox::new(local)), remote)
}

fn datagram_pair() -> (Box<dyn Datagrams>, UdpSocket) {
    let local = UdpSocket::bind("127.0.0.1:0").unwrap();
    let remote = UdpSocket::bind("127.0.0.1:0").unwrap();
    local.connect(remote.local_addr().unwrap()).unwrap();
    remote.connect(local.local_addr().unwrap()).unwrap();
    local.set_nonblocking(true).unwrap();
    remote.set_nonblocking(true).unwrap();
    (Box::new(DirectUdp(local)), remote)
}

fn association(ctrl: Box<dyn Stream>, chan: Box<dyn Datagrams>) -> SocksUdp {
    SocksUdp::new(ctrl, chan, encode_addr_parts("1.2.3.4", 53).unwrap()).unwrap()
}

fn close_event(udp: &mut SocksUdp) -> io::Error {
    let mut fds = Vec::new();
    let deadline = Instant::now() + crate::testscale::dur_secs(2);
    while Instant::now() < deadline {
        fds.clear();
        udp.poll_set(&mut fds, false);
        assert!(fds.iter().all(|fd| fd.events == POLLIN));
        let ms = deadline
            .saturating_duration_since(Instant::now())
            .as_millis() as i32;
        poller::poll(&mut fds, ms).unwrap();
        if let Some(error) = fds
            .iter()
            .filter(|event| event.revents != 0)
            .find_map(|event| udp.on_ready(event).err())
        {
            return error;
        }
    }
    panic!("control EOF must fail an otherwise idle association");
}

#[test]
fn control_fin_wakes_idle_udp_and_is_terminal_for_both_directions() {
    let (ctrl, mut peer) = control_pair();
    let (chan, udp_peer) = datagram_pair();
    let mut udp = association(ctrl, chan);
    // A final control payload must not conceal the FIN behind it.
    peer.write_all(b"control").unwrap();
    peer.shutdown(Shutdown::Write).unwrap();
    assert_eq!(close_event(&mut udp).kind(), io::ErrorKind::BrokenPipe);
    assert_eq!(
        udp.send(b"expired").unwrap_err().kind(),
        io::ErrorKind::BrokenPipe
    );
    assert_eq!(
        udp.recv(&mut [0; 32]).unwrap_err().kind(),
        io::ErrorKind::BrokenPipe
    );
    assert_eq!(
        udp_peer.recv(&mut [0; 32]).unwrap_err().kind(),
        io::ErrorKind::WouldBlock
    );
    assert_eq!(
        peer.read(&mut [0; 1]).unwrap(),
        0,
        "local control was closed too"
    );
}

#[test]
fn a_forward_hops_control_close_reaches_the_outer_association() {
    let (inner_ctrl, inner_peer) = control_pair();
    let (chan, udp_peer) = datagram_pair();
    let inner = association(inner_ctrl, chan);
    let (outer_ctrl, mut outer_peer) = control_pair();
    let mut outer = association(outer_ctrl, Box::new(inner));
    let mut fds = Vec::new();
    outer.poll_set(&mut fds, false);
    assert_eq!(fds.len(), 3, "UDP plus both control streams");
    inner_peer.shutdown(Shutdown::Both).unwrap();
    assert_eq!(close_event(&mut outer).kind(), io::ErrorKind::BrokenPipe);
    assert_eq!(
        outer.send(b"expired").unwrap_err().kind(),
        io::ErrorKind::BrokenPipe
    );
    assert_eq!(
        udp_peer.recv(&mut [0; 32]).unwrap_err().kind(),
        io::ErrorKind::WouldBlock
    );
    assert_eq!(outer_peer.read(&mut [0; 1]).unwrap(), 0);
}

struct PendingControl {
    socket: UdpSocket,
    pending: Arc<AtomicBool>,
    reads: Arc<AtomicUsize>,
}

impl Read for PendingControl {
    fn read(&mut self, _: &mut [u8]) -> io::Result<usize> {
        self.reads.fetch_add(1, Ordering::Relaxed);
        Err(io::ErrorKind::WouldBlock.into())
    }
}

impl Write for PendingControl {
    fn write(&mut self, bytes: &[u8]) -> io::Result<usize> {
        Ok(bytes.len())
    }
    fn flush(&mut self) -> io::Result<()> {
        self.pending.store(false, Ordering::Relaxed);
        Ok(())
    }
}

impl Stream for PendingControl {
    fn set_nonblocking(&self, _: bool) -> io::Result<()> {
        Ok(())
    }
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Err(io::ErrorKind::Unsupported.into())
    }
    fn poll_socket(&self) -> Option<poller::Socket> {
        Some(poller::socket(&self.socket))
    }
    fn wants_write(&self) -> bool {
        self.pending.load(Ordering::Relaxed)
    }
}

#[test]
fn control_output_only_watches_its_stream_and_data_events_do_not_read_it() {
    let socket = UdpSocket::bind("127.0.0.1:0").unwrap();
    let control_fd = poller::socket(&socket);
    let pending = Arc::new(AtomicBool::new(true));
    let reads = Arc::new(AtomicUsize::new(0));
    let (chan, _peer) = datagram_pair();
    let data_fd = chan.poll_socket().unwrap();
    let mut udp = association(
        Box::new(PendingControl {
            socket,
            pending: Arc::clone(&pending),
            reads: Arc::clone(&reads),
        }),
        chan,
    );
    let mut fds = Vec::new();
    udp.poll_set(&mut fds, false);
    assert_eq!(fds.iter().find(|f| f.fd == data_fd).unwrap().events, POLLIN);
    assert_eq!(
        fds.iter().find(|f| f.fd == control_fd).unwrap().events,
        POLLIN | POLLOUT
    );
    let data_event = PollFd {
        fd: data_fd,
        events: POLLIN,
        revents: POLLIN,
    };
    let before = crate::alloc_count::count();
    for _ in 0..128 {
        udp.on_ready(&data_event).unwrap();
        fds.clear();
        udp.poll_set(&mut fds, false);
    }
    let allocations = crate::alloc_count::count() - before;
    assert_eq!(
        reads.load(Ordering::Relaxed),
        0,
        "no per-datagram control reads"
    );
    assert_eq!(allocations, 0, "readiness registration reuses capacity");
    udp.on_ready(&PollFd {
        fd: control_fd,
        events: POLLOUT,
        revents: POLLOUT,
    })
    .unwrap();
    assert!(!pending.load(Ordering::Relaxed));
    assert!(!udp.wants_write());
    fds.clear();
    udp.poll_set(&mut fds, false);
    assert!(fds.iter().all(|fd| fd.events == POLLIN));
}
