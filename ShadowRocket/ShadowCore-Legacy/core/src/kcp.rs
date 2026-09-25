//! U5's carriage: KCP, the reliable transport the smux frames ride on (`FORMATS_RECOVERED.md` §2).
//!
//! The frame layer (`crate::mux`) is only the frames. What carries them is KCP - the engine links
//! `ikcp`, and the crate here is a port of the same algorithm, so a session built on it speaks the same
//! wire format. What this module adds is the part that is *this node's* rather than the algorithm's:
//!
//! - **The parameters**, which are the node's own mKCP settings. The engine's `DLWKcpConfig` mirrors
//!   v2ray's, down to the field names (`mode`, `tti`, `mtu`, `uplinkCapacity`, `downlinkCapacity`,
//!   `congestion`, `keepalive`, `smuxver`), and its own default mode is **`fast`** - read out of
//!   `+[DLWKcpConfig configWithDictionary:]`, which sets `fast` when the dictionary leaves the mode
//!   empty (and `keepalive` to at least 5, and `smuxver` to 1). Both ends must agree on these or they
//!   are not doing the same protocol, which is why they are a `Tune` and not constants.
//! - **The shape a caller wants**: a session that is fed datagrams, asked for whole messages, and
//!   drained for what it wants to send. KCP is a timer-driven protocol, so `update` is the caller's
//!   clock rather than something this hides.
//!
//! - **The layers a datagram wears**, in the order the engine applies them. `-[DLWKcpSession
//!   update:length:]` decrypts first, then checks the plaintext's CRC-32, then strips the frame's
//!   overhead, then hands what is left to the FEC - so on the wire the block cipher is the outermost
//!   layer and the FEC sits inside it, which is also kcp-go's own pipeline
//!   (`KCP output -> [FEC] -> [Encrypt]`). The cipher is `crate::kcp_crypt` and the FEC
//!   `crate::mkcp_fec`; this module only puts them where the engine does.
//!
//! What is deliberately not here: the other ciphers (`blowfish`, `3des`, `xor`, ...), which
//! `crate::kcp_crypt` refuses by name rather than pretending to speak them.

use crate::kcp_crypt::{derive_key, Cfb};
use crate::mkcp_fec::{Decoder, Encoder};
use kcp::Kcp;
use std::io::{self, Write};
use std::sync::atomic::{AtomicU64, Ordering};
use std::sync::{Arc, Mutex};

/// The default MTU, which is v2ray's and the engine's.
pub const MTU: usize = 1350;
/// The default window, both ways: v2ray's `uplinkCapacity`/`downlinkCapacity` of 128 segments.
pub const WINDOW: u16 = 128;

/// The reset timeout the FEC's continuity rule needs, `IKCP_RTO_DEF` - the same value the Xray road
/// passes, and the one kcp-go builds a connection with.
const RTO_MS: u64 = 200;

/// The cipher a node's `crypt` names, out of the ones this kernel speaks.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Crypt {
    /// `none`: the datagrams go as KCP wrote them.
    None,
    /// `aes` (the engine's default), which is kcp-go's CFB over AES-128 with a CRC-32 in front.
    Aes128,
}

impl Crypt {
    pub fn parse(name: &str) -> Result<Crypt, String> {
        match name.trim().to_ascii_lowercase().as_str() {
            "" | "none" => Ok(Crypt::None),
            "aes" | "aes-128" => Ok(Crypt::Aes128),
            other => Err(format!(
                "mKCP's kcptun road has no {other:?} cipher here: it speaks none and aes"
            )),
        }
    }

    /// How many of the 32 derived bytes the cipher takes, which is `keySize` in the engine.
    pub fn key_size(&self) -> usize {
        match self {
            Crypt::None => 0,
            Crypt::Aes128 => 16,
        }
    }
}

/// How a node's mKCP is tuned.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Tune {
    pub nodelay: bool,
    pub interval: i32,
    pub resend: i32,
    /// Whether the congestion window is off, which v2ray calls `congestion` and ikcp calls `nc`.
    pub nc: bool,
    pub mtu: usize,
    pub sndwnd: u16,
    pub rcvwnd: u16,
    /// Whether the frames are run through snappy (v2ray's `nocomp`, inverted, and **on by default**:
    /// `nocomp: false` is what its field means).
    pub compress: bool,
    /// The cipher (`crypt`), and the password its key is derived from (`key`).
    pub crypt: Crypt,
    pub key: String,
    /// The FEC's shard counts (`datashard`/`parityshard`), zero for no FEC at all.
    pub datashard: u32,
    pub parityshard: u32,
    /// How long an idle session is kept, in the engine's `keepalive`: its floor is five.
    pub keepalive: u32,
    /// The mux version (`smuxver`): two, or one for anything that is not two.
    pub smuxver: u32,
    /// The socket's DSCP value (`dscp`), zero for whatever the socket already does.
    pub dscp: u32,
    /// Whether acknowledgements go out immediately (`acknodelay`): off in the engine's own dictionary.
    pub acknodelay: bool,
}

impl Default for Tune {
    fn default() -> Self {
        // The engine's own default mode, `fast`, with v2ray's other defaults.
        Tune::by_mode("fast", MTU, WINDOW).expect("fast is a mode")
    }
}

impl Tune {
    /// v2ray's four modes, which is the table the engine's `mode` field names.
    ///
    /// Both ends have to agree on this table or they are running different protocols with the same
    /// wire format, which looks exactly like packet loss - so the mode is a setting rather than
    /// something inferred.
    pub fn by_mode(mode: &str, mtu: usize, window: u16) -> Result<Tune, String> {
        // The engine's own table, read out of `-[DLWKcpSession setupKcp]`: all four of its modes turn
        // the congestion window **off** (`nocongestion` is 1 in every one of them), and only `fast2` and
        // `fast3` turn the delayed-ack flag on. Writing `false` for `normal` and `fast` was this
        // kernel's own invention and cost a session every datagram it queued.
        let (nodelay, interval, resend, nc) = match mode.trim().to_ascii_lowercase().as_str() {
            "normal" => (false, 40, 2, true),
            "fast" => (false, 30, 2, true),
            "fast2" => (true, 20, 2, true),
            "fast3" => (true, 10, 2, true),
            other => {
                return Err(format!(
                    "{other:?} is not one of mKCP's four modes (normal, fast, fast2, fast3)"
                ))
            }
        };
        if !(576..=1460).contains(&mtu) {
            return Err(format!(
                "an MTU of {mtu} is outside what KCP can carry here (576..=1460)"
            ));
        }
        Ok(Tune {
            nodelay,
            interval,
            resend,
            nc,
            mtu,
            sndwnd: window,
            rcvwnd: window,
            compress: true,
            // The engine's own defaults for the kcptun road: `crypt` aes, and kcptun's password.
            crypt: Crypt::Aes128,
            key: "it's a secrect".to_string(),
            datashard: 0,
            parityshard: 0,
            keepalive: 5,
            smuxver: 1,
            // Neither of these is normalised by `+[DLWKcpConfig configWithDictionary:]`, so what a tune
            // with nothing said gets is what a zeroed object holds.
            dscp: 0,
            acknodelay: false,
        })
    }
}

impl Tune {
    /// The engine's own floor and its one special case, both out of `+[DLWKcpConfig configWithDictionary:]`:
    /// a `keepalive` of four or less becomes five, and `smuxver` is two only when it is two - anything else
    /// is one. The values are the dictionary's; only the edges are the engine's.
    pub fn with_keepalive(mut self, keepalive: u32, smuxver: u32) -> Tune {
        self.keepalive = keepalive.max(5);
        self.smuxver = if smuxver == 2 { 2 } else { 1 };
        self
    }
}

/// Which session a node's name asks for, which is what `-[DLWServer sessionClass]` decides: it looks at
/// `supportsHTTP2` first and then reads the name, in the order `kcptun`, `cloak`, `gost` and the rest.
///
/// This kernel has one of those - the KCP road, which is this module - so the others are refused by name
/// rather than quietly built as something else.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum SessionKind {
    /// `kcptun`: KCP carrying mux frames.
    Kcp,
}

impl SessionKind {
    pub fn parse(name: &str) -> Result<SessionKind, String> {
        match name.trim().to_ascii_lowercase().as_str() {
            "" | "kcptun" => Ok(SessionKind::Kcp),
            other => Err(format!(
                "{other:?} is not a session this kernel has: the engine reads kcptun, cloak and gost \
                 among others, and kcptun is the one here"
            )),
        }
    }
}

/// What KCP hands to the wire: a queue, because KCP writes whenever it likes and the socket is written
/// when the caller is ready - and, on the way in, the two layers that go around every segment.
///
/// KCP calls this once per segment, which is the granularity both layers want: one FEC shard holds one
/// segment, and one cipher frame holds one datagram. The queue keeps the datagrams apart as well as in
/// order, because a caller writes datagrams and only the KCP layer thinks in segments.
#[derive(Clone)]
struct Wire {
    queue: Arc<Mutex<Vec<Vec<u8>>>>,
    /// The cipher, outermost, which is where the engine has it.
    crypt: Option<Arc<Cfb>>,
    /// The FEC encoder, when the node asked for one. Shared, because the clock the continuity rule reads
    /// is the session's.
    encoder: Option<Arc<Mutex<Encoder>>>,
    now: Arc<AtomicU64>,
}

impl Wire {
    /// Every datagram, in one buffer, for a caller that treats the wire as a byte stream.
    fn take(&self) -> Vec<u8> {
        let mut held = self.queue.lock().expect("the wire");
        std::mem::take(&mut *held).concat()
    }

    /// And the same thing with the datagrams still apart, which is what a datagram socket - and a test
    /// - actually wants.
    fn take_datagrams(&self) -> Vec<Vec<u8>> {
        let mut held = self.queue.lock().expect("the wire");
        std::mem::take(&mut *held)
    }
}

impl Write for Wire {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        // The FEC first and then the cipher, which is the reverse of the way in: the engine's
        // `update:length:` decrypts before it strips the frame's overhead and decodes shards.
        let mut datagrams = match self.encoder.as_ref() {
            Some(encoder) => encoder.lock().expect("the encoder").seal(
                buf,
                self.now.load(Ordering::Relaxed),
                RTO_MS,
            ),
            None => vec![buf.to_vec()],
        };
        let mut held = self.queue.lock().expect("the wire");
        for datagram in datagrams.drain(..) {
            match self.crypt.as_ref() {
                Some(crypt) => held.push(crypt.frame(&datagram)),
                None => held.push(datagram),
            }
        }
        Ok(buf.len())
    }

    fn flush(&mut self) -> io::Result<()> {
        Ok(())
    }
}

/// One KCP conversation, with the layers the node asked for around every datagram.
pub struct Session {
    kcp: Kcp<Wire>,
    wire: Wire,
    /// The cipher, for the receiving side to take off, and the FEC to take apart.
    crypt: Option<Arc<Cfb>>,
    decoder: Option<Decoder>,
    now: Arc<AtomicU64>,
}

impl Session {
    /// A session for `conv`, which both ends have to agree on: it is the first four bytes of every
    /// segment, and a segment for another conversation is ignored rather than guessed at.
    ///
    /// The cipher and the FEC come from the same `Tune`, so two ends with the same settings are wearing
    /// the same layers - and two ends with different ones are not talking the same protocol at all.
    pub fn new(conv: u32, tune: Tune) -> Result<Session, String> {
        // The key: 32 bytes out of the password, of which the cipher takes `keySize`.
        let crypt = match tune.crypt {
            Crypt::None => None,
            Crypt::Aes128 => {
                let derived = derive_key(&tune.key);
                let key: [u8; 16] = derived[..tune.crypt.key_size()].try_into().expect("16");
                Some(Arc::new(Cfb::new(&key)))
            }
        };
        // The FEC: both counts or neither, which is the guard the engine's decode path applies too.
        let shards = match (tune.datashard, tune.parityshard) {
            (0, _) | (_, 0) => None,
            (data, parity) => Some((data as usize, parity as usize)),
        };
        let encoder = match shards {
            Some((data, parity)) => Some(Arc::new(Mutex::new(Encoder::new(data, parity)?))),
            None => None,
        };
        let decoder = match shards {
            Some((data, parity)) => Some(Decoder::new(data, parity)?),
            None => None,
        };

        let now = Arc::new(AtomicU64::new(0));
        let wire = Wire {
            queue: Arc::new(Mutex::new(Vec::new())),
            crypt: crypt.clone(),
            encoder,
            now: now.clone(),
        };
        let mut kcp = Kcp::new(conv, wire.clone());
        kcp.set_nodelay(tune.nodelay, tune.interval, tune.resend, tune.nc);
        kcp.set_wndsize(tune.sndwnd, tune.rcvwnd);
        kcp.set_mtu(tune.mtu).map_err(|e| format!("mtu: {e}"))?;
        Ok(Session {
            kcp,
            wire,
            crypt,
            decoder,
            now,
        })
    }

    /// The conversation this session belongs to.
    pub fn conv(&self) -> u32 {
        self.kcp.conv()
    }

    /// Hand one message to KCP. It is split into segments, sent now if the window allows, and retried
    /// until the peer acknowledges it.
    pub fn send(&mut self, payload: &[u8]) -> Result<usize, String> {
        self.kcp.send(payload).map_err(|e| e.to_string())
    }

    /// Feed one datagram from the peer. KCP takes segments out of it and produces acknowledgements of
    /// its own, which the caller drains.
    pub fn feed(&mut self, datagram: &[u8]) -> Result<usize, String> {
        // The cipher first, and a datagram whose checksum does not match its plaintext is dropped rather
        // than guessed at: the engine logs `invalid checksum` and does not accept it either.
        let plaintext: Vec<u8> = match self.crypt.as_ref() {
            Some(crypt) => match crypt.unframe(datagram) {
                Ok(plaintext) => plaintext,
                Err(_) => return Ok(0),
            },
            None => datagram.to_vec(),
        };
        let Some(decoder) = self.decoder.as_mut() else {
            return self.kcp.input(&plaintext).map_err(|e| e.to_string());
        };
        if plaintext.len() < crate::mkcp_fec::SEGMENT_OFFSET {
            return Ok(0);
        }
        // A data shard's own segment goes to KCP whether or not the parity lets anything be rebuilt: the
        // decoder hands back only what it put together, which is the split the Xray road's `recv_fec`
        // keeps and the engine's reader keeps too.
        let kind = u16::from_le_bytes([plaintext[4], plaintext[5]]);
        let mut taken = 0;
        if kind == crate::mkcp_fec::TYPE_DATA {
            taken += self
                .kcp
                .input(&plaintext[crate::mkcp_fec::SEGMENT_OFFSET..])
                .map_err(|e| e.to_string())?;
        } else if kind != crate::mkcp_fec::TYPE_PARITY {
            return Ok(0);
        }
        if let Some(shards) = decoder.input(&plaintext) {
            for shard in shards {
                // A rebuilt codeword is `[size][segment]`: the region the parity covers, which is what
                // the engine's own reader subtracts two from as well.
                if shard.len() > crate::mkcp_fec::SIZE_FIELD {
                    taken += self
                        .kcp
                        .input(&shard[crate::mkcp_fec::SIZE_FIELD..])
                        .map_err(|e| e.to_string())?;
                }
            }
        }
        Ok(taken)
    }

    /// Advance the clock. KCP's retransmission, probing and flushing all hang off this, so a session
    /// that is never updated is a session that only ever sends once.
    pub fn update(&mut self, now_ms: u32) -> Result<(), String> {
        // The clock the FEC's continuity rule reads: a group that has waited its timeout goes out even if
        // KCP itself has nothing to say.
        self.now.store(u64::from(now_ms), Ordering::Relaxed);
        self.kcp.update(now_ms).map_err(|e| e.to_string())
    }

    /// One whole message, or `None` while the ones that have arrived are not whole.
    ///
    /// `None` is not an error and not an end: it is what a caller that polls a session sees most of the
    /// time, and it is why this is an `Option` rather than a `WouldBlock` error - a session that has
    /// nothing is not a session with a problem.
    pub fn recv(&mut self, out: &mut [u8]) -> Result<Option<usize>, String> {
        match self.kcp.recv(out) {
            Ok(n) => Ok(Some(n)),
            Err(kcp::Error::RecvQueueEmpty) | Err(kcp::Error::ExpectingFragment) => Ok(None),
            Err(e) => Err(e.to_string()),
        }
    }

    /// How many bytes the next whole message is, which is what a caller with a fixed buffer asks before
    /// it reads.
    pub fn peek(&mut self) -> Result<usize, String> {
        match self.kcp.peeksize() {
            Ok(size) => Ok(size),
            Err(kcp::Error::RecvQueueEmpty) | Err(kcp::Error::ExpectingFragment) => Ok(0),
            Err(e) => Err(e.to_string()),
        }
    }

    /// What KCP wants written, and it is empty most of the time: a session with nothing to say says
    /// nothing, which is what makes a timer-driven protocol cheap.
    pub fn drain(&mut self) -> Vec<u8> {
        self.wire.take()
    }

    /// The same, still in datagrams: what a UDP socket sends, and the only shape a caller may hand back
    /// to `feed`, because a cipher frame carries no length to split a concatenation on.
    pub fn drain_datagrams(&mut self) -> Vec<Vec<u8>> {
        self.wire.take_datagrams()
    }

    /// Segments still in flight, for a report about why a session is waiting.
    pub fn in_flight(&self) -> usize {
        self.kcp.wait_snd()
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// KCP delivers on its own clock, so a test that reads from a session has to move it - and the
    /// clock is the caller's, because it has to be **monotonic**: a helper that starts its own at zero
    /// leaves a session waiting for a flush time in its own future, which looks exactly like a peer that
    /// stopped answering. The datagrams go one at a time, the way a socket sends them.
    fn pump(a: &mut Session, b: &mut Session, ticks: u32, now: &mut u32) {
        for _ in 0..ticks {
            *now += 10;
            a.update(*now).expect("a update");
            b.update(*now).expect("b update");
            for datagram in a.drain_datagrams() {
                b.feed(&datagram).expect("b takes it");
            }
            for datagram in b.drain_datagrams() {
                a.feed(&datagram).expect("a takes it");
            }
        }
    }

    /// What a session writes after a send: nothing until its clock has passed a flush interval, and with
    /// FEC the parity shard waits for the continuity timeout on top of that - so this keeps ticking
    /// rather than assuming one interval is enough.
    fn written(session: &mut Session, now: &mut u32, wanted: usize) -> Vec<Vec<u8>> {
        for _ in 0..60 {
            *now += 10;
            session.update(*now).expect("update");
            let datagrams = session.drain_datagrams();
            if datagrams.len() >= wanted {
                return datagrams;
            }
        }
        Vec::new()
    }

    /// The cipher is on the wire, not in the session's head: the same key at both ends reads the
    /// segment, and a different key reads nothing at all - not even a segment to ignore.
    #[test]
    fn the_cipher_belongs_to_the_pair_and_not_to_the_bytes() {
        let mut left = Session::new(7, Tune::default()).expect("session");
        let mut right = Session::new(7, Tune::default()).expect("session");
        let mut wrong = Session::new(
            7,
            Tune {
                key: "the wrong password".to_string(),
                ..Tune::default()
            },
        )
        .expect("session");

        let mut now = 0u32;
        left.send(b"the request").expect("send");
        let datagrams = written(&mut left, &mut now, 1);
        assert!(
            !datagrams.is_empty(),
            "a ciphered session still has something to say"
        );
        for datagram in &datagrams {
            assert!(
                !datagram.windows(11).any(|w| w == b"the request"),
                "the segment went out in the clear"
            );
            right.feed(datagram).expect("feed");
        }

        let mut got = vec![0u8; 64];
        let mut read = None;
        for _ in 0..10 {
            pump(&mut left, &mut right, 5, &mut now);
            if let Some(n) = right.recv(&mut got).expect("recv") {
                read = Some(n);
                break;
            }
        }
        assert_eq!(read, Some(11), "the message arrived once the clock moved");
        assert_eq!(&got[..11], b"the request");

        // The same datagrams at the wrong key: the checksum does not agree, so nothing is even taken
        // in - which is the engine's `invalid checksum` and not an error to report.
        for datagram in &datagrams {
            assert_eq!(
                wrong.feed(datagram).expect("feed"),
                0,
                "the wrong key takes nothing in"
            );
        }
        pump(&mut left, &mut wrong, 20, &mut now);
        assert_eq!(wrong.recv(&mut got).expect("recv"), None);
    }

    /// A datagram that never arrived is covered by the parity shard: that is what asking for FEC on this
    /// road buys, and it only works if the FEC really is inside the cipher and not beside it.
    #[test]
    fn the_fec_covers_a_datagram_that_never_arrived() {
        let tune = Tune {
            datashard: 2,
            parityshard: 1,
            // No peer answers with acks in this test, so the window has to open at once or the second
            // segment never leaves and the group never completes.
            nc: true,
            ..Tune::default()
        };
        let mut left = Session::new(11, tune.clone()).expect("session");
        let mut right = Session::new(11, tune).expect("session");

        // Exactly two segments, so the group has its two data shards and the parity follows at once.
        let mut now = 0u32;
        let segment = MTU - crate::mkcp::DATA_OVERHEAD;
        left.send(&vec![b'x'; segment * 2]).expect("send");
        let datagrams = written(&mut left, &mut now, 3);
        assert!(
            datagrams.len() >= 3,
            "two data shards and a parity packet, got {}",
            datagrams.len()
        );

        // The first one is lost on the way; every later one arrives, and the missing segment comes back
        // from the parity.
        for datagram in datagrams.iter().skip(1) {
            right.feed(datagram).expect("feed");
        }
        let mut got = vec![0u8; segment * 2];
        let mut read = None;
        for _ in 0..20 {
            now += 10;
            right.update(now).expect("update");
            if let Some(n) = right.recv(&mut got).expect("recv") {
                read = Some(n);
                break;
            }
        }
        assert_eq!(
            read,
            Some(segment * 2),
            "the parity shard stood in for the datagram that was lost"
        );
    }
    /// The mode table is the protocol: both ends have to be running the same one, and the engine's own
    /// default is `fast`.
    #[test]
    fn the_modes_are_the_table_both_ends_have_to_agree_on() {
        assert_eq!(
            Tune::default(),
            Tune::by_mode("fast", MTU, WINDOW).expect("fast")
        );
        assert_eq!(Tune::default().interval, 30, "fast is 30ms");
        assert!(!Tune::default().nodelay);

        let normal = Tune::by_mode("normal", MTU, WINDOW).expect("normal");
        assert_eq!((normal.interval, normal.nodelay), (40, false));
        let fast2 = Tune::by_mode("fast2", MTU, WINDOW).expect("fast2");
        assert_eq!((fast2.interval, fast2.nodelay, fast2.nc), (20, true, true));
        let fast3 = Tune::by_mode("FAST3", MTU, WINDOW).expect("fast3");
        assert_eq!(
            fast3.interval, 10,
            "and the mode is read case-insensitively"
        );

        // The engine's table has `nocongestion` set in **all four** modes (`-[DLWKcpSession setupKcp]`),
        // which is the column this kernel had the other way round: with the window on, a session that
        // has no acknowledgement for its own data yet queues everything it is handed and sends none of
        // it - and that is what a loopback session showed before this was fixed.
        for name in ["normal", "fast", "fast2", "fast3"] {
            assert!(
                Tune::by_mode(name, MTU, WINDOW).expect(name).nc,
                "{name} turns the congestion window off, as every mode the engine has does"
            );
        }

        assert!(Tune::by_mode("turbo", MTU, WINDOW).is_err());
        assert!(
            Tune::by_mode("fast", 100, WINDOW).is_err(),
            "an MTU nothing fits"
        );
    }

    /// Two sessions, talking. This is the whole claim of the carriage: what one sends, the other gets,
    /// with only the bytes of the protocol in between.
    #[test]
    fn a_message_crosses_between_two_sessions() {
        let mut a = Session::new(0x1122_3344, Tune::default()).expect("a");
        let mut b = Session::new(0x1122_3344, Tune::default()).expect("b");

        let sent = b"a message that has to arrive whole";
        a.send(sent).expect("send");
        // KCP holds a message until it is updated and the window allows, so the clock is what moves it.
        let mut now = 0u32;
        let mut got = None;
        for _ in 0..64 {
            now += 10;
            a.update(now).expect("a update");
            let wire = a.drain();
            if !wire.is_empty() {
                b.feed(&wire).expect("b takes it");
            }
            b.update(now).expect("b update");
            // And the acknowledgements come back, which is what lets `a` stop retransmitting.
            let back = b.drain();
            if !back.is_empty() {
                a.feed(&back).expect("a takes the ack");
            }
            let mut out = [0u8; 128];
            match b.recv(&mut out).expect("recv") {
                Some(n) => {
                    got = Some(out[..n].to_vec());
                    break;
                }
                None => continue,
            }
        }
        assert_eq!(got.as_deref(), Some(&sent[..]));
    }

    /// The reason for KCP rather than a length-prefixed stream: a segment that never arrives is sent
    /// again. Dropping the first delivery has to change nothing but the timing.
    #[test]
    fn a_datagram_that_is_lost_is_sent_again() {
        let mut a = Session::new(7, Tune::default()).expect("a");
        let mut b = Session::new(7, Tune::default()).expect("b");
        a.send(b"lost first, then resent").expect("send");

        let mut now = 0u32;
        let mut dropped_once = false;
        let mut got = None;
        for _ in 0..200 {
            now += 10;
            a.update(now).expect("a update");
            let wire = a.drain();
            if !wire.is_empty() {
                if dropped_once {
                    b.feed(&wire).expect("b takes it");
                } else {
                    // The first delivery is thrown away: from KCP's point of view nothing arrived.
                    dropped_once = true;
                }
            }
            b.update(now).expect("b update");
            let back = b.drain();
            if !back.is_empty() {
                a.feed(&back).expect("a takes the ack");
            }
            let mut out = [0u8; 128];
            if let Some(n) = b.recv(&mut out).expect("recv") {
                got = Some((out[..n].to_vec(), now));
                break;
            }
        }
        let (payload, at) = got.expect("the retransmission arrived");
        assert_eq!(payload, b"lost first, then resent");
        assert!(at > 0, "and it took some of the clock to get there");
    }

    /// A session for another conversation is ignored rather than mixed in: the conversation id is the
    /// first thing every segment carries.
    #[test]
    fn another_conversation_is_ignored() {
        let mut mine = Session::new(1, Tune::default()).expect("mine");
        let mut theirs = Session::new(2, Tune::default()).expect("theirs");
        theirs.send(b"not yours").expect("send");
        // Driven until it says something, rather than once: when KCP flushes is its own business and a
        // test that assumed one update was enough would be testing the timer rather than the framing.
        let mut now = 0u32;
        let mut wire = Vec::new();
        for _ in 0..8 {
            now += 20;
            theirs.update(now).expect("update");
            wire = theirs.drain();
            if !wire.is_empty() {
                break;
            }
        }
        assert!(!wire.is_empty(), "the other session has something to say");

        let mut out = [0u8; 64];
        assert_eq!(
            mine.recv(&mut out).expect("recv"),
            None,
            "nothing before feeding"
        );
        // Refused rather than silently dropped, which is the stronger half of the same rule: a segment
        // for another conversation is not this session's traffic, and naming both ids is more useful
        // than pretending it was not there.
        let e = mine
            .feed(&wire)
            .expect_err("a segment for another conversation is refused");
        assert!(
            e.contains("expected 1") && e.contains("found 2"),
            "and the refusal names both conversations: {e}"
        );
        mine.update(10).expect("update");
        assert_eq!(
            mine.recv(&mut out).expect("recv"),
            None,
            "a segment for another conversation produces no message"
        );
    }

    /// A session with nothing to say says nothing: what a caller drains is usually empty, and that is
    /// what makes this affordable to run on a timer.
    #[test]
    fn an_idle_session_writes_nothing() {
        let mut session = Session::new(9, Tune::default()).expect("session");
        session.update(10).expect("update");
        assert!(
            session.drain().is_empty(),
            "nothing send means nothing to write"
        );
        assert_eq!(session.in_flight(), 0);
        assert_eq!(session.conv(), 9);
        assert_eq!(
            session.peek().expect("peek"),
            0,
            "and nothing whole to read"
        );
    }

    /// The engine's edges on the kcptun road's own settings: a keepalive under five is five, and a mux
    /// version that is not two is one.
    #[test]
    fn the_keepalive_floor_and_the_one_mux_version_the_engine_keeps() {
        let under = Tune::default().with_keepalive(0, 0);
        assert_eq!(
            (under.keepalive, under.smuxver),
            (5, 1),
            "zero is under the floor"
        );
        let four = Tune::default().with_keepalive(4, 3);
        assert_eq!((four.keepalive, four.smuxver), (5, 1), "four is too");
        let kept = Tune::default().with_keepalive(30, 2);
        assert_eq!(
            (kept.keepalive, kept.smuxver),
            (30, 2),
            "and the rest is the dictionary's"
        );
        assert_eq!(
            (Tune::default().keepalive, Tune::default().smuxver),
            (5, 1),
            "which is what a tune with nothing said gets"
        );
    }

    /// The last two of the kcptun road's twelve keys, and the fact that neither of them is normalised.
    #[test]
    fn the_dscp_and_acknodelay_are_carried_as_the_dictionary_holds_them() {
        let plain = Tune::default();
        assert_eq!(plain.dscp, 0, "a socket option nothing asked for");
        assert!(
            !plain.acknodelay,
            "and acknowledgements are delayed by default"
        );
        let asked = Tune {
            dscp: 46,
            acknodelay: true,
            ..Tune::default()
        };
        assert_eq!((asked.dscp, asked.acknodelay), (46, true));
    }

    /// The engine's selector reads a session name, and this kernel has exactly one of them.
    #[test]
    fn the_session_names_the_engine_reads_and_the_one_that_is_here() {
        assert_eq!(SessionKind::parse("kcptun"), Ok(SessionKind::Kcp));
        assert_eq!(
            SessionKind::parse("KCPTUN"),
            Ok(SessionKind::Kcp),
            "the name is not read case sensitively"
        );
        assert_eq!(
            SessionKind::parse("  kcptun "),
            Ok(SessionKind::Kcp),
            "nor with spaces around it, which a config file invites"
        );
        let cloak = SessionKind::parse("cloak").expect_err("not a session here");
        assert!(
            cloak.contains("cloak"),
            "and it names what it refuses: {cloak}"
        );
    }
}
