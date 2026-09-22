//! XUDP: VMess/VLESS carry their datagrams in these frames, on a stream asked for by name.
//!
//! `analysis/FORMATS_RECOVERED.md` §8.4 has the layout and the addresses it came from, and it notes the
//! thing that makes this verifiable: the engine's frames are **byte-identical with Xray's
//! `common/xudp`**, so a real node can be the peer. Xray's own reader and writer were read to pin the
//! field order, because two of the fields are the kind a reader gets wrong:
//!
//! - **`SessionID`, `status`, `option`, then the network byte**, in that order, and the network byte is
//!   only there when an address follows. A record with no address is `SessionID + status + option` and
//!   nothing else - four bytes of metadata, not five.
//! - **The port comes before the address type**, which `PortThenAddress()` does on Xray's side and the
//!   engine's own writer does too. And the address numbering is Xray's internal one (1 IPv4, 2 domain,
//!   3 IPv6), not SOCKS5's 1/3/4 - which is the numbering VLESS's own head already uses here.
//!
//! How a node is asked for this is the other half of the format: the request head carries
//! `command = Mux` and the destination **`v1.mux.cool:666`**, and that port is the discriminator -
//! Xray's inbound tells XUDP from its own smux by `command == Mux && port == 666`. `MAGIC` and
//! `MAGIC_PORT` are those two values, and the backend is what turns a dial to that name into the right
//! head.
//!
//! What is *not* here: the datagram statuses a server sends that this client never writes, and the
//! `globalId` on the way in, which only rides a New frame and so only travels client to server.

use crate::vmess::addr_and_port;

/// The name a node is asked for, which is what makes the request a datagram request rather than a
/// connection. Xray's own client substitutes both of these when it turns a UDP request into a mux one.
pub const MAGIC: &str = "v1.mux.cool";
pub const MAGIC_PORT: u16 = 666;

/// The session id every frame carries when it is a datagram flow, which is zero because a UoT-style flow
/// is one session. A *stream* on a mux session carries its own id here instead - that is the difference
/// between the two uses of this frame, and the only one.
pub const MUX_SESSION_ID: u16 = 0;
/// The option byte: bit 0 set is `OptionData`, which is what says a payload follows.
pub const OPTION_DATA: u8 = 1;
/// The network byte that says the address in this frame is for UDP.
pub const NETWORK_UDP: u8 = 2;
/// The network byte for a connection, which a mux stream's `New` frame carries instead.
pub const NETWORK_TCP: u8 = 1;
/// What a frame's metadata may hold, from Xray's own reader (`l < 4` is an end of stream).
pub const MAX_METADATA: usize = 0x200;

/// What a frame is for.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Status {
    /// The first frame of a destination: the address rides here.
    New,
    /// Every frame after it, for a destination already named.
    Keep,
    /// The recipient is done with this destination.
    End,
    /// Nothing, and it is not an error: a session sends these to keep a path warm.
    KeepAlive,
}

impl Status {
    pub fn code(self) -> u8 {
        match self {
            Status::New => 1,
            Status::Keep => 2,
            Status::End => 3,
            Status::KeepAlive => 4,
        }
    }

    pub fn from_code(code: u8) -> Result<Status, String> {
        match code {
            1 => Ok(Status::New),
            2 => Ok(Status::Keep),
            3 => Ok(Status::End),
            4 => Ok(Status::KeepAlive),
            other => Err(format!("{other} is not one of the four XUDP statuses")),
        }
    }

    pub fn name(self) -> &'static str {
        match self {
            Status::New => "new",
            Status::Keep => "keep",
            Status::End => "end",
            Status::KeepAlive => "keep-alive",
        }
    }
}

/// A destination as a frame carries it.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Target {
    pub host: String,
    pub port: u16,
}

impl Target {
    pub fn new(host: &str, port: u16) -> Target {
        Target {
            host: host.to_string(),
            port,
        }
    }
}

/// One frame.
///
/// The same frame carries a datagram flow and a mux stream: what differs is the session id (zero for the
/// one flow a datagram session is, the stream's own id on a mux session) and the network byte. The
/// engine's own `DLWV2rayFrame` is this one object with both, and `marshal` is where the layout below was
/// read out of.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Frame {
    /// Which flow or stream this is. Zero on every frame the datagram path writes.
    pub session_id: u16,
    pub status: Status,
    /// Present when the frame carries one: every `New` frame, and a `Keep` frame in cone mode (where the
    /// node is told where the datagram goes).
    pub target: Option<Target>,
    /// [`NETWORK_TCP`] or [`NETWORK_UDP`], which is what the target is *for* and what the node dispatches
    /// on. Written whenever there is a target.
    pub network: u8,
    /// The eight bytes a `New` frame carries so a node can tell two sources apart. Xray's server reads it
    /// only for a `New` frame with a target, which is exactly where this writes it.
    pub global_id: Option<u64>,
    pub payload: Vec<u8>,
}

impl Frame {
    /// A frame with nothing set but what every frame needs, for the tests and the two constructors below.
    pub fn blank(session_id: u16, status: Status) -> Frame {
        Frame {
            session_id,
            status,
            target: None,
            network: NETWORK_TCP,
            global_id: None,
            payload: Vec::new(),
        }
    }

    /// The frame that opens a stream or a datagram flow: the address rides here.
    pub fn opening(session_id: u16, target: Target, network: u8, global_id: Option<u64>) -> Frame {
        Frame {
            session_id,
            status: Status::New,
            target: Some(target),
            network,
            global_id,
            payload: Vec::new(),
        }
    }

    /// A frame carrying bytes for a flow that has already been opened.
    pub fn carrying(session_id: u16, payload: &[u8]) -> Frame {
        Frame {
            session_id,
            status: Status::Keep,
            target: None,
            network: NETWORK_TCP,
            global_id: None,
            payload: payload.to_vec(),
        }
    }

    /// The bytes this frame goes out as.
    pub fn encode(&self) -> Result<Vec<u8>, String> {
        if self.payload.len() > u16::MAX as usize {
            return Err(format!(
                "a datagram of {} bytes does not fit the frame's length field",
                self.payload.len()
            ));
        }
        let mut metadata = Vec::with_capacity(32);
        metadata.extend_from_slice(&self.session_id.to_be_bytes());
        metadata.push(self.status.code());
        // The engine writes the option byte as zero and then sets it to one when a payload follows
        // (`marshal`'s `v9[5] = 1`), which is what this says too rather than "the option is always data".
        metadata.push(if self.payload.is_empty() {
            0
        } else {
            OPTION_DATA
        });
        if let Some(target) = &self.target {
            metadata.push(self.network);
            let (address, port) = addr_and_port(&format!("{}:{}", target.host, target.port))?;
            // The port first: this is the one field order that differs from every other address this
            // project writes, and it is what the node's own parser expects (`PortThenAddress`).
            metadata.extend_from_slice(&port);
            metadata.extend_from_slice(&address);
        }
        if self.status == Status::New && self.target.is_some() {
            metadata.extend_from_slice(&self.global_id.unwrap_or(0).to_be_bytes());
        }
        if metadata.len() > MAX_METADATA {
            return Err(format!(
                "a frame's metadata is {} bytes, over the ceiling of {MAX_METADATA} a reader keeps",
                metadata.len()
            ));
        }
        // The length is the metadata *including* the session id: Xray computes it as `len - 2` on a
        // buffer that already holds both.
        let mut out = Vec::with_capacity(2 + metadata.len() + 2 + self.payload.len());
        out.extend_from_slice(&(metadata.len() as u16).to_be_bytes());
        out.extend_from_slice(&metadata);
        // The payload is a chunked section that is simply **absent** when there is nothing to send. The
        // option byte above is what says so, and a reader acts on it: Xray reads the payload only when
        // the option has data (`meta.Option.Has(OptionData)`), so a zero-length length field here would
        // be read as the *next* frame's metadata length - which is how a mux session closes itself with
        // nothing but an error about a metadata length of zero.
        if !self.payload.is_empty() {
            out.extend_from_slice(&(self.payload.len() as u16).to_be_bytes());
            out.extend_from_slice(&self.payload);
        }
        Ok(out)
    }
}

/// What one look at a buffer found.
#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Parsed {
    Frame(Frame, usize),
    NeedMore,
}

/// Parse one frame from the front of `bytes`.
///
/// This is the *client's* reader, so it reads what a node sends - `Keep`, `End` and `KeepAlive` - and a
/// `New` frame is refused rather than silently accepted, because a `New` on this side means the peer is
/// answering a question nobody asked. A session reads both directions and calls [`parse_any`].
pub fn parse(bytes: &[u8]) -> Result<Parsed, String> {
    match parse_any(bytes)? {
        Parsed::NeedMore => Ok(Parsed::NeedMore),
        Parsed::Frame(frame, used) => {
            if frame.status == Status::New {
                return Err(
                    "a New frame on this side means the node is opening a flow, and nothing here asks a \
                     node to open one"
                        .into(),
                );
            }
            Ok(Parsed::Frame(frame, used))
        }
    }
}

/// Parse one frame, in either direction - what a session needs.
///
/// The difference from [`parse`] is only the `New` frame: a session's peer opens streams and datagram
/// flows, so `New` (and the address a cone-mode `Keep` may carry) is read here rather than refused.
pub fn parse_any(bytes: &[u8]) -> Result<Parsed, String> {
    if bytes.len() < 2 {
        return Ok(Parsed::NeedMore);
    }
    let metadata_len = u16::from_be_bytes([bytes[0], bytes[1]]) as usize;
    if metadata_len < 4 {
        return Err(format!(
            "a frame's metadata is at least four bytes (session id, status, option), and this one says \
             {metadata_len}"
        ));
    }
    if metadata_len > MAX_METADATA {
        return Err(format!(
            "a frame's metadata is {metadata_len} bytes, over the ceiling of {MAX_METADATA}"
        ));
    }
    if bytes.len() < 2 + metadata_len {
        return Ok(Parsed::NeedMore);
    }
    let metadata = &bytes[2..2 + metadata_len];
    let session_id = u16::from_be_bytes([metadata[0], metadata[1]]);
    let status = Status::from_code(metadata[2])?;

    // A target is present when the metadata says more than the four bytes every frame has, and the
    // network byte in front of it says what it is for: one byte the engine's `marshal` always writes
    // before an address.
    let mut target = None;
    let mut network = NETWORK_TCP;
    let mut at = 4usize;
    if metadata.len() > at {
        network = metadata[at];
        at += 1;
        let Some((parsed, used)) = read_target(&metadata[at..])? else {
            return Ok(Parsed::NeedMore);
        };
        at += used;
        target = Some(parsed);
    }
    // The eight bytes a New frame carries behind its address, when they are all there.
    let global_id = if status == Status::New && target.is_some() && metadata.len() >= at + 8 {
        Some(u64::from_be_bytes(
            metadata[at..at + 8].try_into().expect("eight bytes"),
        ))
    } else {
        None
    };

    let length_at = 2 + metadata_len;
    // The payload is there when the option says so, and absent when it does not: a frame with nothing to
    // say (`option` zero) ends at its metadata. Reading a length field the peer did not write would take
    // the next frame's metadata as this one's payload.
    let has_payload = metadata[3] & OPTION_DATA != 0;
    let mut payload = Vec::new();
    let mut total = length_at;
    if has_payload {
        if bytes.len() < length_at + 2 {
            return Ok(Parsed::NeedMore);
        }
        let length = u16::from_be_bytes([bytes[length_at], bytes[length_at + 1]]) as usize;
        total = length_at + 2 + length;
        if bytes.len() < total {
            return Ok(Parsed::NeedMore);
        }
        payload = bytes[length_at + 2..total].to_vec();
    }
    Ok(Parsed::Frame(
        Frame {
            session_id,
            status,
            target,
            network,
            global_id,
            payload,
        },
        total,
    ))
}

/// Every whole frame in `bytes`.
pub fn parse_all(bytes: &[u8]) -> Result<(Vec<Frame>, usize), String> {
    parse_all_with(bytes, false)
}

/// Every whole frame in `bytes`, in either direction - what a session reads.
pub fn parse_all_any(bytes: &[u8]) -> Result<(Vec<Frame>, usize), String> {
    parse_all_with(bytes, true)
}

fn parse_all_with(bytes: &[u8], any: bool) -> Result<(Vec<Frame>, usize), String> {
    let mut frames = Vec::new();
    let mut at = 0usize;
    loop {
        let parsed = if any {
            parse_any(&bytes[at..])?
        } else {
            parse(&bytes[at..])?
        };
        match parsed {
            Parsed::NeedMore => return Ok((frames, at)),
            Parsed::Frame(frame, used) => {
                frames.push(frame);
                at += used;
            }
        }
    }
}

/// A destination off the wire: the port, then the address type and the address.
///
/// `None` means the bytes are not all here yet, which is why this is not an error: a stream hands over
/// whatever arrived.
fn read_target(bytes: &[u8]) -> Result<Option<(Target, usize)>, String> {
    if bytes.len() < 3 {
        return Ok(None);
    }
    let port = u16::from_be_bytes([bytes[0], bytes[1]]);
    let mut at = 2usize;
    let host = match bytes[at] {
        // Xray's own numbering, which is what VLESS's head uses here too - not SOCKS5's.
        1 => {
            if bytes.len() < at + 1 + 4 {
                return Ok(None);
            }
            let octets: [u8; 4] = bytes[at + 1..at + 5].try_into().expect("four bytes");
            at += 5;
            std::net::Ipv4Addr::from(octets).to_string()
        }
        3 => {
            if bytes.len() < at + 1 + 16 {
                return Ok(None);
            }
            let octets: [u8; 16] = bytes[at + 1..at + 17].try_into().expect("sixteen bytes");
            at += 17;
            std::net::Ipv6Addr::from(octets).to_string()
        }
        2 => {
            at += 1;
            let Some(length) = bytes.get(at).copied() else {
                return Ok(None);
            };
            at += 1;
            if bytes.len() < at + length as usize {
                return Ok(None);
            }
            let host = String::from_utf8_lossy(&bytes[at..at + length as usize]).to_string();
            at += length as usize;
            host
        }
        other => return Err(format!("{other} is not an address type XUDP frames carry")),
    };
    Ok(Some((Target::new(&host, port), at)))
}

/// A writer that knows which frame it is on, because the first one to a destination is the odd one.
#[derive(Clone, Debug)]
pub struct Writer {
    /// The destination the first frame will name.
    first: Target,
    sent: bool,
    /// The id the first frame carries, which is the engine's own counter: it is what a node uses to tell
    /// two of a client's sources apart, and it is only ever written once per destination.
    global_id: u64,
}

impl Writer {
    pub fn new(target: Target, global_id: u64) -> Writer {
        Writer {
            first: target,
            sent: false,
            global_id,
        }
    }

    /// The bytes for one datagram: `New` with the address the first time, `Keep` after that.
    pub fn frame(&mut self, payload: &[u8]) -> Result<Vec<u8>, String> {
        let frame = if self.sent {
            Frame {
                session_id: MUX_SESSION_ID,
                network: NETWORK_TCP,
                status: Status::Keep,
                target: None,
                global_id: None,
                payload: payload.to_vec(),
            }
        } else {
            self.sent = true;
            Frame {
                session_id: MUX_SESSION_ID,
                network: NETWORK_UDP,
                status: Status::New,
                target: Some(self.first.clone()),
                global_id: Some(self.global_id),
                payload: payload.to_vec(),
            }
        };
        frame.encode()
    }

    /// Whether the address has gone out yet, which a caller reports rather than guesses.
    pub fn started(&self) -> bool {
        self.sent
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// A `New` frame, byte for byte, in the order the node's parser reads: the length, the session id,
    /// the status, the option, the network, the port, the address type, the name, the global id, then the
    /// payload's length and the payload.
    #[test]
    fn a_new_frame_is_the_bytes_the_node_reads() {
        let frame = Frame {
            session_id: MUX_SESSION_ID,
            network: NETWORK_UDP,
            status: Status::New,
            target: Some(Target::new("example.com", 53)),
            global_id: Some(0x0102_0304_0506_0708),
            payload: b"dns".to_vec(),
        };
        let bytes = frame.encode().expect("encode");
        assert_eq!(
            &bytes[..2],
            &[0, 28],
            "metadata: 2 id + status + option + network + 2 port + 1 type + 1 length + 11 name + 8 id"
        );
        assert_eq!(&bytes[2..4], &[0, 0], "the session id");
        assert_eq!(bytes[4], 1, "new");
        assert_eq!(bytes[5], OPTION_DATA);
        assert_eq!(bytes[6], NETWORK_UDP);
        assert_eq!(&bytes[7..9], &[0, 53], "the port, before the address type");
        assert_eq!(bytes[9], 2, "a domain is 2 in this numbering");
        assert_eq!(bytes[10], 11);
        assert_eq!(&bytes[11..22], b"example.com");
        assert_eq!(
            &bytes[22..30],
            &[1, 2, 3, 4, 5, 6, 7, 8],
            "the global id, only on a new frame"
        );
        assert_eq!(&bytes[30..32], &[0, 3], "the payload's length");
        assert_eq!(&bytes[32..], b"dns");
        assert_eq!(bytes.len(), 35);
    }

    /// A `Keep` frame carries no address, so its metadata is four bytes and not five - which is the one
    /// byte a reader is most likely to invent.
    #[test]
    fn a_keep_frame_has_no_address_and_no_network_byte() {
        let frame = Frame {
            session_id: MUX_SESSION_ID,
            network: NETWORK_TCP,
            status: Status::Keep,
            target: None,
            global_id: None,
            payload: b"more".to_vec(),
        };
        let bytes = frame.encode().expect("encode");
        assert_eq!(
            &bytes[..2],
            &[0, 4],
            "id and status and option, and nothing else"
        );
        assert_eq!(&bytes[2..6], &[0, 0, 2, 1]);
        assert_eq!(&bytes[6..8], &[0, 4]);
        assert_eq!(&bytes[8..], b"more");
    }

    /// The address forms, including the ordering trap: the port comes first.
    #[test]
    fn the_address_is_the_port_then_the_type() {
        let ipv4 = Frame {
            session_id: MUX_SESSION_ID,
            network: NETWORK_UDP,
            status: Status::New,
            target: Some(Target::new("1.2.3.4", 443)),
            global_id: None,
            payload: Vec::new(),
        }
        .encode()
        .expect("encode");
        assert_eq!(&ipv4[7..9], &[0x01, 0xbb], "443, then the type");
        assert_eq!(ipv4[9], 1, "IPv4 is 1");
        assert_eq!(&ipv4[10..14], &[1, 2, 3, 4]);

        let ipv6 = Frame {
            session_id: MUX_SESSION_ID,
            network: NETWORK_UDP,
            status: Status::New,
            target: Some(Target::new("::1", 53)),
            global_id: None,
            payload: Vec::new(),
        }
        .encode()
        .expect("encode");
        assert_eq!(&ipv6[7..9], &[0, 53]);
        assert_eq!(
            ipv6[9], 3,
            "IPv6 is 3 in this numbering, where SOCKS5 says 4"
        );
        assert_eq!(
            ipv6.len(),
            2 + 5 + 2 + 1 + 16 + 8,
            "the global id rides even when it is zero, and **no** payload section follows: a frame with\
             nothing to say ends at its metadata, which is what the option byte says"
        );
    }

    /// What a node sends back: a `Keep` with the source address on it, and a `KeepAlive` with nothing.
    #[test]
    fn a_node_s_keep_frame_is_read_back() {
        let reply = Frame {
            session_id: MUX_SESSION_ID,
            network: NETWORK_UDP,
            status: Status::Keep,
            target: Some(Target::new("127.0.0.1", 40000)),
            global_id: None,
            payload: b"pong".to_vec(),
        };
        let bytes = reply.encode().expect("encode");
        assert_eq!(
            parse(&bytes),
            Ok(Parsed::Frame(reply, bytes.len())),
            "a keep frame's address is read, and its payload with it"
        );

        let alive = Frame {
            session_id: MUX_SESSION_ID,
            network: NETWORK_TCP,
            status: Status::KeepAlive,
            target: None,
            global_id: None,
            payload: Vec::new(),
        };
        let bytes = alive.encode().expect("encode");
        assert_eq!(parse(&bytes), Ok(Parsed::Frame(alive, bytes.len())));
    }

    /// Two frames in one look, and a partial one is not an error: it is what a stream hands over.
    #[test]
    fn frames_are_cut_out_of_a_stream_and_a_partial_one_waits() {
        let first = Frame {
            session_id: MUX_SESSION_ID,
            network: NETWORK_TCP,
            status: Status::Keep,
            target: None,
            global_id: None,
            payload: b"one".to_vec(),
        }
        .encode()
        .expect("encode");
        let second = Frame {
            session_id: MUX_SESSION_ID,
            network: NETWORK_TCP,
            status: Status::End,
            target: None,
            global_id: None,
            payload: Vec::new(),
        }
        .encode()
        .expect("encode");
        let mut both = first.clone();
        both.extend_from_slice(&second);

        let (frames, used) = parse_all(&both).expect("parse");
        assert_eq!(frames.len(), 2);
        assert_eq!(used, both.len());
        assert_eq!(frames[0].payload, b"one");
        assert_eq!(frames[1].status, Status::End);

        for cut in 1..first.len() {
            assert_eq!(
                parse(&first[..cut]),
                Ok(Parsed::NeedMore),
                "{cut} bytes is not a whole frame"
            );
        }
    }

    /// What a reader refuses: a status this side never reads, an address type that is not one, and
    /// metadata that is shorter than a frame's own header.
    #[test]
    fn a_frame_that_is_not_one_is_refused() {
        assert!(Status::from_code(5).is_err());
        assert!(Status::from_code(0).is_err());

        let mut bad_type = Frame {
            session_id: MUX_SESSION_ID,
            network: NETWORK_UDP,
            status: Status::Keep,
            target: Some(Target::new("example.com", 53)),
            global_id: None,
            payload: Vec::new(),
        }
        .encode()
        .expect("encode");
        bad_type[9] = 9; // the address type
        assert!(parse(&bad_type).is_err());

        let too_short = [0u8, 3, 0, 0];
        assert!(
            parse(&too_short).is_err(),
            "four bytes of metadata is the floor"
        );

        let over = [0x02u8, 0x01, 0, 0, 2, 1];
        assert!(parse(&over).is_err(), "metadata over the ceiling");
    }

    /// The writer's state machine, which is the whole reason it exists: the address goes out once.
    #[test]
    fn the_first_frame_names_the_destination_and_the_rest_do_not() {
        let mut writer = Writer::new(Target::new("example.com", 53), 7);
        assert!(!writer.started());

        let first = parse_written(&writer.frame(b"a").expect("frame"));
        assert_eq!(first.status, Status::New);
        assert_eq!(first.target, Some(Target::new("example.com", 53)));
        assert_eq!(first.global_id, Some(7));
        assert!(writer.started());

        let second = parse_written(&writer.frame(b"b").expect("frame"));
        assert_eq!(second.status, Status::Keep);
        assert_eq!(
            second.target, None,
            "the node already knows where this goes"
        );
        assert_eq!(second.global_id, None);
        assert_eq!(second.payload, b"b");
    }

    /// Read back what the writer wrote, by parsing the metadata without insisting on a node's statuses.
    fn parse_written(bytes: &[u8]) -> Frame {
        let metadata_len = u16::from_be_bytes([bytes[0], bytes[1]]) as usize;
        let metadata = &bytes[2..2 + metadata_len];
        let session_id = u16::from_be_bytes([metadata[0], metadata[1]]);
        let status = Status::from_code(metadata[2]).expect("a status");
        let mut global_id = None;
        let mut network = NETWORK_TCP;
        let target = if metadata.len() > 4 {
            network = metadata[4];
            let (target, used) = read_target(&metadata[5..])
                .expect("a target")
                .expect("all of it");
            if status == Status::New {
                let at = 5 + used;
                global_id = Some(u64::from_be_bytes(
                    metadata[at..at + 8].try_into().expect("eight bytes"),
                ));
            }
            Some(target)
        } else {
            None
        };
        let length_at = 2 + metadata_len;
        let length = u16::from_be_bytes([bytes[length_at], bytes[length_at + 1]]) as usize;
        Frame {
            session_id,
            status,
            target,
            network,
            global_id,
            payload: bytes[length_at + 2..length_at + 2 + length].to_vec(),
        }
    }

    /// The two values that turn a connection request into a datagram one, and the fact that the port is
    /// the discriminator rather than the name alone.
    #[test]
    fn a_node_is_asked_for_datagrams_by_name_and_port() {
        assert_eq!(MAGIC, "v1.mux.cool");
        assert_eq!(MAGIC_PORT, 666);
        assert_eq!(format!("{MAGIC}:{MAGIC_PORT}"), "v1.mux.cool:666");
    }
}
