//! UoT: a datagram inside a stream, for the UDP flows a rule sends to a proxy.
//!
//! The engine has two of these, and `analysis/FORMATS_RECOVERED.md` §8 has the layouts with the
//! addresses they came from. A node that is asked for UDP over TCP is asked by *name*: the handshake
//! carries `sp.udp-over-tcp.arpa` (version one) or `sp.v2.udp-over-tcp.arpa` (version two) with a port
//! of zero, and everything after that is frames on the stream. Which of the two is used is the node's
//! own setting (`isUoTVersion2` is `isDatagram && server.uot == 2`), so a caller has to know it rather
//! than guess - the two framings are not compatible.
//!
//! The two framings, byte for byte:
//!
//! ```text
//!   v1, every frame:   [type][address][port u16 BE][length u16 BE][payload]
//!                      type: 0 = IPv4, 1 = IPv6, 2 = a name - *not* the SOCKS5 numbering
//!
//!   v2, first frame:   \x01 [ATYP][address][port u16 BE]   - the SOCKS5 form, sent once
//!   v2, every frame:   [length u16 BE][payload]
//! ```
//!
//! Two things about v2 that the recovery is explicit about and a reader would otherwise get wrong:
//! the address rides in the *first* frame only, and the receiving side reads bare lengths - so the two
//! directions are not symmetric. That asymmetry is why this module has a writer and a reader rather
//! than one codec used twice.
//!
//! The third variant in the engine, XUDP, is for VMess/VLESS and is byte-identical with Xray's
//! `common/xudp`; it is not here because this kernel's VLESS/VMess backends do not carry datagrams yet.

use crate::socks::encode_addr;

/// The name version one is asked for.
pub const V1_ADDRESS: &str = "sp.udp-over-tcp.arpa";
/// The name version two is asked for.
pub const V2_ADDRESS: &str = "sp.v2.udp-over-tcp.arpa";
/// Both handshakes write this port: the address is what identifies the request, not the port.
pub const PORT: u16 = 0;
/// How long a frame's payload may be, since the length field is sixteen bits.
pub const MAX_PAYLOAD: usize = 65_535;

/// Which framing a node expects.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Version {
    /// `sp.udp-over-tcp.arpa`: the address is repeated in every frame.
    V1,
    /// `sp.v2.udp-over-tcp.arpa`: the address once, then lengths.
    V2,
}

impl Version {
    /// The name the handshake asks for.
    pub fn address(self) -> &'static str {
        match self {
            Version::V1 => V1_ADDRESS,
            Version::V2 => V2_ADDRESS,
        }
    }

    /// The version a node's own setting means (`isUoTVersion2` is `server.uot == 2`).
    pub fn from_setting(uot: u8) -> Version {
        if uot == 2 {
            Version::V2
        } else {
            Version::V1
        }
    }
}

/// A destination as a UoT frame carries it.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Target {
    /// An address literal, or a name to be resolved by the node.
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

/// One datagram out of a stream.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Datagram {
    pub target: Option<Target>,
    pub payload: Vec<u8>,
}

/// What one look at a buffer found, the same shape `mux` uses: a frame, or an honest "not yet".
#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Parsed {
    Frame(Datagram, usize),
    NeedMore,
}

/// The version-one type byte: **not** the SOCKS5 numbering, which is why it is written out here.
fn v1_type(host: &str) -> Option<u8> {
    if host.parse::<std::net::Ipv4Addr>().is_ok() {
        Some(0)
    } else if host.parse::<std::net::Ipv6Addr>().is_ok() {
        Some(1)
    } else if !host.is_empty() {
        Some(2)
    } else {
        None
    }
}

/// One version-one frame: the address, then the payload.
pub fn v1_frame(target: &Target, payload: &[u8]) -> Result<Vec<u8>, String> {
    let kind = v1_type(&target.host)
        .ok_or_else(|| format!("{:?} is not an address a UoT frame can carry", target.host))?;
    if payload.len() > MAX_PAYLOAD {
        return Err(format!(
            "a datagram of {} bytes does not fit a UoT length field",
            payload.len()
        ));
    }
    let mut out = Vec::with_capacity(payload.len() + 32);
    out.push(kind);
    match kind {
        0 => out.extend_from_slice(
            &target
                .host
                .parse::<std::net::Ipv4Addr>()
                .expect("checked")
                .octets(),
        ),
        1 => out.extend_from_slice(
            &target
                .host
                .parse::<std::net::Ipv6Addr>()
                .expect("checked")
                .octets(),
        ),
        _ => {
            if target.host.len() > u8::MAX as usize {
                return Err(format!("the name {:?} is too long", target.host));
            }
            out.push(target.host.len() as u8);
            out.extend_from_slice(target.host.as_bytes());
        }
    }
    out.extend_from_slice(&target.port.to_be_bytes());
    out.extend_from_slice(&(payload.len() as u16).to_be_bytes());
    out.extend_from_slice(payload);
    Ok(out)
}

/// The bytes a version-two *first* frame starts with: `\x01` and the SOCKS5 address form, which is
/// what `sub_1000C1C14` writes (`\x01` then `[ATYP][addr][port]`).
pub fn v2_head(target: &Target) -> Result<Vec<u8>, String> {
    let mut out = vec![1u8];
    out.extend_from_slice(&encode_addr(&format!("{}:{}", target.host, target.port))?);
    Ok(out)
}

/// A version-two frame after the first: a bare length, then the payload. The address is not repeated.
pub fn v2_frame(payload: &[u8]) -> Result<Vec<u8>, String> {
    if payload.len() > MAX_PAYLOAD {
        return Err(format!(
            "a datagram of {} bytes does not fit a UoT length field",
            payload.len()
        ));
    }
    let mut out = Vec::with_capacity(payload.len() + 2);
    out.extend_from_slice(&(payload.len() as u16).to_be_bytes());
    out.extend_from_slice(payload);
    Ok(out)
}

/// A writer that knows which frame it is on, because version two's first frame is the odd one.
///
/// A caller that forgot this would send a length-prefixed frame first and the node would read the
/// length as the version byte's neighbour - which is why the state lives here rather than in the
/// caller's head.
#[derive(Clone, Debug)]
pub struct Writer {
    version: Version,
    /// The target of the first frame, kept so the first frame can be the one that carries it.
    first: Option<Target>,
    /// Whether a frame has gone out yet.
    sent: bool,
}

impl Writer {
    pub fn new(version: Version, target: Target) -> Writer {
        Writer {
            version,
            first: Some(target),
            sent: false,
        }
    }

    /// The bytes for one datagram. `target` is honoured for version one (every frame carries one) and
    /// ignored after the first frame for version two (where the address was already sent).
    pub fn frame(&mut self, target: &Target, payload: &[u8]) -> Result<Vec<u8>, String> {
        let out = match (self.version, self.sent) {
            (Version::V1, _) => v1_frame(target, payload)?,
            (Version::V2, false) => {
                let mut out = v2_head(self.first.as_ref().unwrap_or(target))?;
                out.extend_from_slice(&v2_frame(payload)?);
                out
            }
            (Version::V2, true) => v2_frame(payload)?,
        };
        self.sent = true;
        Ok(out)
    }
}

/// Read a version-one frame: the address is part of it.
pub fn parse_v1(bytes: &[u8]) -> Result<Parsed, String> {
    let mut at = 0usize;
    let kind = *bytes.first().ok_or_else(|| "an empty frame".to_string())?;
    at += 1;
    let host: String = match kind {
        0 => {
            if bytes.len() < at + 4 {
                return Ok(Parsed::NeedMore);
            }
            let octets: [u8; 4] = bytes[at..at + 4].try_into().expect("four bytes");
            at += 4;
            std::net::Ipv4Addr::from(octets).to_string()
        }
        1 => {
            if bytes.len() < at + 16 {
                return Ok(Parsed::NeedMore);
            }
            let octets: [u8; 16] = bytes[at..at + 16].try_into().expect("sixteen bytes");
            at += 16;
            std::net::Ipv6Addr::from(octets).to_string()
        }
        2 => {
            let Some(len) = bytes.get(at).copied() else {
                return Ok(Parsed::NeedMore);
            };
            at += 1;
            if bytes.len() < at + len as usize {
                return Ok(Parsed::NeedMore);
            }
            let host = String::from_utf8_lossy(&bytes[at..at + len as usize]).to_string();
            at += len as usize;
            host
        }
        other => return Err(format!("{other} is not a UoT version-one type")),
    };
    if bytes.len() < at + 2 {
        return Ok(Parsed::NeedMore);
    }
    let port = u16::from_be_bytes([bytes[at], bytes[at + 1]]);
    at += 2;
    let Some((payload, used)) = read_payload(bytes, at)? else {
        return Ok(Parsed::NeedMore);
    };
    Ok(Parsed::Frame(
        Datagram {
            target: Some(Target::new(&host, port)),
            payload,
        },
        used,
    ))
}

/// Read a version-two frame after the first: a bare length, then the payload. The address is not on
/// the wire in this direction, which the recovery is explicit about - what comes back is a length.
pub fn parse_v2(bytes: &[u8]) -> Result<Parsed, String> {
    let Some(payload) = read_payload(bytes, 0)? else {
        return Ok(Parsed::NeedMore);
    };
    Ok(Parsed::Frame(
        Datagram {
            target: None,
            payload: payload.0,
        },
        payload.1,
    ))
}

/// The length-prefixed payload at `at`, with the whole frame's length. `None` means not yet.
fn read_payload(bytes: &[u8], at: usize) -> Result<Option<(Vec<u8>, usize)>, String> {
    if bytes.len() < at + 2 {
        return Ok(None);
    }
    let len = u16::from_be_bytes([bytes[at], bytes[at + 1]]) as usize;
    if bytes.len() < at + 2 + len {
        return Ok(None);
    }
    Ok(Some((bytes[at + 2..at + 2 + len].to_vec(), at + 2 + len)))
}

#[cfg(test)]
mod tests {
    use super::*;

    /// Version one's frames are the layout the engine writes, including its own type numbering, which
    /// is not SOCKS5's.
    #[test]
    fn a_version_one_frame_is_the_layout_the_engine_writes() {
        let frame = v1_frame(&Target::new("1.2.3.4", 53), b"ab").expect("frame");
        assert_eq!(
            frame,
            vec![0x00, 1, 2, 3, 4, 0x00, 0x35, 0x00, 0x02, b'a', b'b'],
            "type zero for IPv4, the address, the port big-endian, a two-byte length, then the payload"
        );

        let named = v1_frame(&Target::new("dns.example", 53), b"x").expect("frame");
        assert_eq!(&named[..1], &[0x02], "a name is type two");
        assert_eq!(named[1], 11, "its length comes next");
        assert_eq!(&named[2..13], b"dns.example");
        assert_eq!(&named[13..15], &53u16.to_be_bytes());
        assert_eq!(&named[15..], &[0x00, 0x01, b'x']);

        // And it reads back, address and all.
        match parse_v1(&frame).expect("parse") {
            Parsed::Frame(datagram, used) => {
                assert_eq!(datagram.target, Some(Target::new("1.2.3.4", 53)));
                assert_eq!(datagram.payload, b"ab");
                assert_eq!(used, frame.len());
            }
            Parsed::NeedMore => panic!("the whole frame is there"),
        }
        let mut partial = frame.clone();
        partial.pop();
        assert_eq!(parse_v1(&partial).expect("a prefix"), Parsed::NeedMore);
    }

    /// Version two: the address rides in the first frame only, and after that a frame is a length and
    /// a payload - which is the asymmetry the recovery warns about.
    #[test]
    fn version_two_carries_the_address_once_and_then_lengths() {
        let target = Target::new("1.2.3.4", 53);
        let mut writer = Writer::new(Version::V2, target.clone());

        let first = writer.frame(&target, b"one").expect("frame");
        assert_eq!(first[0], 0x01, "the version-two marker");
        assert_eq!(
            &first[1..6],
            &[0x01, 1, 2, 3, 4],
            "then the SOCKS5 address form: IPv4, four bytes"
        );
        assert_eq!(&first[6..8], &53u16.to_be_bytes(), "and its port");
        assert_eq!(
            &first[8..],
            &[0x00, 0x03, b'o', b'n', b'e'],
            "then the payload's length"
        );

        let second = writer
            .frame(&Target::new("9.9.9.9", 1), b"two")
            .expect("frame");
        assert_eq!(
            second,
            vec![0x00, 0x03, b't', b'w', b'o'],
            "no address again: the node already knows the destination"
        );

        // What comes back is a bare length, which is why the reader is not the writer's mirror.
        match parse_v2(&second).expect("parse") {
            Parsed::Frame(datagram, used) => {
                assert_eq!(datagram.target, None);
                assert_eq!(datagram.payload, b"two");
                assert_eq!(used, second.len());
            }
            Parsed::NeedMore => panic!("the whole frame is there"),
        }
        assert_eq!(parse_v2(&second[..3]).expect("a prefix"), Parsed::NeedMore);
    }

    /// The version a node wants is its own setting, and the two framings are not interchangeable.
    #[test]
    fn the_version_comes_from_the_nodes_setting() {
        assert_eq!(Version::from_setting(2), Version::V2);
        assert_eq!(Version::from_setting(1), Version::V1);
        assert_eq!(Version::from_setting(0), Version::V1);
        assert_eq!(Version::V2.address(), "sp.v2.udp-over-tcp.arpa");
        assert_eq!(Version::V1.address(), "sp.udp-over-tcp.arpa");
        assert_eq!(
            PORT, 0,
            "the handshake writes a zero port; the name is what asks for UoT"
        );
    }

    /// A payload that does not fit the length field is refused where it is made, and a type that is not
    /// one of the three is refused rather than sent as a name.
    #[test]
    fn what_the_framing_cannot_carry_is_refused() {
        let e = v1_frame(&Target::new("1.2.3.4", 53), &vec![0u8; MAX_PAYLOAD + 1])
            .expect_err("too big");
        assert!(e.contains("length"), "got: {e}");
        let e = v1_frame(&Target::new("", 53), &[]).expect_err("no address");
        assert!(e.contains("not an address"), "got: {e}");
        let e = parse_v1(&[9u8, 1, 2, 3, 4, 0, 53]).expect_err("type nine");
        assert!(e.contains("type"), "got: {e}");
    }
}
