//! mKCP's segments: the wire format of the engine's KCP path (`DLWMkcpSegment`), not ikcp's.
//!
//! `crate::kcp` is the `kcp` crate, which is **ikcp**: a `u32` conversation id, every field little
//! endian, a 24-byte header. `analysis/FORMATS_RECOVERED.md` and the engine's own classes say the KCP
//! the engine actually speaks is v2ray's, and it is a different format:
//!
//! ```text
//!  data   [conv u16 BE][cmd 1][opt 1][timestamp u32 BE][number u32 BE][sendingNext u32 BE][len u16 BE][payload]
//!  ack    [conv u16 BE][cmd 0][opt 1][window u32 BE][next u32 BE][timestamp u32 BE][count u8][number u32 BE x count]
//!  cmd    [conv u16 BE][cmd 1][opt 1][sendingNext u32 BE][next u32 BE][peerRTO u32 BE]
//! ```
//!
//! Everything after `cmd`/`opt` is big endian, the conversation id is **two** bytes, and the data
//! segment's overhead is **18** - Xray's `DataSegmentOverhead`, `AckSegment.ByteSize` and
//! `CmdOnlySegment.ByteSize` are where those numbers come from, and they are the reason this module
//! exists at all: the `kcp` crate cannot be made to write them.
//!
//! The engine agrees with Xray rather than with ikcp, and its own evidence is one instruction:
//! `+[DLWMkcpSegment segmentWithData:]` reads **one byte at offset 2** and picks
//! `DLWMkcpDataSegment` (1), `DLWMkcpAckSegment` (0) or `DLWMkcpCmdOnlySegment` (anything else) -
//! which is exactly `ReadSegment` in `transport/internet/kcp/segment.go`.
//!
//! What is *not* here, and what the rest of that road needs: the reliable layer itself (the sending
//! queue, the receiving window, retransmission, the output loop and congestion control - Xray's
//! `kcp.go`, `sending.go`, `receiving.go` and `output.go`), the obfuscation header
//! (`DLWMkcpObfs obfsWithName:config:`) and the block crypt kcptun adds (`DLWKcpBlockCrypt`). This is
//! the codec those sit on, and nothing more.

/// What a segment's command byte says it is.
///
/// Xray numbers them ACK 0, DATA 1, TERMINATE 2, PING 3, and the engine's own dispatch treats
/// everything that is not 0 or 1 as a "cmd only" segment - so the two agree on the shape: the command
/// decides both the class and what follows it.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Command {
    Ack,
    Data,
    /// Anything that is neither: a terminate, a ping, or a number from a future version.
    Other(u8),
}

impl Command {
    pub fn code(self) -> u8 {
        match self {
            Command::Ack => 0,
            Command::Data => 1,
            Command::Other(byte) => byte,
        }
    }

    fn from_code(byte: u8) -> Command {
        match byte {
            0 => Command::Ack,
            1 => Command::Data,
            other => Command::Other(other),
        }
    }

    pub fn name(self) -> &'static str {
        match self {
            Command::Ack => "ack",
            Command::Data => "data",
            Command::Other(_) => "cmd-only",
        }
    }
}

/// The option byte's one defined value so far.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Option {
    None,
    /// `SegmentOptionClose` - the peer is going away.
    Close,
}

impl Option {
    pub fn code(self) -> u8 {
        match self {
            Option::None => 0,
            Option::Close => 1,
        }
    }

    fn from_code(byte: u8) -> Option {
        match byte {
            1 => Option::Close,
            _ => Option::None,
        }
    }
}

/// The fixed part of a data segment, which is what "18 bytes of overhead" means.
pub const DATA_OVERHEAD: usize = 18;
/// The fixed part of a command-only segment, which is two bytes shorter than a data one: it carries
/// three numbers and nothing else (`CmdOnlySegment.ByteSize` in Xray is 2 + 1 + 1 + 4 + 4 + 4).
pub const CMD_OVERHEAD: usize = 16;
/// How many numbers one ack may carry, which is Xray's `ackNumberLimit`.
pub const ACK_NUMBERS: usize = 128;

/// A data segment: the bytes of the stream, numbered.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Data {
    pub conv: u16,
    pub option: Option,
    pub timestamp: u32,
    /// The sequence number of this payload.
    pub number: u32,
    /// The next number this sender will use, which is what the peer reads to see a gap.
    pub sending_next: u32,
    pub payload: Vec<u8>,
}

/// An acknowledgement: what has arrived, and what the window is.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Ack {
    pub conv: u16,
    pub option: Option,
    pub receiving_window: u32,
    pub receiving_next: u32,
    pub timestamp: u32,
    pub numbers: Vec<u32>,
}

/// A segment with nothing but the handshake's own numbers: a terminate or a ping.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct CmdOnly {
    pub conv: u16,
    pub command: Command,
    pub option: Option,
    pub sending_next: u32,
    pub receiving_next: u32,
    pub peer_rto: u32,
}

/// One segment, as it came off the wire or is about to go on it.
#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Segment {
    Ack(Ack),
    Data(Data),
    CmdOnly(CmdOnly),
}

impl Segment {
    pub fn conv(&self) -> u16 {
        match self {
            Segment::Ack(ack) => ack.conv,
            Segment::Data(data) => data.conv,
            Segment::CmdOnly(cmd) => cmd.conv,
        }
    }

    pub fn command(&self) -> Command {
        match self {
            Segment::Ack(_) => Command::Ack,
            Segment::Data(_) => Command::Data,
            Segment::CmdOnly(cmd) => cmd.command,
        }
    }

    /// The bytes this segment goes out as.
    pub fn encode(&self) -> Vec<u8> {
        match self {
            Segment::Data(data) => {
                let mut out = Vec::with_capacity(DATA_OVERHEAD + data.payload.len());
                out.extend_from_slice(&data.conv.to_be_bytes());
                out.push(Command::Data.code());
                out.push(data.option.code());
                out.extend_from_slice(&data.timestamp.to_be_bytes());
                out.extend_from_slice(&data.number.to_be_bytes());
                out.extend_from_slice(&data.sending_next.to_be_bytes());
                out.extend_from_slice(&(data.payload.len() as u16).to_be_bytes());
                out.extend_from_slice(&data.payload);
                out
            }
            Segment::Ack(ack) => {
                let mut out = Vec::with_capacity(CMD_OVERHEAD + ack.numbers.len() * 4);
                out.extend_from_slice(&ack.conv.to_be_bytes());
                out.push(Command::Ack.code());
                out.push(ack.option.code());
                out.extend_from_slice(&ack.receiving_window.to_be_bytes());
                out.extend_from_slice(&ack.receiving_next.to_be_bytes());
                out.extend_from_slice(&ack.timestamp.to_be_bytes());
                out.push(ack.numbers.len() as u8);
                for number in &ack.numbers {
                    out.extend_from_slice(&number.to_be_bytes());
                }
                out
            }
            Segment::CmdOnly(cmd) => {
                let mut out = Vec::with_capacity(CMD_OVERHEAD);
                out.extend_from_slice(&cmd.conv.to_be_bytes());
                out.push(cmd.command.code());
                out.push(cmd.option.code());
                out.extend_from_slice(&cmd.sending_next.to_be_bytes());
                out.extend_from_slice(&cmd.receiving_next.to_be_bytes());
                out.extend_from_slice(&cmd.peer_rto.to_be_bytes());
                out
            }
        }
    }
}

/// What one look at a datagram found.
///
/// A datagram holds **one** segment, which is what Xray's writer does (`SimpleSegmentWriter` writes a
/// single serialised segment per `Write`) - and what its reader assumes. `NeedMore` is not an error:
/// a datagram that has not arrived yet is not a datagram.
#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Parsed {
    Segment(Segment, usize),
    NeedMore,
}

/// Parse one segment from the front of `bytes`.
///
/// The command byte is read at offset 2 and decides everything after it, which is the same dispatch the
/// engine's `+[DLWMkcpSegment segmentWithData:]` makes - and a segment whose length does not match its
/// command is refused rather than guessed at, because the rest of the datagram is a different segment
/// if it is.
pub fn parse(bytes: &[u8]) -> Result<Parsed, String> {
    if bytes.len() < 4 {
        return Ok(Parsed::NeedMore);
    }
    let conv = u16::from_be_bytes([bytes[0], bytes[1]]);
    let command = Command::from_code(bytes[2]);
    let option = Option::from_code(bytes[3]);
    let rest = &bytes[4..];
    match command {
        Command::Data => {
            if rest.len() < DATA_OVERHEAD - 4 {
                return Ok(Parsed::NeedMore);
            }
            let payload_len = u16::from_be_bytes([rest[12], rest[13]]) as usize;
            if rest.len() < DATA_OVERHEAD - 4 + payload_len {
                return Ok(Parsed::NeedMore);
            }
            Ok(Parsed::Segment(
                Segment::Data(Data {
                    conv,
                    option,
                    timestamp: u32::from_be_bytes(rest[..4].try_into().expect("four")),
                    number: u32::from_be_bytes(rest[4..8].try_into().expect("four")),
                    sending_next: u32::from_be_bytes(rest[8..12].try_into().expect("four")),
                    payload: rest[14..14 + payload_len].to_vec(),
                }),
                DATA_OVERHEAD + payload_len,
            ))
        }
        Command::Ack => {
            if rest.len() < 13 {
                return Ok(Parsed::NeedMore);
            }
            let count = rest[12] as usize;
            if count > ACK_NUMBERS {
                return Err(format!(
                    "an ack carries at most {ACK_NUMBERS} numbers, and this one says {count}"
                ));
            }
            if rest.len() < 13 + count * 4 {
                return Ok(Parsed::NeedMore);
            }
            let mut numbers = Vec::with_capacity(count);
            for at in 0..count {
                let start = 13 + at * 4;
                numbers.push(u32::from_be_bytes(
                    rest[start..start + 4].try_into().expect("four"),
                ));
            }
            Ok(Parsed::Segment(
                Segment::Ack(Ack {
                    conv,
                    option,
                    receiving_window: u32::from_be_bytes(rest[..4].try_into().expect("four")),
                    receiving_next: u32::from_be_bytes(rest[4..8].try_into().expect("four")),
                    timestamp: u32::from_be_bytes(rest[8..12].try_into().expect("four")),
                    numbers,
                }),
                4 + 13 + count * 4,
            ))
        }
        Command::Other(code) => {
            if rest.len() < 12 {
                return Ok(Parsed::NeedMore);
            }
            Ok(Parsed::Segment(
                Segment::CmdOnly(CmdOnly {
                    conv,
                    command: Command::Other(code),
                    option,
                    sending_next: u32::from_be_bytes(rest[..4].try_into().expect("four")),
                    receiving_next: u32::from_be_bytes(rest[4..8].try_into().expect("four")),
                    peer_rto: u32::from_be_bytes(rest[8..12].try_into().expect("four")),
                }),
                CMD_OVERHEAD,
            ))
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// The layout, byte for byte, as Xray's own `Serialize` writes it: a `u16` conversation id, the
    /// command at offset 2, everything after it big endian, and eighteen bytes before the payload.
    ///
    /// This is the test that matters for this module: the fields and their order are the whole content
    /// of the format, and a mistake here is invisible to any test that only round-trips through this
    /// same code.
    #[test]
    fn a_data_segment_is_the_bytes_xray_serializes() {
        let data = Data {
            conv: 0x0BAD,
            option: Option::None,
            timestamp: 0x0102_0304,
            number: 0x0506_0708,
            sending_next: 0x090A_0B0C,
            payload: b"hi".to_vec(),
        };
        let bytes = Segment::Data(data.clone()).encode();
        assert_eq!(bytes.len(), DATA_OVERHEAD + 2);
        assert_eq!(
            &bytes[..2],
            &[0x0B, 0xAD],
            "the conversation id, big endian"
        );
        assert_eq!(bytes[2], 1, "DATA is 1");
        assert_eq!(bytes[3], 0, "no option");
        assert_eq!(&bytes[4..8], &[1, 2, 3, 4], "timestamp");
        assert_eq!(&bytes[8..12], &[5, 6, 7, 8], "the number");
        assert_eq!(&bytes[12..16], &[9, 10, 11, 12], "the next number");
        assert_eq!(&bytes[16..18], &[0, 2], "the payload's length");
        assert_eq!(&bytes[18..], b"hi");

        assert_eq!(
            parse(&bytes),
            Ok(Parsed::Segment(Segment::Data(data), bytes.len()))
        );
    }

    /// An ack: window, next, timestamp, a count byte, then that many numbers.
    #[test]
    fn an_ack_segment_is_the_bytes_xray_serializes() {
        let ack = Ack {
            conv: 7,
            option: Option::None,
            receiving_window: 0x0001_0000,
            receiving_next: 2,
            timestamp: 9,
            numbers: vec![1, 2],
        };
        let bytes = Segment::Ack(ack.clone()).encode();
        assert_eq!(bytes.len(), 4 + 13 + 8);
        assert_eq!(bytes[2], 0, "ACK is 0");
        assert_eq!(&bytes[4..8], &[0, 1, 0, 0], "the window");
        assert_eq!(&bytes[8..12], &[0, 0, 0, 2], "the next number");
        assert_eq!(&bytes[12..16], &[0, 0, 0, 9], "the timestamp");
        assert_eq!(bytes[16], 2, "how many numbers follow");
        assert_eq!(&bytes[17..21], &[0, 0, 0, 1]);
        assert_eq!(&bytes[21..25], &[0, 0, 0, 2]);
        assert_eq!(
            parse(&bytes),
            Ok(Parsed::Segment(Segment::Ack(ack), bytes.len()))
        );

        // And the count is bounded, because the byte carries at most 255 and Xray's own limit is 128:
        // a count that cannot be one is refused rather than read as a longer frame.
        let mut long = bytes.clone();
        long[16] = 200;
        long.resize(17 + 200 * 4, 0);
        assert!(parse(&long).is_err());
    }

    /// A command-only segment - a terminate or a ping - carries three numbers and no payload.
    #[test]
    fn a_command_only_segment_carries_the_handshake_numbers() {
        let cmd = CmdOnly {
            conv: 1,
            command: Command::Other(2),
            option: Option::Close,
            sending_next: 4,
            receiving_next: 5,
            peer_rto: 6,
        };
        let bytes = Segment::CmdOnly(cmd.clone()).encode();
        assert_eq!(bytes.len(), CMD_OVERHEAD);
        assert_eq!(bytes[2], 2, "the command, which is what makes it cmd-only");
        assert_eq!(bytes[3], 1, "OptionClose");
        assert_eq!(&bytes[4..8], &[0, 0, 0, 4]);
        assert_eq!(&bytes[8..12], &[0, 0, 0, 5]);
        assert_eq!(&bytes[12..16], &[0, 0, 0, 6]);
        assert_eq!(
            parse(&bytes),
            Ok(Parsed::Segment(Segment::CmdOnly(cmd), bytes.len()))
        );
    }

    /// A datagram that has not fully arrived is not an error: a keeper waits for the rest.
    #[test]
    fn a_segment_that_is_not_all_here_waits() {
        let data = Data {
            conv: 1,
            option: Option::None,
            timestamp: 1,
            number: 1,
            sending_next: 2,
            payload: b"0123456789".to_vec(),
        };
        let bytes = Segment::Data(data).encode();
        assert_eq!(
            parse(&bytes[..3]),
            Ok(Parsed::NeedMore),
            "not even the header"
        );
        assert_eq!(
            parse(&bytes[..bytes.len() - 1]),
            Ok(Parsed::NeedMore),
            "one byte of payload short"
        );
        assert!(matches!(
            parse(&bytes).expect("whole"),
            Parsed::Segment(Segment::Data(_), _)
        ));
    }

    /// The engine's dispatch and Xray's `ReadSegment` are the same rule, and this is that rule: the
    /// byte at offset 2 - and only that byte - says which of the three segments follows.
    #[test]
    fn the_command_at_offset_two_decides_what_follows() {
        assert_eq!(Command::from_code(0), Command::Ack);
        assert_eq!(Command::from_code(1), Command::Data);
        assert_eq!(Command::from_code(2), Command::Other(2));
        assert_eq!(Command::from_code(200), Command::Other(200));
        assert_eq!(Command::Other(3).name(), "cmd-only");
        assert_eq!(Option::from_code(1), Option::Close);
        assert_eq!(Option::from_code(9), Option::None);
    }

    /// The tests above check this codec against bytes written by hand from Xray's source, which is one
    /// author reading one file twice. This one hands the same bytes to Xray's own code: `scripts/mkcp-peer`
    /// is a Go program that imports `transport/internet/kcp` and answers with `Serialize` and
    /// `ReadSegment`, so a layout mistake has to survive both implementations to pass.
    #[test]
    #[ignore = "needs the peer: run scripts/interop.sh"]
    fn the_peers_own_code_agrees_with_our_segments() {
        let peer = std::env::var("SHADOWCORE_MKCP_PEER").expect("set it to the built peer");

        // Our bytes, read by the peer.
        let data = Segment::Data(Data {
            conv: 0x0BAD,
            option: Option::None,
            timestamp: 0x0102_0304,
            number: 0x0506_0708,
            sending_next: 0x090A_0B0C,
            payload: b"hi".to_vec(),
        });
        let ours = data.encode();
        let answered = peer_says(&peer, &format!("decode {}", hex(&ours)));
        assert_eq!(
            answered,
            format!("data {} {}\n", 0x0BAD, ours.len()),
            "the peer has to read our data segment as one, and as this conversation's"
        );

        // The peer's bytes, read by us - and they have to be the same bytes, which is the round trip
        // that says both implementations agree rather than merely each being self-consistent.
        let theirs = peer_says(&peer, "encode data 2989 0 16909060 84281096 151653132 6869");
        let raw = unhex(theirs.trim().strip_prefix("ok ").expect("ok"));
        assert_eq!(raw, ours, "the peer's encoder writes what ours does");
        assert_eq!(
            parse(&raw),
            Ok(Parsed::Segment(data, raw.len())),
            "and we read its bytes as the segment it meant"
        );

        // The ack, whose trailing count byte is the part with a rule of its own.
        let ack = Segment::Ack(Ack {
            conv: 7,
            option: Option::None,
            receiving_window: 0x0001_0000,
            receiving_next: 2,
            timestamp: 9,
            numbers: vec![1, 2],
        });
        let theirs = peer_says(&peer, "encode ack 7 0 65536 2 9 1,2");
        let raw = unhex(theirs.trim().strip_prefix("ok ").expect("ok"));
        assert_eq!(raw, ack.encode(), "an ack with two numbers, both ways");
        assert_eq!(parse(&raw), Ok(Parsed::Segment(ack, raw.len())));

        // And the command-only segment, which is the one whose length is *not* the data segment's.
        let cmd = Segment::CmdOnly(CmdOnly {
            conv: 1,
            command: Command::Other(2),
            option: Option::Close,
            sending_next: 4,
            receiving_next: 5,
            peer_rto: 6,
        });
        let theirs = peer_says(&peer, "encode cmd 1 2 1 4 5 6");
        let raw = unhex(theirs.trim().strip_prefix("ok ").expect("ok"));
        assert_eq!(raw, cmd.encode(), "a terminate, both ways");
        assert_eq!(parse(&raw), Ok(Parsed::Segment(cmd, raw.len())));
        assert_eq!(raw.len(), CMD_OVERHEAD, "sixteen, not eighteen");
    }

    fn hex(bytes: &[u8]) -> String {
        bytes.iter().map(|b| format!("{b:02x}")).collect()
    }

    fn unhex(text: &str) -> Vec<u8> {
        (0..text.len() / 2)
            .map(|at| u8::from_str_radix(&text[at * 2..at * 2 + 2], 16).expect("hex"))
            .collect()
    }

    /// One line to the peer program and the one line it answers with.
    fn peer_says(peer: &str, line: &str) -> String {
        use std::io::Write as _;
        let mut child = std::process::Command::new(peer)
            .stdin(std::process::Stdio::piped())
            .stdout(std::process::Stdio::piped())
            .spawn()
            .expect("the peer program");
        child
            .stdin
            .as_mut()
            .expect("its stdin")
            .write_all(format!("{line}\n").as_bytes())
            .expect("a line to the peer");
        let out = child.wait_with_output().expect("its answer");
        assert!(
            out.status.success(),
            "the peer failed: {}",
            String::from_utf8_lossy(&out.stderr)
        );
        String::from_utf8_lossy(&out.stdout).to_string()
    }
}
