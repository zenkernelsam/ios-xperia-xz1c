//! Incremental MASQUE H2 capsules with the native receive-buffer ceiling.
use super::{valid_ip_packet, WIRE_MTU};
use crate::backend::datagram_queue::DatagramQueue;
use crate::h3;
use std::io;

// masque_h2_init allocates config.wire_mtu + 16; the PacketTunnel wrapper
// sets wire_mtu=1400. The header's actual encoded widths count toward this
// limit. Reject impossible lengths before retaining their payload.
pub(super) const MAX_ENCODED: usize = WIRE_MTU + 16;

#[derive(Default)]
pub(super) struct Decoder {
    header: [u8; 16],
    header_len: usize,
    current: Option<(u64, usize)>,
    body: Vec<u8>,
    failed: bool,
}

impl Decoder {
    fn fail(&mut self, kind: io::ErrorKind, reason: &'static str) -> io::Error {
        self.failed = true;
        self.header_len = 0;
        self.current = None;
        self.body = Vec::new();
        io::Error::new(kind, reason)
    }

    fn next_header(&mut self, input: &mut &[u8]) -> io::Result<Option<(u64, usize)>> {
        loop {
            if let Some((typ, first)) = h3::get_varint(&self.header[..self.header_len]) {
                if let Some((length, second)) = h3::get_varint(&self.header[first..self.header_len])
                {
                    if length > (MAX_ENCODED - first - second) as u64 {
                        return Err(self.fail(
                            io::ErrorKind::InvalidData,
                            "masque h2: capsule exceeds native buffer limit",
                        ));
                    }
                    self.header_len = 0;
                    return Ok(Some((typ, length as usize)));
                }
            }
            let Some((&byte, rest)) = input.split_first() else {
                return Ok(None);
            };
            // Two QUIC varints occupy at most sixteen bytes.
            self.header[self.header_len] = byte;
            self.header_len += 1;
            *input = rest;
        }
    }

    pub(super) fn feed(&mut self, mut input: &[u8], packets: &mut DatagramQueue) -> io::Result<()> {
        if self.failed {
            return Err(io::Error::new(
                io::ErrorKind::InvalidData,
                "masque h2: capsule decoder already failed",
            ));
        }
        loop {
            let (typ, remaining) = match self.current {
                Some(current) => current,
                None => match self.next_header(&mut input)? {
                    Some(current) => current,
                    None => return Ok(()),
                },
            };
            let n = remaining.min(input.len());
            if typ == 0 {
                if self.body.is_empty() && n == remaining {
                    // Complete contiguous packet: one copy into the consumer's
                    // owner, no capsule staging buffer or shifting a suffix.
                    if valid_ip_packet(&input[..n]) {
                        packets.push_back(input[..n].to_vec());
                    }
                } else if n != 0 {
                    if self.body.is_empty() {
                        self.body = Vec::with_capacity(remaining);
                    }
                    self.body.extend_from_slice(&input[..n]);
                    if n == remaining {
                        let packet = std::mem::take(&mut self.body);
                        if valid_ip_packet(&packet) {
                            packets.push_back(packet);
                        }
                    }
                }
            }
            // Unknown/control capsule bodies are ignored without allocation.
            input = &input[n..];
            self.current = (n != remaining).then_some((typ, remaining - n));
            if input.is_empty() {
                return Ok(());
            }
        }
    }

    pub(super) fn finish(&mut self) -> io::Result<()> {
        if self.failed || self.header_len != 0 || self.current.is_some() {
            return Err(self.fail(io::ErrorKind::UnexpectedEof, "masque h2: truncated capsule"));
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::super::capsule_encode;
    use super::*;

    fn packet(length: usize) -> Vec<u8> {
        let mut bytes = vec![0x5a; length];
        bytes[0] = 0x45;
        bytes
    }

    #[test]
    fn masque_h2_capsule_partial_packet_moves_its_allocation_to_reader() {
        let expected = packet(1400);
        let capsule = capsule_encode(0, &expected);
        let mut decoder = Decoder::default();
        let mut queue = DatagramQueue::new();
        decoder.feed(&capsule[..103], &mut queue).unwrap();
        assert!(queue.is_empty());
        assert_eq!(decoder.body.len(), 100);
        assert_eq!(decoder.body.capacity(), 1400);
        let pointer = decoder.body.as_ptr();
        decoder.feed(&capsule[103..], &mut queue).unwrap();
        let actual = queue.pop_front().unwrap();
        assert_eq!(actual, expected);
        assert_eq!(actual.as_ptr(), pointer);
        assert_eq!(decoder.body.capacity(), 0);
        decoder.finish().unwrap();
    }

    #[test]
    fn masque_h2_capsule_unknown_bodies_never_allocate_or_accumulate() {
        let capsule = capsule_encode(0x1234, &[7; 1400]);
        let mut decoder = Decoder::default();
        let mut queue = DatagramQueue::new();
        for _ in 0..1024 {
            for bytes in capsule.chunks(17) {
                decoder.feed(bytes, &mut queue).unwrap();
                assert_eq!(decoder.body.capacity(), 0);
                assert!(decoder.header_len <= 16);
            }
        }
        assert!(queue.is_empty());
        decoder.finish().unwrap();
    }

    #[test]
    fn masque_h2_capsule_native_bound_counts_nonminimal_header_widths() {
        for length in [1400usize, 1401] {
            let mut wire = ((3u64 << 62) | 0).to_be_bytes().to_vec();
            wire.extend_from_slice(&((3u64 << 62) | length as u64).to_be_bytes());
            wire.extend_from_slice(&packet(length));
            let mut decoder = Decoder::default();
            let mut queue = DatagramQueue::new();
            let result = decoder.feed(&wire, &mut queue);
            if length == 1400 {
                result.unwrap();
                assert_eq!(queue.pop_front(), Some(packet(length)));
                decoder.finish().unwrap();
            } else {
                assert_eq!(result.unwrap_err().kind(), io::ErrorKind::InvalidData);
                assert!(queue.is_empty());
                assert_eq!(decoder.body.capacity(), 0);
                assert!(decoder
                    .feed(&capsule_encode(0, &packet(20)), &mut queue)
                    .is_err());
            }
        }
    }
}
