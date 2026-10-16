//! Incremental response message state, separate from QPACK/frame syntax.
//! RFC 9114 §§4.1–4.3 and PacketTunnel's nghttp3 HTTP callbacks.

#[derive(Clone, Copy, Debug, PartialEq)]
pub(crate) enum Error {
    Sequence,
    Malformed(&'static str),
}

#[derive(Clone, Copy, Default, PartialEq)]
enum Phase {
    #[default]
    Initial,
    Headers,
    Body,
    Trailers,
    End,
}

#[derive(Default)]
pub(crate) struct Response {
    phase: Phase,
    connect: bool,
    status: Option<u16>,
    regular: bool,
    length: Option<u64>,
    received: u64,
}

impl Response {
    pub(crate) fn status(&self) -> Option<u16> {
        self.status
    }
    pub(crate) fn content_length(&self) -> Option<u64> {
        self.length
    }
    pub(crate) fn connect() -> Self {
        Self {
            connect: true,
            ..Self::default()
        }
    }

    pub fn begin_headers(&mut self) -> Result<(), Error> {
        self.phase = match self.phase {
            Phase::Initial => Phase::Headers,
            Phase::Body if !self.connect => Phase::Trailers,
            _ => return Err(Error::Sequence),
        };
        self.regular = false;
        Ok(())
    }

    #[cfg(test)]
    pub fn field(&mut self, name: &str, value: &str) -> Result<bool, Error> {
        self.field_bytes(name.as_bytes(), value.as_bytes())
    }

    /// False is native REMOVE_HTTP_HEADER. Validate original octets without
    /// converting or allocating Strings, including legal non-UTF-8 values.
    pub fn field_bytes(&mut self, name: &[u8], value: &[u8]) -> Result<bool, Error> {
        if !matches!(self.phase, Phase::Headers | Phase::Trailers) {
            return Err(Error::Sequence);
        }
        let malformed = Error::Malformed;
        if name.is_empty() {
            self.regular = true;
            return Ok(false);
        }
        if name.starts_with(b":") {
            if self.phase == Phase::Trailers
                || self.regular
                || name != b":status"
                || self.status.is_some()
            {
                return Err(malformed("invalid or duplicate response pseudo-header"));
            }
            if value.len() != 3 || !value.iter().all(u8::is_ascii_digit) {
                return Err(malformed("invalid response status"));
            }
            let code = (value[0] - b'0') as u16 * 100
                + (value[1] - b'0') as u16 * 10
                + (value[2] - b'0') as u16;
            if !(100..1000).contains(&code) || code == 101 {
                return Err(malformed("invalid response status"));
            }
            self.status = Some(code);
            return Ok(true);
        }
        self.regular = true;
        for &b in name {
            if b.is_ascii_lowercase() || b.is_ascii_digit() || b"!#$%&'*+-.^_`|~".contains(&b) {
                continue;
            }
            if b.is_ascii_uppercase() {
                return Err(malformed("uppercase field name"));
            }
            return Ok(false);
        }
        if [
            b"connection".as_slice(),
            b"proxy-connection",
            b"keep-alive",
            b"transfer-encoding",
            b"upgrade",
        ]
        .contains(&name)
        {
            return Err(malformed("connection-specific field in HTTP/3"));
        }
        if name == b"te" {
            if !value.eq_ignore_ascii_case(b"trailers") {
                return Err(malformed("invalid TE field"));
            }
            return Ok(true);
        }
        if name == b"content-length" {
            if self.connect
                && self
                    .status
                    .is_some_and(|status| (200..300).contains(&status))
            {
                return Ok(false);
            }
            if self.phase == Phase::Trailers {
                return Ok(false);
            }
            if self.length.is_some() || value.is_empty() || !value.iter().all(u8::is_ascii_digit) {
                return Err(malformed("invalid or duplicate Content-Length"));
            }
            let mut length = 0u64;
            for &digit in value {
                length = length
                    .checked_mul(10)
                    .and_then(|n| n.checked_add((digit - b'0') as u64))
                    .filter(|n| *n < 1 << 62)
                    .ok_or(malformed("Content-Length out of range"))?;
            }
            self.length = Some(length);
            return Ok(true);
        }
        if value.first().is_some_and(|b| matches!(*b, b' ' | b'\t'))
            || value.last().is_some_and(|b| matches!(*b, b' ' | b'\t'))
            || value.iter().any(|&b| (b < 32 && b != 9) || b == 127)
        {
            return Ok(false);
        }
        Ok(true)
    }

    pub fn end_headers(&mut self) -> Result<(), Error> {
        match self.phase {
            Phase::Headers if self.status.is_some_and(|status| status < 200) => {
                self.phase = Phase::Initial;
                self.status = None;
                self.length = None;
            }
            Phase::Headers if self.status.is_some() => self.phase = Phase::Body,
            Phase::Headers => return Err(Error::Malformed("missing response status")),
            Phase::Trailers => {}
            _ => return Err(Error::Sequence),
        }
        Ok(())
    }

    pub fn data(&mut self, length: u64) -> Result<(), Error> {
        if self.phase != Phase::Body {
            return Err(Error::Sequence);
        }
        let count = self
            .received
            .checked_add(length)
            .ok_or(Error::Malformed("response body length overflow"))?;
        if self.length.is_some_and(|expected| count > expected) {
            return Err(Error::Malformed("response exceeds Content-Length"));
        }
        self.received = count;
        Ok(())
    }

    pub fn finish(&mut self) -> Result<(), Error> {
        if !matches!(self.phase, Phase::Body | Phase::Trailers | Phase::End) {
            return Err(Error::Malformed("response ended before final headers"));
        }
        if self
            .length
            .is_some_and(|expected| expected != self.received)
        {
            return Err(Error::Malformed("response shorter than Content-Length"));
        }
        self.phase = Phase::End;
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn headers() -> Response {
        let mut r = Response::default();
        r.begin_headers().unwrap();
        r.field(":status", "200").unwrap();
        r
    }

    #[test]
    fn h3_message_connect_ignores_body_length_and_has_no_trailers() {
        let mut r = Response::connect();
        r.begin_headers().unwrap();
        r.field(":status", "200").unwrap();
        assert!(!r.field("content-length", "not a number").unwrap());
        r.end_headers().unwrap();
        r.data(100).unwrap();
        assert_eq!(r.begin_headers(), Err(Error::Sequence));
        r.finish().unwrap();
    }

    #[test]
    fn h3_message_length_overrun_and_duplicates_are_rejected() {
        for length in [
            "",
            "+3",
            "-1",
            "3, 3",
            "18446744073709551616",
            "4611686018427387904",
        ] {
            assert!(matches!(
                headers().field("content-length", length),
                Err(Error::Malformed(_))
            ));
        }
        let mut r = headers();
        r.field("content-length", "3").unwrap();
        assert!(r.field("content-length", "3").is_err());
        r.end_headers().unwrap();
        assert!(matches!(r.data(4), Err(Error::Malformed(_))));
    }

    #[test]
    fn h3_message_trailers_cannot_change_framing_or_repeat() {
        let mut r = headers();
        r.field("content-length", "3").unwrap();
        r.end_headers().unwrap();
        r.data(3).unwrap();
        r.begin_headers().unwrap();
        r.field("content-length", "999").unwrap();
        r.field("x-trailer", "ok").unwrap();
        r.end_headers().unwrap();
        assert_eq!(r.begin_headers(), Err(Error::Sequence));
        assert_eq!(r.data(0), Err(Error::Sequence));
        r.finish().unwrap();
    }

    #[test]
    fn h3_message_value_and_pseudo_header_boundaries() {
        for value in ["\0", "a\nb", "a\rb", "a\x7fb", " a", "a\t"] {
            assert!(!headers().field("x-field", value).unwrap());
        }
        headers().field("x-field", "a\tb").unwrap();
        headers().field("te", "Trailers").unwrap();
        for status in ["", "0200", "099", "101", "1000", "2a0"] {
            let mut r = Response::default();
            r.begin_headers().unwrap();
            assert!(r.field(":status", status).is_err());
        }
        let mut r = headers();
        r.end_headers().unwrap();
        r.begin_headers().unwrap();
        assert!(r.field(":status", "200").is_err());
    }
}
