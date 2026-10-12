use super::*;
use std::sync::atomic::{AtomicBool, AtomicUsize, Ordering};

struct Control;
impl std::io::Read for Control {
    fn read(&mut self, _: &mut [u8]) -> io::Result<usize> {
        Ok(0)
    }
}
impl std::io::Write for Control {
    fn write(&mut self, bytes: &[u8]) -> io::Result<usize> {
        Ok(bytes.len())
    }
    fn flush(&mut self) -> io::Result<()> {
        Ok(())
    }
}
impl Stream for Control {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Err(io::ErrorKind::Unsupported.into())
    }
}

const FRAME: &[u8] = &[0, 0, 0, 1, 1, 2, 3, 4, 0, 53, b'a', b'b', b'c', b'd'];

struct Carrier {
    ready: Arc<AtomicBool>,
    sends: Arc<AtomicUsize>,
}
impl Datagrams for Carrier {
    fn send(&mut self, bytes: &[u8]) -> io::Result<()> {
        assert_eq!(bytes, FRAME);
        self.sends.fetch_add(1, Ordering::Relaxed);
        Ok(())
    }
    fn recv(&mut self, out: &mut [u8]) -> io::Result<usize> {
        if !self.ready.swap(false, Ordering::Relaxed) {
            return Err(io::ErrorKind::WouldBlock.into());
        }
        out[..FRAME.len()].copy_from_slice(FRAME);
        Ok(FRAME.len())
    }
}

#[test]
fn socks_udp_steady_send_receive_and_would_block_do_not_allocate() {
    let ready = Arc::new(AtomicBool::new(true));
    let sends = Arc::new(AtomicUsize::new(0));
    let mut udp = SocksUdp {
        ctrl: Box::new(Control),
        chan: Box::new(Carrier {
            ready: Arc::clone(&ready),
            sends: Arc::clone(&sends),
        }),
        addr: vec![1, 1, 2, 3, 4, 0, 53],
        send_buffer: Vec::new(),
        receive_buffer: Vec::new(),
        closed: false,
    };
    let mut out = [0u8; 4];
    udp.send(b"abcd").unwrap();
    assert_eq!(udp.recv(&mut out).unwrap(), 4);
    let before = crate::alloc_count::count();
    for _ in 0..128 {
        udp.send(b"abcd").unwrap();
        assert_eq!(
            udp.recv(&mut out).unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        ready.store(true, Ordering::Relaxed);
        assert_eq!(udp.recv(&mut out).unwrap(), 4);
        assert_eq!(&out, b"abcd");
    }
    let allocations = crate::alloc_count::count() - before;
    assert_eq!(sends.load(Ordering::Relaxed), 129);
    assert_eq!(
        allocations, 0,
        "steady SOCKS UDP framing must reuse its buffers"
    );
}
