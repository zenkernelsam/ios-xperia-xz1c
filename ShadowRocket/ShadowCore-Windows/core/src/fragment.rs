//! `GCDSSLFragment` — TLS-record fragmentation (`fragment=` on the server).
//!
//! Binary contract (`-[DLWServerFragment parseFragment:]` 0x10005e320,
//! `-[GCDSSLFragment *]` 0x1002366xx):
//!
//! - The fragment string grammar is
//!   `[enabled,]lenMin-lenMax,intervalMin-intervalMax[,start-end|word]` —
//!   a leading `<int>,` sets `enabled` (only `1` enables; `0` or `2`
//!   disable); without it the scanner rewinds and the entry is treated as
//!   enabled (`v14` resets to 1). A malformed main pattern falls back to
//!   `enabled=0`, `length=40-60`, `interval=30-50`, `packets=0-1`/`tlshello`.
//! - `PacketsEnd == 0` makes `initWithDict:` return nil — the fragment
//!   object does not exist.
//! - "tlshello" leaves the scanned defaults `start=0,end=1` — only record
//!   index 1 (the ClientHello) is fragmented; `isTLSHandshake` is `end==1`.
//! - `shouldBypassFragmentation`: `index < start || index > end` → the
//!   record passes through unmodified.
//! - The TCP TLS path always runs `setType:2` — record-rewrite mode: each
//!   segment is emitted as its own TLS record (`[5B hdr, len=seg][bytes]`),
//!   which is what defeats DPI ClientHello inspection.
//! - `generateSegmentWithLength`: remaining ≤ `LengthMax` → the rest,
//!   else uniform `[LengthMin, LengthMax)` (`arc4random_uniform`).
//! - `randomInterval` uniform `[IntervalMin, IntervalMax)` ms between
//!   segment writes.
//! - `isCompleted`: `index > end` or (`index == end` && record drained) —
//!   afterwards everything bypasses.

use crate::io_util::Stream;
use std::collections::VecDeque;
use std::io::{self, Read, Write};
use std::sync::{Arc, Mutex};

/// `DLWServerFragment` — the parsed `fragment=` value.
#[derive(Clone, Debug, Default)]
pub struct FragCfg {
    pub enabled: bool,
    pub length_min: u16,
    pub length_max: u16,
    pub interval_min: u16,
    pub interval_max: u16,
    /// `packets.start` — 0 in the `tlshello` arm.
    pub packets_start: u16,
    /// `packets.end` — 0 ⇒ the fragment object is never created.
    pub packets_end: u16,
}

impl FragCfg {
    /// `fragment=` absent or resolved disabled/empty — cheap call-site test.
    pub fn is_disabled(&self) -> bool {
        !self.enabled || self.packets_end == 0
    }
}

/// `-[DLWServerFragment parseFragment:]` — same grammar and the same
/// malformed-input defaults (`enabled=0`, `40-60`, `30-50`, `0-1`).
pub fn parse_fragment(spec: &str) -> FragCfg {
    let mut cfg = FragCfg {
        enabled: false,
        length_min: 40,
        length_max: 60,
        interval_min: 30,
        interval_max: 50,
        packets_start: 0,
        packets_end: 1,
    };
    let spec = spec.trim();
    if spec.is_empty() {
        return cfg;
    }
    // The leading `enabled` token is optional: `scanInt` + `,` must both
    // succeed, otherwise the scanner rewinds (v14 resets to 1 → enabled).
    let mut rest = spec;
    let mut enabled = true;
    if let Some((head, tail)) = spec.split_once(',') {
        if let Ok(v) = head.trim().parse::<i64>() {
            enabled = v == 1;
            rest = tail;
        }
    }
    let mut it = rest.splitn(3, ',');
    let (Some(len), Some(iv)) = (it.next(), it.next()) else {
        return cfg;
    };
    let Some((lmin, lmax)) = parse_range(len) else {
        return cfg;
    };
    let Some((imin, imax)) = parse_range(iv) else {
        return cfg;
    };
    // The main pattern parsed — the binary's malformed-input fallback
    // (`v14 = 0`) no longer applies, so the enabled prefix counts.
    cfg.enabled = enabled;
    cfg.length_min = lmin;
    cfg.length_max = lmax;
    cfg.interval_min = imin;
    cfg.interval_max = imax;
    if let Some(pkts) = it.next() {
        if let Some((s, e)) = parse_range(pkts) {
            cfg.packets_start = s;
            cfg.packets_end = e;
        }
        // Any word ("tlshello" or other) leaves start=0,end=1 — the word
        // itself is only stored, never branched on.
    }
    cfg
}

fn parse_range(s: &str) -> Option<(u16, u16)> {
    let (a, b) = s.trim().split_once('-')?;
    Some((a.trim().parse().ok()?, b.trim().parse().ok()?))
}

/// `arc4random_uniform(n)` — unbiased uniform in `[0, n)`.
fn uniform(n: u32) -> u32 {
    if n <= 1 {
        return 0;
    }
    let zone = u32::MAX - u32::MAX % n;
    loop {
        match getrandom::u32() {
            Ok(v) if v < zone => return v % n,
            Ok(_) => continue,
            Err(_) => return 0,
        }
    }
}

/// One outbound unit: already-formed wire bytes, plus whether a
/// `randomInterval` wait precedes the next unit (`SEP` markers in the
/// binary's dispatch queue).
struct Seg {
    bytes: Vec<u8>,
    sleep_after: bool,
}

/// A stream that rewrites in-range outbound TLS records into fragments.
///
/// Sits *under* the TLS session (the binary intercepts the socket's write
/// path): rustls' `write_tls` hands complete TLS records which are parsed,
/// counted, and — inside `[start, end]` — re-emitted as one record per
/// segment with `interval` delays. Inbound and post-window writes pass
/// through untouched.
pub struct FragmentStream {
    inner: Arc<Mutex<FragInner>>,
}

struct FragInner {
    sock: Box<dyn Stream>,
    cfg: FragCfg,
    /// Unconsumed bytes of the *outbound* direction awaiting a complete
    /// record — parsing is incremental since `write` boundaries are
    /// arbitrary.
    pending: Vec<u8>,
    /// Records seen (`_index`); inside `[start, end]` they fragment.
    index: u32,
    /// `isCompleted` — past `end`, stop parsing entirely.
    bypass: bool,
    /// Fully-formed outbound queue (rewritten records + passthrough).
    outq: VecDeque<Seg>,
}

impl FragmentStream {
    pub fn new(sock: Box<dyn Stream>, cfg: FragCfg) -> Self {
        Self {
            inner: Arc::new(Mutex::new(FragInner {
                sock,
                cfg,
                pending: Vec::new(),
                index: 0,
                bypass: false,
                outq: VecDeque::new(),
            })),
        }
    }

    /// Wrap `sock` when the server has an enabled fragment spec —
    /// `PacketsEnd == 0`/`!enabled` leaves it untouched (`initWithDict`
    /// returning nil).
    pub fn wrap(sock: Box<dyn Stream>, cfg: &FragCfg) -> Box<dyn Stream> {
        if cfg.is_disabled() {
            sock
        } else {
            Box::new(Self::new(sock, cfg.clone()))
        }
    }
}

impl FragInner {
    /// `generateSegmentWithLength`: remaining ≤ max → the rest, else
    /// uniform `[min, max)`.
    fn segment_len(&self, remaining: usize) -> usize {
        let max = self.cfg.length_max as usize;
        if max == 0 || remaining <= max {
            remaining
        } else {
            self.cfg.length_min as usize
                + uniform((max - self.cfg.length_min as usize) as u32) as usize
        }
    }

    fn in_range(&self, index: u32) -> bool {
        index >= self.cfg.packets_start as u32 && index <= self.cfg.packets_end as u32
    }

    /// Move complete records out of `pending` into `outq`, fragmenting the
    /// in-range ones (type 2: one TLS record per segment).
    fn drain_records(&mut self) {
        while !self.bypass {
            if self.pending.len() < 5 {
                break;
            }
            let len = u16::from_be_bytes([self.pending[3], self.pending[4]]) as usize;
            if self.pending.len() < 5 + len {
                break;
            }
            self.index += 1;
            let rec: Vec<u8> = self.pending.drain(..5 + len).collect();
            if !self.in_range(self.index) {
                self.outq.push_back(Seg {
                    bytes: rec,
                    sleep_after: false,
                });
            } else {
                // `[hdr][seg]…` — each segment a full TLS record of the same
                // type/version, a `randomInterval` wait before the next.
                let mut off = 0;
                while off < len {
                    let seg = self.segment_len(len - off);
                    let mut s = Vec::with_capacity(5 + seg);
                    s.extend_from_slice(&rec[..3]);
                    s.extend_from_slice(&(seg as u16).to_be_bytes());
                    s.extend_from_slice(&rec[5 + off..5 + off + seg]);
                    off += seg;
                    self.outq.push_back(Seg {
                        bytes: s,
                        sleep_after: off < len,
                    });
                }
            }
            // `isCompleted`: `index > end` — afterwards bypass.
            if self.index > self.cfg.packets_end as u32 {
                self.bypass = true;
            }
        }
        if self.bypass && !self.pending.is_empty() {
            let rest = std::mem::take(&mut self.pending);
            self.outq.push_back(Seg {
                bytes: rest,
                sleep_after: false,
            });
        }
    }

    /// Push `outq` onto the socket, sleeping `randomInterval` ms at the
    /// marked boundaries (only ever inside fragmented records, which are
    /// handshake-time — blocking sleeps there are faithful).
    fn push(&mut self) -> io::Result<()> {
        while let Some(seg) = self.outq.pop_front() {
            match self.write_all(&seg.bytes) {
                Ok(()) => {}
                Err(e) => {
                    // Restore the unit for retry — a WouldBlock keeps the
                    // tail queued rather than letting the caller resend.
                    self.outq.push_front(seg);
                    return Err(e);
                }
            }
            if seg.sleep_after {
                let ms = self.cfg.interval_min as u32
                    + uniform((self.cfg.interval_max - self.cfg.interval_min) as u32);
                if ms > 0 {
                    std::thread::sleep(std::time::Duration::from_millis(ms as u64));
                }
            }
        }
        Ok(())
    }

    fn write_all(&mut self, mut buf: &[u8]) -> io::Result<()> {
        while !buf.is_empty() {
            match self.sock.write(buf) {
                Ok(0) => return Err(io::ErrorKind::WriteZero.into()),
                Ok(n) => buf = &buf[n..],
                Err(e) => return Err(e),
            }
        }
        Ok(())
    }
}

impl Read for FragmentStream {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        self.inner.lock().expect("fragment").sock.read(out)
    }
}

impl Write for FragmentStream {
    /// `write` accepts the whole buffer into the pending parse queue and
    /// drains whatever is complete — matching the `TlsStream` contract
    /// that plaintext taken is plaintext owned (no caller retries).
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        let mut s = self.inner.lock().expect("fragment");
        s.pending.extend_from_slice(buf);
        s.drain_records();
        s.push()?;
        Ok(buf.len())
    }

    fn flush(&mut self) -> io::Result<()> {
        let mut s = self.inner.lock().expect("fragment");
        s.drain_records();
        s.push()?;
        s.sock.flush()
    }
}

impl Stream for FragmentStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(Self {
            inner: Arc::clone(&self.inner),
        }))
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.inner
            .lock()
            .expect("fragment")
            .sock
            .set_nonblocking(on)
    }

    fn shareable_across_threads(&self) -> bool {
        false
    }

    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        let s = self.inner.lock().expect("fragment");
        s.sock.poll_events(
            readable,
            writable || !s.outq.is_empty() || !s.pending.is_empty(),
        )
    }

    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> io::Result<()> {
        let s = self.inner.lock().expect("fragment");
        s.sock.poll_stream_set(
            out,
            readable,
            writable || !s.outq.is_empty() || !s.pending.is_empty(),
        )
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.inner.lock().expect("fragment").sock.poll_socket()
    }

    fn wants_write(&self) -> bool {
        let s = self.inner.lock().expect("fragment");
        !s.outq.is_empty() || !s.pending.is_empty() || s.sock.wants_write()
    }

    fn shutdown_write(&self) -> io::Result<()> {
        let mut s = self.inner.lock().expect("fragment");
        s.drain_records();
        s.push()?;
        s.sock.shutdown_write()
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::Cursor;

    /// Shared-capture pipe: the test reads whatever reached the wire.
    struct Pipe {
        wire: Arc<Mutex<Vec<u8>>>,
        rd: Cursor<Vec<u8>>,
    }
    impl Pipe {
        fn new() -> (Self, Arc<Mutex<Vec<u8>>>) {
            let wire = Arc::new(Mutex::new(Vec::new()));
            (
                Self {
                    wire: Arc::clone(&wire),
                    rd: Cursor::new(Vec::new()),
                },
                wire,
            )
        }
    }
    impl Read for Pipe {
        fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
            self.rd.read(out)
        }
    }
    impl Write for Pipe {
        fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
            self.wire.lock().unwrap().extend_from_slice(buf);
            Ok(buf.len())
        }
        fn flush(&mut self) -> io::Result<()> {
            Ok(())
        }
    }
    impl Stream for Pipe {
        fn dup(&self) -> io::Result<Box<dyn Stream>> {
            unimplemented!()
        }
        fn set_nonblocking(&self, _on: bool) -> io::Result<()> {
            Ok(())
        }
        fn poll_socket(&self) -> Option<crate::poller::Socket> {
            None
        }
    }

    fn rec(typ: u8, payload: &[u8]) -> Vec<u8> {
        let mut r = vec![typ, 3, 3];
        r.extend_from_slice(&(payload.len() as u16).to_be_bytes());
        r.extend_from_slice(payload);
        r
    }

    fn wire_of(f: &FragmentStream, wire: &Arc<Mutex<Vec<u8>>>) -> Vec<u8> {
        let _ = f;
        wire.lock().unwrap().clone()
    }

    /// `parseFragment:` — defaults, the enabled prefix, the full form.
    #[test]
    fn parse_fragment_grammar() {
        let d = parse_fragment("");
        assert!(!d.enabled, "empty → disabled default");
        assert_eq!((d.length_min, d.length_max), (40, 60));
        assert_eq!((d.interval_min, d.interval_max), (30, 50));
        assert_eq!((d.packets_start, d.packets_end), (0, 1));

        let e = parse_fragment("1,10-20,5-15,tlshello");
        assert!(e.enabled);
        assert_eq!((e.length_min, e.length_max), (10, 20));
        assert_eq!((e.interval_min, e.interval_max), (5, 15));
        assert_eq!((e.packets_start, e.packets_end), (0, 1));

        let n = parse_fragment("1,10-20,5-15,1-3");
        assert_eq!((n.packets_start, n.packets_end), (1, 3));

        // Leading int without `1` disables; no prefix at all enables.
        assert!(!parse_fragment("0,10-20,5-15,tlshello").enabled);
        assert!(!parse_fragment("2,10-20,5-15,tlshello").enabled);
        assert!(parse_fragment("10-20,5-15,tlshello").enabled);

        // Malformed main pattern → binary defaults (disabled).
        let m = parse_fragment("garbage");
        assert!(!m.enabled && m.length_min == 40);
        assert!(m.is_disabled());
        // `PacketsEnd=0` → `initWithDict` nil → no fragment object.
        assert!(parse_fragment("1,10-20,5-15,0-0").is_disabled());
    }

    /// Type-2 rewrite: an in-range record becomes one TLS record per
    /// segment, headers re-emitted with the segment length, payload bytes
    /// verbatim.
    #[test]
    fn in_range_record_is_rewritten_into_segment_records() {
        let c = parse_fragment("1,10-10,0-0,tlshello");
        let (pipe, wire) = Pipe::new();
        let mut f = FragmentStream::new(Box::new(pipe), c);
        let payload = vec![0xAB; 25];
        let record = rec(22, &payload);
        f.write_all(&record).unwrap();
        f.flush().unwrap();
        let wire = wire_of(&f, &wire);
        // 25B → segments ≤10: 10+10+5 → three records.
        assert_eq!(wire.len(), 25 + 3 * 5);
        let mut off = 0;
        let mut segs = Vec::new();
        let mut joined = Vec::new();
        while off < wire.len() {
            let l = u16::from_be_bytes([wire[off + 3], wire[off + 4]]) as usize;
            segs.push(l);
            assert_eq!(&wire[off..off + 3], &[22, 3, 3], "header kept");
            joined.extend_from_slice(&wire[off + 5..off + 5 + l]);
            off += 5 + l;
        }
        assert_eq!(segs, vec![10, 10, 5]);
        assert_eq!(off, wire.len());
        assert_eq!(joined, payload, "payload verbatim across segments");
    }

    /// Out-of-range records pass through untouched; once `end` is passed
    /// everything bypasses (`isCompleted`).
    #[test]
    fn out_of_range_records_pass_through() {
        let c = parse_fragment("1,10-10,0-0,tlshello"); // end=1 → only rec 1
        let (pipe, wire) = Pipe::new();
        let mut f = FragmentStream::new(Box::new(pipe), c);
        let r1 = rec(22, &vec![7; 25]); // record 1 → fragmented
        let r2 = rec(23, &vec![9; 25]); // record 2 → passthrough
        f.write_all(&r1).unwrap();
        f.write_all(&r2).unwrap();
        f.flush().unwrap();
        let wire = wire_of(&f, &wire);
        assert!(wire.ends_with(&r2), "record 2 emitted verbatim");
        assert_eq!(wire.len(), 25 + 3 * 5 + r2.len());
    }

    /// `packets.start..=end` bounds the window: records 1-3 fragment,
    /// record 4 bypasses.
    #[test]
    fn numeric_packet_window_bounds_the_rewrite() {
        let c = parse_fragment("1,10-10,0-0,1-3");
        let (pipe, wire) = Pipe::new();
        let mut f = FragmentStream::new(Box::new(pipe), c);
        for i in 0..4u8 {
            f.write_all(&rec(22, &vec![i; 12])).unwrap();
        }
        f.flush().unwrap();
        let wire = wire_of(&f, &wire);
        // Records 1-3 fragment (12 → 10+2 = 2 recs each = 7B+7B hdr'd →
        // 3×(12+10)); record 4 verbatim (12+5).
        assert_eq!(wire.len(), 3 * (12 + 10) + (12 + 5));
        let tail = &wire[wire.len() - 17..];
        assert_eq!(tail[0], 22, "record 4 verbatim");
    }

    /// Partial header/payload across writes still parses (incremental).
    #[test]
    fn partial_writes_still_parse_the_record() {
        let c = parse_fragment("1,10-10,0-0,tlshello");
        let (pipe, wire) = Pipe::new();
        let mut f = FragmentStream::new(Box::new(pipe), c);
        let record = rec(22, &vec![5; 25]);
        f.write_all(&record[..3]).unwrap();
        f.write_all(&record[3..12]).unwrap();
        f.write_all(&record[12..]).unwrap();
        f.flush().unwrap();
        assert_eq!(wire_of(&f, &wire).len(), 25 + 3 * 5);
    }
}
