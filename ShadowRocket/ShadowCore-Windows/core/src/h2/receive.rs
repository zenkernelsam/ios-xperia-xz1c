//! Shared inbound framing and automatic receive credit for the H2 clients.
//! DATA borrows the caller's read buffer; only incomplete control frames are
//! assembled. PacketTunnel uses nghttp2's default half-window update rule
//! (0x100457218, 0x10045c8b0, 0x10045c9e8), independently of its mux read budget.

use super::*;

pub(crate) const STREAM_WINDOW: u32 = 0x40_0000;
pub(crate) const CONNECTION_WINDOW: u32 = STREAM_WINDOW + 65_535;

#[derive(Debug)]
pub(crate) struct Failure {
    pub code: u32,
    reason: &'static str,
}

impl std::fmt::Display for Failure {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(f, "h2: {}", self.reason)
    }
}

impl std::error::Error for Failure {}

pub(crate) fn fail(code: u32, reason: &'static str) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, Failure { code, reason })
}

pub(crate) fn error_code(error: &io::Error) -> u32 {
    error
        .get_ref()
        .and_then(|e| e.downcast_ref::<Failure>())
        .map_or(1, |e| e.code)
}

/// Complete an already-started output frame before GOAWAY. Error shutdown
/// must not block indefinitely on a failed carrier: this is a bounded,
/// nonblocking, best-effort flush, using the existing descriptor set API.
pub(crate) fn send_goaway(io: &mut dyn Stream, tail: &[u8], code: u32) -> io::Result<()> {
    io.set_nonblocking(true)?;
    let deadline = Instant::now() + Duration::from_secs(1);
    let mut goaway = [0u8; 17];
    goaway[2] = 8;
    goaway[3] = GOAWAY;
    // Push is disabled: no peer-initiated stream has been processed.
    goaway[13..].copy_from_slice(&code.to_be_bytes());
    let parts = [tail, &goaway];
    let (mut part, mut offset) = (0, 0);
    let mut fds = Vec::new();
    loop {
        if Instant::now() >= deadline {
            return Err(io::ErrorKind::TimedOut.into());
        }
        while part < parts.len() && offset == parts[part].len() {
            part += 1;
            offset = 0;
        }
        let result = if part < parts.len() {
            match io.write(&parts[part][offset..]) {
                Ok(0) => return Err(io::ErrorKind::WriteZero.into()),
                Ok(n) => {
                    offset += n;
                    continue;
                }
                Err(e) => Err(e),
            }
        } else {
            match io.flush() {
                Ok(()) if !io.wants_write() => return Ok(()),
                Ok(()) => Err(io::ErrorKind::WouldBlock.into()),
                Err(e) => Err(e),
            }
        };
        match result {
            Err(e) if e.kind() == io::ErrorKind::Interrupted => continue,
            Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                if part < parts.len() {
                    let pending = io.wants_write();
                    match io.flush() {
                        Ok(()) if pending && !io.wants_write() => continue,
                        Ok(()) => {}
                        Err(e)
                            if matches!(
                                e.kind(),
                                io::ErrorKind::WouldBlock | io::ErrorKind::Interrupted
                            ) => {}
                        Err(e) => return Err(e),
                    }
                }
            }
            Err(e) => return Err(e),
            Ok(()) => unreachable!(),
        }
        fds.clear();
        io.poll_stream_set(&mut fds, false, true)?;
        if fds.is_empty() {
            return Err(io::ErrorKind::WouldBlock.into());
        }
        let millis = deadline
            .saturating_duration_since(Instant::now())
            .as_millis()
            .min(1000) as i32;
        crate::poller::poll(&mut fds, millis.max(1))?;
    }
}

pub(crate) fn validate_header(typ: u8, flags: u8, sid: u32, len: usize) -> io::Result<()> {
    if matches!(typ, DATA | HEADERS | PRIORITY | RST_STREAM | CONTINUATION) && sid == 0 {
        return Err(fail(1, "stream frame on stream zero"));
    }
    if matches!(typ, SETTINGS | PING | GOAWAY) && sid != 0 {
        return Err(fail(1, "connection frame on a stream"));
    }
    let bad_size = match typ {
        PRIORITY => len != 5,
        RST_STREAM | WINDOW_UPDATE => len != 4,
        SETTINGS => len % 6 != 0 || (flags & FLAG_ACK != 0 && len != 0),
        PING => len != 8,
        GOAWAY => len < 8,
        HEADERS => {
            len < usize::from(flags & FLAG_PRIORITY != 0) * 5
                + usize::from(flags & FLAG_PADDED != 0)
        }
        _ => false,
    };
    if bad_size {
        return Err(fail(6, "invalid frame payload length"));
    }
    if typ == DATA && flags & FLAG_PADDED != 0 && len == 0 {
        return Err(fail(1, "DATA has no pad length"));
    }
    if typ == PUSH_PROMISE {
        return Err(fail(1, "PUSH_PROMISE while push is disabled"));
    }
    Ok(())
}

pub(crate) fn unpad(typ: u8, flags: u8, payload: &[u8]) -> io::Result<&[u8]> {
    if matches!(typ, DATA | HEADERS) && flags & FLAG_PADDED != 0 {
        let Some(&pad) = payload.first() else {
            return Err(fail(1, "missing pad length"));
        };
        if pad as usize >= payload.len() {
            return Err(fail(1, "padding exceeds frame payload"));
        }
        Ok(&payload[1..payload.len() - pad as usize])
    } else {
        Ok(payload)
    }
}

pub(crate) fn add_send_credit(window: &mut i64, payload: &[u8]) -> io::Result<()> {
    if payload.len() != 4 {
        return Err(fail(6, "WINDOW_UPDATE length is not four"));
    }
    let amount = u32::from_be_bytes(payload.try_into().unwrap()) & 0x7fff_ffff;
    if amount == 0 {
        return Err(fail(1, "WINDOW_UPDATE increment is zero"));
    }
    if *window + amount as i64 > i32::MAX as i64 {
        return Err(fail(3, "WINDOW_UPDATE overflows the send window"));
    }
    *window += amount as i64;
    Ok(())
}

/// Credit includes pad length and padding, but excludes the nine-byte header.
/// A queued grant is not available again until its carrier write completes.
pub(crate) struct Window {
    size: u32,
    received: u32,
    queued: u32,
    wire_end: u64,
    updates: bool,
}

impl Window {
    pub fn new(size: u32) -> Self {
        Self {
            size,
            received: 0,
            queued: 0,
            wire_end: 0,
            updates: true,
        }
    }

    pub fn receive(&mut self, bytes: usize, allow_update: bool) -> io::Result<()> {
        if bytes > (self.size - self.received) as usize {
            return Err(fail(3, "DATA exceeds the receive window"));
        }
        self.received += bytes as u32;
        self.updates &= allow_update;
        Ok(())
    }

    pub fn queue_update(&mut self, wire_end: u64) -> Option<u32> {
        if self.updates && self.queued == 0 && self.received > 0 && self.received >= self.size / 2 {
            self.queued = self.received;
            self.wire_end = wire_end;
            Some(self.queued)
        } else {
            None
        }
    }

    pub fn confirm(&mut self, wire_end: u64) {
        if self.queued != 0 && self.wire_end <= wire_end {
            self.received -= self.queued;
            self.queued = 0;
        }
    }
}

#[derive(Clone, Copy, Default)]
struct Header {
    typ: u8,
    flags: u8,
    sid: u32,
    len: usize,
}

pub(crate) enum Event<'a> {
    Frame {
        typ: u8,
        flags: u8,
        sid: u32,
        payload: &'a [u8],
    },
    Data {
        sid: u32,
        payload: &'a [u8],
        flow_bytes: usize,
        end_stream: bool,
        frame_end: bool,
    },
}

#[derive(Default)]
pub(crate) struct Decoder {
    header: [u8; 9],
    header_len: usize,
    current: Option<Header>,
    remaining: usize,
    pad_length_needed: bool,
    padding: usize,
    control: Vec<u8>,
    continuation: Option<u32>,
    continuations: u8,
    failed: bool,
    max_frame: Option<usize>,
}

impl Decoder {
    pub fn with_max_frame(max_frame: usize) -> Self {
        Self {
            max_frame: Some(max_frame),
            ..Self::default()
        }
    }

    pub fn is_partial(&self) -> bool {
        self.header_len != 0 || self.current.is_some() || self.continuation.is_some()
    }

    pub fn buffered_len(&self) -> usize {
        self.header_len + self.control.len()
    }

    pub fn feed(
        &mut self,
        bytes: &[u8],
        event: impl FnMut(Event<'_>) -> io::Result<()>,
    ) -> io::Result<()> {
        if self.failed {
            return Err(fail(1, "input after a fatal connection error"));
        }
        let result = self.feed_inner(bytes, event);
        self.failed |= result.is_err();
        result
    }

    fn feed_inner(
        &mut self,
        mut bytes: &[u8],
        mut event: impl FnMut(Event<'_>) -> io::Result<()>,
    ) -> io::Result<()> {
        loop {
            if self.current.is_none() {
                let n = bytes.len().min(9 - self.header_len);
                self.header[self.header_len..self.header_len + n].copy_from_slice(&bytes[..n]);
                self.header_len += n;
                bytes = &bytes[n..];
                if self.header_len < 9 {
                    return Ok(());
                }
                let h = Header {
                    typ: self.header[3],
                    flags: self.header[4],
                    sid: u32::from_be_bytes(self.header[5..9].try_into().unwrap()) & 0x7fff_ffff,
                    len: u32::from_be_bytes([0, self.header[0], self.header[1], self.header[2]])
                        as usize,
                };
                if h.len > self.max_frame.unwrap_or(0x00ff_ffff) {
                    return Err(fail(6, "frame exceeds the advertised maximum"));
                }
                validate_header(h.typ, h.flags, h.sid, h.len)?;
                match (self.continuation, h.typ) {
                    (Some(sid), CONTINUATION) if sid == h.sid => {}
                    (Some(_), _) | (None, CONTINUATION) => {
                        return Err(fail(1, "interrupted or unexpected CONTINUATION"))
                    }
                    _ => {}
                }
                if matches!(h.typ, HEADERS | CONTINUATION) {
                    if h.typ == HEADERS {
                        self.continuations = 0;
                    } else {
                        self.continuations += 1;
                        // nghttp2_option_set_max_continuations defaults to 8;
                        // the native clients use session_client_new defaults.
                        if self.continuations > 8 {
                            return Err(fail(1, "too many CONTINUATION frames"));
                        }
                    }
                    self.continuation = if h.flags & FLAG_END_HEADERS == 0 {
                        Some(h.sid)
                    } else {
                        None
                    };
                }
                self.current = Some(h);
                self.remaining = h.len;
                self.pad_length_needed = h.typ == DATA && h.flags & FLAG_PADDED != 0;
                self.padding = 0;
                self.control.clear();
                self.header_len = 0;
            }
            let h = self.current.unwrap();
            if h.typ == DATA {
                let mut prefix = 0;
                if self.pad_length_needed {
                    let Some((&pad, rest)) = bytes.split_first() else {
                        return Ok(());
                    };
                    if pad as usize >= self.remaining {
                        return Err(fail(1, "padding exceeds DATA payload"));
                    }
                    self.padding = pad as usize;
                    self.pad_length_needed = false;
                    self.remaining -= 1;
                    prefix = 1;
                    bytes = rest;
                }
                let n = bytes.len().min(self.remaining);
                let content = n.min(self.remaining.saturating_sub(self.padding));
                self.remaining -= n;
                if n != 0 || prefix != 0 || self.remaining == 0 {
                    event(Event::Data {
                        sid: h.sid,
                        payload: &bytes[..content],
                        flow_bytes: n + prefix,
                        end_stream: h.flags & FLAG_END_STREAM != 0,
                        frame_end: self.remaining == 0,
                    })?;
                }
                bytes = &bytes[n..];
            } else {
                let n = bytes.len().min(self.remaining);
                // Unknown extension frames are ignored without allocating for
                // their potentially large payload, as required by RFC 9113.
                if h.typ <= CONTINUATION {
                    if self.control.is_empty() && n == self.remaining {
                        event(Event::Frame {
                            typ: h.typ,
                            flags: h.flags,
                            sid: h.sid,
                            payload: &bytes[..n],
                        })?;
                    } else {
                        self.control.extend_from_slice(&bytes[..n]);
                        if n == self.remaining {
                            event(Event::Frame {
                                typ: h.typ,
                                flags: h.flags,
                                sid: h.sid,
                                payload: &self.control,
                            })?;
                            self.control.clear();
                        }
                    }
                }
                self.remaining -= n;
                bytes = &bytes[n..];
            }
            if self.remaining != 0 {
                return Ok(());
            }
            self.current = None;
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn receive_flow_padded_data_is_identical_at_every_input_split() {
        let mut wire = frame(
            DATA,
            FLAG_PADDED | FLAG_END_STREAM,
            1,
            &[2, b'a', b'b', b'c', 0, 0],
        );
        wire.extend(frame(PING, FLAG_PADDED, 0, &[0x5a; 8]));
        for split in 0..=wire.len() {
            let mut decoder = Decoder::default();
            let mut data = Vec::new();
            let mut credit = 0;
            let mut ends = 0;
            let mut pings = 0;
            for input in [&wire[..split], &wire[split..]] {
                decoder
                    .feed(input, |event| {
                        match event {
                            Event::Data {
                                sid,
                                payload,
                                flow_bytes,
                                end_stream,
                                frame_end,
                            } => {
                                assert_eq!(sid, 1);
                                data.extend_from_slice(payload);
                                credit += flow_bytes;
                                ends += usize::from(end_stream && frame_end);
                            }
                            Event::Frame { typ, payload, .. } => {
                                assert_eq!(typ, PING);
                                assert_eq!(payload, [0x5a; 8]);
                                pings += 1;
                            }
                        }
                        Ok(())
                    })
                    .unwrap();
            }
            assert_eq!(data, b"abc", "split {split}");
            assert_eq!((credit, ends, pings), (6, 1, 1), "split {split}");
            assert_eq!(decoder.buffered_len(), 0);
        }
    }

    #[test]
    fn receive_flow_padding_and_end_wait_for_the_final_wire_byte() {
        let wire = frame(DATA, FLAG_PADDED | FLAG_END_STREAM, 1, &[2, b'x', 0, 0]);
        let mut decoder = Decoder::default();
        let mut data = Vec::new();
        let mut credit = 0;
        let mut ended = false;
        for (index, byte) in wire.iter().enumerate() {
            decoder
                .feed(std::slice::from_ref(byte), |event| {
                    if let Event::Data {
                        payload,
                        flow_bytes,
                        end_stream,
                        frame_end,
                        ..
                    } = event
                    {
                        data.extend_from_slice(payload);
                        credit += flow_bytes;
                        ended |= end_stream && frame_end;
                    }
                    Ok(())
                })
                .unwrap();
            assert_eq!(ended, index + 1 == wire.len());
        }
        assert_eq!(data, b"x");
        assert_eq!(credit, 4);
    }

    #[test]
    fn receive_flow_large_data_does_not_require_a_frame_sized_buffer() {
        let mut decoder = Decoder::default();
        let mut header = Vec::new();
        frame_header_into(&mut header, DATA, FLAG_END_STREAM, 1, 1024 * 1024);
        decoder.feed(&header, |_| Ok(())).unwrap();
        let chunk = [0xa5; 16384];
        let mut total = 0;
        let mut ends = 0;
        let before = crate::alloc_count::count();
        for _ in 0..64 {
            decoder
                .feed(&chunk, |event| {
                    if let Event::Data {
                        payload,
                        frame_end,
                        end_stream,
                        ..
                    } = event
                    {
                        total += payload.len();
                        ends += usize::from(frame_end && end_stream);
                    }
                    Ok(())
                })
                .unwrap();
            assert_eq!(decoder.buffered_len(), 0);
        }
        assert_eq!(crate::alloc_count::count() - before, 0);
        assert_eq!((total, ends), (1024 * 1024, 1));
    }

    #[test]
    fn receive_flow_unknown_extension_payload_is_discarded_without_allocation() {
        let mut decoder = Decoder::default();
        let wire = frame(0xff, 0xff, 0, &vec![0xa5; 131072]);
        let before = crate::alloc_count::count();
        decoder
            .feed(&wire[..12], |_| panic!("extension callback"))
            .unwrap();
        decoder
            .feed(&wire[12..], |_| panic!("extension callback"))
            .unwrap();
        assert_eq!(crate::alloc_count::count() - before, 0);
        assert_eq!(decoder.buffered_len(), 0);
    }

    #[test]
    fn receive_flow_window_grant_requires_its_own_wire_completion() {
        let mut window = Window::new(16);
        window.receive(8, true).unwrap();
        assert_eq!(window.queue_update(100), Some(8));
        window.receive(8, true).unwrap();
        assert!(window.receive(1, true).is_err());
        window.confirm(99);
        assert!(window.receive(1, true).is_err());
        window.confirm(100);
        window.receive(1, true).unwrap();
        assert_eq!(window.queue_update(113), Some(9));
        window.confirm(100);
        assert!(window.receive(8, true).is_err());
    }

    #[test]
    fn receive_flow_send_window_honors_reserved_bit_and_signed_boundaries() {
        let mut window = -5;
        add_send_credit(&mut window, &0x8000_0006u32.to_be_bytes()).unwrap();
        assert_eq!(window, 1);
        add_send_credit(&mut window, &(i32::MAX as u32 - 1).to_be_bytes()).unwrap();
        assert_eq!(window, i32::MAX as i64);
        assert!(add_send_credit(&mut window, &1u32.to_be_bytes()).is_err());
        assert_eq!(window, i32::MAX as i64);
    }

    #[test]
    fn receive_flow_continuation_limit_matches_the_native_client_default() {
        for count in [8, 9] {
            let mut decoder = Decoder::default();
            let mut wire = frame(HEADERS, FLAG_END_STREAM, 1, &[]);
            for index in 0..count {
                wire.extend(frame(
                    CONTINUATION,
                    if index + 1 == count {
                        FLAG_END_HEADERS
                    } else {
                        0
                    },
                    1,
                    &[],
                ));
            }
            let result = decoder.feed(&wire, |_| Ok(()));
            assert_eq!(result.is_ok(), count == 8);
        }
    }

    #[test]
    fn receive_flow_cannot_resume_a_decoder_after_a_fatal_error() {
        let mut decoder = Decoder::default();
        assert!(decoder
            .feed(&frame(PING, 0, 0, &[0; 7]), |_| Ok(()))
            .is_err());
        assert!(decoder
            .feed(&frame(DATA, 0, 1, b"untrusted suffix"), |_| panic!(
                "fatal connection resumed"
            ))
            .is_err());
    }

    #[test]
    fn receive_flow_goaway_completes_partial_output_and_flushes_buffered_short_writes() {
        struct ShortWriter {
            wire: Vec<u8>,
            pending: bool,
        }
        impl Read for ShortWriter {
            fn read(&mut self, _: &mut [u8]) -> io::Result<usize> {
                Err(io::ErrorKind::WouldBlock.into())
            }
        }
        impl Write for ShortWriter {
            fn write(&mut self, bytes: &[u8]) -> io::Result<usize> {
                if self.pending {
                    return Err(io::ErrorKind::WouldBlock.into());
                }
                let n = bytes.len().min(3);
                self.wire.extend_from_slice(&bytes[..n]);
                self.pending = true;
                Ok(n)
            }
            fn flush(&mut self) -> io::Result<()> {
                self.pending = false;
                Ok(())
            }
        }
        impl Stream for ShortWriter {
            fn set_nonblocking(&self, _: bool) -> io::Result<()> {
                Ok(())
            }
            fn dup(&self) -> io::Result<Box<dyn Stream>> {
                Err(io::ErrorKind::Unsupported.into())
            }
            fn wants_write(&self) -> bool {
                self.pending
            }
        }
        let previous = frame(DATA, 0, 1, b"already accepted");
        let mut writer = ShortWriter {
            wire: previous[..5].to_vec(),
            pending: false,
        };
        send_goaway(&mut writer, &previous[5..], 3).unwrap();
        assert!(!writer.pending);
        let mut wire = std::io::Cursor::new(writer.wire);
        assert_eq!(
            read_frame(&mut wire).unwrap(),
            (DATA, 0, 1, b"already accepted".to_vec())
        );
        assert_eq!(
            read_frame(&mut wire).unwrap(),
            (
                GOAWAY,
                0,
                0,
                [0u32.to_be_bytes(), 3u32.to_be_bytes()].concat()
            )
        );
        assert_eq!(wire.position() as usize, wire.get_ref().len());
    }
}
