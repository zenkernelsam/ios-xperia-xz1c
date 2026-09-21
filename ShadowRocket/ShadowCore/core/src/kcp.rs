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
//! What is deliberately not here: the block cipher KCP can be wrapped in (`crypt`/`key`, `aes` by
//! default), and the FEC. The engine's config has them; this kernel has no other use for either, and a
//! session that silently skipped a cipher the peer is applying would be worse than one that says so.

use kcp::Kcp;
use std::io::{self, Write};
use std::sync::{Arc, Mutex};

/// The default MTU, which is v2ray's and the engine's.
pub const MTU: usize = 1350;
/// The default window, both ways: v2ray's `uplinkCapacity`/`downlinkCapacity` of 128 segments.
pub const WINDOW: u16 = 128;

/// How a node's mKCP is tuned.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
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
        let (nodelay, interval, resend, nc) = match mode.trim().to_ascii_lowercase().as_str() {
            "normal" => (false, 40, 2, false),
            "fast" => (false, 30, 2, false),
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
        })
    }
}

/// What KCP hands to the wire: a queue, because KCP writes whenever it likes and the socket is written
/// when the caller is ready.
#[derive(Clone, Default)]
struct Wire(Arc<Mutex<Vec<u8>>>);

impl Wire {
    fn take(&self) -> Vec<u8> {
        let mut held = self.0.lock().expect("the wire");
        std::mem::take(&mut *held)
    }
}

impl Write for Wire {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        self.0.lock().expect("the wire").extend_from_slice(buf);
        Ok(buf.len())
    }

    fn flush(&mut self) -> io::Result<()> {
        Ok(())
    }
}

/// One KCP conversation.
pub struct Session {
    kcp: Kcp<Wire>,
    wire: Wire,
}

impl Session {
    /// A session for `conv`, which both ends have to agree on: it is the first four bytes of every
    /// segment, and a segment for another conversation is ignored rather than guessed at.
    pub fn new(conv: u32, tune: Tune) -> Result<Session, String> {
        let wire = Wire::default();
        let mut kcp = Kcp::new(conv, wire.clone());
        kcp.set_nodelay(tune.nodelay, tune.interval, tune.resend, tune.nc);
        kcp.set_wndsize(tune.sndwnd, tune.rcvwnd);
        kcp.set_mtu(tune.mtu).map_err(|e| format!("mtu: {e}"))?;
        Ok(Session { kcp, wire })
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
        self.kcp.input(datagram).map_err(|e| e.to_string())
    }

    /// Advance the clock. KCP's retransmission, probing and flushing all hang off this, so a session
    /// that is never updated is a session that only ever sends once.
    pub fn update(&mut self, now_ms: u32) -> Result<(), String> {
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

    /// Segments still in flight, for a report about why a session is waiting.
    pub fn in_flight(&self) -> usize {
        self.kcp.wait_snd()
    }
}

#[cfg(test)]
mod tests {
    use super::*;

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
}
