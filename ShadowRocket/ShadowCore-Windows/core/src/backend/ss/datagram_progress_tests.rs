use super::*;

struct State {
    blocked: bool,
    wire: Vec<u8>,
}
struct ShortCarrier(Arc<Mutex<State>>);
impl Read for ShortCarrier {
    fn read(&mut self, _: &mut [u8]) -> io::Result<usize> {
        Err(io::ErrorKind::WouldBlock.into())
    }
}
impl Write for ShortCarrier {
    fn write(&mut self, input: &[u8]) -> io::Result<usize> {
        let mut state = self.0.lock().unwrap();
        let n = if state.blocked {
            input.len().min(3usize.saturating_sub(state.wire.len()))
        } else {
            input.len()
        };
        if n == 0 {
            return Err(io::ErrorKind::WouldBlock.into());
        }
        state.wire.extend_from_slice(&input[..n]);
        Ok(n)
    }
    fn flush(&mut self) -> io::Result<()> {
        Ok(())
    }
}
impl Stream for ShortCarrier {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Err(io::ErrorKind::Unsupported.into())
    }
}

#[test]
fn accepted_uot_packet_drains_on_receive_service_without_a_second_send() {
    let state = Arc::new(Mutex::new(State {
        blocked: true,
        wire: Vec::new(),
    }));
    let mut channel = uot_channel(
        Box::new(ShortCarrier(Arc::clone(&state))),
        vec![0, 1, 2, 3, 4, 0, 53],
        false,
    )
    .unwrap();
    channel.send(b"abcd").unwrap();
    assert_eq!(state.lock().unwrap().wire, [0, 1, 2]);
    assert!(channel.wants_write());
    state.lock().unwrap().blocked = false;
    assert_eq!(
        channel.recv(&mut [0u8; 32]).unwrap_err().kind(),
        io::ErrorKind::WouldBlock
    );
    assert_eq!(
        state.lock().unwrap().wire,
        [0, 1, 2, 3, 4, 0, 53, 0, 4, b'a', b'b', b'c', b'd']
    );
    assert!(!channel.wants_write(), "the pending packet was not drained");
}
