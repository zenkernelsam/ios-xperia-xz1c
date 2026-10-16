//! Shared bounded HTTP/3 request frame/header state. Transport owners keep
//! their DATA admission, member callbacks, and stream lifetime policy.
use super::message;
use crate::h3;
use std::io;

pub(crate) struct Request {
    pub(crate) buf: Vec<u8>,
    /// Remaining non-DATA frame payload; HEADERS fields parse incrementally.
    pub(crate) cur: Option<(u64, u64)>,
    /// Remaining bytes of an in-flight DATA frame payload.
    pub(crate) data_rem: u64,
    pub(crate) message: message::Response,
    pub(crate) message_failed: bool,
    pub(crate) headers_blocked: bool,
    pub(crate) header_prefix: Option<h3::qpack::FieldPrefix>,
    pub(crate) prefix_state: h3::qpack::PrefixState,
    pub(crate) header_offset: usize,
    pub(crate) recv_ended: bool,
    pub(crate) send_ended: bool,
}

impl Request {
    pub(crate) fn new() -> Self {
        Request {
            buf: Vec::new(),
            cur: None,
            data_rem: 0,
            message: message::Response::default(),
            message_failed: false,
            headers_blocked: false,
            header_prefix: None,
            prefix_state: h3::qpack::PrefixState::default(),
            header_offset: 0,
            recv_ended: false,
            send_ended: false,
        }
    }
}

impl Request {
    pub(crate) fn connect() -> Self {
        Self {
            message: message::Response::connect(),
            ..Self::new()
        }
    }
}

fn compact_header_buffer(request: &mut Request) {
    if request.header_offset != 0 {
        request.buf.drain(..request.header_offset);
        request.header_offset = 0;
    }
    // Release a completed large literal's spare allocation before returning
    // to DATA or a small next field. Compact once per read, not per field.
    if request.buf.capacity() > 32768
        && request.buf.capacity() > request.buf.len().saturating_mul(2)
    {
        request.buf = request.buf.to_vec();
    }
}

pub(crate) enum HeaderStep {
    Wait,
    Again,
    RejectStatus,
    Done(u64, Result<(), message::Error>),
    MessageError(message::Error),
    Blocked(h3::qpack::FieldPrefix),
}

/// One prefix or field per step. Buffer only an incomplete bounded literal,
/// never a complete aggregate HEADERS payload or a Vec of all decoded fields.
pub(crate) fn header_step(
    decoder: &h3::qpack::Decoder,
    request: &mut Request,
) -> io::Result<HeaderStep> {
    let (_, remaining) = request.cur.unwrap();
    let available = remaining.min((request.buf.len() - request.header_offset) as u64) as usize;
    let start = request.header_offset;
    let prefix = match request.header_prefix {
        Some(prefix) => prefix,
        None => match decoder.field_prefix_incremental(
            &request.buf[start..start + available],
            &mut request.prefix_state,
        )? {
            Some(prefix) => {
                let used = prefix.encoded_len();
                request.header_offset += used;
                request.cur = Some((h3::FRAME_HEADERS, remaining - used as u64));
                request.header_prefix = Some(prefix);
                if prefix.required_insert_count > decoder.insert_count() {
                    request.headers_blocked = true;
                    compact_header_buffer(request);
                    return Ok(HeaderStep::Blocked(prefix));
                }
                return Ok(HeaderStep::Again);
            }
            None if available as u64 == remaining => {
                return Err(io::Error::new(
                    io::ErrorKind::InvalidData,
                    "truncated QPACK prefix",
                ))
            }
            None => {
                compact_header_buffer(request);
                return Ok(HeaderStep::Wait);
            }
        },
    };
    if remaining == 0 {
        request.cur = None;
        request.header_prefix = None;
        request.prefix_state = h3::qpack::PrefixState::default();
        compact_header_buffer(request);
        return Ok(HeaderStep::Done(
            prefix.required_insert_count,
            request.message.end_headers(),
        ));
    }
    match decoder.decode_field(&request.buf[start..start + available], prefix)? {
        Some((used, field)) => {
            request.header_offset += used;
            request.cur = Some((h3::FRAME_HEADERS, remaining - used as u64));
            Ok(
                match request.message.field_bytes(&field.name, &field.value) {
                    Ok(true)
                        if field.name.as_ref() == b":status" && field.value.as_ref() != b"200" =>
                    {
                        HeaderStep::RejectStatus
                    }
                    Ok(_) => HeaderStep::Again,
                    Err(error) => HeaderStep::MessageError(error),
                },
            )
        }
        None if available as u64 == remaining => Err(io::Error::new(
            io::ErrorKind::InvalidData,
            "truncated QPACK field",
        )),
        None => {
            compact_header_buffer(request);
            Ok(HeaderStep::Wait)
        }
    }
}
