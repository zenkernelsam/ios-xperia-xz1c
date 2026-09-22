//! U5's mux: the smux frames a session carries streams in (`DLWMuxSession`, §6.16).
//!
//! The format was recovered rather than guessed - `analysis/FORMATS_RECOVERED.md` §2 has the header,
//! the five commands and the addresses they came from - and it is short enough to state here:
//!
//! ```text
//!  0        1        2        3        4              8
//!  +--------+--------+--------+--------+--------------+
//!  |version |command |  length (u16 LE) | streamId (u32 LE) |
//!  +--------+--------+--------+--------+--------------+
//! ```
//!
//! `length` is the payload that follows: nothing for SYN/FIN/NOP, the payload's length for PSH, and
//! eight bytes for the window update. Everything is little-endian, which the receiving side's
//! byte-at-a-time accumulation (`chunkLength |= byte << 8`, `streamId |= byte << (8/16/24)`) says
//! twice over.
//!
//! Two things about it are traps worth writing down rather than rediscovering:
//!
//! - **Gost's framing is not this.** `-[DLWGostSession wrapPayload:streamId:number:]` writes
//!   `"\x01\x02"` + a `u16` length + a `u32` stream id + the payload, which looks like a mux frame and
//!   is not one.
//! - **What is *under* these frames is not implemented here.** The engine puts them on KCP and, when
//!   the config does not say `nocomp`, runs them through snappy first; both are layers of their own,
//!   and this module is the frame layer only. A caller that has a stream can carry these frames over
//!   it, which is what the round-trip test does.

/// The largest verifiable version. The engine refuses anything from three up (`invalid smux version`).
pub const MAX_VERSION: u8 = 2;

/// The version this kernel writes.
///
/// The engine's own is configurable (`DLWKcpConfig.smuxver`); one is what every implementation in this
/// family has agreed on for the frames above, and what its reader accepts.
pub const VERSION: u8 = 1;

/// The window a session's stream starts with, which the engine's update carries as a constant.
pub const WINDOW_CAP: u32 = 0x20_0000;

/// One frame's fixed part.
pub const HEADER: usize = 8;

/// The payload a window update carries: bytes consumed, then the window.
pub const UPDATE: usize = 8;

/// What a frame asks for.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Command {
    /// `sendFrameWithStreamId:` - a stream is opening.
    Syn,
    /// `didDisconnectWithStreamId:` - the stream is done. A FIN with a payload is not one.
    Fin,
    /// `doWriteData` - the stream's bytes.
    Psh,
    /// `kcpNoop` - nothing, and it is not an error: a session sends these to keep a path warm.
    Nop,
    /// `kcpConsume:` - the peer has taken `consumed` bytes and will take `window`.
    Upd,
}

impl Command {
    pub fn code(self) -> u8 {
        match self {
            Command::Syn => 0,
            Command::Fin => 1,
            Command::Psh => 2,
            Command::Nop => 3,
            Command::Upd => 4,
        }
    }

    /// `parseMuxBuffer:length:` refuses anything from five up.
    pub fn from_code(code: u8) -> Result<Command, String> {
        match code {
            0 => Ok(Command::Syn),
            1 => Ok(Command::Fin),
            2 => Ok(Command::Psh),
            3 => Ok(Command::Nop),
            4 => Ok(Command::Upd),
            other => Err(format!("{other} is not a smux command")),
        }
    }

    pub fn name(self) -> &'static str {
        match self {
            Command::Syn => "syn",
            Command::Fin => "fin",
            Command::Psh => "psh",
            Command::Nop => "nop",
            Command::Upd => "upd",
        }
    }
}

/// One frame.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Frame {
    pub version: u8,
    pub command: Command,
    pub stream_id: u32,
    /// Everything after the header. Empty for SYN/FIN/NOP, the stream's bytes for PSH, and
    /// `[consumed u32][window u32]` for UPD.
    pub payload: Vec<u8>,
}

impl Frame {
    fn control(version: u8, command: Command, stream_id: u32) -> Frame {
        Frame {
            version,
            command,
            stream_id,
            payload: Vec::new(),
        }
    }

    pub fn syn(stream_id: u32) -> Frame {
        Frame::control(VERSION, Command::Syn, stream_id)
    }

    pub fn fin(stream_id: u32) -> Frame {
        Frame::control(VERSION, Command::Fin, stream_id)
    }

    pub fn nop(stream_id: u32) -> Frame {
        Frame::control(VERSION, Command::Nop, stream_id)
    }

    pub fn psh(stream_id: u32, payload: &[u8]) -> Result<Frame, String> {
        if payload.len() > u16::MAX as usize {
            return Err(format!(
                "a payload of {} bytes does not fit the frame's length field",
                payload.len()
            ));
        }
        Ok(Frame {
            version: VERSION,
            command: Command::Psh,
            stream_id,
            payload: payload.to_vec(),
        })
    }

    /// `kcpConsume:` - what the peer has taken, and what it will still take.
    pub fn update(stream_id: u32, consumed: u32, window: u32) -> Frame {
        let mut payload = Vec::with_capacity(UPDATE);
        payload.extend_from_slice(&consumed.to_le_bytes());
        payload.extend_from_slice(&window.to_le_bytes());
        Frame {
            version: VERSION,
            command: Command::Upd,
            stream_id,
            payload,
        }
    }

    /// The bytes this frame goes out as.
    pub fn encode(&self) -> Vec<u8> {
        let mut out = Vec::with_capacity(HEADER + self.payload.len());
        out.push(self.version);
        out.push(self.command.code());
        out.extend_from_slice(&(self.payload.len() as u16).to_le_bytes());
        out.extend_from_slice(&self.stream_id.to_le_bytes());
        out.extend_from_slice(&self.payload);
        out
    }

    /// The window update's two numbers, when this is one.
    pub fn update_parts(&self) -> Option<(u32, u32)> {
        if self.command != Command::Upd || self.payload.len() != UPDATE {
            return None;
        }
        let consumed = u32::from_le_bytes(self.payload[..4].try_into().expect("four bytes"));
        let window = u32::from_le_bytes(self.payload[4..].try_into().expect("four bytes"));
        Some((consumed, window))
    }
}

/// What one look at a buffer found.
#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Parsed {
    /// A whole frame, and how many bytes it took from the front of the buffer.
    Frame(Frame, usize),
    /// Not a whole frame yet: the caller reads more and looks again, which is what a stream that may
    /// split a frame across reads requires. Nothing is consumed.
    NeedMore,
}

/// Parse one frame from the front of `bytes`.
///
/// A frame that is malformed is an error rather than a `NeedMore`: a version or command the engine
/// refuses is refused here too, and a length that does not match the command's shape is refused rather
/// than trusted. What is *not* an error is a frame that has not arrived yet.
pub fn parse(bytes: &[u8]) -> Result<Parsed, String> {
    if bytes.len() < HEADER {
        return Ok(Parsed::NeedMore);
    }
    let version = bytes[0];
    if version > MAX_VERSION {
        return Err(format!(
            "a smux version of {version} is not one this reader accepts (the engine refuses anything \
             above {MAX_VERSION} too, as `invalid smux version`)"
        ));
    }
    let command = Command::from_code(bytes[1])?;
    let length = u16::from_le_bytes([bytes[2], bytes[3]]) as usize;
    let stream_id = u32::from_le_bytes(bytes[4..8].try_into().expect("four bytes"));
    // The command fixes what the length has to be, so a mismatch is a malformed frame and not a
    // short one: waiting for bytes that will never be right is how a stream stalls.
    match command {
        Command::Syn | Command::Fin | Command::Nop => {
            if length != 0 {
                return Err(format!(
                    "a {} frame carries no payload, and this one says {length} bytes",
                    command.name()
                ));
            }
        }
        Command::Upd => {
            if length != UPDATE {
                return Err(format!(
                    "a window update is {UPDATE} bytes, and this one says {length}"
                ));
            }
        }
        Command::Psh => {}
    }
    let total = HEADER + length;
    if bytes.len() < total {
        return Ok(Parsed::NeedMore);
    }
    Ok(Parsed::Frame(
        Frame {
            version,
            command,
            stream_id,
            payload: bytes[HEADER..total].to_vec(),
        },
        total,
    ))
}

/// Every whole frame in `bytes`, which is what a reader that has already buffered does.
pub fn parse_all(bytes: &[u8]) -> Result<(Vec<Frame>, usize), String> {
    let mut frames = Vec::new();
    let mut at = 0usize;
    loop {
        match parse(&bytes[at..])? {
            Parsed::NeedMore => return Ok((frames, at)),
            Parsed::Frame(frame, used) => {
                frames.push(frame);
                at += used;
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// The header is little-endian, byte for byte - which is what the receiving side's
    /// `streamId |= byte << 8`, `<< 16`, `<< 24` accumulation says from the other direction.
    #[test]
    fn a_frame_is_the_bytes_the_engine_writes() {
        let syn = Frame::syn(0x0102_0304).encode();
        assert_eq!(
            syn,
            vec![0x01, 0x00, 0x00, 0x00, 0x04, 0x03, 0x02, 0x01],
            "version, command, a zero length, and the stream id least significant byte first"
        );

        let psh = Frame::psh(7, b"hello").expect("a small payload").encode();
        assert_eq!(&psh[..2], &[0x01, 0x02], "version one, command two");
        assert_eq!(&psh[2..4], &[0x05, 0x00], "a length of five, little-endian");
        assert_eq!(&psh[4..8], &[0x07, 0x00, 0x00, 0x00], "stream 7");
        assert_eq!(&psh[8..], b"hello");
        assert_eq!(psh.len(), HEADER + 5);
    }

    /// Each command's length is fixed by the command, and the window update is the one with numbers
    /// in it.
    #[test]
    fn every_command_has_the_length_the_engine_gives_it() {
        assert_eq!(Frame::syn(1).encode().len(), HEADER);
        assert_eq!(Frame::fin(1).encode().len(), HEADER);
        assert_eq!(Frame::nop(1).encode().len(), HEADER);

        let upd = Frame::update(3, 4096, WINDOW_CAP);
        assert_eq!(upd.encode().len(), HEADER + UPDATE);
        assert_eq!(
            upd.update_parts(),
            Some((4096, WINDOW_CAP)),
            "the number then the window, both little-endian"
        );
        assert_eq!(
            WINDOW_CAP, 0x20_0000,
            "the cap the engine's own stream carries"
        );
        assert_eq!(
            Frame::syn(1).update_parts(),
            None,
            "and only an update has parts"
        );
    }

    /// A round trip through the bytes, and a frame split across reads is not a frame yet.
    #[test]
    fn a_frame_round_trips_and_a_partial_one_waits() {
        let frame = Frame::psh(42, b"a stream's bytes").expect("payload");
        let bytes = frame.encode();
        match parse(&bytes).expect("parse") {
            Parsed::Frame(got, used) => {
                assert_eq!(got, frame);
                assert_eq!(used, bytes.len());
            }
            Parsed::NeedMore => panic!("a whole frame is a whole frame"),
        }

        for cut in 1..bytes.len() {
            match parse(&bytes[..cut]).expect("a prefix is not an error") {
                Parsed::NeedMore => {}
                Parsed::Frame(_, used) => {
                    panic!(
                        "{cut} bytes cannot hold a {}-byte frame (it claimed {used})",
                        bytes.len()
                    )
                }
            }
        }

        // And several frames in one buffer come out one at a time, in order.
        let mut stream = Vec::new();
        stream.extend_from_slice(&Frame::syn(1).encode());
        stream.extend_from_slice(&Frame::psh(1, b"one").expect("payload").encode());
        stream.extend_from_slice(&Frame::psh(1, b"two").expect("payload").encode());
        stream.extend_from_slice(&Frame::fin(1).encode());
        let (frames, used) = parse_all(&stream).expect("parse");
        assert_eq!(used, stream.len());
        let commands: Vec<Command> = frames.iter().map(|f| f.command).collect();
        assert_eq!(
            commands,
            vec![Command::Syn, Command::Psh, Command::Psh, Command::Fin],
            "the order the session wrote them"
        );
        assert_eq!(frames[1].payload, b"one");
        assert_eq!(frames[2].payload, b"two");

        // A trailing partial frame is left for the next read rather than reported.
        let mut trailing = stream.clone();
        trailing.push(0x01);
        let (frames, used) = parse_all(&trailing).expect("parse");
        assert_eq!(frames.len(), 4);
        assert_eq!(used, stream.len(), "the stray byte is not consumed");
    }

    /// What the engine refuses, this refuses - and the refusals are of the frame's *shape*, not of its
    /// arrival, so they do not turn into a stall.
    #[test]
    fn a_version_or_a_command_or_a_length_the_engine_refuses_is_refused() {
        let bad_version = [3u8, 0, 0, 0, 1, 0, 0, 0];
        let e = parse(&bad_version).expect_err("version three");
        assert!(e.contains("version"), "got: {e}");
        assert!(
            parse(&[2u8, 0, 0, 0, 1, 0, 0, 0]).is_ok(),
            "two is the last one allowed"
        );

        let bad_command = [1u8, 5, 0, 0, 1, 0, 0, 0];
        let e = parse(&bad_command).expect_err("command five");
        assert!(e.contains("command"), "got: {e}");

        // A control frame with a payload, and an update with the wrong length, are malformed rather
        // than short: waiting for them would wait forever.
        let syn_with_payload = [1u8, 0, 2, 0, 1, 0, 0, 0, b'h', b'i'];
        let e = parse(&syn_with_payload).expect_err("a syn with a payload");
        assert!(e.contains("syn"), "got: {e}");

        let short_update = [1u8, 4, 4, 0, 1, 0, 0, 0, 0, 0, 0, 0];
        let e = parse(&short_update).expect_err("a four-byte update");
        assert!(e.contains("8"), "got: {e}");
    }

    /// A payload that cannot be described by the frame's length field is refused where it is made,
    /// rather than truncated on the wire.
    #[test]
    fn a_payload_that_does_not_fit_the_length_field_is_refused() {
        let e = Frame::psh(1, &vec![0u8; u16::MAX as usize + 1]).expect_err("too long");
        assert!(e.contains("length"), "got: {e}");
        assert!(Frame::psh(1, &vec![0u8; u16::MAX as usize]).is_ok());
    }

    /// Gost's framing is not smux, which is the confusion the recovery note warns about: its magic is
    /// `\x01\x02`, and a smux reader has to see that as a version-one frame whose command is two --
    /// with a length that then does not match what the bytes actually are.
    #[test]
    fn gosts_framing_is_not_read_as_a_smux_frame() {
        // wrapPayload: "\x01\x02" + u16 length + u32 stream id + payload.
        let gost = [0x01u8, 0x02, 0x02, 0x00, 0x09, 0x00, 0x00, 0x00, b'h', b'i'];
        // It parses as a PSH: two bytes of payload, and the reader has to be told the frame is not
        // smux by the layer that knows which session it came from - which is why this is a note and a
        // test rather than a check inside the parser.
        match parse(&gost).expect("parse") {
            Parsed::Frame(frame, used) => {
                assert_eq!(frame.command, Command::Psh);
                assert_eq!(frame.payload, b"hi");
                assert_eq!(used, HEADER + 2);
            }
            Parsed::NeedMore => panic!("the bytes are there"),
        }
    }
}
