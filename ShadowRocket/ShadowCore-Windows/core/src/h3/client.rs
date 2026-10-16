//! A bounded HTTP/3 response driver for single-request transports such as
//! Hysteria authentication and CONNECT-IP. Owners retain their status policy,
//! application streams/datagrams, and transport scheduling.
use super::{
    control, message,
    request::{header_step, HeaderStep, Request},
};
use crate::{h3, quic::Quic};
use quinn_proto::{Dir, StreamId};
use std::{collections::HashMap, io};

#[derive(Clone, Copy)]
struct Failure {
    code: u64,
    reason: &'static str,
    request: bool,
}

#[cfg(test)]
mod tests {
    use super::*;
    use quinn_proto::Side;

    fn request_id() -> StreamId {
        StreamId::new(Side::Client, Dir::Bi, 0)
    }
    fn peer_id(index: u64) -> StreamId {
        StreamId::new(Side::Server, Dir::Uni, index)
    }

    #[test]
    fn single_response_headers_stream_without_aggregate_storage() {
        let mut client = Client::new(false);
        let sid = request_id();
        client.request(sid);
        let bytes = 1024 * 1024;
        let mut header = vec![1];
        h3::put_varint(&mut header, bytes + 8);
        header.extend_from_slice(&[0, 0, 0x5f, 10, 3, b'2', b'3', b'3']);
        client.request.buf = header;
        client.parse_response(sid);
        let part = [0x21, b'x', 1, b'y'].repeat(2048);
        for _ in 0..bytes as usize / part.len() {
            client.request.buf.extend_from_slice(&part);
            client.parse_response(sid);
            assert!(client.failed.is_none());
            assert!(client.request.buf.capacity() <= 128 * 1024);
        }
        assert_eq!(client.status, Some(233));
        assert!(client.request.buf.is_empty());
    }

    #[test]
    fn single_response_blocking_preserves_data_and_acknowledges_after_insert() {
        let mut client = Client::new(false);
        let sid = request_id();
        client.request(sid);
        client.request.buf = h3::frame(1, &[2, 0, 0x80]);
        client.request.buf.extend_from_slice(&h3::frame(0, b"body"));
        client.parse_response(sid);
        assert!(client.request.headers_blocked && client.status.is_none());
        let mut encoder = vec![2, 0x3f, 0x21, 0x47];
        encoder.extend_from_slice(b":status\x03233");
        client.uni_data(peer_id(0), &encoder);
        assert!(!client.request.headers_blocked);
        assert_eq!(client.status, Some(233));
        assert_eq!(client.feedback, [0x80]);
        assert!(client.request.buf.is_empty());
    }

    #[test]
    fn single_response_connect_and_ordinary_length_rules_differ() {
        for connect in [false, true] {
            let mut client = Client::new(connect);
            let sid = request_id();
            client.request(sid);
            client.request.buf = h3::frame(
                1,
                &h3::qpack::encode_block(&[(":status", "201"), ("content-length", "1")]),
            );
            client.request.buf.extend_from_slice(&h3::frame(0, b"body"));
            client.parse_response(sid);
            assert_eq!(client.status, Some(201));
            if connect {
                assert!(client.failed.is_none());
            } else {
                let error = client.failed.unwrap();
                assert_eq!(error.code, 0x10e);
                assert!(error.request);
            }
        }
    }

    #[test]
    fn single_response_critical_roles_and_decoder_feedback_are_checked() {
        for role in [0, 2, 3] {
            let mut client = Client::new(false);
            client.uni_data(peer_id(0), &[role]);
            client.uni_data(peer_id(1), &[role]);
            assert_eq!(client.failed.unwrap().code, 0x103);
            let mut client = Client::new(false);
            client.uni_data(peer_id(0), &[role]);
            client.end_uni(peer_id(0));
            assert_eq!(client.failed.unwrap().code, 0x104);
        }
        let mut client = Client::new(false);
        client.uni_data(peer_id(0), &[3, 0x80]);
        assert_eq!(client.failed.unwrap().code, 0x202);
        let mut client = Client::new(false);
        assert!(client.uni_data(peer_id(0), &[0x21, 1, 2, 3]));
        assert!(client.partial.is_empty());
    }
}

pub(crate) struct Client {
    pub control: control::Parser,
    pub status: Option<u16>,
    pub ended: bool,
    request: Request,
    sid: Option<StreamId>,
    read_ready: bool,
    local: [Option<StreamId>; 3],
    roles: HashMap<StreamId, u64>,
    partial: HashMap<StreamId, Vec<u8>>,
    seen: u8,
    decoder: h3::qpack::Decoder,
    encoder_input: Vec<u8>,
    encoder_work: usize,
    decoder_input: Vec<u8>,
    feedback: Vec<u8>,
    known_received: u64,
    failed: Option<Failure>,
}

impl Client {
    pub fn new(connect: bool) -> Self {
        Self::with_qpack_capacity(connect, 4096)
    }

    pub fn with_qpack_capacity(connect: bool, maximum: usize) -> Self {
        Self {
            control: control::Parser::default(),
            status: None,
            ended: false,
            request: if connect {
                Request::connect()
            } else {
                Request::new()
            },
            sid: None,
            read_ready: false,
            local: [None; 3],
            roles: HashMap::new(),
            partial: HashMap::new(),
            seen: 0,
            decoder: h3::qpack::Decoder::with_max_capacity(maximum),
            encoder_input: Vec::new(),
            encoder_work: 0,
            decoder_input: Vec::new(),
            feedback: Vec::new(),
            known_received: 0,
            failed: None,
        }
    }

    pub fn local_stream(&mut self, role: u64, sid: StreamId) {
        let index = match role {
            0 => 0,
            2 => 1,
            3 => 2,
            _ => unreachable!(),
        };
        self.local[index] = Some(sid);
    }

    pub fn request(&mut self, sid: StreamId) {
        self.sid = Some(sid);
        self.read_ready = true;
    }

    fn fail(&mut self, code: u64, reason: &'static str, request: bool) {
        self.failed.get_or_insert(Failure {
            code,
            reason,
            request,
        });
    }

    fn message_error(&mut self, error: message::Error) {
        match error {
            message::Error::Sequence => self.fail(0x105, "invalid response frame order", false),
            message::Error::Malformed(reason) => self.fail(0x10e, reason, true),
        }
    }

    fn instruction(&mut self, mut value: u64, bits: u8, flags: u8) {
        if self.feedback.len() > 2000 {
            self.fail(0x107, "QPACK feedback not draining", false);
            return;
        }
        let mask = (1u64 << bits) - 1;
        if value < mask {
            self.feedback.push(flags | value as u8);
            return;
        }
        self.feedback.push(flags | mask as u8);
        value -= mask;
        while value >= 128 {
            self.feedback.push(value as u8 & 127 | 128);
            value >>= 7;
        }
        self.feedback.push(value as u8);
    }

    fn flush_feedback(&mut self, q: &mut Quic) {
        let Some(sid) = self.local[2] else {
            return;
        };
        if self.feedback.is_empty() {
            return;
        }
        match q.stream_write(sid, &self.feedback) {
            Ok(n) => {
                self.feedback.drain(..n);
            }
            Err(error) if error.kind() == io::ErrorKind::WouldBlock => {}
            Err(_) => self.fail(0x104, "QPACK decoder stream stopped", false),
        }
    }

    /// Consumes only H3 streams. Other readable/writable application streams
    /// remain owned by the transport, which reads them directly from Quic.
    pub fn pump(&mut self, q: &mut Quic) -> io::Result<()> {
        if self.failed.is_none() {
            while let Some(sid) = q.accept_uni() {
                if sid.dir() != Dir::Uni {
                    self.fail(0x103, "peer bidirectional stream", false);
                    break;
                }
                self.read_uni(q, sid);
                if self.failed.is_some() {
                    break;
                }
            }
            while let Some(sid) = q.take_readable() {
                if self.failed.is_some() {
                    break;
                }
                if sid.dir() == Dir::Uni {
                    self.read_uni(q, sid);
                } else if self.sid == Some(sid) {
                    self.read_ready = true;
                }
            }
            while let Some(sid) = q.take_stopped() {
                if self.local.contains(&Some(sid)) {
                    self.fail(0x104, "critical stream stopped", false);
                } else if self.sid == Some(sid) {
                    // Stopping upload does not reset the response direction.
                    // These owners already submitted their complete request.
                    self.request.send_ended = true;
                }
            }
            while let Some(sid) = q.take_finished() {
                if self.local.contains(&Some(sid)) {
                    self.fail(0x104, "critical stream finished", false);
                }
            }
            while q.take_writable().is_some() {}
            if let Some(sid) = self.sid {
                if !self.ended && q.stream_received_reset(sid).is_some() {
                    self.fail(0x10c, "request reset", true);
                }
                if self.request.headers_blocked
                    && self
                        .request
                        .header_prefix
                        .is_some_and(|p| p.required_insert_count <= self.decoder.insert_count())
                {
                    self.request.headers_blocked = false;
                    self.read_ready = true;
                }
                if self.read_ready
                    && !self.ended
                    && !self.request.headers_blocked
                    && self.failed.is_none()
                {
                    self.read_response(q, sid);
                }
            }
            self.flush_feedback(q);
        }
        if let Some(failure) = self.failed {
            if failure.request {
                if let Some(sid) = self.sid.take() {
                    self.instruction(u64::from(sid), 6, 0x40);
                    let _ = q.stream_stop(sid, failure.code);
                    let _ = q.stream_reset(sid, failure.code);
                    q.retire_receive(sid);
                    self.flush_feedback(q);
                }
            } else {
                q.close_application(failure.code, failure.reason);
            }
            return Err(io::Error::new(
                io::ErrorKind::InvalidData,
                format!("HTTP/3 {} (0x{:x})", failure.reason, failure.code),
            ));
        }
        Ok(())
    }

    fn read_response(&mut self, q: &mut Quic, sid: StreamId) {
        let mut scratch = [0; 8192];
        self.read_ready = false;
        loop {
            self.parse_response(sid);
            if self.failed.is_some() || self.request.headers_blocked {
                return;
            }
            match q.stream_read(sid, &mut scratch) {
                Ok(0) => {
                    if self.request.cur.is_some()
                        || self.request.data_rem != 0
                        || !self.request.buf.is_empty()
                    {
                        self.fail(0x106, "truncated response frame", false);
                    } else if let Err(error) = self.request.message.finish() {
                        self.message_error(error);
                    }
                    self.ended = true;
                    q.retire_receive(sid);
                    return;
                }
                Ok(n) => self.request.buf.extend_from_slice(&scratch[..n]),
                Err(error) if error.kind() == io::ErrorKind::WouldBlock => return,
                Err(_) => {
                    self.fail(0x10c, "request reset", true);
                    return;
                }
            }
        }
    }

    fn parse_response(&mut self, sid: StreamId) {
        loop {
            let request = &mut self.request;
            if self.failed.is_some() || request.headers_blocked {
                return;
            }
            if request.data_rem != 0 {
                let n = request.data_rem.min(request.buf.len() as u64) as usize;
                if n == 0 {
                    return;
                }
                request.buf.drain(..n);
                request.data_rem -= n as u64;
            } else if let Some((typ, remaining)) = request.cur {
                if typ != h3::FRAME_HEADERS {
                    let n = remaining.min(request.buf.len() as u64) as usize;
                    if n == 0 {
                        return;
                    }
                    request.buf.drain(..n);
                    request.cur = (remaining != n as u64).then_some((typ, remaining - n as u64));
                    continue;
                }
                match header_step(&self.decoder, request) {
                    Ok(HeaderStep::Again | HeaderStep::RejectStatus) => {}
                    Ok(HeaderStep::Wait | HeaderStep::Blocked(_)) => return,
                    Ok(HeaderStep::MessageError(error)) => self.message_error(error),
                    Ok(HeaderStep::Done(required, outcome)) => {
                        if required != 0 {
                            self.instruction(u64::from(sid), 7, 0x80);
                            self.known_received = self.known_received.max(required);
                        }
                        self.encoder_work = 0;
                        match outcome {
                            Ok(()) => self.status = self.request.message.status(),
                            Err(error) => self.message_error(error),
                        }
                    }
                    Err(error) => self.fail(
                        if h3::qpack::is_size_error(&error) {
                            0x107
                        } else {
                            0x200
                        },
                        "invalid QPACK field section",
                        false,
                    ),
                }
            } else {
                let Some((typ, n)) = h3::get_varint(&request.buf) else {
                    return;
                };
                let Some((len, m)) = h3::get_varint(&request.buf[n..]) else {
                    return;
                };
                request.buf.drain(..n + m);
                if matches!(typ, 2 | 3 | 4 | 6 | 7 | 8 | 9 | 13) {
                    self.fail(0x105, "invalid response frame type", false);
                } else if typ == 5 {
                    self.fail(0x108, "PUSH_PROMISE without push credit", false);
                } else if typ == h3::FRAME_DATA {
                    match request.message.data(len) {
                        Ok(()) => request.data_rem = len,
                        Err(error) => self.message_error(error),
                    }
                } else if typ == h3::FRAME_HEADERS {
                    match request.message.begin_headers() {
                        Ok(()) => request.cur = Some((typ, len)),
                        Err(error) => self.message_error(error),
                    }
                } else {
                    request.cur = (len != 0).then_some((typ, len));
                }
            }
        }
    }

    fn read_uni(&mut self, q: &mut Quic, sid: StreamId) {
        let mut scratch = [0; 8192];
        loop {
            match q.stream_read(sid, &mut scratch) {
                Ok(0) => {
                    self.end_uni(sid);
                    q.retire_receive(sid);
                    return;
                }
                Ok(n) => {
                    if self.uni_data(sid, &scratch[..n]) {
                        let _ = q.stream_stop(sid, 0x103);
                        q.retire_receive(sid);
                        return;
                    }
                    if self.failed.is_some() {
                        return;
                    }
                }
                Err(error) if error.kind() == io::ErrorKind::WouldBlock => return,
                Err(_) => {
                    self.end_uni(sid);
                    q.retire_receive(sid);
                    return;
                }
            }
        }
    }

    fn end_uni(&mut self, sid: StreamId) {
        let role = self.roles.remove(&sid);
        let partial = self.partial.remove(&sid).is_some_and(|b| !b.is_empty());
        if matches!(role, Some(0 | 2 | 3)) {
            self.fail(0x104, "critical stream ended", false);
        } else if partial {
            self.fail(0x101, "truncated stream type", false);
        }
    }

    fn uni_data(&mut self, sid: StreamId, mut data: &[u8]) -> bool {
        let role = if let Some(role) = self.roles.get(&sid).copied() {
            role
        } else {
            let partial = self.partial.entry(sid).or_default();
            if partial.is_empty() {
                let Some((&first, rest)) = data.split_first() else {
                    return false;
                };
                partial.push(first);
                data = rest;
            }
            let needed = 1usize << (partial[0] >> 6);
            let n = (needed - partial.len()).min(data.len());
            partial.extend_from_slice(&data[..n]);
            data = &data[n..];
            let Some((role, _)) = h3::get_varint(partial) else {
                return false;
            };
            self.partial.remove(&sid);
            let bit = match role {
                0 => 1,
                2 => 2,
                3 => 4,
                1 => {
                    self.fail(0x103, "unsupported push stream", false);
                    return false;
                }
                _ => return true,
            };
            if self.seen & bit != 0 {
                self.fail(0x103, "duplicate critical stream", false);
                return false;
            }
            self.seen |= bit;
            self.roles.insert(sid, role);
            role
        };
        match role {
            0 => {
                if let Err(error) = self.control.feed(data) {
                    self.fail(error.code, error.reason, false);
                }
            }
            2 => {
                self.encoder_work = self.encoder_work.saturating_add(data.len());
                if self.encoder_work > 128 * 1024 {
                    self.fail(0x201, "QPACK encoder work exceeded", false);
                    return false;
                }
                self.encoder_input.extend_from_slice(data);
                match self.decoder.feed_encoder(&self.encoder_input) {
                    Ok(used) => {
                        self.encoder_input.drain(..used);
                    }
                    Err(_) => {
                        self.fail(0x201, "invalid QPACK encoder instruction", false);
                        return false;
                    }
                }
                // Resume the response before issuing the increment; its ACK
                // itself acknowledges the required insert count.
                if let Some(sid) = self.sid {
                    if self.request.headers_blocked
                        && self
                            .request
                            .header_prefix
                            .is_some_and(|p| p.required_insert_count <= self.decoder.insert_count())
                    {
                        self.request.headers_blocked = false;
                        self.parse_response(sid);
                        self.read_ready = true;
                    }
                }
                let received = self.decoder.insert_count();
                if received > self.known_received {
                    self.instruction(received - self.known_received, 6, 0);
                    self.known_received = received;
                }
            }
            3 => {
                self.decoder_input.extend_from_slice(data);
                match h3::qpack::feed_static_decoder(&self.decoder_input) {
                    Ok(used) => {
                        self.decoder_input.drain(..used);
                    }
                    Err(_) => self.fail(0x202, "invalid QPACK decoder instruction", false),
                }
            }
            _ => unreachable!(),
        }
        false
    }
}
