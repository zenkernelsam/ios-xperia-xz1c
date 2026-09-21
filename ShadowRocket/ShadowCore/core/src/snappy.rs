//! The compression KCP sessions run through: snappy's **framed** format, not raw blocks.
//!
//! Which one it was is not a matter of taste, and it is not something the engine's symbols alone
//! settled - `snappy::RawCompress` is linked, which suggests blocks. What settles it is
//! `-[DLWSnappyStreamReader input:length:]`: its state machine reads one byte at a time into
//! `chunkid`, then three little-endian length bytes into `chunklen`, then four into `chunksum` - and
//! when the id is 255 it skips the sum and goes straight to a six-byte body. That is snappy's
//! `framing_format.txt` field for field:
//!
//! ```text
//!   [chunkid u8][chunklen u24 LE][masked crc32c u32 LE][body]      id 0 = compressed, 1 = raw
//!   [0xff][6][sNaPpY]                                              the stream identifier
//! ```
//!
//! The engine's own writer has a `wroteStreamHeader` flag, so the identifier goes out **once per
//! stream** rather than per message, and a reader has to tolerate it appearing again - which is what
//! its state machine does when it sees 255 mid-stream.
//!
//! That makes this a *byte stream* layer over a message-oriented transport, which is the part that
//! matters to a caller: chunks do not line up with messages, so what comes back from the decoder is
//! bytes and whoever put frames in has to parse them out again. `crate::mux_session` is where that
//! happens.

use std::io;

/// The stream identifier, which says "the thing that follows is snappy-framed".
pub const HEADER: [u8; 10] = [0xff, 0x06, 0x00, 0x00, b's', b'N', b'a', b'P', b'p', b'Y'];

/// The largest uncompressed chunk the format allows, and what this splits at.
pub const MAX_CHUNK: usize = 65_536;

/// The chunk types.
pub const COMPRESSED: u8 = 0x00;
pub const UNCOMPRESSED: u8 = 0x01;
/// The stream identifier's type.
pub const IDENTIFIER: u8 = 0xff;
/// Types from here up are skippable: a reader may ignore them, and this one does.
const SKIPPABLE: u8 = 0x80;
/// Types below here - other than 0 and 1 - are not skippable, so a reader has to refuse them.
const UNCOMPRESSED_LIMIT: u8 = 0x7f;

/// The mask the format puts over the checksum, which is there so a stream cannot be confused with one
/// carrying a CRC32 rather than a CRC32C: `((crc >> 15) | (crc << 17)) + 0xa282ead8`.
pub fn mask(crc: u32) -> u32 {
    crc.rotate_right(15).wrapping_add(0xa282_ead8)
}

/// CRC-32C (Castagnoli), which is the checksum this format uses - not the far more common CRC-32.
pub fn checksum(data: &[u8]) -> u32 {
    crc::Crc::<u32>::new(&crc::CRC_32_ISCSI).checksum(data)
}

/// Writes framed chunks. The identifier goes out before the first chunk and not again, which is what
/// the engine's `wroteStreamHeader` does.
pub struct Encoder {
    raw: snap::raw::Encoder,
    header_sent: bool,
}

impl Default for Encoder {
    fn default() -> Self {
        Encoder::new()
    }
}

impl Encoder {
    pub fn new() -> Encoder {
        Encoder {
            raw: snap::raw::Encoder::new(),
            header_sent: false,
        }
    }

    /// Whether the identifier has gone out, which a caller reports rather than guesses.
    pub fn started(&self) -> bool {
        self.header_sent
    }

    /// Frame `data` into chunks. A payload larger than one chunk is split, because the length field is
    /// three bytes and the format's own limit is 65536.
    pub fn encode(&mut self, data: &[u8]) -> Vec<u8> {
        let mut out = Vec::with_capacity(data.len() + 16);
        if !self.header_sent {
            out.extend_from_slice(&HEADER);
            self.header_sent = true;
        }
        for chunk in data.chunks(MAX_CHUNK) {
            let compressed = self.raw.compress_vec(chunk).unwrap_or_default();
            // The format's own rule: if compressing did not make it smaller, send it as it is. A
            // payload of already-compressed data would otherwise grow.
            let (kind, body) = if compressed.len() < chunk.len() {
                (COMPRESSED, compressed)
            } else {
                (UNCOMPRESSED, chunk.to_vec())
            };
            out.push(kind);
            let length = body.len() as u32;
            out.extend_from_slice(&length.to_le_bytes()[..3]);
            // The sum is over the *uncompressed* bytes, so a reader can check it before it trusts what
            // it decompressed.
            out.extend_from_slice(&mask(checksum(chunk)).to_le_bytes());
            out.extend_from_slice(&body);
        }
        out
    }
}

/// Where the reader is in a chunk header.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum State {
    Id,
    Length(usize),
    Sum(usize),
    Body(usize),
}

/// Reads framed chunks, one byte at a time, exactly as the engine's state machine does.
///
/// One byte at a time on purpose: this format has no alignment to lean on, a chunk may be split across
/// any two reads, and a reader that assumed a whole header was in hand would have to buffer to get it -
/// which is the state machine written a more complicated way.
pub struct Decoder {
    state: State,
    id: u8,
    length: usize,
    sum: u32,
    body: Vec<u8>,
    out: Vec<u8>,
}

impl Default for Decoder {
    fn default() -> Self {
        Decoder::new()
    }
}

impl Decoder {
    pub fn new() -> Decoder {
        Decoder {
            state: State::Id,
            id: 0,
            length: 0,
            sum: 0,
            body: Vec::new(),
            out: Vec::new(),
        }
    }

    /// Take in bytes, which may be any part of a chunk. What has been decoded comes out of `take`.
    pub fn feed(&mut self, bytes: &[u8]) -> Result<(), String> {
        for &byte in bytes {
            match self.state {
                State::Id => {
                    self.id = byte;
                    self.length = 0;
                    self.sum = 0;
                    self.state = State::Length(0);
                }
                State::Length(at) => {
                    self.length |= (byte as usize) << (8 * at);
                    if at == 2 {
                        // The identifier has no checksum - which is the one branch in the format that
                        // is not "header, then body".
                        self.state = if self.id == IDENTIFIER {
                            State::Body(0)
                        } else {
                            State::Sum(0)
                        };
                    } else {
                        self.state = State::Length(at + 1);
                    }
                }
                State::Sum(at) => {
                    self.sum |= (byte as u32) << (8 * at);
                    if at == 3 {
                        self.body = vec![0u8; self.length];
                        self.state = State::Body(0);
                    } else {
                        self.state = State::Sum(at + 1);
                    }
                }
                State::Body(at) => {
                    if self.body.len() < self.length {
                        self.body.push(byte);
                    } else {
                        self.body[at] = byte;
                    }
                    let filled = at + 1;
                    if filled < self.length {
                        self.state = State::Body(filled);
                    } else {
                        self.finish()?;
                        self.state = State::Id;
                    }
                }
            }
        }
        Ok(())
    }

    /// One chunk is complete: check it, and hand out what it says.
    fn finish(&mut self) -> Result<(), String> {
        let body = std::mem::take(&mut self.body);
        match self.id {
            IDENTIFIER => {
                if body != HEADER[4..] {
                    return Err(format!(
                        "the stream identifier is {:?} rather than {:?}",
                        String::from_utf8_lossy(&body),
                        String::from_utf8_lossy(&HEADER[4..])
                    ));
                }
            }
            COMPRESSED | UNCOMPRESSED => {
                let plain = if self.id == COMPRESSED {
                    snap::raw::Decoder::new()
                        .decompress_vec(&body)
                        .map_err(|e| format!("a chunk did not decompress: {e}"))?
                } else {
                    body
                };
                let expected = mask(checksum(&plain));
                if expected != self.sum {
                    return Err(format!(
                        "a chunk's checksum is {:#010x} and its body reads as {expected:#010x}",
                        self.sum
                    ));
                }
                self.out.extend_from_slice(&plain);
            }
            other if other >= SKIPPABLE => {
                // A skippable chunk is one a reader may ignore, and this one does.
            }
            other => {
                return Err(format!(
                "chunk type {other:#04x} is not skippable and not one this format defines, so a \
                     reader that guessed would be reading something else"
            ))
            }
        }
        self.length = 0;
        Ok(())
    }

    /// What has been decoded since the last call.
    pub fn take(&mut self) -> Vec<u8> {
        std::mem::take(&mut self.out)
    }
}

/// What a raw `snap` decoder would refuse, wrapped so a caller sees an `io::Error` where one is
/// expected.
pub fn decompress(raw: &[u8]) -> io::Result<Vec<u8>> {
    snap::raw::Decoder::new()
        .decompress_vec(raw)
        .map_err(|e| io::Error::new(io::ErrorKind::InvalidData, e.to_string()))
}

#[cfg(test)]
mod tests {
    use super::*;

    /// A fresh stream starts with the identifier, and it is ten bytes of a known shape - the check a
    /// peer makes to decide the stream is compressed at all.
    #[test]
    fn a_stream_starts_with_the_identifier() {
        let mut encoder = Encoder::new();
        assert!(!encoder.started());
        let framed = encoder.encode(b"hello hello hello hello hello");
        assert!(encoder.started());
        assert_eq!(&framed[..10], &HEADER, "0xff, length 6, then sNaPpY");
        assert_eq!(
            &framed[10..11],
            &[COMPRESSED],
            "and then a compressed chunk"
        );
        let length = framed[11] as usize | (framed[12] as usize) << 8 | (framed[13] as usize) << 16;
        assert_eq!(
            length,
            framed.len() - 18,
            "the body's length, little-endian, three bytes: ten of identifier, eight of chunk header"
        );

        // And not twice: the identifier says what the stream is, not what a message is.
        let again = encoder.encode(b"more");
        assert_ne!(
            &again[..1],
            &[IDENTIFIER],
            "and the identifier does not go out twice"
        );
    }

    /// Encode, decode, and get the same bytes - including a payload of several chunks, because the
    /// length field is three bytes and sits in front of each one.
    #[test]
    fn a_payload_round_trips() {
        let mut encoder = Encoder::new();
        let mut decoder = Decoder::new();
        let payload: Vec<u8> = (0..200_000u32).map(|i| (i % 251) as u8).collect();
        decoder.feed(&encoder.encode(&payload)).expect("decoded");
        assert_eq!(decoder.take(), payload, "200000 bytes is four chunks");
    }

    /// Data that does not compress goes out raw rather than inflated, which is what keeps a session
    /// from making traffic bigger when the traffic is already compressed.
    #[test]
    fn data_that_does_not_compress_goes_out_raw() {
        let mut encoder = Encoder::new();
        // A pattern snappy cannot do much with: high-entropy bytes.
        let mut awkward = vec![0u8; 4096];
        getrandom::fill(&mut awkward).expect("randomness");
        let framed = encoder.encode(&awkward);
        assert_eq!(framed[10], UNCOMPRESSED, "raw, because that is smaller");

        let mut decoder = Decoder::new();
        decoder.feed(&framed).expect("decoded");
        assert_eq!(decoder.take(), awkward);
    }

    /// The state machine is per byte because the format has no alignment: a chunk split at every
    /// possible place has to read the same.
    #[test]
    fn a_chunk_that_arrives_one_byte_at_a_time() {
        let mut encoder = Encoder::new();
        let framed = encoder.encode(b"a short payload that still has a header");
        let mut decoder = Decoder::new();
        for byte in &framed {
            decoder.feed(&[*byte]).expect("one byte at a time");
        }
        assert_eq!(
            decoder.take(),
            b"a short payload that still has a header",
            "and nothing was lost or double-counted"
        );
    }

    /// A checksum that does not match is refused rather than passed on: this is the one integrity
    /// check the format has, and a decoder that skipped it would hand a caller corrupted bytes.
    #[test]
    fn a_corrupted_chunk_is_refused() {
        let mut encoder = Encoder::new();
        let mut framed = encoder.encode(b"the bytes that have to be checked");
        // The sum sits in the four bytes before the body.
        let length = framed[11] as usize | (framed[12] as usize) << 8 | (framed[13] as usize) << 16;
        let sum_at = 14;
        framed[sum_at] ^= 0xff;
        let mut decoder = Decoder::new();
        let e = decoder.feed(&framed).expect_err("a bad checksum");
        assert!(e.contains("checksum"), "got: {e}");
        assert_eq!(decoder.take().len(), 0, "and nothing was handed out");
        assert!(length > 0);
    }

    /// An identifier in the middle is accepted, which is what the reader's state machine does when it
    /// sees 255 after a chunk: the identifier says what the stream is, and a stream may say so again.
    #[test]
    fn an_identifier_in_the_middle_is_accepted() {
        let mut first = Encoder::new();
        let mut second = Encoder::new();
        let mut decoder = Decoder::new();
        decoder.feed(&first.encode(b"before")).expect("decoded");
        decoder.feed(&second.encode(b"after")).expect("decoded");
        assert_eq!(decoder.take(), b"beforeafter");
    }

    /// A type a reader cannot skip and cannot read is refused: guessing there means reading something
    /// else's bytes as payload.
    #[test]
    fn a_type_that_cannot_be_skipped_is_refused() {
        let mut decoder = Decoder::new();
        // Type 0x02 is unskippable and not defined by this format.
        let e = decoder
            .feed(&[0x02, 1, 0, 0, 0, 0, 0, 0, 0x41])
            .expect_err("a type nothing defines");
        assert!(e.contains("not skippable"), "got: {e}");
    }
}
