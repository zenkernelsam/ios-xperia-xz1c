//! mKCP's header obfuscation: the fake protocol header every datagram is wrapped in.
//!
//! `header` in a node's `kcpSettings` names one of these, and then every datagram starts with that
//! protocol's header instead of being a bare KCP packet. Nothing about the header is secret - it is a
//! *shape*, and what it is for is that a filter looking for mKCP sees SRTP or a WeChat voice packet.
//!
//! Evidence, both sides at once, because this is one of the few places where they agree byte for byte:
//!
//! - the engine's `DLWMkcpObfs` family - `DLWMkcpObfsSRTP`, `UTP`, `Wechat`, `DTLS`, `Wireguard` - each
//!   with a `serialize:`/`serializeBytes:` that writes a fixed-size header and keeps a counter
//!   (`-[DLWMkcpObfsSRTP serializeBytes:]` bumps its number and writes two big-endian words, and so on);
//! - the peer's own code for the same five, `finalmask/header/<name>/conn.go`: `srtp` writes
//!   `header`/`number` big-endian, `utp` a connection id then `1, 0`, `wechat` `a1 08` + a serial number
//!   + `00 10 11 18 30 22 30`, `dtls` a `17 fe fd` record header with an epoch, a six-byte sequence and
//!   a length that walks, and `wireguard` `04 00 00 00`.
//!
//! The engine writes its constants as native little-endian words (its WeChat middle is the literal
//! `403771392`, which is `00 10 11 18` on the wire) and the peer writes them as bytes; the result is the
//! same on the wire, which is what the tests here pin.
//!
//! Two shapes both sides also have, `dns` and `custom`, are **refused by name**: a DNS response and a
//! user-supplied mask are each a piece of work rather than a fixed header.
//!
//! The receiver skips a fixed size and reads nothing from the header - that is the engine's
//! `unserialize:` and the peer's `ReadFrom`, which both return `len - Size()`. So the counters matter
//! only to an observer, and a fresh connection starts them at random the way the peer's client does.

/// One of the shapes: the fake protocol a datagram pretends to be.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Kind {
    Srtp,
    Utp,
    Wechat,
    Dtls,
    Wireguard,
}

impl Kind {
    /// The name a node's `kcpSettings.header` uses, which is what the engine's `obfsWithName:config:`
    /// takes. Nothing said, or `none`, is no obfuscation at all.
    pub fn parse(name: &str) -> Result<Option<Kind>, String> {
        match name.trim().to_ascii_lowercase().as_str() {
            "" | "none" => Ok(None),
            "srtp" => Ok(Some(Kind::Srtp)),
            "utp" => Ok(Some(Kind::Utp)),
            "wechat-video" | "wechat_video" | "wechat" => Ok(Some(Kind::Wechat)),
            "dtls" => Ok(Some(Kind::Dtls)),
            "wireguard" => Ok(Some(Kind::Wireguard)),
            // Both sides have these two; neither is a fixed header, so neither is here.
            "dns" => Err(
                "mKCP's dns header is not implemented: it is a whole DNS response rather than a fixed \
                 header"
                    .to_string(),
            ),
            "custom" => Err(
                "mKCP's custom header is not implemented: it is a caller-supplied mask, which this \
                 kernel's configuration has nowhere to carry"
                    .to_string(),
            ),
            other => Err(format!(
                "mKCP has no {other:?} header: the five are srtp, utp, wechat-video, dtls and wireguard"
            )),
        }
    }

    pub fn name(&self) -> &'static str {
        match self {
            Kind::Srtp => "srtp",
            Kind::Utp => "utp",
            Kind::Wechat => "wechat-video",
            Kind::Dtls => "dtls",
            Kind::Wireguard => "wireguard",
        }
    }

    /// How many bytes this shape puts in front of a datagram, which is what a receiver skips.
    pub fn size(&self) -> usize {
        match self {
            Kind::Srtp | Kind::Utp | Kind::Wireguard => 4,
            Kind::Wechat | Kind::Dtls => 13,
        }
    }
}

/// The srtp header's own first word, which is the peer's client default.
const SRTP_HEADER: u16 = 0xB5E8;

/// One shape's state: the counters its header carries.
pub struct Obfs {
    kind: Kind,
    /// srtp's header word and its counter.
    header: u16,
    number: u16,
    /// utp's connection id (`1` and `0` are the two constants that follow it).
    connection: u16,
    /// wechat's serial number.
    sn: u32,
    /// dtls's epoch, its sequence and the fuzz length that walks.
    epoch: u16,
    sequence: u32,
    length: u16,
}

impl Obfs {
    /// A shape with counters a connection has not used yet. The peer's client draws them at random -
    /// a filter that sees the same numbers every time can learn the protocol - so this draws them from
    /// the system the same way, and falls back on zero when there is no entropy to be had (a receiver
    /// reads nothing from them, so a repeat costs a fingerprint, not a connection).
    pub fn new(kind: Kind) -> Obfs {
        let mut seed = [0u8; 8];
        let _ = getrandom::fill(&mut seed);
        Obfs {
            kind,
            header: SRTP_HEADER,
            number: u16::from_le_bytes([seed[0], seed[1]]),
            connection: u16::from_le_bytes([seed[2], seed[3]]),
            sn: u32::from_le_bytes([seed[4], seed[5], seed[6], seed[7]]),
            epoch: 0,
            sequence: 0,
            length: 0,
        }
    }

    pub fn kind(&self) -> Kind {
        self.kind
    }

    /// Put this shape's header in front of a datagram, in place.
    pub fn wrap(&mut self, datagram: &mut Vec<u8>) {
        let mut header = vec![0u8; self.kind.size()];
        match self.kind {
            Kind::Srtp => {
                self.number = self.number.wrapping_add(1);
                header[..2].copy_from_slice(&self.header.to_be_bytes());
                header[2..].copy_from_slice(&self.number.to_be_bytes());
            }
            Kind::Utp => {
                header[..2].copy_from_slice(&self.connection.to_be_bytes());
                // The engine writes these two as one word and the peer as two bytes: `01 00` either way.
                header[2] = 1;
            }
            Kind::Wechat => {
                self.sn = self.sn.wrapping_add(1);
                header[..2].copy_from_slice(&[0xa1, 0x08]);
                header[2..6].copy_from_slice(&self.sn.to_be_bytes());
                header[6..].copy_from_slice(&[0x00, 0x10, 0x11, 0x18, 0x30, 0x22, 0x30]);
            }
            Kind::Dtls => {
                header[..3].copy_from_slice(&[0x17, 0xfe, 0xfd]);
                header[3..5].copy_from_slice(&self.epoch.to_be_bytes());
                // The six-byte sequence is two zero bytes and then the counter.
                header[7..11].copy_from_slice(&self.sequence.to_be_bytes());
                self.sequence = self.sequence.wrapping_add(1);
                header[11..].copy_from_slice(&self.length.to_be_bytes());
                // The length is not the payload's: it walks by seventeen and wraps at a hundred, which
                // is the engine's `>= 0x65` and the peer's `> 100` - the same place.
                self.length = self.length.wrapping_add(17);
                if self.length > 100 {
                    self.length -= 50;
                }
            }
            Kind::Wireguard => header.copy_from_slice(&[0x04, 0x00, 0x00, 0x00]),
        }
        header.extend_from_slice(datagram);
        *datagram = header;
    }

    /// Where the payload starts in a datagram this shape wrapped, or `None` when it is too short to be
    /// one. Nothing in the header is read: a receiver skips a fixed size, which is what both sides do.
    pub fn strip(&self, datagram: &[u8]) -> Option<usize> {
        (datagram.len() >= self.kind.size()).then_some(self.kind.size())
    }

    /// A shape whose counters a test can predict, so the bytes can be pinned.
    #[cfg(test)]
    fn at(kind: Kind) -> Obfs {
        Obfs {
            kind,
            header: SRTP_HEADER,
            number: 0,
            connection: 0,
            sn: 0,
            epoch: 0,
            sequence: 0,
            length: 0,
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn hex(bytes: &[u8]) -> String {
        bytes.iter().map(|b| format!("{b:02x}")).collect()
    }

    /// Each shape's header is the bytes the peer writes and the engine writes, which for these five is
    /// the same bytes - the engine's constants are just spelled as native words.
    #[test]
    fn every_header_is_the_bytes_both_sides_write() {
        let cases: [(Kind, &str); 5] = [
            // srtp: the header word then a counter that starts above zero.
            (Kind::Srtp, "b5e80001"),
            // utp: the connection id, then `1` and `0`.
            (Kind::Utp, "00000100"),
            // wechat: `a1 08`, a serial number, then the seven constant bytes.
            (Kind::Wechat, "a1080000000100101118302230"),
            // dtls: a `17 fe fd` record, a zero epoch, a zero sequence and the walking length.
            (Kind::Dtls, "17fefd00000000000000000000"),
            // wireguard: the type word and three zero bytes.
            (Kind::Wireguard, "04000000"),
        ];
        for (kind, want) in cases {
            let mut obfs = Obfs::at(kind);
            let mut datagram = b"payload".to_vec();
            obfs.wrap(&mut datagram);
            assert_eq!(
                hex(&datagram[..kind.size()]),
                want,
                "{} header",
                kind.name()
            );
            assert_eq!(
                &datagram[kind.size()..],
                b"payload",
                "and the payload behind it"
            );
            assert_eq!(
                obfs.strip(&datagram),
                Some(kind.size()),
                "which a receiver skips"
            );
        }
    }

    /// The counters move the way the peer's do, and each shape keeps its own.
    #[test]
    fn the_counters_move_the_way_the_peers_do() {
        let mut srtp = Obfs::at(Kind::Srtp);
        for want in 1..=3u16 {
            let mut datagram = Vec::new();
            srtp.wrap(&mut datagram);
            assert_eq!(
                u16::from_be_bytes([datagram[2], datagram[3]]),
                want,
                "srtp counts each datagram"
            );
        }

        let mut dtls = Obfs::at(Kind::Dtls);
        let mut lengths = Vec::new();
        let mut sequences = Vec::new();
        for _ in 0..8 {
            let mut datagram = Vec::new();
            dtls.wrap(&mut datagram);
            lengths.push(u16::from_be_bytes([datagram[11], datagram[12]]));
            sequences.push(u32::from_be_bytes([
                datagram[7],
                datagram[8],
                datagram[9],
                datagram[10],
            ]));
        }
        assert_eq!(sequences, (0..8).collect::<Vec<u32>>(), "dtls counts too");
        // 0, 17, 34, 51, 68, 85, 102 -> 52, 69: it walks by seventeen and wraps down at a hundred.
        assert_eq!(lengths, vec![0, 17, 34, 51, 68, 85, 52, 69]);
    }

    /// A datagram too short to hold a header is not one, and a name this kernel has no shape for is
    /// refused rather than guessed at.
    #[test]
    fn a_short_datagram_is_not_one_and_an_unknown_name_is_refused() {
        let obfs = Obfs::at(Kind::Wechat);
        assert_eq!(
            obfs.strip(&[0u8; 12]),
            None,
            "twelve bytes is not a wechat header"
        );
        assert_eq!(obfs.strip(&[0u8; 13]), Some(13));

        assert_eq!(Kind::parse("").expect("nothing said"), None);
        assert_eq!(Kind::parse("none").expect("none"), None);
        assert_eq!(Kind::parse("SRTP").expect("srtp"), Some(Kind::Srtp));
        assert_eq!(
            Kind::parse("wechat-video").expect("wechat"),
            Some(Kind::Wechat)
        );
        assert_eq!(
            Kind::parse("wechat_video").expect("wechat"),
            Some(Kind::Wechat)
        );
        for refused in ["dns", "custom"] {
            let e = Kind::parse(refused).expect_err("not a fixed header");
            assert!(e.contains("not implemented"), "got: {e}");
        }
        let e = Kind::parse("quic").expect_err("not a shape");
        assert!(e.contains("the five are"), "got: {e}");
    }
}
