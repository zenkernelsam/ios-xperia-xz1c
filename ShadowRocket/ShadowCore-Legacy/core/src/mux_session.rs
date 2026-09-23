//! U5's mux session: the smux frames (`crate::mux`) carried by KCP (`crate::kcp`).
//!
//! `crate::mux` is the frame layer and `crate::kcp` is the transport; this is what puts one on the
//! other, and it is small because KCP *preserves message boundaries* - one `send` is one `recv` - so a
//! frame goes out as one message and arrives whole. There is no stream to re-frame here, and a session
//! that treated KCP as a byte stream would be doing work the transport already did.
//!
//! What a session adds on top of the frames is the part the frames do not have: the clock. KCP is
//! timer-driven, so a caller has to `update` it and drain what it wants written; `pump` in the tests is
//! that loop, and any real caller needs one of its own.
//!
//! **Compression is deliberately not here.** The engine links snappy and runs the frames through it
//! unless the node says `nocomp` (`analysis/FORMATS_RECOVERED.md` §2), so a session that ignored it
//! would be wrong in a way that looks like corruption rather than a missing feature. But *where* it
//! sits - one block per mKCP message, or one compressed stream under all of them - is not something the
//! corpus settles: no caller of `snappy::RawCompress` appears outside snappy's own functions, and
//! v2ray's mKCP does it as a connection wrapper while the raw symbol suggests a block. That is the
//! difference between "the text is gzip" and "each line is gzip", and guessing it wrong would be
//! invisible until a peer that is not this kernel looked at the bytes.

use crate::kcp::{Session as Kcp, Tune};
use crate::mux;
use crate::snappy;
use std::collections::{HashMap, VecDeque};

/// The largest frame KCP will carry, which is the largest message a session hands back.
const MAX_FRAME: usize = 64 * 1024;

/// One mux session: frames on KCP, and the queue of frames that have arrived.
pub struct Session {
    kcp: Kcp,
    /// The compression, when the node's KCP settings ask for it. `None` is `nocomp`, and then a frame
    /// is one message; with it, the frames are a *byte stream* inside snappy chunks, which is why
    /// `inbox` exists at all.
    encoder: Option<snappy::Encoder>,
    decoder: Option<snappy::Decoder>,
    /// Bytes decoded out of the compression that are not a whole frame yet.
    inbox: Vec<u8>,
    /// The payloads that have arrived for each stream, in order.
    ///
    /// Per stream rather than one queue, because a session carries many streams at once and their frames
    /// interleave: one shared queue would make a reader for stream 1 stop at stream 2's first frame and
    /// never reach its own bytes.
    arrived: HashMap<u32, VecDeque<Vec<u8>>>,
    /// The control frames that have arrived - a `SYN`, a window update, a `NOP` - for a caller that
    /// wants to see them. Data is not in here: it is what `read` is for.
    control: VecDeque<mux::Frame>,
    /// Streams whose FIN has been seen, so a caller can stop reading one.
    closed: Vec<u32>,
    /// The next stream id this session will open. Streams are opened by the side that starts them, and
    /// the engine numbers them from one.
    next: u32,
}

impl Session {
    /// A session for `conv`, which both ends must agree on - it is the transport's own conversation id.
    pub fn new(conv: u32, tune: Tune) -> Result<Session, String> {
        let compressing = tune.compress;
        Ok(Session {
            kcp: Kcp::new(conv, tune)?,
            encoder: compressing.then(snappy::Encoder::new),
            decoder: compressing.then(snappy::Decoder::new),
            inbox: Vec::new(),
            arrived: HashMap::new(),
            control: VecDeque::new(),
            closed: Vec::new(),
            next: 0,
        })
    }

    /// Open a stream and hand back its id. The `SYN` goes out on the next `update`.
    pub fn open(&mut self) -> Result<u32, String> {
        self.next = self.next.saturating_add(1).max(1);
        let id = self.next;
        self.send(&mux::Frame::syn(id))?;
        Ok(id)
    }

    /// Set the next stream id, for a peer that has opened streams of its own and whose numbering this
    /// session must not collide with.
    pub fn next_stream(&mut self, id: u32) {
        self.next = self.next.max(id);
    }

    /// One stream's bytes, as a `PSH`.
    pub fn payload(&mut self, stream_id: u32, data: &[u8]) -> Result<(), String> {
        self.send(&mux::Frame::psh(stream_id, data)?)
    }

    /// The end of a stream.
    pub fn fin(&mut self, stream_id: u32) -> Result<(), String> {
        self.send(&mux::Frame::fin(stream_id))
    }

    /// A window update: what this side has taken, and what it will still take.
    pub fn window(&mut self, stream_id: u32, consumed: u32, window: u32) -> Result<(), String> {
        self.send(&mux::Frame::update(stream_id, consumed, window))
    }

    /// Whether the peer has ended a stream.
    pub fn is_closed(&self, stream_id: u32) -> bool {
        self.closed.contains(&stream_id)
    }

    /// The bytes that have arrived for a stream, in order, drained.
    pub fn read(&mut self, stream_id: u32) -> Vec<u8> {
        let Some(queue) = self.arrived.get_mut(&stream_id) else {
            return Vec::new();
        };
        let mut out = Vec::new();
        while let Some(payload) = queue.pop_front() {
            out.extend_from_slice(&payload);
        }
        self.arrived.remove(&stream_id);
        out
    }

    /// The next control frame, which is what a caller that watches streams wants to see: the `SYN` that
    /// opens one, a window update, a `NOP`. Data is not here - that is `read`.
    pub fn next_control(&mut self) -> Option<mux::Frame> {
        self.control.pop_front()
    }

    /// Advance the transport's clock, and take whatever has arrived as frames.
    ///
    /// Taking the frames here rather than in `read` is what makes one `update` do all the work a pass
    /// owes: KCP may have several messages ready, and each is one frame.
    pub fn update(&mut self, now_ms: u32) -> Result<(), String> {
        self.kcp.update(now_ms)?;
        let mut buf = vec![0u8; MAX_FRAME];
        while let Some(n) = self.kcp.recv(&mut buf)? {
            // With compression on, a message is part of a byte stream and the frames have to be cut
            // out of it: chunks do not line up with messages, and one message can hold half a frame or
            // three. Without it, a message is a frame.
            let bytes = match self.decoder.as_mut() {
                Some(decoder) => {
                    decoder.feed(&buf[..n])?;
                    let decoded = decoder.take();
                    if decoded.is_empty() {
                        continue;
                    }
                    self.inbox.extend_from_slice(&decoded);
                    std::mem::take(&mut self.inbox)
                }
                None => buf[..n].to_vec(),
            };
            let (frames, used) = mux::parse_all(&bytes)?;
            if used != bytes.len() {
                if self.decoder.is_none() {
                    return Err(format!(
                        "a message of {} bytes held {used} bytes of whole frames; the transport is \
                         message-oriented with compression off, so a partial frame here means the peer \
                         wrote something else",
                        bytes.len()
                    ));
                }
                // Compression on: the rest is the front of the next frame, so keep it.
                self.inbox = bytes[used..].to_vec();
            }
            for frame in frames {
                match frame.command {
                    mux::Command::Psh => self
                        .arrived
                        .entry(frame.stream_id)
                        .or_default()
                        .push_back(frame.payload.clone()),
                    mux::Command::Fin => {
                        self.closed.push(frame.stream_id);
                        self.control.push_back(frame);
                    }
                    mux::Command::Syn => {
                        // A peer that has opened a stream has used that id, so this session's own
                        // numbering moves past it: two sides that both started at one would otherwise
                        // open different streams with the same id.
                        self.next = self.next.max(frame.stream_id);
                        self.control.push_back(frame);
                    }
                    _ => self.control.push_back(frame),
                }
            }
        }
        Ok(())
    }

    /// Hand the transport a datagram from the peer.
    pub fn feed(&mut self, datagram: &[u8]) -> Result<usize, String> {
        self.kcp.feed(datagram)
    }

    /// What the transport wants written, which is usually nothing.
    pub fn drain(&mut self) -> Vec<u8> {
        self.kcp.drain()
    }

    /// The same, still in datagrams - which is the only shape a caller may hand back to a peer that
    /// wears a cipher, because a frame carries no length of its own to split a concatenation on.
    pub fn drain_datagrams(&mut self) -> Vec<Vec<u8>> {
        self.kcp.drain_datagrams()
    }

    /// The conversation id, so a caller can tell two sessions apart.
    pub fn conv(&self) -> u32 {
        self.kcp.conv()
    }

    fn send(&mut self, frame: &mux::Frame) -> Result<(), String> {
        let encoded = frame.encode();
        let message = match self.encoder.as_mut() {
            Some(encoder) => encoder.encode(&encoded),
            None => encoded,
        };
        self.kcp.send(&message)?;
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// Move everything both sessions want to say.
    ///
    /// This is what a real caller has to write for itself: KCP is timer-driven, so a session only moves
    /// when its clock does - and the clock has to be **monotonic**, which is the trap this helper walked
    /// into first. A caller that restarts its clock (a fresh `now` from zero) leaves the session waiting
    /// for a flush time that is in its own future, and it looks exactly like a peer that stopped
    /// answering.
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

    /// The claim of the carriage, end to end: a stream is opened, bytes cross, the stream ends, and both
    /// sides know.
    #[test]
    fn a_stream_crosses_between_two_sessions() {
        let mut a = Session::new(0x0bad_c0de, Tune::default()).expect("a");
        let mut b = Session::new(0x0bad_c0de, Tune::default()).expect("b");

        let id = a.open().expect("open");
        a.payload(id, b"the first part, ").expect("payload");
        a.payload(id, b"and the second").expect("payload");
        a.fin(id).expect("fin");
        let mut now = 0u32;
        pump(&mut a, &mut b, 64, &mut now);

        assert_eq!(
            b.read(id),
            b"the first part, and the second",
            "the bytes arrive in order"
        );
        assert!(b.is_closed(id), "and the end of the stream with them");

        // And the other way, so neither direction is the only one that works.
        let back = b.open().expect("b opens");
        assert_ne!(back, id, "ids are not shared");
        b.payload(back, b"a reply").expect("payload");
        pump(&mut a, &mut b, 64, &mut now);
        assert_eq!(a.read(back), b"a reply");
    }

    /// The compressed path: the same stream, with snappy in between. It is a different shape on the
    /// wire - the frames are a byte stream inside chunks rather than one message each - so it gets its
    /// own test rather than being assumed to follow from the uncompressed one.
    #[test]
    fn a_stream_crosses_with_compression_on() {
        let tune = Tune::default();
        assert!(
            tune.compress,
            "and that is the default: `nocomp` is what has to be asked for"
        );

        let mut a = Session::new(21, tune.clone()).expect("a");
        let mut b = Session::new(21, tune.clone()).expect("b");
        let id = a.open().expect("open");
        // Big enough to span several KCP segments at this MTU, and compressible.
        let body: Vec<u8> = (0..30_000u32).map(|i| (i % 97) as u8).collect();
        a.payload(id, &body).expect("payload");
        a.fin(id).expect("fin");

        let mut now = 0u32;
        pump(&mut a, &mut b, 400, &mut now);
        assert_eq!(
            b.read(id),
            body,
            "and it comes back whole out of the chunks"
        );
        assert!(b.is_closed(id));

        // The other switch, on the same payload: `nocomp` is a setting rather than an assumption.
        let plain = Tune {
            compress: false,
            ..Tune::default()
        };
        let mut c = Session::new(22, plain.clone()).expect("c");
        let mut d = Session::new(22, plain.clone()).expect("d");
        let id = c.open().expect("open");
        c.payload(id, &body).expect("payload");
        let mut now = 0u32;
        pump(&mut c, &mut d, 400, &mut now);
        assert_eq!(
            d.read(id),
            body,
            "and it works with the compression off as well"
        );
    }

    /// Frames for other streams and frames of other kinds are not mixed into a stream's bytes: a session
    /// carries many streams and a caller reads one at a time.
    #[test]
    fn a_stream_only_gets_its_own_bytes() {
        let mut a = Session::new(11, Tune::default()).expect("a");
        let mut b = Session::new(11, Tune::default()).expect("b");

        let first = a.open().expect("open");
        let second = a.open().expect("open");
        a.payload(first, b"one").expect("payload");
        a.payload(second, b"two").expect("payload");
        a.window(first, 3, mux::WINDOW_CAP).expect("window");
        let mut now = 0u32;
        pump(&mut a, &mut b, 64, &mut now);

        assert_eq!(b.read(first), b"one", "the window update is not payload");
        assert_eq!(b.read(second), b"two");
        assert_eq!(b.read(first), b"", "and nothing is handed out twice");
    }

    /// A frame the peer never receives is sent again by the transport, which is the whole reason the
    /// frames ride KCP rather than a plain socket.
    #[test]
    fn a_lost_frame_still_arrives() {
        let mut a = Session::new(12, Tune::default()).expect("a");
        let mut b = Session::new(12, Tune::default()).expect("b");
        let id = a.open().expect("open");
        a.payload(id, b"has to arrive").expect("payload");

        let mut now = 0u32;
        let mut dropped = 0;
        let mut got = None;
        for _ in 0..400 {
            now += 10;
            a.update(now).expect("a update");
            b.update(now).expect("b update");
            for datagram in a.drain_datagrams() {
                // The first two datagrams are thrown away: nothing arrives, so KCP resends.
                if dropped < 2 {
                    dropped += 1;
                } else {
                    b.feed(&datagram).expect("b takes it");
                }
            }
            for datagram in b.drain_datagrams() {
                a.feed(&datagram).expect("a takes the ack");
            }
            let bytes = b.read(id);
            if !bytes.is_empty() {
                got = Some(bytes);
                break;
            }
        }
        assert_eq!(got.as_deref(), Some(&b"has to arrive"[..]));
        assert_eq!(dropped, 2, "and it was the loss the transport covered");
    }

    /// The session's own bookkeeping: a conversation id, and message-oriented reading that refuses a
    /// message that is not the frames it claims to be.
    #[test]
    fn a_message_that_is_not_frames_is_refused() {
        // Without compression, which is the shape this checks: with it on, a message is part of a byte
        // stream and a few stray bytes are simply not a chunk yet - the decoder waits, correctly, and
        // there is nothing to refuse.
        let plain = Tune {
            compress: false,
            ..Tune::default()
        };
        let mut sender = Session::new(13, plain.clone()).expect("sender");
        let mut receiver = Session::new(13, plain.clone()).expect("receiver");
        assert_eq!(receiver.conv(), 13);
        assert!(receiver.next_control().is_none(), "nothing has arrived");
        assert_eq!(receiver.read(1), b"", "and nothing for a stream");

        // A message the peer could not have produced: KCP delivers what was sent and keeps the
        // boundary, so a message whose tail is not a whole frame means the sender is not a session.
        sender.kcp.send(b"\x01\x02\x03").expect("a private poke");
        let mut now = 0u32;
        let mut failed = None;
        for _ in 0..64 {
            now += 10;
            sender.update(now).expect("sender update");
            for datagram in sender.drain_datagrams() {
                receiver.feed(&datagram).expect("it takes it");
            }
            for datagram in receiver.drain_datagrams() {
                sender.feed(&datagram).expect("the ack");
            }
            if let Err(e) = receiver.update(now) {
                failed = Some(e);
                break;
            }
        }
        let e = failed.expect("a message that is not frames is refused");
        assert!(e.contains("whole frames"), "got: {e}");
    }
}
