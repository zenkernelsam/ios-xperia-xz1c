//! Streaming client-side HTTP/3 control frames. Unknown payloads are skipped;
//! SETTINGS pairs and GOAWAY IDs require only a bounded partial varint buffer.
use crate::h3;

#[derive(Debug, Clone, Copy, PartialEq)]
pub(super) struct Error {
    pub code: u64,
    pub reason: &'static str,
}

fn error(code: u64, reason: &'static str) -> Error {
    Error { code, reason }
}

pub(super) struct Parser {
    buf: Vec<u8>,
    cur: Option<(u64, u64)>,
    setting_id: Option<u64>,
    started: bool,
    pub settings_complete: bool,
    pub goaway: Option<u64>,
    peer_qpack_capacity: u64,
    peer_blocked_streams: u64,
    pub peer_max_field_section: u64,
    connect_enabled: bool,
    datagram_enabled: bool,
}

impl Default for Parser {
    fn default() -> Self {
        Self {
            buf: Vec::new(),
            cur: None,
            setting_id: None,
            started: false,
            settings_complete: false,
            goaway: None,
            peer_qpack_capacity: 0,
            peer_blocked_streams: 0,
            peer_max_field_section: (1 << 62) - 1,
            connect_enabled: false,
            datagram_enabled: false,
        }
    }
}

impl Parser {
    pub fn feed(&mut self, data: &[u8]) -> Result<(), Error> {
        for mut chunk in data.chunks(8192) {
            if self.buf.is_empty() {
                if let Some((typ, remaining)) = self.cur {
                    if typ != 4 && typ != 7 {
                        let skip = remaining.min(chunk.len() as u64) as usize;
                        self.cur =
                            (remaining != skip as u64).then_some((typ, remaining - skip as u64));
                        chunk = &chunk[skip..];
                    }
                }
            }
            self.buf.extend_from_slice(chunk);
            self.parse()?;
        }
        Ok(())
    }

    fn parse(&mut self) -> Result<(), Error> {
        let mut off = 0;
        loop {
            let Some((typ, remaining)) = self.cur else {
                let Some((typ, first)) = h3::get_varint(&self.buf[off..]) else {
                    break;
                };
                if !self.started && typ != 4 {
                    return Err(error(0x10a, "missing initial SETTINGS"));
                }
                if (self.started && typ == 4) || matches!(typ, 0 | 1 | 2 | 5 | 6 | 8 | 9 | 13) {
                    return Err(error(0x105, "frame type not allowed on control stream"));
                }
                if typ == 3 {
                    return Err(error(0x108, "CANCEL_PUSH without push credit"));
                }
                let Some((length, second)) = h3::get_varint(&self.buf[off + first..]) else {
                    break;
                };
                if typ == 4 {
                    self.started = true;
                }
                if typ == 7 && !(1..=8).contains(&length) {
                    return Err(error(0x106, "invalid GOAWAY size"));
                }
                off += first + second;
                self.cur = Some((typ, length));
                continue;
            };
            if remaining == 0 {
                if typ == 4 {
                    if self.setting_id.is_some() {
                        return Err(error(0x106, "incomplete SETTINGS pair"));
                    }
                    self.settings_complete = true;
                }
                self.cur = None;
                continue;
            }
            let available = remaining.min((self.buf.len() - off) as u64) as usize;
            if typ == 4 || typ == 7 {
                let Some((value, used)) = h3::get_varint(&self.buf[off..off + available]) else {
                    if available as u64 == remaining {
                        return Err(error(0x106, "truncated control varint"));
                    }
                    break;
                };
                if typ == 4 {
                    if let Some(id) = self.setting_id.take() {
                        self.setting(id, value)?;
                    } else {
                        self.setting_id = Some(value);
                    }
                } else {
                    if used as u64 != remaining {
                        return Err(error(0x106, "extra GOAWAY payload"));
                    }
                    if value & 3 != 0 || self.goaway.is_some_and(|last| value > last) {
                        return Err(error(0x108, "invalid or increasing GOAWAY ID"));
                    }
                    self.goaway = Some(value);
                }
                off += used;
                self.cur = Some((typ, remaining - used as u64));
            } else {
                if available == 0 {
                    break;
                }
                off += available;
                self.cur = Some((typ, remaining - available as u64));
            }
        }
        if off != 0 {
            self.buf.drain(..off);
        }
        Ok(())
    }

    /// Native on_settings_entry_received behavior. Unknown settings are
    /// ignored without retaining an unbounded set of their identifiers.
    fn setting(&mut self, id: u64, value: u64) -> Result<(), Error> {
        match id {
            2..=5 => return Err(error(0x109, "HTTP/2 reserved setting")),
            1 => {
                if self.peer_qpack_capacity != 0 {
                    return Err(error(0x109, "repeated QPACK capacity"));
                }
                self.peer_qpack_capacity = value;
            }
            7 => {
                if self.peer_blocked_streams != 0 {
                    return Err(error(0x109, "repeated QPACK blocked limit"));
                }
                self.peer_blocked_streams = value;
            }
            6 => self.peer_max_field_section = value,
            8 => {
                if value > 1 || (value == 0 && self.connect_enabled) {
                    return Err(error(0x109, "invalid CONNECT setting"));
                }
                self.connect_enabled = value != 0;
            }
            0x33 => {
                if value > 1 {
                    return Err(error(0x109, "invalid DATAGRAM setting"));
                }
                self.datagram_enabled = value != 0;
            }
            _ => {}
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn h3_control_unknown_payload_is_streamed_and_following_goaway_survives() {
        let mut parser = Parser::default();
        parser.feed(&h3::frame(4, &[])).unwrap();
        let mut header = vec![0x21];
        h3::put_varint(&mut header, 4 * 1024 * 1024);
        parser.feed(&header).unwrap();
        for _ in 0..256 {
            parser.feed(&[0x5a; 16384]).unwrap();
            assert!(parser.buf.len() <= 16);
        }
        parser.feed(&h3::frame(7, &[0])).unwrap();
        assert_eq!(parser.goaway, Some(0));
    }

    #[test]
    fn h3_control_settings_parse_across_every_byte_boundary() {
        let mut parser = Parser::default();
        let mut payload = Vec::new();
        for (id, value) in [
            (1, 4096),
            (7, 100),
            (6, 65536),
            (8, 1),
            (0x33, 1),
            (0x1f1f, 9000),
        ] {
            h3::put_varint(&mut payload, id);
            h3::put_varint(&mut payload, value);
        }
        for byte in h3::frame(4, &payload) {
            parser.feed(&[byte]).unwrap();
        }
        assert!(parser.settings_complete);
        assert_eq!(parser.peer_max_field_section, 65536);
        assert!(parser.feed(&h3::frame(4, &[])).is_err());
    }

    #[test]
    fn h3_control_native_setting_guards_and_partial_pairs() {
        for payload in [
            vec![2, 0],
            vec![8, 2],
            vec![0x33, 2],
            vec![1, 1, 1, 1],
            vec![7, 1, 7, 1],
            vec![8, 1, 8, 0],
        ] {
            assert_eq!(
                Parser::default()
                    .feed(&h3::frame(4, &payload))
                    .unwrap_err()
                    .code,
                0x109
            );
        }
        for payload in [vec![1], vec![1, 0x40]] {
            assert_eq!(
                Parser::default()
                    .feed(&h3::frame(4, &payload))
                    .unwrap_err()
                    .code,
                0x106
            );
        }
        let mut parser = Parser::default();
        parser
            .feed(&h3::frame(4, &[1, 0, 1, 0, 7, 0, 7, 0]))
            .unwrap();
    }

    #[test]
    fn h3_control_initial_settings_frame_types_and_goaway_ids() {
        assert_eq!(
            Parser::default()
                .feed(&h3::frame(7, &[0]))
                .unwrap_err()
                .code,
            0x10a
        );
        for typ in [0, 1, 2, 4, 5, 6, 8, 9, 13] {
            let mut parser = Parser::default();
            parser.feed(&h3::frame(4, &[])).unwrap();
            assert_eq!(parser.feed(&h3::frame(typ, &[])).unwrap_err().code, 0x105);
        }
        let mut parser = Parser::default();
        parser.feed(&h3::frame(4, &[])).unwrap();
        parser.feed(&h3::frame(7, &[4])).unwrap();
        assert_eq!(parser.feed(&h3::frame(7, &[8])).unwrap_err().code, 0x108);
    }
}
