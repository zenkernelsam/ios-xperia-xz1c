//! The IKCP core `DLWKcpSession` embeds — the corpus's `ikcp_*` functions
//! (`ikcp_create` 0x1003f6720 … `ikcp_waitsnd` 0x1003f7f20) are the
//! skywind3000 reference implementation carried by kcp-go, in stream mode
//! (`var45 = 1` — `kcpSendv` feeds each iovec through `ikcp_send`).
//!
//! Verified against the binary's own constants:
//!   - `ikcp_create`: `rx_rto = 200` def, `rx_minrto = 100`, `dead_link = 20`,
//!     `snd_wnd = 32`, `rcv_wnd = 128`, `mtu = 1400`, `interval = 100`,
//!     `ts_flush = current`, `probe_wait = 0`.
//!   - `ikcp_nodelay` (0x1003f7e9c): `rx_minrto = nodelay ? 30 : 100`,
//!     `interval` clamped `[10, 5000]`, `fastresend`/`nocwnd` stored raw.
//!   - `ikcp_flush` (0x1003f7734): original-kcp retransmit arms —
//!     `resendts = current + rto + rtomin` on first send,
//!     `rto += max(rto, rx_rto)` on RTO under `nodelay == 0`,
//!     `rto += rto/2` under `nodelay == 1`, `resendts = current + rto`,
//!     `fastack >= resent` fast-retrans gated by `xmit <= fastlimit`,
//!     `xmit >= dead_link` sets `state = -1`.

#![allow(dead_code)]

pub(crate) const IKCP_RTO_NDL: u32 = 30; // nodelay min rto
pub(crate) const IKCP_RTO_MIN: u32 = 100; // normal min rto
pub(crate) const IKCP_RTO_DEF: u32 = 200;
pub(crate) const IKCP_RTO_MAX: u32 = 60000;
pub(crate) const IKCP_CMD_PUSH: u8 = 81;
pub(crate) const IKCP_CMD_ACK: u8 = 82;
pub(crate) const IKCP_CMD_WASK: u8 = 83; // window ask
pub(crate) const IKCP_CMD_WINS: u8 = 84; // window tell
pub(crate) const IKCP_ASK_SEND: u32 = 1;
pub(crate) const IKCP_ASK_TELL: u32 = 2;
pub(crate) const IKCP_WND_SND: u32 = 32;
pub(crate) const IKCP_WND_RCV: u32 = 128;
pub(crate) const IKCP_MTU_DEF: usize = 1400;
pub(crate) const IKCP_ACK_FAST: u32 = 3;
pub(crate) const IKCP_INTERVAL: u32 = 100;
pub(crate) const IKCP_OVERHEAD: usize = 24;
pub(crate) const IKCP_DEADLINK: u32 = 20;
pub(crate) const IKCP_THRESH_INIT: u32 = 2;
pub(crate) const IKCP_THRESH_MIN: u32 = 2;
pub(crate) const IKCP_PROBE_INIT: u32 = 7000;
pub(crate) const IKCP_PROBE_LIMIT: u32 = 120000;
pub(crate) const IKCP_FASTACK_LIMIT: u32 = 5;

/// `a - b` in wrap-around signed time units (`_itimediff`).
#[inline]
fn itimediff(later: u32, earlier: u32) -> i32 {
    later.wrapping_sub(earlier) as i32
}

/// One queued or in-flight segment (`IKCPSEG`).
#[derive(Clone, Debug)]
pub(crate) struct Seg {
    pub conv: u32,
    pub cmd: u8,
    pub frg: u8,
    pub wnd: u16,
    pub ts: u32,
    pub sn: u32,
    pub una: u32,
    pub resendts: u32,
    pub rto: u32,
    pub fastack: u32,
    pub xmit: u32,
    pub data: Vec<u8>,
}

impl Seg {
    fn encode(&self, buf: &mut Vec<u8>) {
        buf.extend_from_slice(&self.conv.to_le_bytes());
        buf.push(self.cmd);
        buf.push(self.frg);
        buf.extend_from_slice(&self.wnd.to_le_bytes());
        buf.extend_from_slice(&self.ts.to_le_bytes());
        buf.extend_from_slice(&self.sn.to_le_bytes());
        buf.extend_from_slice(&self.una.to_le_bytes());
        buf.extend_from_slice(&(self.data.len() as u32).to_le_bytes());
        buf.extend_from_slice(&self.data);
    }
}

/// `ikcpcb` — the KCP control block.
pub(crate) struct Kcp {
    pub conv: u32,
    pub mtu: usize,
    pub mss: usize,
    pub state: i32,
    pub snd_una: u32,
    pub snd_nxt: u32,
    pub rcv_nxt: u32,
    pub ssthresh: u32,
    rx_rttval: i32,
    rx_srtt: i32,
    rx_rto: u32,
    rx_minrto: u32,
    pub snd_wnd: u32,
    pub rcv_wnd: u32,
    rmt_wnd: u32,
    cwnd: u32,
    probe: u32,
    current: u32,
    pub interval: u32,
    ts_flush: u32,
    pub xmit: u32,
    pub nodelay: u32,
    updated: bool,
    ts_probe: u32,
    probe_wait: u32,
    pub dead_link: u32,
    incr: u32,
    acklist: Vec<(u32, u32)>,
    snd_queue: VecDeque<Seg>,
    rcv_queue: VecDeque<Seg>,
    snd_buf: VecDeque<Seg>,
    rcv_buf: Vec<Seg>,
    pub fastresend: i32,
    pub fastlimit: u32,
    pub nocwnd: bool,
    /// `var45` — stream mode: `frg` is always 0 and `recv` merges freely.
    pub stream: bool,
    /// Bytes emitted by `flush` since the last `take_output`.
    output: Vec<Vec<u8>>,
    out_mtu_frag: Vec<u8>,
}

use std::collections::VecDeque;

impl Kcp {
    /// `ikcp_create` — conv given, user data unused.
    pub fn new(conv: u32) -> Kcp {
        let mut k = Kcp {
            conv,
            mtu: IKCP_MTU_DEF,
            mss: IKCP_MTU_DEF - IKCP_OVERHEAD,
            state: 0,
            snd_una: 0,
            snd_nxt: 0,
            rcv_nxt: 0,
            ssthresh: IKCP_THRESH_INIT,
            rx_rttval: 0,
            rx_srtt: 0,
            rx_rto: IKCP_RTO_DEF,
            rx_minrto: IKCP_RTO_MIN,
            snd_wnd: IKCP_WND_SND,
            rcv_wnd: IKCP_WND_RCV,
            rmt_wnd: IKCP_WND_RCV,
            cwnd: 0,
            probe: 0,
            current: 0,
            interval: IKCP_INTERVAL,
            ts_flush: 0,
            xmit: 0,
            nodelay: 0,
            updated: false,
            ts_probe: 0,
            probe_wait: 0,
            dead_link: IKCP_DEADLINK,
            incr: 0,
            acklist: Vec::new(),
            snd_queue: VecDeque::new(),
            rcv_queue: VecDeque::new(),
            snd_buf: VecDeque::new(),
            rcv_buf: Vec::new(),
            fastresend: 0,
            fastlimit: IKCP_FASTACK_LIMIT,
            nocwnd: false,
            stream: false,
            output: Vec::new(),
            out_mtu_frag: Vec::new(),
        };
        // `ikcp_create` stores 0 into rx_rttval/rx_srtt then sets the same
        // defaults — and the window counts above come from the corpus init.
        k.rcv_queue.clear();
        k
    }

    /// `ikcp_nodelay`: `interval` clamped [10,5000], minrto = 30 or 100.
    pub fn nodelay(&mut self, nodelay: i32, interval: i32, resend: i32, nc: i32) -> i32 {
        if nodelay >= 0 {
            self.nodelay = nodelay as u32;
            self.rx_minrto = if nodelay != 0 {
                IKCP_RTO_NDL
            } else {
                IKCP_RTO_MIN
            };
        }
        if interval >= 0 {
            let interval = interval.clamp(10, 5000);
            self.interval = interval as u32;
        }
        if resend >= 0 {
            self.fastresend = resend;
        }
        if nc >= 0 {
            self.nocwnd = nc != 0;
        }
        0
    }

    /// `ikcp_wndsize` — binary clamps `rcv_wnd` to a **128 floor**
    /// (`if (a3 <= 0x80) v3 = 128 else v3 = a3`); `snd_wnd` stores raw.
    pub fn wndsize(&mut self, sndwnd: i32, rcvwnd: i32) -> i32 {
        if sndwnd >= 1 {
            self.snd_wnd = sndwnd as u32;
        }
        if rcvwnd >= 1 {
            self.rcv_wnd = if rcvwnd <= 0x80 { 128 } else { rcvwnd as u32 };
        }
        0
    }

    /// `ikcp_setmtu` — rejects `mtu < 50`; `mss = mtu - 24`.
    pub fn setmtu(&mut self, mtu: i32) -> i32 {
        let buffer = (mtu as usize)
            .saturating_add(IKCP_OVERHEAD)
            .saturating_mul(3);
        if buffer == 0 || mtu < 50 {
            return -1;
        }
        self.mtu = mtu as usize;
        self.mss = self.mtu - IKCP_OVERHEAD;
        0
    }

    /// `ikcp_waitsnd` — segments waiting to go out plus in flight.
    #[allow(dead_code)]
    pub fn waitsnd_pub(&self) -> usize {
        self.waitsnd()
    }

    #[allow(dead_code)]
    pub fn rmt_wnd_pub(&self) -> u32 {
        self.rmt_wnd
    }

    /// `ikcp_waitsnd` — segments waiting to go out plus in flight.
    pub fn waitsnd(&self) -> usize {
        self.snd_buf.len() + self.snd_queue.len()
    }

    /// `-[DLWKcpSession hasSendSpace]` — the disassembly reads
    /// `IKCPCB+0x38` (`snd_wnd`) and `+0x40` (**`rmt_wnd`**, the remote's
    /// advertised window — not `rcv_wnd`): `waitsnd < snd_wnd && < rmt_wnd`.
    pub fn has_send_space(&self) -> bool {
        let w = self.waitsnd() as u32;
        w < self.snd_wnd && w < self.rmt_wnd
    }

    /// Free receive window: `rcv_wnd - rcv_queue.len()`.
    fn wnd_unused(&self) -> u16 {
        let n = self.rcv_queue.len() as u32;
        if self.rcv_wnd > n {
            (self.rcv_wnd - n) as u16
        } else {
            0
        }
    }

    /// `ikcp_send` — message mode fragments by `frg`; stream mode tops-up the
    /// last queued segment then splits the remainder on `mss` boundaries.
    pub fn send(&mut self, buffer: &[u8]) -> i32 {
        if self.mss == 0 || buffer.is_empty() {
            return -1;
        }
        let mut off = 0usize;
        let mut remaining = buffer.len();
        if self.stream {
            // stream mode: top-up the last queued segment first.
            if let Some(old) = self.snd_queue.back_mut() {
                if old.data.len() < self.mss {
                    let extend = (self.mss - old.data.len()).min(remaining);
                    old.data.extend_from_slice(&buffer[..extend]);
                    off += extend;
                    remaining -= extend;
                }
            }
            if remaining == 0 {
                return 0;
            }
        }
        let count = (remaining + self.mss - 1) / self.mss;
        if count >= 256 || count == 0 {
            return -2;
        }
        for i in 0..count {
            let size = remaining.min(self.mss);
            let seg = Seg {
                conv: self.conv,
                cmd: IKCP_CMD_PUSH,
                frg: if self.stream {
                    0
                } else {
                    (count - i - 1) as u8
                },
                wnd: 0,
                ts: 0,
                sn: 0,
                una: 0,
                resendts: 0,
                rto: 0,
                fastack: 0,
                xmit: 0,
                data: buffer[off..off + size].to_vec(),
            };
            off += size;
            remaining -= size;
            self.snd_queue.push_back(seg);
        }
        0
    }

    /// `ikcp_peeksize` — length of the next complete message, -1 if none,
    /// -2 if a fragment group exceeds `len` (the caller passes -1 → any).
    pub fn peeksize(&self) -> i32 {
        if self.rcv_queue.is_empty() {
            return -1;
        }
        let seq = &self.rcv_queue[0];
        if seq.frg == 0 {
            return seq.data.len() as i32;
        }
        if (self.rcv_queue.len() as usize) < (seq.frg as usize + 1) {
            return -1;
        }
        let mut length = 0usize;
        for seg in self.rcv_queue.iter() {
            length += seg.data.len();
            if seg.frg == 0 {
                break;
            }
        }
        length as i32
    }

    /// `ikcp_recv` — move one complete message (or `max` stream bytes) out
    /// of `rcv_queue`. Returns bytes written, -1 empty, -2 over `max`.
    pub fn recv(&mut self, out: &mut Vec<u8>, max: usize) -> i32 {
        if self.rcv_queue.is_empty() {
            return -1;
        }
        let peeksize = self.peeksize();
        if peeksize < 0 {
            return -1;
        }
        if !self.stream && peeksize as usize > max {
            return -2;
        }
        let recover = self.rcv_queue.len() as u32 >= self.rcv_wnd;
        let want = if self.stream {
            (peeksize as usize).min(max)
        } else {
            peeksize as usize
        };
        let mut n = 0usize;
        while n < want {
            let Some(mut seg) = self.rcv_queue.pop_front() else {
                break;
            };
            if self.stream {
                let take = (want - n).min(seg.data.len());
                out.extend_from_slice(&seg.data[..take]);
                n += take;
                if take < seg.data.len() {
                    seg.data.drain(..take);
                    self.rcv_queue.push_front(seg);
                    break;
                }
            } else {
                let last = seg.frg == 0;
                out.extend_from_slice(&seg.data);
                n += seg.data.len();
                if last {
                    break;
                }
            }
        }
        self.slide_rcv_buf();
        // window reopened → tell the peer (probe |= ASK_TELL).
        if recover && (self.rcv_queue.len() as u32) < self.rcv_wnd {
            self.probe |= IKCP_ASK_TELL;
        }
        n as i32
    }

    /// Move any newly-contiguous segments from `rcv_buf` to `rcv_queue`
    /// and set `probe |= ASK_TELL` when the window just reopened.
    fn slide_rcv_buf(&mut self) {
        loop {
            let idx = self.rcv_buf.iter().position(|s| s.sn == self.rcv_nxt);
            match idx {
                Some(i) => {
                    let seg = self.rcv_buf.remove(i);
                    self.rcv_queue.push_back(seg);
                    self.rcv_nxt = self.rcv_nxt.wrapping_add(1);
                }
                None => break,
            }
        }
    }

    /// `ikcp_input` — original kcp.c semantics per 0x1003f7094:
    ///   per-segment: `parse_una` + `shrink_buf`; PUSH queues an ack and an
    ///   ordered `rcv_buf` insert; ACK does inline `update_ack`, `parse_ack`
    ///   (unlink that sn) and tracks `(maxack, lastack_ts)` — bumped only when
    ///   **both** `sn > maxack` and `ts > lastack_ts` (the binary's joint
    ///   predicate); WASK sets ASK_TELL; WINS no-ops. The tail runs a single
    ///   deferred `parse_fastack(maxack, lastack_ts)` iff any ACK arrived,
    ///   then the cwnd-growth arm gated on `snd_una` having advanced (there
    ///   is no `nocwnd` gate here — it lives in `flush`).
    pub fn input(&mut self, data: &[u8]) -> i32 {
        let prev_una = self.snd_una;
        let mut offset = 0usize;
        let mut saw_ack = false;
        let mut maxack = 0u32;
        let mut lastack_ts = 0u32;
        if self.state < 0 {
            return -1;
        }
        while offset + IKCP_OVERHEAD <= data.len() {
            let conv = u32::from_le_bytes(data[offset..offset + 4].try_into().unwrap());
            let cmd = data[offset + 4];
            let frg = data[offset + 5];
            let wnd = u16::from_le_bytes(data[offset + 6..offset + 8].try_into().unwrap());
            let ts = u32::from_le_bytes(data[offset + 8..offset + 12].try_into().unwrap());
            let sn = u32::from_le_bytes(data[offset + 12..offset + 16].try_into().unwrap());
            let una = u32::from_le_bytes(data[offset + 16..offset + 20].try_into().unwrap());
            let len =
                u32::from_le_bytes(data[offset + 20..offset + 24].try_into().unwrap()) as usize;
            offset += IKCP_OVERHEAD;
            if conv != self.conv {
                return -1;
            }
            if len > data.len() - offset {
                return -2;
            }
            if !(IKCP_CMD_PUSH..=IKCP_CMD_WINS).contains(&cmd) {
                return -3;
            }
            self.rmt_wnd = wnd as u32;
            self.parse_una(una);
            self.shrink_buf();
            match cmd {
                IKCP_CMD_ACK => {
                    if itimediff(self.current, ts) >= 0 {
                        self.update_ack(itimediff(self.current, ts));
                    }
                    self.parse_ack(sn);
                    self.shrink_buf();
                    saw_ack = true;
                    // The binary's joint predicate: bump (maxack, lastack_ts)
                    // only when the segment beats BOTH prior fields.
                    if (itimediff(sn, maxack) > 0 && itimediff(ts, lastack_ts) > 0)
                        || maxack == 0 && lastack_ts == 0
                    {
                        maxack = sn;
                        lastack_ts = ts;
                    }
                }
                IKCP_CMD_PUSH => {
                    if itimediff(sn, self.rcv_nxt.wrapping_add(self.rcv_wnd)) < 0 {
                        self.acklist.push((sn, ts));
                        if itimediff(sn, self.rcv_nxt) >= 0 {
                            let seg = Seg {
                                conv,
                                cmd,
                                frg,
                                wnd,
                                ts,
                                sn,
                                una,
                                resendts: 0,
                                rto: 0,
                                fastack: 0,
                                xmit: 0,
                                data: data[offset..offset + len].to_vec(),
                            };
                            self.parse_data(seg);
                        }
                    }
                }
                IKCP_CMD_WASK => self.probe |= IKCP_ASK_TELL,
                IKCP_CMD_WINS => {}
                _ => return -3,
            }
            offset += len;
        }
        // deferred `ikcp_parse_fastack(kcp, maxack, lastack_ts)`.
        if saw_ack && itimediff(maxack, self.snd_una) >= 0 && itimediff(maxack, self.snd_nxt) < 0 {
            for seg in self.snd_buf.iter_mut() {
                if itimediff(maxack, seg.sn) < 0 {
                    break;
                }
                if seg.sn != maxack && itimediff(lastack_ts, seg.ts) >= 0 {
                    seg.fastack = seg.fastack.wrapping_add(1);
                }
            }
        }
        // cwnd growth — gated on snd_una advancing (binary LABEL_9).
        if itimediff(self.snd_una, prev_una) < 1 {
            return 0;
        }
        let rmt_wnd = self.rmt_wnd;
        if self.cwnd < rmt_wnd {
            let mss = self.mss as u32;
            if self.cwnd < self.ssthresh {
                self.cwnd += 1;
                self.incr += mss;
            } else {
                if self.incr <= mss {
                    self.incr = mss;
                }
                self.incr += mss / 16 + mss * mss / self.incr;
                if mss + mss * self.cwnd <= self.incr {
                    self.cwnd = (self.incr + mss - 1) / mss.max(1);
                }
            }
            if self.cwnd > rmt_wnd {
                self.cwnd = rmt_wnd;
                self.incr = mss * rmt_wnd;
            }
        }
        0
    }

    /// `ikcp_parse_una` — drop snd_buf segs with `sn < una`.
    fn parse_una(&mut self, una: u32) {
        while let Some(f) = self.snd_buf.front() {
            if itimediff(una, f.sn) > 0 {
                self.snd_buf.pop_front();
            } else {
                break;
            }
        }
    }

    /// `ikcp_shrink_buf` — `snd_una` = snd_buf front, or `snd_nxt` if empty.
    fn shrink_buf(&mut self) {
        self.snd_una = match self.snd_buf.front() {
            Some(f) => f.sn,
            None => self.snd_nxt,
        };
    }

    /// `ikcp_parse_ack` — unlink the segment with `sn == sn`.
    fn parse_ack(&mut self, sn: u32) {
        if itimediff(sn, self.snd_una) < 0 || itimediff(sn, self.snd_nxt) >= 0 {
            return;
        }
        if let Some(pos) = self.snd_buf.iter().position(|s| s.sn == sn) {
            self.snd_buf.remove(pos);
        }
    }

    /// `ikcp_parse_data` — ordered insert into `rcv_buf`; duplicates dropped.
    fn parse_data(&mut self, seg: Seg) {
        let sn = seg.sn;
        if itimediff(sn, self.rcv_nxt.wrapping_add(self.rcv_wnd)) >= 0
            || itimediff(sn, self.rcv_nxt) < 0
        {
            return;
        }
        let pos = self
            .rcv_buf
            .iter()
            .position(|s| itimediff(sn, s.sn) <= 0)
            .unwrap_or(self.rcv_buf.len());
        if pos < self.rcv_buf.len() && self.rcv_buf[pos].sn == sn {
            return; // dup
        }
        self.rcv_buf.insert(pos, seg);
        self.slide_rcv_buf();
    }

    /// `ikcp_update_ack` — `rttval = (3*rttval + |rtt - srtt|) / 4`,
    /// `srtt = (7*srtt + rtt) / 8` floor 1,
    /// `rx_rto = clamp(srtt + max(interval, 4*rttval), rx_minrto, 60000)`.
    fn update_ack(&mut self, rtt: i32) {
        if self.rx_srtt == 0 {
            self.rx_srtt = rtt;
            self.rx_rttval = rtt / 2;
        } else {
            let delta = (rtt - self.rx_srtt).abs();
            self.rx_rttval = (3 * self.rx_rttval + delta) / 4;
            self.rx_srtt = (7 * self.rx_srtt + rtt) / 8;
            if self.rx_srtt < 1 {
                self.rx_srtt = 1;
            }
        }
        let rto = self.rx_srtt + (self.interval as i32).max(4 * self.rx_rttval);
        self.rx_rto = rto.clamp(self.rx_minrto as i32, IKCP_RTO_MAX as i32) as u32;
    }

    /// Emit one encoded segment; when `out` would exceed `mtu`, flush first.
    fn emit(&mut self, seg: &Seg) {
        emit_to(&mut self.out_mtu_frag, &mut self.output, self.mtu, seg);
    }

    /// Flush the mtu fragment if non-empty.
    fn emit_flush(&mut self) {
        if !self.out_mtu_frag.is_empty() {
            let buf = std::mem::take(&mut self.out_mtu_frag);
            self.output.push(buf);
        }
    }

    /// `ikcp_flush` — the decoded 0x1003f7734 flow.
    pub fn flush(&mut self) {
        if !self.updated {
            return;
        }
        let current = self.current;
        // 1. pending acks.
        let wnd = self.wnd_unused();
        for &(sn, ts) in &self.acklist.clone() {
            let seg = Seg {
                conv: self.conv,
                cmd: IKCP_CMD_ACK,
                frg: 0,
                wnd,
                ts,
                sn,
                una: self.rcv_nxt,
                resendts: 0,
                rto: 0,
                fastack: 0,
                xmit: 0,
                data: Vec::new(),
            };
            self.emit(&seg);
        }
        self.acklist.clear();

        // 2. probe bookkeeping (rmt_wnd == 0).
        if self.rmt_wnd == 0 {
            if self.probe_wait == 0 {
                self.probe_wait = IKCP_PROBE_INIT;
                self.ts_probe = current + self.probe_wait;
            } else if itimediff(current, self.ts_probe) >= 0 {
                if self.probe_wait < IKCP_PROBE_INIT {
                    self.probe_wait = IKCP_PROBE_INIT;
                }
                self.probe_wait += self.probe_wait / 2;
                if self.probe_wait > IKCP_PROBE_LIMIT {
                    self.probe_wait = IKCP_PROBE_LIMIT;
                }
                self.ts_probe = current + self.probe_wait;
                self.probe |= IKCP_ASK_SEND;
            }
        } else {
            self.ts_probe = 0;
            self.probe_wait = 0;
        }

        // 3. ask/tell probes.
        if self.probe & IKCP_ASK_SEND != 0 {
            let seg = Seg {
                conv: self.conv,
                cmd: IKCP_CMD_WASK,
                frg: 0,
                wnd: self.wnd_unused(),
                ts: 0,
                sn: 0,
                una: self.rcv_nxt,
                resendts: 0,
                rto: 0,
                fastack: 0,
                xmit: 0,
                data: Vec::new(),
            };
            self.emit(&seg);
        }
        if self.probe & IKCP_ASK_TELL != 0 {
            let seg = Seg {
                conv: self.conv,
                cmd: IKCP_CMD_WINS,
                frg: 0,
                wnd: self.wnd_unused(),
                ts: 0,
                sn: 0,
                una: self.rcv_nxt,
                resendts: 0,
                rto: 0,
                fastack: 0,
                xmit: 0,
                data: Vec::new(),
            };
            self.emit(&seg);
        }
        self.probe = 0;

        // 4. move snd_queue → snd_buf under the effective window.
        let mut cwnd_cap = self.snd_wnd.min(self.rmt_wnd);
        if !self.nocwnd && self.cwnd < cwnd_cap {
            cwnd_cap = self.cwnd;
        }
        while itimediff(self.snd_nxt, self.snd_una + cwnd_cap) < 0 {
            let Some(mut seg) = self.snd_queue.pop_front() else {
                break;
            };
            seg.conv = self.conv;
            seg.cmd = IKCP_CMD_PUSH;
            seg.frg = seg.frg; // kept
            seg.wnd = self.wnd_unused();
            seg.ts = current;
            seg.sn = self.snd_nxt;
            self.snd_nxt = self.snd_nxt.wrapping_add(1);
            seg.una = self.rcv_nxt;
            seg.resendts = current;
            seg.rto = self.rx_rto;
            seg.fastack = 0;
            seg.xmit = 0;
            self.snd_buf.push_back(seg);
        }

        // 5. retransmit pass.
        let resent: u32 = if self.fastresend > 0 {
            self.fastresend as u32
        } else {
            0xFFFFFFFF
        };
        let rtomin = if self.nodelay == 0 {
            self.rx_rto >> 3
        } else {
            0
        };
        let mut change = false;
        let mut lost = false;
        let wnd_now = self.wnd_unused();
        for i in 0..self.snd_buf.len() {
            // `emit` needs &mut output while the seg is borrowed — do the
            // state update under the borrow, emit through a detached call.
            let (need, dead) = {
                let seg = &mut self.snd_buf[i];
                let mut needsend = false;
                if seg.xmit == 0 {
                    needsend = true;
                    seg.xmit = 1;
                    seg.rto = self.rx_rto;
                    seg.resendts = current.wrapping_add(seg.rto).wrapping_add(rtomin);
                } else if itimediff(current, seg.resendts) >= 0 {
                    needsend = true;
                    seg.xmit += 1;
                    self.xmit += 1;
                    if self.nodelay == 0 {
                        seg.rto += seg.rto.max(self.rx_rto);
                    } else {
                        seg.rto += seg.rto / 2;
                    }
                    seg.resendts = current.wrapping_add(seg.rto);
                    lost = true;
                } else if seg.fastack >= resent {
                    if seg.xmit <= self.fastlimit || self.fastlimit == 0 {
                        needsend = true;
                        seg.xmit += 1;
                        seg.fastack = 0;
                        seg.resendts = current.wrapping_add(seg.rto);
                        change = true;
                    }
                }
                if needsend {
                    seg.ts = current;
                    seg.wnd = wnd_now;
                    seg.una = self.rcv_nxt;
                }
                (needsend, seg.xmit >= self.dead_link)
            };
            if need {
                emit_to(
                    &mut self.out_mtu_frag,
                    &mut self.output,
                    self.mtu,
                    &self.snd_buf[i],
                );
            }
            if dead {
                self.state = -1;
            }
        }
        self.emit_flush();

        // 6. congestion bookkeeping.
        if change {
            let inflight = self.snd_nxt.wrapping_sub(self.snd_una);
            self.ssthresh = (inflight / 2).max(IKCP_THRESH_MIN);
            self.cwnd = self.ssthresh + resent;
            self.incr = self.cwnd * self.mss as u32;
        }
        if lost {
            self.ssthresh = (cwnd_cap / 2).max(IKCP_THRESH_MIN);
            self.cwnd = 1;
            self.incr = self.mss as u32;
        }
        if self.cwnd < 1 {
            self.cwnd = 1;
            self.incr = self.mss as u32;
        }
    }

    /// `ikcp_update` — set `current`, first call latches `updated` and
    /// `ts_flush`; flush when `current - ts_flush >= interval` (with the
    /// reference's hysteresis clamp).
    pub fn update(&mut self, current: u32) {
        self.current = current;
        if !self.updated {
            self.updated = true;
            self.ts_flush = current;
        }
        let mut slap = itimediff(current, self.ts_flush);
        if slap >= 10000 || slap < -10000 {
            slap = 0;
        }
        if slap >= 0 {
            self.ts_flush = self.ts_flush.wrapping_add(self.interval);
            if itimediff(current, self.ts_flush) >= 0 {
                self.ts_flush = current.wrapping_add(self.interval);
            }
            self.flush();
        }
    }

    /// `ikcp_check` — the next required update time.
    pub fn check(&self, current: u32) -> u32 {
        if !self.updated {
            return current;
        }
        let mut ts_flush = self.ts_flush;
        let mut tm_packet = i32::MAX;
        if itimediff(current, ts_flush) >= 10000 || itimediff(current, ts_flush) < -10000 {
            ts_flush = current;
        }
        if itimediff(current, ts_flush) >= 0 {
            return current;
        }
        let tm_flush = itimediff(ts_flush, current);
        for seg in self.snd_buf.iter() {
            let diff = itimediff(seg.resendts, current);
            if diff <= 0 {
                return current;
            }
            if diff < tm_packet {
                tm_packet = diff;
            }
        }
        let mut minimal = tm_packet.min(tm_flush);
        if minimal >= self.interval as i32 {
            minimal = self.interval as i32;
        }
        current.wrapping_add(minimal.max(0) as u32)
    }

    /// Packets produced by `flush` since the last call.
    pub fn take_output(&mut self) -> Vec<Vec<u8>> {
        std::mem::take(&mut self.output)
    }
}

/// `emit` over disjoint fields — used where `&mut self` is unavailable.
fn emit_to(frag: &mut Vec<u8>, output: &mut Vec<Vec<u8>>, mtu: usize, seg: &Seg) {
    if frag.len() + IKCP_OVERHEAD + seg.data.len() > mtu && !frag.is_empty() {
        output.push(std::mem::take(frag));
    }
    seg.encode(frag);
}
