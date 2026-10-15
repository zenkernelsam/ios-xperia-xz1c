//! Incremental response message state, separate from QPACK/frame syntax.
//! RFC 9114 §§4.1–4.3 and PacketTunnel's nghttp3 HTTP callbacks.

#[derive(Clone, Copy, Debug, PartialEq)]
pub(super) enum Error {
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
pub(super) struct Response {
    phase: Phase,
    status: Option<u16>,
    regular: bool,
    length: Option<u64>,
    received: u64,
}

impl Response {
    pub fn begin_headers(&mut self) -> Result<(), Error> {
        self.phase = match self.phase {
            Phase::Initial => Phase::Headers,
            Phase::Body => Phase::Trailers,
            _ => return Err(Error::Sequence),
        };
        self.regular = false;
        Ok(())
    }

    /// False means the native REMOVE_HTTP_HEADER path: consume the field,
    /// preserve pseudo-header ordering, and do not pass it to the callback.
    pub fn field(&mut self, name: &str, value: &str) -> Result<bool, Error> {
        if !matches!(self.phase, Phase::Headers | Phase::Trailers) {
            return Err(Error::Sequence);
        }
        let malformed = Error::Malformed;
        if name.is_empty() {
            self.regular = true;
            return Ok(false);
        }
        if name.starts_with(':') {
            if self.phase == Phase::Trailers
                || self.regular
                || name != ":status"
                || self.status.is_some()
            {
                return Err(malformed("invalid or duplicate response pseudo-header"));
            }
            if value.len() != 3 || !value.bytes().all(|b| b.is_ascii_digit()) {
                return Err(malformed("invalid response status"));
            }
            let code: u16 = value.parse().unwrap();
            // Native accepts three digits starting 1..9, except 101. The
            // XHTTP callback closes every non-200 response immediately.
            if !(100..1000).contains(&code) || code == 101 {
                return Err(malformed("invalid response status"));
            }
            self.status = Some(code);
            return Ok(true);
        }
        self.regular = true;
        for b in name.bytes() {
            if b.is_ascii_lowercase() || b.is_ascii_digit() || b"!#$%&'*+-.^_`|~".contains(&b) {
                continue;
            }
            if b.is_ascii_uppercase() {
                return Err(malformed("uppercase field name"));
            }
            return Ok(false);
        }
        if matches!(
            name,
            "connection" | "proxy-connection" | "keep-alive" | "transfer-encoding" | "upgrade"
        ) {
            return Err(malformed("connection-specific field in HTTP/3"));
        }
        if name == "te" {
            if !value.eq_ignore_ascii_case("trailers") {
                return Err(malformed("invalid TE field"));
            }
            return Ok(true);
        }
        if name == "content-length" {
            if self.phase == Phase::Trailers {
                return Ok(false);
            }
            if self.length.is_some()
                || value.is_empty()
                || !value.bytes().all(|b| b.is_ascii_digit())
            {
                return Err(malformed("invalid or duplicate Content-Length"));
            }
            self.length = Some(
                value
                    .parse::<u64>()
                    .ok()
                    .filter(|n| *n < 1 << 62)
                    .ok_or(malformed("Content-Length out of range"))?,
            );
            return Ok(true);
        }
        if value.starts_with([' ', '\t'])
            || value.ends_with([' ', '\t'])
            || value.bytes().any(|b| (b < 32 && b != 9) || b == 127)
        {
            return Ok(false);
        }
        Ok(true)
    }

    pub fn end_headers(&mut self) -> Result<(), Error> {
        match self.phase {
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
