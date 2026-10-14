//! `DLWAnyTLSBackend`: the AnyTLS outbound — one TLS session carrying
//! framed streams, with the author's padding scheme shaping the first
//! records.
//!
//! Evidence chain (the binary, not the public spec):
//!
//! - `-[DLWAnyTLSSession tcpSocket:didConnectToHost:port:]` — TLS comes up
//!   through `backendTlsSettings`, then `sendPasswordFrame` writes
//!   `sha256(password)[32] || padLen:2BE || zeros[padLen]`, where `padLen`
//!   is `generateRecordPayloadSizesForPacket:0`'s first rolled size.
//! - `-[DLWAnyTLSPadding init]` — the compiled-in scheme is
//!   `stop=8\n0=30-30\n1=100-400\n2=400-500,c,500-1000,c,500-1000,c,500-1000,
//!   c,500-1000\n3=9-9,500-1000\n4..7=500-1000`; `updateSchemeWithString:`
//!   only accepts a scheme containing `stop=` and then publishes
//!   `settings = "v=2\nclient=Shadowrocket/{build}\npadding-md5={md5(raw)}"`.
//! - `-[DLWAnyTLSSession doWriteData]` — the session starts `flags=6`:
//!   the first data write emits `[4][0][setLen:2][settings]` +
//!   `[1][sid][0:2]` in front of the PSH frame, every later write is a
//!   bare `[2][sid][len][data]`; `openFrameWithStreamId:` emits the bare
//!   `[1][sid][0]` SYN for streams after the first.
//! - `-[DLWAnyTLSSession writeFrame:tag:]` — packets 1..stop-1 are split
//!   into the rolled record sizes: each size writes that many frame
//!   bytes, a shortfall is padded with a `[0][0:4][padLen:2][zeros]`
//!   frame, `c` means "frame continues if unfinished, else done", and
//!   once the scheme's list ends any tail goes raw.
//! - `-[DLWAnyTLSSession parseFrameWithBuffer:length:]` — frames are
//!   `[cmd:1][streamId:4BE][len:2BE][payload]`; `cmd>=0x0B` is fatal
//!   (`flags|=0x40` -> `closeWithReason:"invalid command"`); cmd 2 is
//!   stream data, 3 a FIN (`handleFrameWithZero:` -> disconnect), 5 a
//!   nonempty session alert whose text is the close reason, 6 a scheme update,
//!   nonempty 7 a stream error (empty 7 is a successful SYNACK),
//!   8 a heart request (answered with `[9][0][0:2]`),
//!   10 server settings carrying `v=` into `peerVersion`.
//! - `-[DLWAnyTLSBackend backendHandshake]` / `backendWriteData:` /
//!   `backendReadData:state:` — the SOCKS5-style destination head rides
//!   inside the first stream payload; datagrams dial
//!   `sp.v2.udp-over-tcp.arpa:0` and frame each payload UoT-v2 style:
//!   `[01][std-addr]` on the first, `[len:2]` on all, and replies come
//!   back through `DLWAnyTLSPacketParser`'s `[len:2][payload]` records.

use crate::backend::Backend;
use crate::io_util::Stream;
use crate::socks::encode_addr_parts;
use crate::tls;
use std::collections::VecDeque;
use std::io::{self, Read, Write};
use std::sync::{Arc, Mutex};

/// `-[DLWAnyTLSPadding init]`'s compiled-in scheme, verbatim.
const DEFAULT_SCHEME: &str = "stop=8\n0=30-30\n1=100-400\n2=400-500,c,500-1000,c,500-1000,c,500-1000,c,500-1000\n3=9-9,500-1000\n4=500-1000\n5=500-1000\n6=500-1000\n7=500-1000";

/// The `client=Shadowrocket/{CFBundleVersion}` half of the settings
/// string. The extension reads the host app's build at runtime; this
/// clone reports the build the reference binary shipped with.
const CLIENT_BUILD: &str = "2512";

/// `parseRawScheme:` — lines split on `\n`, each kept only when it has
/// exactly two `=` components; the dictionary holds the raw strings with
/// last write winning, so padded or non-canonical keys never satisfy the
/// `"%u"` lookup. `updateSchemeWithString:` then requires a `stop` key.
/// `c` entries parse as `-1` (the carry sentinel `0xFFFFFFFF`).
struct Padding {
    /// `stop` — `-[NSString intValue]` reinterpreted into the u32 `_stop`
    /// ivar: packets past this count skip the record shaping.
    stop: u32,
    /// The scheme dictionary verbatim — lookup keys are `format!("{idx}")`.
    scheme: Vec<(String, String)>,
    /// `rawScheme` — the exact text the settings md5 hashes.
    raw: String,
}

/// `-[NSString longLongValue]`/`intValue`: leading ASCII whitespace, one
/// optional sign, digits; anything else is 0 and a trailing '-' splits
/// early. Saturates at i64.
fn long_long(s: &str) -> i64 {
    let b = s.as_bytes();
    let mut i = 0;
    while i < b.len() && matches!(b[i], b' ' | b'\t' | b'\n' | 0x0b | 0x0c | b'\r') {
        i += 1;
    }
    let neg = if i < b.len() && (b[i] == b'+' || b[i] == b'-') {
        let n = b[i] == b'-';
        i += 1;
        n
    } else {
        false
    };
    let mut v: i64 = 0;
    while i < b.len() && b[i].is_ascii_digit() {
        v = v.saturating_mul(10).saturating_add((b[i] - b'0') as i64);
        i += 1;
    }
    if neg {
        -v
    } else {
        v
    }
}

impl Padding {
    fn parse(raw: &str) -> Option<Padding> {
        let mut scheme: Vec<(String, String)> = Vec::new();
        for line in raw.split('\n') {
            let parts: Vec<&str> = line.split('=').collect();
            if parts.len() != 2 {
                continue;
            }
            // NSMutableDictionary semantics: a repeat key overwrites.
            scheme.retain(|(k, _)| k != parts[0]);
            scheme.push((parts[0].to_string(), parts[1].to_string()));
        }
        let stop = scheme
            .iter()
            .find(|(k, _)| k == "stop")
            .map(|(_, v)| long_long(v) as i32 as u32)?;
        Some(Padding {
            stop,
            scheme,
            raw: raw.to_string(),
        })
    }

    /// `generateRecordPayloadSizesForPacket:` — the value at key `"%u"` is
    /// split on `,`; a token split on `-` must yield exactly two parts
    /// (`longLongValue` each) or equal `c` verbatim, else it is skipped —
    /// never fatal. `min(A,B) < 1` drops the entry; `hi <= lo` answers
    /// `min`, else `arc4random_uniform(hi-lo) + lo` — `[lo, hi)`.
    fn roll(&self, packet: u64) -> Vec<i64> {
        let Some((_, spec)) = self.scheme.iter().find(|(k, _)| k == &packet.to_string()) else {
            return Vec::new();
        };
        spec.split(',')
            .filter_map(|part| {
                let fields: Vec<&str> = part.split('-').collect();
                let (lo, hi) = if fields.len() == 2 {
                    (long_long(fields[0]), long_long(fields[1]))
                } else if part == "c" {
                    return Some(-1);
                } else {
                    return None;
                };
                let min = lo.min(hi);
                if min < 1 {
                    // Entries whose smaller bound is below 1 are skipped
                    // in the original (`v20 >= 1` gate).
                    return None;
                }
                Some(if hi <= lo {
                    min
                } else {
                    // `arc4random_uniform` is rejection-sampled — redraw on
                    // `v >= u64::MAX/n*n` so the roll stays unbiased.
                    let span = (hi - lo) as u64;
                    let cap = u64::MAX / span * span;
                    loop {
                        let mut b = [0u8; 8];
                        getrandom::fill(&mut b).expect("getrandom");
                        let v = u64::from_le_bytes(b);
                        if v < cap {
                            break lo + (v % span) as i64;
                        }
                    }
                })
            })
            .collect()
    }

    /// The cmd-4 settings body: `v=2\nclient=Shadowrocket/{build}\n
    /// padding-md5={md5hex(rawScheme)}`.
    fn settings(&self) -> String {
        use md5::{Digest, Md5};
        let mut h = Md5::new();
        h.update(self.raw.as_bytes());
        let mut md5 = String::with_capacity(32);
        for b in h.finalize() {
            md5.push_str(&format!("{b:02x}"));
        }
        format!("v=2\nclient=Shadowrocket/{CLIENT_BUILD}\npadding-md5={md5}")
    }
}

/// One TLS session = `DLWAnyTLSSession`. This clone carries a single
/// stream per session (sid 1); the wire shape is identical to the
/// original's first stream because the mux is a pool, not a wire form.
struct Session {
    /// TLS transport (`remote` in the original).
    s: Box<dyn Stream>,
    /// `flags & 4` — the first data write prepends `[4][settings][1][sid][0]`.
    first_data: bool,
    /// The SOCKS5 head `backendHandshake` queues as the first stream write.
    head: Vec<u8>,
    /// `packetCounter` — frames emitted, used for record shaping.
    packet: u64,
    padding: Padding,
    /// Frame bytes the socket has not accepted yet (`writeQueue` tail).
    out: Vec<u8>,
    out_off: usize,
    // --- `parseFrameWithBuffer:length:` state ---
    fstate: u8,
    fcmd: u8,
    fsid: u32,
    flen: usize,
    /// Payload bytes of the current frame already consumed (`chunk_off`).
    foff: usize,
    /// Accumulator for the message cmds (5/6/7/10) — `self->message`.
    msg: Vec<u8>,
    /// cmd-2 payload bytes waiting for `read`.
    inbox: VecDeque<u8>,
    /// cmd-3 FIN or nonempty cmd-7 error; reads end after `inbox` drains.
    fin: bool,
    /// `flags & 0x40` — a frame said `cmd >= 0x0B`, or cmd-5 alert.
    dead: Option<String>,
    /// `peerVersion` from the cmd-10 `v=` line.
    peer_version: u8,
}

impl Session {
    fn new(s: Box<dyn Stream>, head: Vec<u8>) -> Session {
        Session {
            s,
            first_data: true,
            head,
            packet: 0,
            padding: Padding::parse(DEFAULT_SCHEME).expect("compiled-in scheme parses"),
            out: Vec::new(),
            out_off: 0,
            fstate: 0,
            fcmd: 0,
            fsid: 0,
            flen: 0,
            foff: 0,
            msg: Vec::new(),
            inbox: VecDeque::new(),
            fin: false,
            dead: None,
            peer_version: 0,
        }
    }

    /// `writeFrame:tag:` — append the frame to `out`, splitting the first
    /// `stop-1` packets into the rolled record sizes (cmd-0 pad frames
    /// fill shortfalls) — then drain what the socket takes.
    fn write_frame(&mut self, frame: &[u8]) -> io::Result<()> {
        self.packet += 1;
        let roll = if self.packet < self.padding.stop as u64 {
            self.padding.roll(self.packet)
        } else {
            Vec::new()
        };
        let mut off = 0usize;
        for n in &roll {
            let n = *n;
            if n == -1 {
                // `c`: the frame keeps filling the next record when
                // unfinished, and ends the walk when done.
                if off == frame.len() {
                    return self.drain();
                }
                continue;
            }
            let n = n as usize;
            let rem = frame.len() - off;
            if n >= rem {
                if rem == 0 {
                    self.push_pad(n);
                } else {
                    self.out.extend_from_slice(&frame[off..]);
                    if n - rem >= 8 {
                        self.push_pad(n - rem - 7);
                    }
                    off = frame.len();
                }
            } else {
                self.out.extend_from_slice(&frame[off..off + n]);
                off += n;
            }
        }
        if off < frame.len() {
            self.out.extend_from_slice(&frame[off..]);
        }
        self.drain()
    }

    /// `[0][0:4][padLen:2BE][zeros]` — the record filler.
    fn push_pad(&mut self, n: usize) {
        self.out.push(0);
        self.out.extend_from_slice(&[0; 4]);
        self.out.extend_from_slice(&(n as u16).to_be_bytes());
        self.out.resize(self.out.len() + n, 0);
    }

    /// Best-effort flush of `out`; the residue stays queued (the
    /// original's writeData:...tag: completion dance) and `wants_write`
    /// reports it.
    fn drain(&mut self) -> io::Result<()> {
        while self.out_off < self.out.len() {
            match self.s.write(&self.out[self.out_off..]) {
                Ok(0) => break,
                Ok(n) => self.out_off += n,
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                Err(e) => return Err(e),
            }
        }
        if self.out_off == self.out.len() {
            self.out.clear();
            self.out_off = 0;
        }
        Ok(())
    }

    /// One stream write: `[2][sid][len][data]`, preceded on the first
    /// call by the settings + SYN frames and the destination head PSH —
    /// the `flags & 4` branch of `doWriteData`.
    fn write_data(&mut self, data: &[u8]) -> io::Result<()> {
        if self.first_data {
            self.first_data = false;
            let settings = self.padding.settings();
            let mut batch = Vec::with_capacity(settings.len() + self.head.len() + 21);
            batch.push(4u8);
            batch.extend_from_slice(&0u32.to_be_bytes());
            batch.extend_from_slice(&(settings.len() as u16).to_be_bytes());
            batch.extend_from_slice(settings.as_bytes());
            batch.push(1u8);
            batch.extend_from_slice(&1u32.to_be_bytes());
            batch.extend_from_slice(&0u16.to_be_bytes());
            batch.push(2u8);
            batch.extend_from_slice(&1u32.to_be_bytes());
            batch.extend_from_slice(&(self.head.len() as u16).to_be_bytes());
            batch.extend_from_slice(&self.head);
            let head_frame = batch;
            self.write_frame(&head_frame)?;
        }
        let mut psh = Vec::with_capacity(data.len() + 7);
        psh.push(2u8);
        psh.extend_from_slice(&1u32.to_be_bytes());
        psh.extend_from_slice(&(data.len() as u16).to_be_bytes());
        psh.extend_from_slice(data);
        self.write_frame(&psh)
    }

    /// The FIN frame `[3][sid][0]` — `writeFrame` with the negative tag
    /// is just ordering metadata in the original.
    fn write_fin(&mut self) -> io::Result<()> {
        let mut fin = Vec::with_capacity(7);
        fin.push(3u8);
        fin.extend_from_slice(&1u32.to_be_bytes());
        fin.extend_from_slice(&0u16.to_be_bytes());
        self.write_frame(&fin)
    }

    /// `parseFrameWithBuffer:length:` — consume stream bytes, queuing
    /// cmd-2 payloads into `inbox`, dispatching the message cmds, and
    /// failing hard on `cmd >= 0x0B`.
    fn feed(&mut self, data: &[u8]) -> io::Result<()> {
        let mut i = 0;
        while i < data.len() {
            if self.fstate == 7 {
                let take = (self.flen - self.foff).min(data.len() - i);
                match self.fcmd {
                    2 => self.inbox.extend(&data[i..i + take]),
                    5..=7 | 10 => self.msg.extend_from_slice(&data[i..i + take]),
                    // parseFrameWithBuffer:0x10004a6e0 advances past padding
                    // and other unhandled payloads without accumulating them.
                    _ => {}
                }
                i += take;
                self.foff += take;
                if self.foff == self.flen {
                    self.fstate = 0;
                    self.frame_done()?;
                }
                continue;
            }
            let b = data[i];
            i += 1;
            match self.fstate {
                0 => {
                    if b >= 0x0B {
                        self.dead = Some("invalid command".into());
                        return Err(io::Error::new(
                            io::ErrorKind::InvalidData,
                            "anytls: peer sent an invalid command",
                        ));
                    }
                    self.fcmd = b;
                    self.fsid = 0;
                    self.fstate = 1;
                }
                1..=4 => {
                    self.fsid = (self.fsid << 8) | b as u32;
                    self.fstate += 1;
                }
                5 => {
                    self.flen = (b as usize) << 8;
                    self.fstate = 6;
                }
                6 => {
                    self.flen |= b as usize;
                    self.msg.clear();
                    self.foff = 0;
                    if self.flen == 0 {
                        self.fstate = 0;
                        self.frame_done()?;
                    } else {
                        self.fstate = 7;
                    }
                }
                _ => unreachable!(),
            }
        }
        Ok(())
    }

    /// `handleFrameWithZero:` + `handleMessageWithBuffer:length:` —
    /// dispatch one completed frame.
    fn frame_done(&mut self) -> io::Result<()> {
        match self.fcmd {
            3 => {
                // FIN: `didDisconnectWithStreamId:` — reads end.
                self.fin = true;
            }
            5 if self.flen != 0 => {
                // `initWithData:encoding:NSUTF8StringEncoding` — an
                // undecodable alert payload kills as bare `alert`; an
                // zero-length frame never calls the message handler in the
                // binary; handleFrameWithZero:0x10004afe0 ignores it.
                let reason =
                    String::from_utf8(self.msg.clone()).unwrap_or_else(|_| "alert".to_string());
                self.dead = Some(reason.clone());
                return Err(io::Error::new(
                    io::ErrorKind::ConnectionAborted,
                    format!("anytls: session closed by peer: {reason}"),
                ));
            }
            6 => {
                if let Ok(s) = std::str::from_utf8(&self.msg) {
                    if let Some(p) = Padding::parse(s) {
                        self.padding = p;
                    }
                }
            }
            7 if self.flen != 0 => {
                // Only a nonempty SYNACK reaches handleMessageWithBuffer:
                // (0x10004a978) and disconnects with its error. An empty ACK
                // takes handleFrameWithZero: and leaves the stream open.
                self.fin = true;
            }
            8 => {
                // heart request -> `[9][0][0:2]`.
                self.out.extend_from_slice(&[9u8, 0, 0, 0, 0, 0, 0]);
                self.drain()?;
            }
            10 => {
                if let Ok(s) = std::str::from_utf8(&self.msg) {
                    for line in s.split('\n') {
                        if let Some(v) = line.strip_prefix("v=") {
                            self.peer_version = v.trim().parse().unwrap_or(0);
                        }
                    }
                }
            }
            _ => {}
        }
        self.msg.clear();
        Ok(())
    }
}

/// The TCP channel: one AnyTLS stream over one TLS session.
struct AnyTlsStream {
    core: Arc<Mutex<Session>>,
    /// FIN queued — `write` after `shutdown_write` is a broken pipe.
    fin_sent: bool,
}

impl Read for AnyTlsStream {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let mut c = self.core.lock().expect("anytls session");
        loop {
            if let Some(e) = c.dead.take() {
                return Err(io::Error::new(io::ErrorKind::ConnectionAborted, e));
            }
            if !c.inbox.is_empty() {
                let n = c.inbox.len().min(buf.len());
                for (i, b) in c.inbox.drain(..n).enumerate() {
                    buf[i] = b;
                }
                return Ok(n);
            }
            if c.fin {
                return Ok(0);
            }
            let mut chunk = [0u8; 8192];
            match c.s.read(&mut chunk) {
                Ok(0) => {
                    c.fin = true;
                    return Ok(0);
                }
                Ok(n) => c.feed(&chunk[..n])?,
                Err(e) => return Err(e),
            }
        }
    }
}

impl Write for AnyTlsStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        let mut c = self.core.lock().expect("anytls session");
        if self.fin_sent {
            return Err(io::Error::new(
                io::ErrorKind::BrokenPipe,
                "anytls: FIN sent",
            ));
        }
        if c.out_off < c.out.len() {
            // A previous frame still owns the wire: retrying here would
            // interleave the new frame into the old one's tail.
            c.drain()?;
            if c.out_off < c.out.len() {
                return Err(io::ErrorKind::WouldBlock.into());
            }
        }
        c.write_data(buf)?;
        Ok(buf.len())
    }

    fn flush(&mut self) -> io::Result<()> {
        let mut c = self.core.lock().expect("anytls session");
        c.drain()?;
        c.s.flush()
    }
}

impl Stream for AnyTlsStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(AnyTlsStream {
            core: Arc::clone(&self.core),
            fin_sent: self.fin_sent,
        }))
    }

    fn shutdown_write(&self) -> io::Result<()> {
        let mut c = self.core.lock().expect("anytls session");
        c.write_fin()
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.core
            .lock()
            .expect("anytls session")
            .s
            .set_nonblocking(on)
    }

    fn shareable_across_threads(&self) -> bool {
        false
    }

    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        let c = self.core.lock().expect("anytls session");
        c.s.poll_events(readable, writable || c.out_off < c.out.len())
    }

    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> io::Result<()> {
        let c = self.core.lock().expect("anytls session");
        c.s.poll_stream_set(out, readable, writable || c.out_off < c.out.len())
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.core.lock().expect("anytls session").s.poll_socket()
    }

    fn wants_write(&self) -> bool {
        let c = self.core.lock().expect("anytls session");
        c.out_off < c.out.len() || c.s.wants_write()
    }
}

/// The datagram channel: a session whose destination head is
/// `sp.v2.udp-over-tcp.arpa:0`, then UoT-v2 frames as stream data and
/// `DLWAnyTLSPacketParser`'s `[len:2][payload]` replies.
struct AnyTlsUdp {
    core: Arc<Mutex<Session>>,
    /// The `sub_1000C1C14` std-form destination for the first frame.
    dest: Vec<u8>,
    sent_first: bool,
    /// `[len:2][payload]` parser state (`DLWAnyTLSPacketParser`).
    plen: usize,
    stream: Vec<u8>,
    packets: VecDeque<Vec<u8>>,
}

impl AnyTlsUdp {
    /// Feed stream bytes through the length-prefixed parser — a static
    /// helper so it can run while the session lock is held.
    fn parse_parts(stream: &mut Vec<u8>, plen: &mut usize, packets: &mut VecDeque<Vec<u8>>) {
        loop {
            if *plen == 0 {
                if stream.len() < 2 {
                    return;
                }
                *plen = u16::from_be_bytes([stream[0], stream[1]]) as usize;
                stream.drain(..2);
            }
            if stream.len() < *plen {
                return;
            }
            let pkt: Vec<u8> = stream.drain(..*plen).collect();
            packets.push_back(pkt);
            *plen = 0;
        }
    }
}

impl crate::backend::Datagrams for AnyTlsUdp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        let mut c = self.core.lock().expect("anytls session");
        let mut frame = Vec::with_capacity(data.len() + self.dest.len() + 3);
        if !self.sent_first {
            self.sent_first = true;
            frame.push(1u8);
            frame.extend_from_slice(&self.dest);
        }
        frame.extend_from_slice(&(data.len() as u16).to_be_bytes());
        frame.extend_from_slice(data);
        if c.out_off < c.out.len() {
            c.drain()?;
            if c.out_off < c.out.len() {
                return Err(io::ErrorKind::WouldBlock.into());
            }
        }
        c.write_data(&frame)
    }

    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let mut c = self.core.lock().expect("anytls session");
        loop {
            if let Some(e) = c.dead.take() {
                return Err(io::Error::new(io::ErrorKind::ConnectionAborted, e));
            }
            if let Some(pkt) = self.packets.pop_front() {
                if pkt.len() > buf.len() {
                    return Err(io::Error::new(
                        io::ErrorKind::InvalidData,
                        "anytls: datagram larger than the buffer",
                    ));
                }
                buf[..pkt.len()].copy_from_slice(&pkt);
                return Ok(pkt.len());
            }
            if c.fin {
                return Err(io::Error::new(
                    io::ErrorKind::UnexpectedEof,
                    "anytls: datagram channel closed",
                ));
            }
            // Pull stream payload into the datagram parser.
            let mut chunk = [0u8; 8192];
            match c.s.read(&mut chunk) {
                Ok(0) => c.fin = true,
                Ok(n) => {
                    c.feed(&chunk[..n])?;
                    // Whatever cmd-2 produced flows into the len parser.
                    self.stream.extend(c.inbox.drain(..));
                    Self::parse_parts(&mut self.stream, &mut self.plen, &mut self.packets);
                }
                Err(e) => return Err(e),
            }
        }
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.core.lock().expect("anytls session").s.poll_socket()
    }

    fn wants_write(&self) -> bool {
        let c = self.core.lock().expect("anytls session");
        c.out_off < c.out.len() || c.s.wants_write()
    }
}

/// `DLWAnyTLSBackend`.
pub struct AnyTls {
    srv: crate::backend::Server,
}

/// Registry entry point.
pub fn new(srv: &crate::backend::Server) -> Result<Box<dyn Backend>, String> {
    if srv.password.is_empty() {
        return Err("AnyTLS needs a password (\"password\")".into());
    }
    Ok(Box::new(AnyTls { srv: srv.clone() }))
}

impl AnyTls {
    /// TCP -> TLS -> `sendPasswordFrame` — the session bootstrap from
    /// `tcpSocket:didConnectToHost:port:`.
    fn session(&self) -> io::Result<Box<dyn Stream>> {
        self.session_over(None)
    }

    /// `session` over an already-open transport — a chained exit's pipe
    /// arrives with TLS already spoken by the forward link's wrap, so the
    /// password frame goes straight onto it.
    fn session_over(&self, over: Option<Box<dyn Stream>>) -> io::Result<Box<dyn Stream>> {
        let mut tls = match over {
            Some(t) => t,
            None => {
                let tcp = crate::chain_proxy::connect_server(&self.srv)?;
                let sni = if self.srv.sni.is_empty() {
                    self.srv.host.clone()
                } else {
                    self.srv.sni.clone()
                };
                let roots = Arc::new(tls::public_roots());
                Box::new(tls::connect_over_resolved(
                    self.srv.shadow_tls_over(tcp)?,
                    &sni,
                    &self.srv.host,
                    roots,
                    &self.srv.alpns(),
                    self.srv.allow_insecure,
                    &self.srv.fragment_cfg(),
                    self.srv.pin_sha256(),
                    self.srv.client_auth(),
                )?)
            }
        };

        // `sha256(password)[32] || padLen:2BE || zeros[padLen]`, padLen
        // being the scheme[0] roll (30-30 with the compiled-in scheme).
        use sha2::{Digest, Sha256};
        let mut pw = Vec::with_capacity(64);
        pw.extend_from_slice(&Sha256::digest(self.srv.password.as_bytes()));
        let padding = Padding::parse(DEFAULT_SCHEME).expect("compiled-in scheme parses");
        // `_WORD` on the intValue: the roll truncates to u16 for both the
        // length field and the zero count — a -1 sentinel becomes 65535.
        let pad = padding.roll(0).first().copied().unwrap_or(0) as i32 as u16;
        pw.extend_from_slice(&pad.to_be_bytes());
        pw.resize(pw.len() + pad as usize, 0);
        tls.write_all(&pw)?;
        tls.flush()?;
        Ok(tls)
    }
}

impl Backend for AnyTls {
    fn name(&self) -> &str {
        "DLWAnyTLSBackend"
    }

    fn udp_capable(&self) -> bool {
        true
    }

    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        let (host, port) = target.rsplit_once(':').ok_or_else(|| {
            io::Error::new(io::ErrorKind::InvalidInput, "target must be host:port")
        })?;
        let port: u16 = port
            .parse()
            .map_err(|_| io::Error::new(io::ErrorKind::InvalidInput, "bad port"))?;
        let head = encode_addr_parts(host, port)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        let s = self.session()?;
        s.set_nonblocking(true)?;
        Ok(Box::new(AnyTlsStream {
            core: Arc::new(Mutex::new(Session::new(s, head))),
            fin_sent: false,
        }))
    }

    /// The chain leg — the forward hop's pipe (TLS already on it via the
    /// wrap) carries the password frame, then the session protocol.
    fn dial_over(&self, transport: Box<dyn Stream>, target: &str) -> io::Result<Box<dyn Stream>> {
        let (host, port) = target.rsplit_once(':').ok_or_else(|| {
            io::Error::new(io::ErrorKind::InvalidInput, "target must be host:port")
        })?;
        let port: u16 = port
            .parse()
            .map_err(|_| io::Error::new(io::ErrorKind::InvalidInput, "bad port"))?;
        let head = encode_addr_parts(host, port)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        let s = self.session_over(Some(transport))?;
        s.set_nonblocking(true)?;
        Ok(Box::new(AnyTlsStream {
            core: Arc::new(Mutex::new(Session::new(s, head))),
            fin_sent: false,
        }))
    }

    fn dial_udp(
        &self,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic_matched: bool,
    ) -> io::Result<Box<dyn crate::backend::Datagrams>> {
        let head = encode_addr_parts("sp.v2.udp-over-tcp.arpa", 0)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        let dest = encode_addr_parts(host, port)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        let s = self.session()?;
        s.set_nonblocking(true)?;
        Ok(Box::new(AnyTlsUdp {
            core: Arc::new(Mutex::new(Session::new(s, head))),
            dest,
            sent_first: false,
            plen: 0,
            stream: Vec::new(),
            packets: VecDeque::new(),
        }))
    }

    /// `socketWithServer:`'s `supportsRelay` arm — AnyTLS's datagram channel
    /// is always the `sp.v2` stream association, so a chained head is
    /// `DLWTcpRelaySocket`: the session opens over the forward hop's pipe
    /// exactly like `dial_over`.
    fn dial_udp_over(
        &self,
        transport: Box<dyn Stream>,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic_matched: bool,
        _hop: Option<&dyn Backend>,
    ) -> io::Result<Box<dyn crate::backend::Datagrams>> {
        let head = encode_addr_parts("sp.v2.udp-over-tcp.arpa", 0)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        let dest = encode_addr_parts(host, port)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        let s = self.session_over(Some(transport))?;
        s.set_nonblocking(true)?;
        Ok(Box::new(AnyTlsUdp {
            core: Arc::new(Mutex::new(Session::new(s, head))),
            dest,
            sent_first: false,
            plen: 0,
            stream: Vec::new(),
            packets: VecDeque::new(),
        }))
    }

    /// `udp && supportsUdp` — AnyTLS has no native-UDP relay form; its only
    /// datagram channel is the stream association.
    fn udp_over_transport(&self) -> bool {
        true
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::backend::Datagrams;
    use std::sync::Mutex as StdMutex;

    /// A write-capturing stream: each `write` call is one entry so the
    /// record boundaries the padding scheme emitted stay visible.
    struct Spy {
        segs: Vec<Vec<u8>>,
        writes: Arc<StdMutex<Vec<Vec<u8>>>>,
    }
    impl Read for Spy {
        fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
            match self.segs.first_mut() {
                None => Ok(0),
                Some(s) => {
                    let n = out.len().min(s.len());
                    out[..n].copy_from_slice(&s[..n]);
                    s.drain(..n);
                    if s.is_empty() {
                        self.segs.remove(0);
                    }
                    Ok(n)
                }
            }
        }
    }
    impl Write for Spy {
        fn write(&mut self, b: &[u8]) -> io::Result<usize> {
            self.writes.lock().unwrap().push(b.to_vec());
            Ok(b.len())
        }
        fn flush(&mut self) -> io::Result<()> {
            Ok(())
        }
    }
    impl Stream for Spy {
        fn dup(&self) -> io::Result<Box<dyn Stream>> {
            Ok(Box::new(Spy {
                segs: self.segs.clone(),
                writes: self.writes.clone(),
            }))
        }
    }

    fn sess(head: &[u8]) -> (Session, Arc<StdMutex<Vec<Vec<u8>>>>) {
        let w = Arc::new(StdMutex::new(Vec::new()));
        (
            Session::new(
                Box::new(Spy {
                    segs: Vec::new(),
                    writes: w.clone(),
                }),
                head.to_vec(),
            ),
            w,
        )
    }

    fn wire(w: &Arc<StdMutex<Vec<Vec<u8>>>>) -> Vec<u8> {
        w.lock().unwrap().concat()
    }

    /// The compiled-in scheme parses: `stop=8`, key 0 rolls 30-30, the
    /// `c` entries roll the -1 sentinel, and packets past the table get
    /// no shaping.
    #[test]
    fn the_default_scheme_parses_and_rolls() {
        let p = Padding::parse(DEFAULT_SCHEME).expect("scheme parses");
        assert_eq!(p.stop, 8);
        assert_eq!(p.roll(0), vec![30]);
        assert_eq!(p.roll(3)[0], 9);
        let r2 = p.roll(2);
        assert_eq!(r2.len(), 9);
        assert_eq!(r2[1], -1, "the c carry sentinel");
        assert!(r2[0] >= 400 && r2[0] < 500);
        for n in &r2[2..] {
            assert!(*n == -1 || (*n >= 500 && *n < 1000));
        }
        assert!(p.roll(9).is_empty());
        // A scheme without `stop=` is refused wholesale.
        assert!(Padding::parse("0=1-1\n1=2-2").is_none());
    }

    /// `parseRawScheme:` keeps only lines with exactly two `=` parts and
    /// stores the keys verbatim — a padded or non-canonical key never
    /// satisfies the `"%u"` lookup, and `stop ` is not `stop`.
    #[test]
    fn the_scheme_dictionary_is_verbatim() {
        // " stop=8" stores " stop" — the stop lookup misses, scheme dies.
        assert!(Padding::parse(" stop=8\n0=30-30").is_none());
        // "0 =30-30" stores "0 " — packet 0 is never shaped.
        let p = Padding::parse("stop=8\n0 =30-30\n1=40-40").unwrap();
        assert!(p.roll(0).is_empty());
        assert_eq!(p.roll(1), vec![40]);
        // "007" never matches %u=7; a duplicated key keeps the last value.
        let p = Padding::parse("stop=8\n007=30-30\n1=40-40\n1=50-50").unwrap();
        assert!(p.roll(7).is_empty());
        assert_eq!(p.roll(1), vec![50]);
        // "a=b=c" lines are not two parts — ignored, not fatal.
        let p = Padding::parse("stop=8\njunk=a=b\n0=30-30").unwrap();
        assert_eq!(p.roll(0), vec![30]);
    }

    /// `generateRecordPayloadSizesForPacket:` — a token that is not
    /// exactly two `-` parts and is not verbatim "c" is skipped, not
    /// fatal; `stop=0` still parses and simply never shapes.
    #[test]
    fn malformed_tokens_skip_and_stop_zero_is_valid() {
        let p = Padding::parse("stop=8\n0=30-30,bad,7-8-9, c").unwrap();
        let r = p.roll(0);
        assert_eq!(r.len(), 1);
        assert_eq!(r[0], 30);
        let p = Padding::parse("stop=0\n0=30-30").unwrap();
        assert_eq!(p.stop, 0);
        // `intValue` leniency: "8junk" is 8; "junk" is 0.
        let p = Padding::parse("stop=8junk\n0=30-30").unwrap();
        assert_eq!(p.stop, 8);
        let p = Padding::parse("stop=junk\n0=30-30").unwrap();
        assert_eq!(p.stop, 0);
    }

    /// `updateSchemeWithString:` publishes
    /// `v=2\nclient=Shadowrocket/{build}\npadding-md5={md5(raw)}`.
    #[test]
    fn the_settings_string_carries_the_scheme_md5() {
        let p = Padding::parse(DEFAULT_SCHEME).unwrap();
        assert_eq!(
            p.settings(),
            "v=2\nclient=Shadowrocket/2512\npadding-md5=75cff2ad89aadf5e257059ee571ebe11"
        );
    }

    /// Packet 1's write is record-shaped: scheme[1] = 100-400, so a
    /// 20-byte frame leaves as the frame plus a `[0][0:4][n-7:2][zeros]`
    /// pad to the rolled size.
    #[test]
    fn early_packets_are_split_and_padded_to_the_scheme() {
        let (mut s, w) = sess(b"");
        s.write_frame(b"01234567890123456789").unwrap();
        let wire = wire(&w);
        assert!(
            wire.len() >= 100 && wire.len() <= 407,
            "record size: {}",
            wire.len()
        );
        assert_eq!(&wire[..20], b"01234567890123456789");
        let pad = &wire[20..];
        assert_eq!(pad[0], 0, "pad frame cmd 0");
        assert_eq!(&pad[1..5], &[0; 4], "pad frame sid 0");
        let plen = u16::from_be_bytes([pad[5], pad[6]]) as usize;
        assert_eq!(pad.len(), plen + 7);
        assert!(pad[7..].iter().all(|&b| b == 0));
    }

    /// Once `packetCounter` reaches `stop` the shaping is off and each
    /// frame is a single raw write — `flags &= ~2` in the original.
    #[test]
    fn packets_past_stop_go_out_unshaped() {
        let (mut s, w) = sess(b"");
        for _ in 0..8 {
            s.write_frame(b"ab").unwrap();
        }
        let last = w.lock().unwrap().last().unwrap().clone();
        assert_eq!(last, b"ab", "packet 8 is a raw write");
    }

    /// `parseFrameWithBuffer:` — the byte machine walks cmd/sid/len/
    /// payload at any fragmentation, cmd 2 lands in `inbox`, a FIN
    /// closes the stream, and `cmd >= 0x0B` is a protocol failure.
    #[test]
    fn the_frame_parser_walks_frames_at_any_split() {
        let (mut s, _w) = sess(b"");
        // [2][sid=7][len=4]["ping"], delivered one byte at a time.
        let mut frame = vec![2u8, 0, 0, 0, 7, 0, 4];
        frame.extend_from_slice(b"ping");
        for b in &frame {
            s.feed(&[*b]).unwrap();
        }
        let data: Vec<u8> = s.inbox.drain(..).collect();
        assert_eq!(data, b"ping");

        s.feed(&[3u8, 0, 0, 0, 7, 0, 0]).unwrap();
        assert!(s.fin, "cmd 3 with len 0 is the stream FIN");

        let err = s.feed(&[0x0B]).unwrap_err();
        assert_eq!(err.kind(), io::ErrorKind::InvalidData);
        assert_eq!(s.dead.as_deref(), Some("invalid command"));
    }

    /// cmd 8 (heart request) is answered on the wire with
    /// `[9][0:4][0:2]` and nothing else.
    #[test]
    fn a_heart_request_gets_a_heart_response() {
        let (mut s, w) = sess(b"");
        s.feed(&[8u8, 0, 0, 0, 0, 0, 0]).unwrap();
        assert_eq!(wire(&w), vec![9, 0, 0, 0, 0, 0, 0]);
    }

    /// A cmd-5 alert closes the session with the peer's reason string.
    #[test]
    fn a_session_alert_closes_with_the_reason() {
        let (mut s, _w) = sess(b"");
        let mut f = vec![5u8, 0, 0, 0, 0, 0, 3];
        f.extend_from_slice(b"bye");
        let err = s.feed(&f).unwrap_err();
        assert_eq!(err.kind(), io::ErrorKind::ConnectionAborted);
        assert_eq!(s.dead.as_deref(), Some("bye"));
    }

    #[test]
    fn empty_synack_and_message_frames_preserve_data_at_every_split() {
        let mut wire = Vec::new();
        for cmd in [7u8, 5, 6, 10] {
            wire.extend_from_slice(&[cmd, 0, 0, 0, 1, 0, 0]);
        }
        wire.extend_from_slice(&[2, 0, 0, 0, 1, 0, 4]);
        wire.extend_from_slice(b"pong");
        for split in 0..=wire.len() {
            let (mut session, _) = sess(b"");
            session.feed(&wire[..split]).unwrap();
            session.feed(&wire[split..]).unwrap();
            assert!(!session.fin, "empty SYNACK ended stream at split {split}");
            assert!(session.dead.is_none(), "empty message became an alert");
            assert_eq!(session.inbox.iter().copied().collect::<Vec<_>>(), b"pong");
            // An actual error payload remains terminal after all fragments.
            let error = [7u8, 0, 0, 0, 1, 0, 3, b'b', b'a', b'd'];
            for byte in error {
                session.feed(&[byte]).unwrap();
            }
            assert!(session.fin, "nonempty SYNACK error was ignored");
        }
    }

    #[test]
    fn incoming_padding_is_skipped_without_message_storage_or_allocations() {
        let (mut session, _) = sess(b"");
        let mut padding = vec![0u8; 7 + 4096];
        padding[5..7].copy_from_slice(&4096u16.to_be_bytes());
        let before = crate::alloc_count::count();
        for _ in 0..128 {
            for part in padding.chunks(31) {
                session.feed(part).unwrap();
            }
        }
        let allocated = crate::alloc_count::count() - before;
        assert_eq!(allocated, 0, "unused padding allocated message storage");
        assert_eq!(session.msg.capacity(), 0);
        assert!(session.inbox.is_empty());
        assert_eq!(session.fstate, 0);
    }

    /// The first data write emits `[4][settings]` + `[1][sid][0]` +
    /// `[2][sid][head]` before the `[2][sid][data]` PSH — the
    /// `flags & 4` first-write path.
    #[test]
    fn the_first_write_carries_settings_syn_and_the_head() {
        let head = encode_addr_parts("example.com", 443).unwrap();
        let (mut s, w) = sess(&head);
        s.write_data(b"hi").unwrap();
        let wire1 = wire(&w);
        // The wire is record-shaped, so walk the frames rather than
        // compare offsets.
        let mut pos = 0;
        let mut frames = Vec::new();
        while pos + 7 <= wire1.len() {
            let cmd = wire1[pos];
            let sid = u32::from_be_bytes([
                wire1[pos + 1],
                wire1[pos + 2],
                wire1[pos + 3],
                wire1[pos + 4],
            ]);
            let len = u16::from_be_bytes([wire1[pos + 5], wire1[pos + 6]]) as usize;
            let payload = wire1[pos + 7..pos + 7 + len].to_vec();
            frames.push((cmd, sid, payload));
            pos += 7 + len;
        }
        assert_eq!(pos, wire1.len(), "whole wire de-frames");
        let real: Vec<&(u8, u32, Vec<u8>)> = frames.iter().filter(|f| f.0 != 0).collect();
        let cmds: Vec<u8> = real.iter().map(|f| f.0).collect();
        assert_eq!(cmds, vec![4, 1, 2, 2]);
        assert!(String::from_utf8_lossy(&real[0].2).contains("padding-md5="));
        assert_eq!(
            (real[1].0, real[1].1, real[1].2.len()),
            (1, 1, 0),
            "bare SYN on sid 1"
        );
        assert_eq!(real[2].2, head, "the destination head is the first PSH");
        assert_eq!(real[3].2, b"hi");
        // The second write is a lone PSH.
        s.write_data(b"yo").unwrap();
        let wire2 = wire(&w);
        assert!(wire2
            .windows(9)
            .any(|w| w == [2, 0, 0, 0, 1, 0, 2, b'y', b'o']));
    }

    /// Datagrams: `[01][std-addr][len][p]` on the first send, bare
    /// `[len][p]` after, and `[len][payload]` replies come back through
    /// the `DLWAnyTLSPacketParser` length parser.
    #[test]
    fn uot_frames_latch_the_address_on_the_first_send() {
        let w = Arc::new(StdMutex::new(Vec::new()));
        let mut u = AnyTlsUdp {
            core: Arc::new(Mutex::new(Session::new(
                Box::new(Spy {
                    segs: Vec::new(),
                    writes: w.clone(),
                }),
                encode_addr_parts("sp.v2.udp-over-tcp.arpa", 0).unwrap(),
            ))),
            dest: encode_addr_parts("1.2.3.4", 53).unwrap(),
            sent_first: false,
            plen: 0,
            stream: Vec::new(),
            packets: VecDeque::new(),
        };
        u.send(b"hi").unwrap();
        u.send(b"yo").unwrap();
        let wire = w.lock().unwrap().concat();
        // De-frame every [cmd][sid][len][payload] on the wire and pull
        // the cmd-2 payloads — they carry the UoT frames.
        let mut pos = 0;
        let mut psh = Vec::new();
        while pos + 7 <= wire.len() {
            let len = u16::from_be_bytes([wire[pos + 5], wire[pos + 6]]) as usize;
            if wire[pos] == 2 {
                psh.push(wire[pos + 7..pos + 7 + len].to_vec());
            }
            pos += 7 + len;
        }
        // psh[0] = the magic-host head, psh[1] = first datagram,
        // psh[2] = second datagram (no address).
        let uot2_head = encode_addr_parts("sp.v2.udp-over-tcp.arpa", 0).unwrap();
        assert_eq!(psh[0], uot2_head);
        let dest = encode_addr_parts("1.2.3.4", 53).unwrap();
        let mut expect1 = vec![1u8];
        expect1.extend_from_slice(&dest);
        expect1.extend_from_slice(&2u16.to_be_bytes());
        expect1.extend_from_slice(b"hi");
        assert_eq!(psh[1], expect1);
        let mut expect2 = Vec::new();
        expect2.extend_from_slice(&2u16.to_be_bytes());
        expect2.extend_from_slice(b"yo");
        assert_eq!(psh[2], expect2);

        // Reply path: [len:2][payload] records -> datagrams.
        u.stream.extend_from_slice(&[0, 4, b'p', b'o', b'n', b'g']);
        AnyTlsUdp::parse_parts(&mut u.stream, &mut u.plen, &mut u.packets);
        assert_eq!(u.packets.pop_front().unwrap(), b"pong");
    }

    /// The live leg: `SHADOWCORE_ANYTLS_INTEROP` names the node,
    /// `SHADOWCORE_ANYTLS_CERT` the CA DER to pin, `SHADOWCORE_ANYTLS_SNI`
    /// the handshake name, and `SHADOWCORE_ANYTLS_TARGET` the origin to
    /// reach through it. sing-box's anytls inbound is the reference peer.
    #[test]
    #[ignore = "needs an anytls node: run scripts/interop.sh"]
    fn anytls_reaches_the_origin_through_a_node() {
        let addr = std::env::var("SHADOWCORE_ANYTLS_INTEROP")
            .expect("set SHADOWCORE_ANYTLS_INTEROP=host:port (scripts/interop.sh does)");
        let hpkp = std::env::var("SHADOWCORE_ANYTLS_CERT")
            .map(|p| crate::tls::pin_hex_of_file(&p).expect("pin"))
            .expect("cert path");
        let target = std::env::var("SHADOWCORE_ANYTLS_TARGET")
            .expect("set the origin address it should reach");
        let (host, port) = addr.split_once(':').expect("host:port");

        let mut s = crate::backend::Server {
            kind: "AnyTLS".into(),
            host: host.to_string(),
            port: port.parse().expect("port"),
            password: std::env::var("SHADOWCORE_ANYTLS_PASSWORD")
                .unwrap_or_else(|_| "shadowcore-interop".into()),
            hpkp,
            sni: std::env::var("SHADOWCORE_ANYTLS_SNI")
                .unwrap_or_else(|_| "shadowcore.test".into()),
            ..Default::default()
        };
        let backend = new(&s).expect("backend");
        let mut conn = backend.dial(&target).expect("dial");
        conn.write_all(b"GET / HTTP/1.1\r\nHost: origin.test\r\nConnection: close\r\n\r\n")
            .expect("write");
        conn.flush().expect("flush");

        conn.set_nonblocking(true).expect("nonblocking");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        let mut got = Vec::with_capacity(64);
        let mut buf = [0u8; 1024];
        loop {
            match conn.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    got.extend_from_slice(&buf[..n]);
                    if got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK") {
                        break;
                    }
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "anytls: peer stalled; the origin marker never arrived"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                Err(e) => panic!("anytls: read through the node: {e}"),
            }
        }
        assert!(
            got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK"),
            "missing marker in {got:?}"
        );
        s.password.clear();
    }

    /// The UoT-v2 datagram channel against the same node:
    /// `SHADOWCORE_INTEROP_UDP_TARGET` names the UDP echo, and the echo
    /// proves the `[01][addr][len][p]` / `[len][p]` framing survived
    /// both directions.
    #[test]
    #[ignore = "needs an anytls node: run scripts/interop.sh"]
    fn anytls_uot_carries_a_datagram_both_ways_through_a_node() {
        let addr = std::env::var("SHADOWCORE_ANYTLS_INTEROP")
            .expect("set SHADOWCORE_ANYTLS_INTEROP=host:port (scripts/interop.sh does)");
        let hpkp = std::env::var("SHADOWCORE_ANYTLS_CERT")
            .map(|p| crate::tls::pin_hex_of_file(&p).expect("pin"))
            .expect("cert path");
        let target =
            std::env::var("SHADOWCORE_INTEROP_UDP_TARGET").expect("set the udp echo address");
        let (host, port) = addr.split_once(':').expect("host:port");
        let (thost, tport) = target.split_once(':').expect("host:port");

        let s = crate::backend::Server {
            kind: "AnyTLS".into(),
            host: host.to_string(),
            port: port.parse().expect("port"),
            password: std::env::var("SHADOWCORE_ANYTLS_PASSWORD")
                .unwrap_or_else(|_| "shadowcore-interop".into()),
            hpkp,
            sni: std::env::var("SHADOWCORE_ANYTLS_SNI")
                .unwrap_or_else(|_| "shadowcore.test".into()),
            ..Default::default()
        };
        let backend = new(&s).expect("backend");
        assert!(backend.udp_capable(), "the backend advertises UDP");
        let mut chan = backend
            .dial_udp(thost, tport.parse().expect("port"), 1, false)
            .expect("dial_udp");

        const MSG: &[u8] = b"SHADOWCORE-ANYTLS-UOT";
        chan.send(MSG).expect("send the datagram");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        let mut buf = [0u8; 2048];
        loop {
            match chan.recv(&mut buf) {
                Ok(n) => {
                    assert_eq!(&buf[..n], MSG, "the echo returns the same datagram");
                    break;
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "anytls uot: node stalled; the echo never arrived within the deadline"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                Err(e) => panic!("anytls uot: read through the node: {e}"),
            }
        }
    }

    /// AnyTLS over TLS against sing-box's own inbound — the sha256
    /// password frame, padding scheme, and session protocol checked by
    /// code we did not write.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn anytls_exchanges_with_a_sing_box_node() {
        use crate::backend::interop_test::{assert_echo, echo_origin, sing_box_node};
        let origin = echo_origin();
        let (port, mut node_proc) = sing_box_node(
            r#"{"type":"anytls","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"users":[{"name":"t","password":"shadowcore-anytls"}],"tls":{"enabled":true,"certificate_path":"__CERT__","key_path":"__KEY__"}}"#,
        );
        let s = crate::backend::Server {
            kind: "AnyTLS".into(),
            host: "127.0.0.1".into(),
            port,
            password: "shadowcore-anytls".into(),
            sni: "pkcs12-test".into(),
            allow_insecure: true,
            ..Default::default()
        };
        let backend = new(&s).expect("backend");
        let mut conn = backend
            .dial(&origin.to_string())
            .expect("dial through the sing-box anytls node");
        assert_echo(&mut *conn, b"SHADOWCORE-ORIGIN-OK", "anytls/sing-box");
        let _ = node_proc.kill();
    }

    /// A bulk response exercises small framed reads over full TLS records;
    /// a short echo cannot expose plaintext-buffer exhaustion in the carrier.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn anytls_downloads_a_full_body_through_a_sing_box_node() {
        use crate::backend::interop_test::sing_box_node;
        use std::net::{Shutdown, TcpListener};
        use std::time::{Duration, Instant};
        const TOTAL: usize = 1024 * 1024;
        let origin = TcpListener::bind("127.0.0.1:0").unwrap();
        origin.set_nonblocking(true).unwrap();
        let target = origin.local_addr().unwrap();
        let deadline = Instant::now() + crate::testscale::dur_secs(8);
        let writer = std::thread::spawn(move || -> io::Result<()> {
            let mut socket = loop {
                match origin.accept() {
                    Ok((s, _)) => break s,
                    Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                        if Instant::now() >= deadline {
                            return Err(io::ErrorKind::TimedOut.into());
                        }
                        std::thread::sleep(Duration::from_millis(1));
                    }
                    Err(e) => return Err(e),
                }
            };
            socket.set_nonblocking(false)?;
            socket.set_read_timeout(Some(crate::testscale::dur_secs(8)))?;
            socket.set_write_timeout(Some(crate::testscale::dur_secs(8)))?;
            let mut request = [0u8; 1];
            socket.read_exact(&mut request)?;
            assert_eq!(request, [b'D']);
            let block = [0x5Au8; 32768];
            for _ in 0..TOTAL / block.len() {
                socket.write_all(&block)?;
            }
            socket.shutdown(Shutdown::Write)
        });
        let (port, mut node_proc) = sing_box_node(
            r#"{"type":"anytls","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"users":[{"name":"t","password":"shadowcore-anytls"}],"tls":{"enabled":true,"certificate_path":"__CERT__","key_path":"__KEY__"}}"#,
        );
        let backend = new(&crate::backend::Server {
            kind: "AnyTLS".into(),
            host: "127.0.0.1".into(),
            port,
            password: "shadowcore-anytls".into(),
            sni: "pkcs12-test".into(),
            allow_insecure: true,
            ..Default::default()
        })
        .unwrap();
        let mut stream = backend.dial(&target.to_string()).unwrap();
        let outcome = (|| -> io::Result<usize> {
            stream.write_all(b"D")?;
            let mut total = 0;
            let mut buf = [0u8; 8192];
            loop {
                if Instant::now() >= deadline {
                    return Err(io::ErrorKind::TimedOut.into());
                }
                match stream.read(&mut buf) {
                    Ok(0) => return Ok(total),
                    Ok(n) => {
                        if !buf[..n].iter().all(|&b| b == 0x5A) {
                            return Err(io::Error::new(
                                io::ErrorKind::InvalidData,
                                "payload changed",
                            ));
                        }
                        total += n;
                    }
                    Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                        crate::poller::poll_one(
                            stream.poll_socket().unwrap(),
                            crate::poller::POLLIN,
                            10,
                        )?;
                    }
                    Err(e) => {
                        return Err(io::Error::new(
                            e.kind(),
                            format!("after {total} bytes: {e}"),
                        ))
                    }
                }
            }
        })();
        drop(stream);
        let _ = node_proc.kill();
        let sent = writer.join().unwrap();
        eprintln!("AnyTLS bulk read={outcome:?}; origin write={sent:?}");
        assert_eq!(outcome.expect("complete AnyTLS download"), TOTAL);
        sent.expect("origin wrote the complete body");
    }

    /// The UoT-v2 datagram channel against sing-box's anytls inbound —
    /// the `[01][addr][len][p]` framing survives both directions through
    /// code we did not write.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn anytls_carries_a_datagram_through_a_sing_box_node() {
        use crate::backend::interop_test::{assert_udp_echo, sing_box_node, udp_echo_origin};
        let origin = udp_echo_origin();
        let (port, mut node_proc) = sing_box_node(
            r#"{"type":"anytls","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"users":[{"name":"t","password":"shadowcore-anytls"}],"tls":{"enabled":true,"certificate_path":"__CERT__","key_path":"__KEY__"}}"#,
        );
        let s = crate::backend::Server {
            kind: "AnyTLS".into(),
            host: "127.0.0.1".into(),
            port,
            password: "shadowcore-anytls".into(),
            sni: "pkcs12-test".into(),
            allow_insecure: true,
            ..Default::default()
        };
        let backend = new(&s).expect("backend");
        assert!(backend.udp_capable(), "the backend advertises UDP");
        let mut chan = backend
            .dial_udp(&origin.ip().to_string(), origin.port(), 1, false)
            .expect("dial_udp");
        assert_udp_echo(&mut *chan, b"SHADOWCORE-ORIGIN-OK", "anytls-udp/sing-box");
        let _ = node_proc.kill();
    }
}
