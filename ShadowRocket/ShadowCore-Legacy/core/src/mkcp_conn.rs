//! mKCP's reliable layer: the part under the segments in `crate::mkcp`.
//!
//! `crate::mkcp` reads and writes v2ray's segment format and nothing else - it was implemented
//! first, and checked against Xray's own `Serialize`/`ReadSegment` through `scripts/mkcp-peer`.
//! This is what sits under it: the numbered, acknowledged, retransmitted stream that the segments
//! carry. It is a port of Xray's `transport/internet/kcp`, read file by file:
//!
//! - `sending.go`: the unacknowledged window in number order, `Flush`'s "due" test
//!   (`current - timeout` in wrapping arithmetic, so a deadline in the future is not due), the
//!   congestion window multiplied by twenty, and the fast-ack rule that pulls a segment's deadline
//!   back by `rto/3` when a later number is acknowledged.
//! - `receiving.go`: the receive window keyed by number, the ack list that holds a number until its
//!   own deadline so a lost ack is repeated without being re-reported, and `next` / `next + window`
//!   as the advertisement a peer uses to size its sending.
//! - `connection.go`: the RTT estimate (RFC 6298 with the `rto * 5 / 4` that Xray adds, capped at
//!   ten seconds), the states a connection moves through, and `ProcessSegment`'s order of business
//!   (the peer's window first, then the numbers).
//!
//! What is deliberately **not** here, because it is a layer above or beside this one:
//!
//! - the obfuscation header (`DLWMkcpObfs`'s DNS/DTLS/SRTP shapes) and Xray's `header`/`security`
//!   (AES) - the plain path is the default on both sides;
//! - FEC, the seed that turns a string into a conversation id, and the kcptun block crypts;
//! - congestion control: the field is present and implemented (it is ten lines) but off by default,
//!   which is what Xray's own protobuf default is;
//! - the smux-over-KCP shape (`crate::mux_session` drives `crate::kcp` for that road, which is the
//!   kcptun one and cannot interop with this).
//!
//! Time is a parameter, not a clock: every call that needs it takes `now` in milliseconds. That is
//! what makes this testable without threads or sleeping, and it is why the module has no locks - one
//! connection is driven by one thread, which is the relay's thread.

use std::collections::BTreeMap;
use std::collections::VecDeque;

use crate::mkcp::{self, Ack, CmdOnly, Command, Data, Option as SegmentOption, Parsed, Segment};
use crate::mkcp_fec;
use crate::mkcp_obfs;
use serde::{Deserialize, Serialize};

/// The knobs the mKCP configuration carries, with the engine's own JSON keys and defaults.
///
/// `-[DLWMkcpConfig initWithJSON:]` reads exactly five of them from the node's `kcpSettings` - `mtu`
/// (default 1350), `tti` (50), `uplinkCapacity` (5), `downlinkCapacity` (20) and `congestion` (false) -
/// and the field names here are its own. It also reads `header` (the fake protocol every datagram wears)
/// and `seed` (a security layer this kernel does not have). `header` is here; `seed`, and any other key
/// the engine does not read, is **refused by name** rather than quietly dropped.
#[derive(Clone, Debug, PartialEq, Eq, Deserialize, Serialize)]
#[serde(default, deny_unknown_fields)]
pub struct Tune {
    /// The datagram size the two ends agree on (`mtu`).
    pub mtu: u32,
    /// How often the connection flushes, in milliseconds (`tti`).
    pub tti: u32,
    /// MiB/s the sender assumes it has, which sizes its in-flight window (`uplinkCapacity`).
    #[serde(rename = "uplinkCapacity")]
    pub uplink: u32,
    /// The same for the receiver, which sizes what it will hold out of order (`downlinkCapacity`).
    #[serde(rename = "downlinkCapacity")]
    pub downlink: u32,
    /// How many bytes may sit in the sending window. Not a `kcpSettings` key: the engine's own mKCP
    /// config does not read one either, so this stays a kernel-side default.
    pub write_buffer: u32,
    /// Whether packet loss moves the congestion window (`congestion`; off is the engine's default too).
    pub congestion: bool,
    /// The fake protocol every datagram wears (`header`), which is the engine's `DLWMkcpObfs` family:
    /// nothing said, or `none`, is no obfuscation at all. Resolved by [`Tune::obfs`], which is where a
    /// name this kernel has no shape for is refused.
    pub header: String,
    /// The forward error correction's shard counts, which are **not** part of this object: the engine's
    /// mKCP config has no such property (`DLWMkcpConfig`), its FEC living on the kcptun config
    /// (`DLWKcpConfig`) instead - so these are the node's own two keys, filled in beside it.
    #[serde(skip)]
    pub datashard: u32,
    #[serde(skip)]
    pub parityshard: u32,
    /// The security layer's seed (`seed`): the AEAD the engine derives from it, inside the
    /// obfuscation.
    pub seed: String,
}

impl Default for Tune {
    fn default() -> Self {
        Tune {
            mtu: 1350,
            tti: 50,
            uplink: 5,
            downlink: 20,
            write_buffer: 2 * 1024 * 1024,
            congestion: false,
            header: String::new(),
            datashard: 0,
            parityshard: 0,
            seed: String::new(),
        }
    }
}

impl Tune {
    /// The fake protocol this node asks for, when it asks for one.
    ///
    /// A name the kernel has no shape for is refused here rather than silently leaving a connection
    /// unobfuscated - which is the failure that would matter, since the peer would be looking for the
    /// header and find a bare KCP packet.
    pub fn obfs(&self) -> Result<Option<mkcp_obfs::Kind>, String> {
        mkcp_obfs::Kind::parse(&self.header)
    }

    /// The shard counts, when this connection carries FEC at all: both have to be positive, which is
    /// the engine's own condition for putting it on.
    pub fn shards(&self) -> Option<(usize, usize)> {
        (self.datashard > 0 && self.parityshard > 0)
            .then_some((self.datashard as usize, self.parityshard as usize))
    }

    /// How much of a datagram the payload may take: the MTU less a data segment's fixed part.
    pub fn mss(&self) -> usize {
        (self.mtu as usize).saturating_sub(mkcp::DATA_OVERHEAD)
    }

    /// How many segments may be in flight before an ack, which is what the peer's window is sized by.
    pub fn sending_in_flight(&self) -> u32 {
        let per_second = 1000 / self.tti.max(1);
        (self.uplink * 1024 * 1024 / self.mtu / per_second).max(8)
    }

    /// How many segments may be held out of order, advertised as `next + this`.
    pub fn receiving_in_flight(&self) -> u32 {
        let per_second = 1000 / self.tti.max(1);
        (self.downlink * 1024 * 1024 / self.mtu / per_second).max(8)
    }

    /// How many segments the sending window may hold at all.
    pub fn sending_buffer(&self) -> u32 {
        self.write_buffer / self.mtu
    }
}

/// Where a connection is, which is a smaller set than Xray's: `Terminating` and its friends are the
/// teardown handshake's states and this kernel ends a flow by closing it.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum State {
    Active,
    /// The application ended its side: segments go out with the close option until the peer answers.
    ReadyToClose,
    /// The peer ended its side.
    PeerClosed,
}

/// One unacknowledged segment, which is what a retransmission is made of.
struct Sent {
    number: u32,
    /// When it was last put on the wire, echoed back by the peer's ack for the RTT estimate.
    timestamp: u32,
    /// When it is worth sending again.
    timeout: u32,
    /// How many times it has been sent, which is what tells a loss from a first transmission.
    transmit: u32,
    payload: Vec<u8>,
}

/// One number waiting to be acknowledged, with the deadline that makes a lost ack repeat.
struct Pending {
    number: u32,
    timestamp: u32,
    /// Not before this time.
    next_flush: u32,
}

/// One end of an mKCP connection.
pub struct Conn {
    conv: u16,
    tune: Tune,
    state: State,

    /// The unacknowledged window, in number order: the front is `first_unacked`.
    window: VecDeque<Sent>,
    first_unacked: u32,
    next_number: u32,
    /// The number the peer said it expects next, which is the far edge of its window.
    remote_next: u32,
    /// The congestion window, in segments, when `congestion` is on.
    control_window: u32,
    /// How many segments have ever been sent from the window, for the loss rate Xray reports.
    total_in_flight: u32,

    /// Received segments the application has not taken yet, by number.
    ///
    /// The map, not a queue: a segment is held until the application reads it, because the number
    /// the acks advertise has to be the *read* frontier rather than the received one. Xray does the
    /// same thing from the other side (`nextNumber` advances in `ReadMultiBuffer`, not in
    /// `ProcessSegment`), and it is what makes the receive window real back-pressure: an application
    /// that stops reading stops the peer, instead of letting it fill memory the reader never takes.
    received: BTreeMap<u32, Vec<u8>>,
    /// What the application has read part of, `off` bytes into the first entry.
    leftover: Option<(Vec<u8>, usize)>,
    /// The number the application reads next, which is what `receiving_next` advertises.
    next_recv: u32,
    /// Numbers received and not yet acknowledged, each with its own retry deadline.
    pending: VecDeque<Pending>,
    /// What the application wrote and the window has not taken yet.
    queued: VecDeque<Vec<u8>>,
    /// Whether anything is waiting to be acknowledged at all, which is when an empty ack is worth
    /// sending (Xray's `dirty`).
    ack_dirty: bool,

    /// RFC 6298's smoothed round trip and its variation, and the timeout they produce.
    srtt: u32,
    variation: u32,
    rto: u32,
    /// The peer's own timeout, which it sends on every command-only segment.
    peer_rto: u32,
    /// The forward error correction, when the tune asked for it: the encoder seals every segment on the
    /// way out, and the decoder rebuilds what the parity allows on the way in.
    fec: Option<(mkcp_fec::Encoder, mkcp_fec::Decoder)>,
    /// The fake protocol header, when the tune asked for one. It wraps the whole datagram, so it is
    /// applied last on the way out and taken off first on the way in.
    security: Option<crate::kcp_crypt::Aead>,
    /// This end's nonce: one per sealed datagram, and the peer reads it off the wire.
    nonce: crate::kcp_crypt::Nonce,
    obfs: Option<mkcp_obfs::Obfs>,

    /// Whether the peer's window moved, which is what Xray answers with a ping: an ack-only stream
    /// has nothing to carry a lost window update.
    window_moved: bool,
}

impl Conn {
    pub fn new(conv: u16, tune: Tune) -> Conn {
        // Read what the tune says before it is moved in: the congestion window is its own field.
        let control_window = tune.sending_in_flight();
        // The two layers this connection may wear, built before the tune is moved in: each comes from
        // what the tune says.
        let fec = tune.shards().and_then(|(data, parity)| {
            // The numbers are validated where the configuration is read (`mkcp_fec::Encoder::new` is the
            // one answer to "can these shards be made at all"), so a pair that got through is a pair that
            // works; anything else simply means no FEC.
            Some((
                mkcp_fec::Encoder::new(data, parity).ok()?,
                mkcp_fec::Decoder::new(data, parity).ok()?,
            ))
        });
        // The name is resolved where the configuration is read, so a shape that got this far is one this
        // kernel has; anything else simply means no header.
        // The security, which the engine builds from the seed: its reader opens it right after
        // the obfuscation header comes off, and its writer seals before that header goes on.
        let security = if tune.seed.is_empty() {
            None
        } else {
            Some(crate::kcp_crypt::Aead::from_seed(&tune.seed))
        };
        let obfs = tune.obfs().ok().flatten().map(mkcp_obfs::Obfs::new);
        Conn {
            conv,
            tune,
            state: State::Active,
            window: VecDeque::new(),
            first_unacked: 0,
            next_number: 0,
            // Xray starts this at 32 rather than 0: the peer's window is unknown until its first
            // segment arrives, and starting at zero would refuse to send anything at all.
            remote_next: 32,
            control_window,
            total_in_flight: 0,
            received: BTreeMap::new(),
            leftover: None,
            next_recv: 0,
            pending: VecDeque::new(),
            queued: VecDeque::new(),
            ack_dirty: false,
            srtt: 0,
            variation: 0,
            rto: 0,
            peer_rto: 0,
            window_moved: false,
            fec,
            obfs,
            security,
            nonce: crate::kcp_crypt::Nonce::default(),
        }
    }

    pub fn conv(&self) -> u16 {
        self.conv
    }

    pub fn state(&self) -> State {
        self.state
    }

    pub fn mss(&self) -> usize {
        self.tune.mss()
    }

    /// The fake protocol this connection wears, for a caller that reports it rather than guessing.
    pub fn obfs_kind(&self) -> Option<&'static str> {
        self.obfs.as_ref().map(|obfs| obfs.kind().name())
    }

    /// The timeout in use: zero until an ack has been measured, which Xray treats as "no estimate".
    pub fn rto(&self) -> u32 {
        self.rto
    }

    pub fn srtt(&self) -> u32 {
        self.srtt
    }

    /// Segments written but not acknowledged.
    pub fn in_flight(&self) -> usize {
        self.window.len()
    }

    /// Whether the application can write anything at all, which is unbounded for Xray's queue and
    /// bounded here by the size of the sending window.
    pub fn can_write(&self) -> bool {
        (self.window.len() + self.queued.len()) as u32 <= self.tune.sending_buffer()
    }

    /// End the application's side. Everything already written is still sent (and retransmitted until
    /// acknowledged), and each segment carries the close option so the peer learns why the stream is
    /// finishing.
    pub fn shutdown_write(&mut self) {
        if self.state == State::Active {
            self.state = State::ReadyToClose;
        }
    }

    /// How long until something is due - a retransmission, a repeated ack, or a keepalive. `None`
    /// when nothing is pending, which is the state an idle connection is in.
    ///
    /// A caller that owns the socket uses this to size its wait, so a retransmission is not late by
    /// whatever a fixed poll timeout happens to be.
    pub fn next_timeout(&self, now: u32) -> Option<u32> {
        let soonest = |so_far: Option<u32>, when: u32| -> Option<u32> {
            // A deadline in the past - or one more than half the clock away, which is a wrapped one -
            // is due now.
            let wait = if due(now, when) {
                0
            } else {
                when.wrapping_sub(now)
            };
            Some(so_far.map_or(wait, |best| best.min(wait)))
        };
        let mut best = None;
        for sent in &self.window {
            best = soonest(best, sent.timeout);
        }
        for one in &self.pending {
            best = soonest(best, one.next_flush);
        }
        best
    }

    /// Queue payload for the peer, in `mss` pieces, and return how many bytes were taken.
    ///
    /// Zero means the window is full: the caller should come back after [`Conn::flush`] has drained
    /// it, which is the back-pressure this layer owes the relay above it.
    pub fn write(&mut self, payload: &[u8]) -> usize {
        if !self.can_write() {
            return 0;
        }
        let mut taken = 0;
        while taken < payload.len() {
            let end = (taken + self.tune.mss()).min(payload.len());
            self.queued.push_back(payload[taken..end].to_vec());
            taken = end;
        }
        taken
    }

    /// Take whatever the peer has delivered, in order.
    ///
    /// This is what moves the advertised window: a segment is only ever counted as delivered here.
    pub fn read(&mut self, out: &mut [u8]) -> usize {
        if out.is_empty() {
            return 0;
        }
        if let Some((buf, off)) = self.leftover.as_mut() {
            let n = (buf.len() - *off).min(out.len());
            out[..n].copy_from_slice(&buf[*off..*off + n]);
            *off += n;
            if *off >= buf.len() {
                self.leftover = None;
            }
            return n;
        }
        let Some(front) = self.received.remove(&self.next_recv) else {
            return 0;
        };
        self.next_recv = self.next_recv.wrapping_add(1);
        let n = front.len().min(out.len());
        out[..n].copy_from_slice(&front[..n]);
        if n < front.len() {
            self.leftover = Some((front, n));
        }
        n
    }

    /// Whether the application has something to read.
    pub fn has_data(&self) -> bool {
        self.leftover.is_some() || self.received.contains_key(&self.next_recv)
    }

    /// Whether the peer ended its side and everything it sent has been taken.
    pub fn peer_ended(&self) -> bool {
        self.state == State::PeerClosed && !self.has_data()
    }

    /// Take one datagram from the peer.
    ///
    /// One segment per datagram is what Xray's reader assumes (its writer emits one), and a segment
    /// that does not parse is refused rather than guessed at: the datagram is the unit, so there is
    /// nothing to resynchronise to.
    pub fn recv(&mut self, datagram: &[u8], now: u32) -> Result<(), String> {
        // The header comes off first, whatever is inside it: it is the outermost layer on the wire.
        let datagram = match &self.obfs {
            Some(obfs) => match obfs.strip(datagram) {
                Some(at) => &datagram[at..],
                // Not even a header, so this is not one of this connection's datagrams.
                None => return Ok(()),
            },
            None => datagram,
        };
        // Then the security, and a frame whose tag does not agree is dropped rather than parsed - which
        // is what the engine's reader does too.
        let opened: Vec<u8> = match &self.security {
            Some(security) => match security.open(datagram) {
                Ok(plaintext) => plaintext,
                Err(_) => return Ok(()),
            },
            None => datagram.to_vec(),
        };
        if self.fec.is_some() {
            return self.recv_fec(&opened, now);
        }
        self.recv_segment(&opened, now)
    }

    /// With FEC on, a datagram is one FEC packet: a data packet's segment goes to the connection, and
    /// so does anything the parity lets the decoder rebuild. A parity packet on its own carries no
    /// segment, and a datagram whose type is neither is not this layer's at all.
    fn recv_fec(&mut self, datagram: &[u8], now: u32) -> Result<(), String> {
        if datagram.len() < mkcp_fec::SEGMENT_OFFSET {
            return Ok(());
        }
        let kind = u16::from_le_bytes([datagram[4], datagram[5]]);
        if kind == mkcp_fec::TYPE_DATA {
            self.recv_segment(&datagram[mkcp_fec::SEGMENT_OFFSET..], now)?;
        } else if kind != mkcp_fec::TYPE_PARITY {
            return Ok(());
        }
        let recovered = match self.fec.as_mut() {
            Some((_, decoder)) => decoder.input(datagram),
            None => None,
        };
        if let Some(shards) = recovered {
            for shard in shards {
                // A rebuilt codeword is `[size][segment]`: the region the parity covers, which is what
                // the engine's own reader subtracts two from as well.
                if shard.len() > mkcp_fec::SIZE_FIELD {
                    self.recv_segment(&shard[mkcp_fec::SIZE_FIELD..], now)?;
                }
            }
        }
        Ok(())
    }

    fn recv_segment(&mut self, datagram: &[u8], now: u32) -> Result<(), String> {
        match mkcp::parse(datagram)? {
            // A datagram that has not fully arrived is not an error; a keeper waits for the rest.
            Parsed::NeedMore => Ok(()),
            Parsed::Segment(segment, _) => {
                if segment.conv() != self.conv {
                    // Another conversation's datagram, which happens on a shared socket.
                    return Ok(());
                }
                match segment {
                    Segment::Data(data) => self.on_data(data, now),
                    Segment::Ack(ack) => self.on_ack(ack, now),
                    Segment::CmdOnly(cmd) => self.on_command(cmd, now),
                }
                Ok(())
            }
        }
    }

    fn on_data(&mut self, data: Data, now: u32) {
        // The peer's sending-next is where its window starts, and clearing our ack list below that
        // is how a lost ack stops being repeated: its own retransmission covers it.
        self.clear_pending(data.sending_next);
        let idx = data.number.wrapping_sub(self.next_recv);
        if idx >= self.tune.receiving_in_flight() {
            // Outside the window: not our number yet (or one we have moved past).
            return;
        }
        self.pending.push_back(Pending {
            number: data.number,
            timestamp: data.timestamp,
            next_flush: now,
        });
        self.ack_dirty = true;
        // Held until the application reads it - and a duplicate is simply dropped, because the
        // window is numbered rather than counted.
        self.received.entry(data.number).or_insert(data.payload);
    }

    fn on_ack(&mut self, ack: Ack, now: u32) {
        if self.remote_next < ack.receiving_window {
            self.remote_next = ack.receiving_window;
        }
        self.clear_window(ack.receiving_next);
        if ack.numbers.is_empty() {
            return;
        }
        // Xray initialises this to zero and only moves it when a *larger* number is acknowledged, so
        // segment zero - the first one any connection sends - never produces a measurement. That is
        // what the estimate of a fresh connection stays unset until its second segment is acked.
        let mut max_acked = 0u32;
        let mut removed = false;
        for number in &ack.numbers {
            if self.remove_sent(*number) {
                removed = true;
            }
            if max_acked < *number {
                max_acked = *number;
            }
        }
        if removed && max_acked > 0 {
            self.fast_ack(max_acked);
            // Xray keeps the measurement to a sane age rather than timing an ancient segment.
            if now.wrapping_sub(ack.timestamp) < 10_000 {
                self.update_rtt(now.wrapping_sub(ack.timestamp));
            }
        }
    }

    fn on_command(&mut self, cmd: CmdOnly, _now: u32) {
        if cmd.peer_rto != 0 {
            self.peer_rto = cmd.peer_rto;
        }
        // A terminate is the peer saying it is done: its side of the stream ends here. A ping (or
        // anything else Xray may add) is answered by the next flush's own numbers.
        if cmd.command == Command::Other(2) {
            self.state = State::PeerClosed;
        }
    }

    /// Drop the numbers below a sending-next, which is what an ack's `ReceivingNext` means.
    fn clear_pending(&mut self, below: u32) {
        self.pending.retain(|one| one.number >= below);
    }

    /// Drop the unacknowledged segments below the peer's `ReceivingNext`.
    fn clear_window(&mut self, below: u32) {
        while let Some(front) = self.window.front() {
            if front.number >= below {
                break;
            }
            self.window.pop_front();
        }
        self.find_first_unacked();
    }

    fn remove_sent(&mut self, number: u32) -> bool {
        // Below the window base, or past what has been written: neither is in the window.
        if number.wrapping_sub(self.first_unacked) > 0x7FFF_FFFF
            || number.wrapping_sub(self.next_number) < 0x7FFF_FFFF
        {
            return false;
        }
        let Some(at) = self.window.iter().position(|sent| sent.number == number) else {
            return false;
        };
        self.window.remove(at);
        if self.total_in_flight > 0 {
            self.total_in_flight -= 1;
        }
        self.find_first_unacked();
        true
    }

    fn find_first_unacked(&mut self) {
        let before = self.first_unacked;
        self.first_unacked = match self.window.front() {
            Some(sent) => sent.number,
            None => self.next_number,
        };
        if before != self.first_unacked {
            self.window_moved = true;
        }
    }

    /// The fast-ack rule: a segment before the acknowledged number that has already been sent has
    /// its deadline pulled back by a third of the timeout, so a gap is filled sooner than the
    /// timeout would.
    fn fast_ack(&mut self, number: u32) {
        let rto = self.rto.max(1);
        for sent in self.window.iter_mut() {
            if sent.number >= number {
                break;
            }
            if sent.transmit > 0 && sent.timeout > rto / 3 {
                sent.timeout -= rto / 3;
            }
        }
    }

    /// RFC 6298's estimate, with the two things Xray adds: the timeout is `rto * 5 / 4` and it is
    /// capped at ten seconds.
    ///
    /// Xray's `minRtt` field is never written by anything, so its branch (`srtt = minRtt` when the
    /// estimate dips below it, and `+variation` rather than `+4 * variation`) always takes the
    /// `minRtt == 0` side. That is why there is no such field here.
    fn update_rtt(&mut self, rtt: u32) {
        if rtt > 0x7FFF_FFFF {
            return;
        }
        if self.srtt == 0 {
            self.srtt = rtt;
            self.variation = rtt / 2;
        } else {
            let delta = self.srtt.abs_diff(rtt);
            self.variation = (3 * self.variation + delta) / 4;
            self.srtt = (7 * self.srtt + rtt) / 8;
        }
        let rto = (self.srtt + 4 * self.variation).min(10_000);
        self.rto = rto * 5 / 4;
    }

    /// Everything that should go on the wire now, as datagrams.
    ///
    /// A retransmission, a first transmission and an ack are all here, because Xray flushes them
    /// from one place on one timer - and the caller sends what comes back without looking at it.
    pub fn flush(&mut self, now: u32, out: &mut Vec<Vec<u8>>) {
        self.flush_acks(now, out);
        self.flush_sending(now, out);
        if self.window_moved && !self.window.is_empty() {
            // The window base moved: say so, because a lost ack would otherwise leave the peer
            // waiting for a number that has been acknowledged.
            self.window_moved = false;
            out.push(self.command(Command::Other(3), false, now));
        }
        if let Some((encoder, _)) = self.fec.as_mut() {
            // Every segment becomes a data packet, and a full set adds its parity packets. One packet
            // per datagram, which is what kcp-go's own output does: the parity is what makes a lost
            // datagram recoverable without a retransmission.
            // kcp-go's own gate is `now - latest < rto`, and its `rto` is `IKCP_RTO_DEF` (200ms) until a
            // round trip has been measured - with the zero this connection starts at, no set would ever
            // be worth protecting.
            let rto = u64::from(self.rto.max(200));
            let segments = std::mem::take(out);
            for segment in segments {
                out.extend(encoder.seal(&segment, u64::from(now), rto));
            }
        }
        if let Some(security) = self.security.as_ref() {
            // `writeSegment:` seals and only then serialises the header, so what the header covers is
            // the ciphertext rather than the other way round.
            let mut sealed = Vec::with_capacity(out.len());
            for datagram in out.drain(..) {
                let nonce = self.nonce.advance();
                sealed.push(security.seal(&nonce, &datagram));
            }
            *out = sealed;
        }
        if let Some(obfs) = self.obfs.as_mut() {
            // Last on the way out: the header is what a filter sees first.
            for datagram in out.iter_mut() {
                obfs.wrap(datagram);
            }
        }
    }

    fn flush_acks(&mut self, now: u32, out: &mut Vec<Vec<u8>>) {
        if self.pending.is_empty() && !self.ack_dirty {
            return;
        }
        // Only the numbers whose own deadline has passed go out in this segment. Xray also repeats
        // the not-yet-due ones when there is room in the segment, which fills a gap sooner; every
        // number is answered either way, so this is left out rather than guessed at.
        let rto = self.rto.max(1);
        let mut numbers = Vec::new();
        let mut latest = 0u32;
        for one in self.pending.iter_mut() {
            if !due(now, one.next_flush) {
                continue;
            }
            if numbers.len() >= mkcp::ACK_NUMBERS {
                break;
            }
            numbers.push(one.number);
            latest = one.timestamp;
            one.next_flush = now + (rto / 2).max(20);
        }
        if numbers.is_empty() && !self.ack_dirty {
            return;
        }
        self.ack_dirty = false;
        let ack = Ack {
            conv: self.conv,
            option: if self.state == State::ReadyToClose {
                SegmentOption::Close
            } else {
                SegmentOption::None
            },
            receiving_window: self.next_recv.wrapping_add(self.tune.receiving_in_flight()),
            receiving_next: self.next_recv,
            timestamp: latest,
            numbers,
        };
        out.push(Segment::Ack(ack).encode());
    }

    fn flush_sending(&mut self, now: u32, out: &mut Vec<Vec<u8>>) {
        // Take what the application queued into the window, in order, as far as it goes.
        while !self.queued.is_empty() {
            if self.window.len() as u32 > self.tune.sending_buffer() {
                break;
            }
            let payload = self.queued.pop_front().expect("the front is there");
            self.window.push_back(Sent {
                number: self.next_number,
                timestamp: now,
                // Due immediately: a first transmission has no deadline to wait for.
                timeout: now,
                transmit: 0,
                payload,
            });
            self.next_number = self.next_number.wrapping_add(1);
        }
        if self.window.is_empty() {
            return;
        }
        // Xray's window arithmetic: the in-flight size, the peer's window, and the congestion
        // window, multiplied by twenty because the visit below spends one per segment.
        let mut cwnd = self.tune.sending_in_flight();
        let peer = self.remote_next.wrapping_sub(self.first_unacked);
        if cwnd > peer {
            cwnd = peer;
        }
        if self.tune.congestion && cwnd > self.control_window {
            cwnd = self.control_window;
        }
        cwnd = cwnd.saturating_mul(20);

        let rto = self.rto.max(1);
        let mut lost = 0u32;
        let mut sent_now = 0u32;
        let mut datagrams = Vec::new();
        for sent in self.window.iter_mut() {
            if !due(now, sent.timeout) {
                continue;
            }
            if sent.transmit == 0 {
                self.total_in_flight += 1;
            } else {
                lost += 1;
            }
            sent.timeout = now.wrapping_add(rto);
            sent.timestamp = now;
            sent.transmit += 1;
            datagrams.push(
                Segment::Data(Data {
                    conv: self.conv,
                    option: if self.state == State::ReadyToClose {
                        SegmentOption::Close
                    } else {
                        SegmentOption::None
                    },
                    timestamp: now,
                    number: sent.number,
                    sending_next: self.first_unacked,
                    payload: sent.payload.clone(),
                })
                .encode(),
            );
            sent_now += 1;
            if sent_now >= cwnd {
                break;
            }
        }
        if self.tune.congestion && !datagrams.is_empty() && self.total_in_flight > 0 && lost > 0 {
            self.on_packet_loss(lost * 100 / self.total_in_flight);
        }
        out.extend(datagrams);
    }

    /// Xray's congestion response: a lossy pass shrinks the control window by a quarter, a clean
    /// one grows it, and it never goes below sixteen segments or above twice the in-flight size.
    fn on_packet_loss(&mut self, loss_rate: u32) {
        if loss_rate >= 15 {
            self.control_window = 3 * self.control_window / 4;
        } else if loss_rate <= 5 {
            self.control_window += self.control_window / 4;
        }
        self.control_window = self.control_window.max(16);
        let cap = 2 * self.tune.sending_in_flight();
        if self.control_window > cap {
            self.control_window = cap;
        }
    }

    fn command(&self, command: Command, close: bool, _now: u32) -> Vec<u8> {
        Segment::CmdOnly(CmdOnly {
            conv: self.conv,
            command,
            option: if close {
                SegmentOption::Close
            } else {
                SegmentOption::None
            },
            sending_next: self.first_unacked,
            receiving_next: self.next_recv,
            peer_rto: self.rto,
        })
        .encode()
    }

    /// Tell the peer the connection is over, if it is.
    pub fn shutdown(&mut self, now: u32, out: &mut Vec<Vec<u8>>) {
        if self.state != State::ReadyToClose {
            self.shutdown_write();
        }
        self.flush(now, out);
        out.push(self.command(Command::Other(2), true, now));
    }
}

/// Whether a deadline is in the past, in the wrapping arithmetic both ends use.
fn due(now: u32, when: u32) -> bool {
    now.wrapping_sub(when) < 0x7FFF_FFFF
}

#[cfg(test)]
mod tests {
    use super::*;

    /// A pair of connections and a clock, with datagrams carried by hand.
    struct Link {
        a: Conn,
        b: Conn,
        now: u32,
    }

    /// The same pair, with FEC on: the engine's `datashard`/`parityshard`, off unless both are set.
    fn fec_link(data: u32, parity: u32) -> Link {
        let tune = Tune {
            datashard: data,
            parityshard: parity,
            ..Tune::default()
        };
        Link {
            a: Conn::new(1, tune.clone()),
            b: Conn::new(1, tune),
            now: 0,
        }
    }

    /// The same pair, with the engine's `seed` on: the security layer, inside the obfuscation.
    fn seeded_link(seed: &str) -> Link {
        let tune = Tune {
            seed: seed.to_string(),
            ..Tune::default()
        };
        Link {
            a: Conn::new(1, tune.clone()),
            b: Conn::new(1, tune),
            now: 0,
        }
    }

    /// The same pair, with the tune asking for a header.
    fn obfs_link(header: &str) -> Link {
        let tune = Tune {
            header: header.to_string(),
            ..Tune::default()
        };
        Link {
            a: Conn::new(1, tune.clone()),
            b: Conn::new(1, tune),
            now: 0,
        }
    }

    impl Link {
        fn new() -> Link {
            let tune = Tune::default();
            Link {
                a: Conn::new(1, tune.clone()),
                b: Conn::new(1, tune),
                now: 0,
            }
        }

        /// Move everything either side wants to send, as many times as it takes for both to go
        /// quiet, which is what a relay does over time.
        fn settle(&mut self) -> usize {
            let mut moved = 0;
            for _ in 0..64 {
                let mut out = Vec::new();
                self.now += 1;
                self.a.flush(self.now, &mut out);
                for datagram in out {
                    self.b.recv(&datagram, self.now).expect("b reads it");
                    moved += 1;
                }
                let mut out = Vec::new();
                self.b.flush(self.now, &mut out);
                for datagram in out {
                    self.a.recv(&datagram, self.now).expect("a reads it");
                    moved += 1;
                }
                if self.a.in_flight() == 0 && self.b.in_flight() == 0 {
                    break;
                }
            }
            moved
        }
    }

    /// A datagram wears the header the tune asked for, which is the outermost layer - and the receiver
    /// takes it off before anything else.
    #[test]
    fn a_datagram_wears_the_header_the_tune_asked_for() {
        let mut link = obfs_link("wireguard");
        assert_eq!(link.a.write(b"a message"), 9);
        let mut out = Vec::new();
        link.now += 1;
        link.a.flush(link.now, &mut out);
        assert!(!out.is_empty());
        assert_eq!(
            &out[0][..4],
            &[0x04, 0x00, 0x00, 0x00],
            "the shape's own bytes"
        );
        assert!(
            mkcp::parse(&out[0][4..]).is_ok(),
            "with the segment behind the header"
        );

        for datagram in &out {
            link.b.recv(datagram, link.now).expect("b reads it");
        }
        let mut got = [0u8; 32];
        let n = link.b.read(&mut got);
        assert_eq!(&got[..n], b"a message", "and it comes off on the way in");
    }

    /// The two layers are layers apart: the FEC packet sits inside the header, and a datagram that never
    /// arrives is still rebuilt from the parity.
    #[test]
    fn the_header_and_the_parity_are_layers_apart() {
        let tune = Tune {
            header: "srtp".to_string(),
            datashard: 4,
            parityshard: 2,
            ..Tune::default()
        };
        let mut link = Link {
            a: Conn::new(1, tune.clone()),
            b: Conn::new(1, tune),
            now: 0,
        };
        let body = vec![b'z'; link.a.mss() * 4];
        assert_eq!(link.a.write(&body), body.len());

        let mut sent = Vec::new();
        link.now += 1;
        link.a.flush(link.now, &mut sent);
        assert!(
            sent.len() >= 6,
            "four data packets and their parity, not {}",
            sent.len()
        );
        // Header, then the FEC packet, then the segment.
        assert_eq!(&sent[0][..2], &[0xb5, 0xe8], "srtp's header word first");
        assert_eq!(
            u16::from_le_bytes([sent[0][8], sent[0][9]]),
            mkcp_fec::TYPE_DATA,
            "then the FEC packet's type"
        );
        let dropped = sent
            .iter()
            .position(|datagram| {
                u16::from_le_bytes([datagram[8], datagram[9]]) == mkcp_fec::TYPE_DATA
                    && u32::from_le_bytes(datagram[4..8].try_into().expect("four bytes")) == 1
            })
            .expect("a data packet to lose");
        for (at, datagram) in sent.iter().enumerate() {
            if at == dropped {
                continue;
            }
            link.b.recv(datagram, link.now).expect("b reads it");
        }

        let mut got = vec![0u8; body.len()];
        let mut total = 0;
        while total < body.len() {
            let n = link.b.read(&mut got[total..]);
            if n == 0 {
                break;
            }
            total += n;
        }
        assert_eq!(
            total,
            body.len(),
            "the lost datagram was rebuilt behind the header"
        );
        assert_eq!(&got[..total], &body[..]);
    }

    /// The tune's header name is resolved where it is used: a shape this kernel has is a shape, and one
    /// it does not is an error.
    #[test]
    fn the_header_name_reaches_the_connection() {
        assert_eq!(obfs_link("dtls").a.obfs_kind(), Some("dtls"));
        assert_eq!(
            Link::new().a.obfs_kind(),
            None,
            "nothing asked for, nothing worn"
        );
        let e = Tune {
            header: "dns".to_string(),
            ..Tune::default()
        }
        .obfs()
        .expect_err("not a fixed header");
        assert!(e.contains("not implemented"), "got: {e}");
    }

    /// The shard counts are the tune's, and FEC is on only when both of them are positive - the
    /// engine's own gate.
    #[test]
    fn the_shard_counts_come_from_the_tune_and_need_both_numbers() {
        assert_eq!(Tune::default().shards(), None, "off by default");
        assert_eq!(
            Tune {
                datashard: 5,
                parityshard: 0,
                ..Tune::default()
            }
            .shards(),
            None
        );
        assert_eq!(
            Tune {
                datashard: 0,
                parityshard: 3,
                ..Tune::default()
            }
            .shards(),
            None
        );
        assert_eq!(
            Tune {
                datashard: 5,
                parityshard: 3,
                ..Tune::default()
            }
            .shards(),
            Some((5, 3))
        );
    }

    /// The tune is what the node's `kcpSettings` says, read under the engine's own keys - and a key this
    /// kernel has no layer for is refused rather than dropped.
    #[test]
    fn the_tune_is_read_under_the_engines_own_json_keys() {
        let tune: Tune = serde_json::from_str(
            r#"{"mtu":1300,"tti":20,"uplinkCapacity":3,"downlinkCapacity":9,"congestion":true}"#,
        )
        .expect("the engine's own keys");
        assert_eq!(tune.mtu, 1300);
        assert_eq!(tune.tti, 20);
        assert_eq!(tune.uplink, 3);
        assert_eq!(tune.downlink, 9);
        assert!(tune.congestion);
        assert_eq!(tune.write_buffer, Tune::default().write_buffer, "not a key");
        assert_eq!(tune.shards(), None, "and FEC is not in this object");

        // An empty object gives the engine's defaults, which is what `initWithJSON:` falls back to.
        let empty: Tune = serde_json::from_str("{}").expect("defaults");
        assert_eq!(
            (empty.mtu, empty.tti, empty.uplink, empty.downlink),
            (1350, 50, 5, 20)
        );
        assert!(!empty.congestion);

        // `header` is a key that method reads and this kernel now has shapes for; `seed` is one it reads
        // and this kernel has no layer for, so that one is refused by name rather than quietly dropped.
        let header: Tune =
            serde_json::from_str(r#"{"header":"wechat-video"}"#).expect("a shape it has");
        assert_eq!(
            header.obfs().expect("a shape"),
            Some(mkcp_obfs::Kind::Wechat)
        );
        let seeded: Tune = serde_json::from_str(r#"{"seed":"a seed"}"#).expect("a key it reads");
        assert_eq!(seeded.seed, "a seed", "which is what turns the security on");
        assert!(
            serde_json::from_str::<Tune>(r#"{"obfs":"srtp"}"#).is_err(),
            "and a key the engine does not read is not one either"
        );
    }

    /// The security is inside the obfuscation, which is where the engine has it: its writer seals and
    /// only then serialises the header, and its reader takes the header off before it opens. The two
    /// ends that share a seed read each other, and one that shares nothing gets nothing.
    #[test]
    fn the_seed_seals_inside_the_header_and_only_the_pair_reads_it() {
        let tune = Tune {
            header: "dtls".to_string(),
            seed: "a seed".to_string(),
            ..Tune::default()
        };
        let mut left = Conn::new(1, tune.clone());
        let mut right = Conn::new(1, tune);
        let mut wrong = Conn::new(
            1,
            Tune {
                header: "dtls".to_string(),
                seed: "another seed".to_string(),
                ..Tune::default()
            },
        );

        left.write(b"GET / HTTP/1.0");
        let mut out = Vec::new();
        left.flush(1, &mut out);
        assert!(
            !out.is_empty(),
            "a connection with something to say says it"
        );
        for datagram in &out {
            assert!(
                datagram.len() > 13 + crate::kcp_crypt::NONCE_SIZE + crate::kcp_crypt::TAG_SIZE,
                "the header, a nonce and a tag at least, got {} bytes",
                datagram.len()
            );
            assert!(
                !datagram.windows(13).any(|w| w == b"GET / HTTP/1.0"),
                "the segment went out in the clear"
            );
        }

        let mut answered = Vec::new();
        let mut nothing = Vec::new();
        for now in 2..40 {
            right.recv(&out[0], now).expect("the pair reads it");
            right.flush(now, &mut answered);
            wrong
                .recv(&out[0], now)
                .expect("a frame that does not open is not an error");
            wrong.flush(now, &mut nothing);
            if !answered.is_empty() {
                break;
            }
        }
        assert!(
            !answered.is_empty(),
            "the segment arrived, so there is an ack"
        );
        assert!(nothing.is_empty(), "the wrong seed has nothing to say");
    }

    /// What FEC changes on the wire: without it a datagram is a bare KCP segment, with it every
    /// datagram is one FEC packet with the segment behind its header.
    #[test]
    fn the_wire_is_bare_segments_without_fec_and_fec_packets_with_it() {
        let mut plain = Link::new();
        assert_eq!(plain.a.write(b"a message"), 9);
        let mut out = Vec::new();
        plain.now += 1;
        plain.a.flush(plain.now, &mut out);
        assert!(!out.is_empty());
        assert!(
            matches!(mkcp::parse(&out[0]), Ok(Parsed::Segment(..))),
            "a plain connection sends segments"
        );

        let mut wrapped = fec_link(4, 2);
        assert_eq!(wrapped.a.write(b"a message"), 9);
        let mut out = Vec::new();
        wrapped.now += 1;
        wrapped.a.flush(wrapped.now, &mut out);
        assert!(!out.is_empty());
        assert_eq!(
            u16::from_le_bytes([out[0][4], out[0][5]]),
            mkcp_fec::TYPE_DATA,
            "and a connection with FEC sends FEC packets"
        );
        assert!(
            mkcp::parse(&out[0][mkcp_fec::SEGMENT_OFFSET..]).is_ok(),
            "with the segment behind the FEC header"
        );
    }

    /// The point of FEC: a datagram that never arrives costs no retransmission, so the message still
    /// arrives in the same round.
    #[test]
    fn a_lost_datagram_costs_no_retransmission_when_fec_is_on() {
        // Four data shards and two of parity: a set is four segments, so one lost datagram is
        // recoverable.
        let mut link = fec_link(4, 2);
        let body = vec![b'q'; link.a.mss() * 4];
        assert_eq!(link.a.write(&body), body.len());

        let mut sent = Vec::new();
        link.now += 1;
        link.a.flush(link.now, &mut sent);
        assert!(
            sent.len() >= 6,
            "four data packets and their parity, not {}",
            sent.len()
        );
        // One data packet of the first set never arrives.
        let dropped = sent
            .iter()
            .position(|datagram| {
                u16::from_le_bytes([datagram[4], datagram[5]]) == mkcp_fec::TYPE_DATA
                    && u32::from_le_bytes(datagram[..4].try_into().expect("four bytes")) == 1
            })
            .expect("a data packet to lose");
        for (at, datagram) in sent.iter().enumerate() {
            if at == dropped {
                continue;
            }
            link.b.recv(datagram, link.now).expect("b reads it");
        }

        // The sender is not pumped again: what the receiver has is what arrived, plus what the parity
        // rebuilt.
        let mut got = vec![0u8; body.len()];
        let mut total = 0;
        while total < body.len() {
            let n = link.b.read(&mut got[total..]);
            if n == 0 {
                break;
            }
            total += n;
        }
        assert_eq!(
            total,
            body.len(),
            "the lost datagram came back out of the parity"
        );
        assert_eq!(&got[..total], &body[..]);
    }

    /// A message has to cross, in order, however the datagrams fall.
    #[test]
    fn a_message_crosses_between_two_connections() {
        let mut link = Link::new();
        let body = b"the quick brown fox jumps over the lazy dog";
        assert_eq!(link.a.write(body), body.len());
        link.settle();

        let mut got = [0u8; 128];
        let n = link.b.read(&mut got);
        assert_eq!(&got[..n], body);
        assert_eq!(link.a.in_flight(), 0, "and the ack emptied the window");
        // The first segment's ack is number zero, which the estimate does not move (see `on_ack`),
        // so the round trip is still unmeasured at this point - which is Xray's own shape.
        assert_eq!(link.a.rto(), 0);

        // A second message, and now a number above zero is acknowledged - so this is where the
        // estimate is finally made. The ack leaves thirty milliseconds after the segment did, and
        // what the connection reports is that thirty.
        assert_eq!(link.a.write(body), body.len());
        let mut out = Vec::new();
        link.now += 1;
        link.a.flush(link.now, &mut out);
        for datagram in &out {
            link.b.recv(datagram, link.now).expect("b reads it");
        }
        link.now += 30;
        let mut back = Vec::new();
        link.b.flush(link.now, &mut back);
        for datagram in &back {
            link.a.recv(datagram, link.now).expect("a reads it");
        }
        assert_eq!(link.a.srtt(), 30, "the round trip that was measured");
        assert!(
            link.a.rto() > link.a.srtt(),
            "and a timeout above it: {}",
            link.a.rto()
        );
        let n = link.b.read(&mut got);
        assert_eq!(&got[..n], body);
    }

    /// A message larger than a segment is carried as several, in order.
    #[test]
    fn a_message_bigger_than_a_segment_arrives_in_order() {
        let mut link = Link::new();
        let body: Vec<u8> = (0..(link.a.mss() * 3 + 7)).map(|i| i as u8).collect();
        assert_eq!(link.a.write(&body), body.len());
        link.settle();

        let mut got = vec![0u8; body.len() + 16];
        let mut filled = 0;
        loop {
            let n = link.b.read(&mut got[filled..]);
            if n == 0 {
                break;
            }
            filled += n;
        }
        assert_eq!(filled, body.len());
        assert_eq!(&got[..filled], &body[..]);
    }

    /// A datagram that is lost is sent again, and the stream is still in order.
    #[test]
    fn a_lost_datagram_is_sent_again() {
        let mut link = Link::new();
        let body = b"lost one datagram on the way";
        assert_eq!(link.a.write(body), body.len());

        // The first pass: everything a sends is dropped except the last datagram, so b sees a gap.
        let mut out = Vec::new();
        link.now += 1;
        link.a.flush(link.now, &mut out);
        assert!(!out.is_empty());
        let dropped = out[0].clone();
        for datagram in out.iter().skip(1) {
            link.b.recv(datagram, link.now).expect("b reads it");
        }
        // b acknowledges what it got, and a is left with one segment outstanding.
        let mut back = Vec::new();
        link.b.flush(link.now, &mut back);
        for datagram in &back {
            link.a.recv(datagram, link.now).expect("a reads it");
        }
        assert_eq!(link.a.in_flight(), 1, "one segment is unacknowledged");

        // The timeout passes, and a puts that segment on the wire again. The bytes differ from the
        // first attempt - a retransmission carries its own timestamp - so what is compared is the
        // number it carries, which is the identity that matters.
        let rto = link.a.rto().max(1);
        link.now += rto + 1;
        let mut out = Vec::new();
        link.a.flush(link.now, &mut out);
        let resent = out.iter().any(|datagram| {
            matches!(
                mkcp::parse(datagram),
                Ok(mkcp::Parsed::Segment(Segment::Data(data), _))
                    if data.number == 0 && data.payload == body
            )
        });
        assert!(resent, "the same number went out again: {out:?}");
        assert!(
            dropped.len() == out[0].len(),
            "and it is the same size as the first attempt"
        );
        for datagram in out {
            link.b.recv(&datagram, link.now).expect("b reads it");
        }
        let mut got = [0u8; 128];
        let n = link.b.read(&mut got);
        assert_eq!(&got[..n], body.as_slice());
        // Another round of settling carries b's ack for the second copy back, which is what finally
        // empties a's window.
        link.settle();
        assert_eq!(link.a.in_flight(), 0);
    }

    /// A duplicate is delivered once: the window is numbered, not counted.
    #[test]
    fn a_duplicate_segment_is_delivered_once() {
        let mut link = Link::new();
        assert_eq!(link.a.write(b"once"), 4);
        let mut out = Vec::new();
        link.now += 1;
        link.a.flush(link.now, &mut out);
        for datagram in &out {
            link.b.recv(datagram, link.now).expect("first time");
            link.b.recv(datagram, link.now).expect("and again");
        }
        let mut got = [0u8; 32];
        let n = link.b.read(&mut got);
        assert_eq!(&got[..n], b"once");
        assert_eq!(link.b.read(&mut got), 0, "there was only one");
    }

    /// A segment that arrives early waits for the gap, and the ack says so: what is advertised is
    /// how far the application has *read*, so the peer cannot run ahead of the reader.
    #[test]
    fn an_out_of_order_segment_waits_for_the_gap() {
        let mut link = Link::new();
        // Two segments, so the second can arrive first.
        let body: Vec<u8> = vec![b'x'; link.a.mss() + 4];
        assert_eq!(link.a.write(&body), body.len());
        let mut out = Vec::new();
        link.now += 1;
        link.a.flush(link.now, &mut out);
        assert_eq!(out.len(), 2, "two segments, one datagram each");
        link.b
            .recv(&out[1], link.now)
            .expect("the second arrives first");
        let mut got = vec![0u8; body.len()];
        assert_eq!(link.b.read(&mut got), 0, "nothing in order yet");
        // And the ack for that datagram advertises a window that starts where the reader is.
        let mut back = Vec::new();
        link.b.flush(link.now, &mut back);
        let advertised = back
            .iter()
            .find_map(|datagram| match mkcp::parse(datagram) {
                Ok(mkcp::Parsed::Segment(Segment::Ack(ack), _)) => Some(ack),
                _ => None,
            });
        let advertised = advertised.expect("an ack went back");
        assert_eq!(advertised.receiving_next, 0, "the reader has taken nothing");
        assert_eq!(advertised.numbers, vec![1], "but number one did arrive");

        link.b.recv(&out[0], link.now).expect("then the gap");
        let mut filled = 0;
        loop {
            let n = link.b.read(&mut got[filled..]);
            if n == 0 {
                break;
            }
            filled += n;
        }
        assert_eq!(filled, body.len());
    }

    /// An idle connection puts nothing on the wire, which is what an idle tunnel costs.
    #[test]
    fn an_idle_connection_writes_nothing() {
        let mut link = Link::new();
        link.settle();
        let mut out = Vec::new();
        link.now += 1000;
        link.a.flush(link.now, &mut out);
        link.b.flush(link.now, &mut out);
        assert!(out.is_empty(), "an idle link sent {out:?}");
        assert!(link.a.next_timeout(link.now).is_none());
    }

    /// The timeout follows the measurement, and Xray's two additions are in it: a quarter more, and
    /// a ten second ceiling.
    #[test]
    fn the_timeout_follows_the_measured_round_trip() {
        let mut conn = Conn::new(1, Tune::default());
        conn.update_rtt(100);
        assert_eq!(
            conn.srtt(),
            100,
            "the first measurement is the smoothed one"
        );
        assert_eq!(
            conn.rto(),
            (100 + 4 * 50) * 5 / 4,
            "rtt + 4 * rtt/2, plus a quarter"
        );
        // A later measurement moves the estimate towards it rather than jumping.
        conn.update_rtt(200);
        assert!(conn.srtt() > 100 && conn.srtt() < 200, "{}", conn.srtt());
        // And the ceiling holds whatever the measurements say.
        for _ in 0..50 {
            conn.update_rtt(30_000);
        }
        assert_eq!(conn.rto(), 10_000 * 5 / 4);
    }

    /// A segment outside the receive window is not held: it is either old or too far ahead, and
    /// holding either would grow memory for nothing.
    #[test]
    fn a_segment_beyond_the_receive_window_is_ignored() {
        let mut conn = Conn::new(1, Tune::default());
        let far = conn.tune.receiving_in_flight() + 10;
        let datagram = Segment::Data(Data {
            conv: 1,
            option: SegmentOption::None,
            timestamp: 0,
            number: far,
            sending_next: 0,
            payload: b"ahead".to_vec(),
        })
        .encode();
        conn.recv(&datagram, 0).expect("it parses");
        assert!(!conn.has_data());
        assert!(conn.received.is_empty(), "nothing was held for it");
    }

    /// Another conversation's datagram is not ours, which is what a shared socket needs.
    #[test]
    fn another_conversation_is_ignored() {
        let mut conn = Conn::new(7, Tune::default());
        let datagram = Segment::Data(Data {
            conv: 8,
            option: SegmentOption::None,
            timestamp: 0,
            number: 0,
            sending_next: 0,
            payload: b"not ours".to_vec(),
        })
        .encode();
        conn.recv(&datagram, 0).expect("it parses");
        assert!(!conn.has_data());
    }

    /// The peer saying it is done ends the read side, once what it sent has been taken.
    #[test]
    fn a_terminate_ends_the_stream_after_its_data() {
        let mut link = Link::new();
        assert_eq!(link.a.write(b"last words"), 10);
        link.settle();
        let mut got = [0u8; 32];
        assert_eq!(link.b.read(&mut got), 10);
        let mut out = Vec::new();
        link.now += 1;
        link.a.shutdown(link.now, &mut out);
        for datagram in out {
            link.b.recv(&datagram, link.now).expect("b reads it");
        }
        assert_eq!(link.b.state(), State::PeerClosed);
        assert!(link.b.peer_ended());
    }
}
