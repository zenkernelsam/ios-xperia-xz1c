//! `VLESS_VISION_*` — the XTLS Vision splice filter (`flow=xtls-rprx-vision`),
//! ported from PacketTunnel's C layer (`VLESS_VISION_padding` /
//! `VLESS_VISION_unpadding` plus the `sub_1004CF0E4`/`sub_1004CF658`/
//! `sub_1004CF248`/`sub_1004CF1AC` inner-TLS tracker and the
//! `VLESS_STREAM_write` chunk loop).
//!
//! The filter sits between the application stream and the outer TLS: while
//! `filtering`, every write is framed
//!
//! ```text
//! [uuid:16?][cmd:1][dlen:2][plen:2][data:dlen][pad:plen]
//! ```
//!
//! (`uuid` only on the first frame, the binary's `+68` flag). Reads consume
//! matching `[cmd][dlen][plen]` headers after an initial 16-byte uuid echo.
//! `cmd` 0 keeps framing, 1 ends framing after the frame, 2 switches the
//! direction to direct forever (`is_direct_*`). The inner-TLS tracker scans
//! both directions for a ServerHello: once a TLS 1.3 ServerHello is proven
//! (`supported_versions` ext `00 2B 00 02 03 04` + cipher in
//! `0x1301..=0x1304`), the next outbound application_data write emits
//! `cmd = 2` and the stream splices (`+92` → `+64` pending-direct). Any
//! application_data write ends filtering regardless (`+56 = 0`); the splice
//! is just cmd 1 vs cmd 2 on that final frame.
//!
//! Negative return codes are kept as `Err(code)` with the binary's values:
//! -8 bad args, -7 frame too large, -5 uuid mismatch, -6 unknown cmd.

const MAX_RECORD: usize = 0x10000;
const INNER_BUF: usize = 256;
const FILTER_BUDGET: i32 = 8;
const PAD_TARGET_MIN: u16 = 900;
const PAD_TARGET_SPAN: u16 = 0x1F4;
const TLS_MAGIC: [u8; 6] = [0x00, 0x2B, 0x00, 0x02, 0x03, 0x04];

/// `sub_1004CF248` — TLS record-head parser. Type must be in `20..=24`,
/// major must be 3, minor `<= 4`; the length cap is 0x4000 for
/// non-application_data and 0x4800 for it. Returns `(type, body_len)`.
fn record_head(buf: &[u8]) -> Option<(u8, u16)> {
    if buf.len() < 5 {
        return None;
    }
    let t = buf[0];
    if !(20..=24).contains(&t) || buf[1] != 3 || buf[2] > 4 {
        return None;
    }
    let len = u16::from_be_bytes([buf[3], buf[4]]);
    let cap = if t == 23 { 0x4800 } else { 0x4000 };
    (len <= cap).then_some((t, len))
}

/// `sub_1004CF1AC` — offset of the first application_data record head in
/// `buf`, or `None` when the buffer holds none (or too few bytes to tell).
/// Walks whole records; a type-23 head ends the walk.
fn appdata_off(buf: &[u8]) -> Option<usize> {
    if buf.len() < 5 {
        return None;
    }
    let mut pos = 0usize;
    loop {
        let (t, len) = record_head(&buf[pos..])?;
        if t == 23 {
            return Some(pos);
        }
        let next = pos + 5 + len as usize;
        if buf.len() - pos - 5 < len as usize || next + 5 > buf.len() {
            return None;
        }
        pos = next;
    }
}

/// `VLESS_VISION` — one 0x180-byte state block, kept as named fields with
/// the binary's offsets noted for audit.
pub struct Vision {
    uuid: [u8; 16], // +0..16

    // ---- read side ------------------------------------------------------
    uuid_pos: usize,   // +16   bytes of the peer uuid echo matched so far
    uuid_expect: bool, // +20   first inbound frame must start with the uuid
    unpad_on: bool,    // +24   unpadding still active
    dlen: u32,         // +28   data bytes left in the open frame
    plen: u32,         // +32   pad bytes left in the open frame
    cmd: u8,           // +36   command of the open frame
    direct_read: bool, // +40   cmd-2 seen — raw forever
    hdr: [u8; 5],      // +44   partial frame-header scratch
    hdr_pos: usize,    // +52   filled bytes of `hdr`

    // ---- write side -----------------------------------------------------
    filtering: bool,      // +56   frames still being emitted
    direct_write: bool,   // +60   splice complete — raw forever
    pending_direct: bool, // +64   cmd-2 emitted — next write is direct
    emit_uuid: bool,      // +68   first frame still carries the uuid

    // ---- shared inner-TLS tracker --------------------------------------
    budget: i32,           // +72   walk attempts left (init 8, refunded on progress)
    is_tls: bool,          // +76   inner stream proven TLS
    sh_seen: bool,         // +80   ServerHello record seen
    xtls_on: bool,         // +84   enable_xtls — allows the cmd-2 fast splice
    client: bool,          // +88   client side (set_client)
    peer_tls13: bool,      // +92   TLS 1.3 ServerHello proven
    cipher: u16,           // +96   ServerHello cipher suite
    rec_rem: u16,          // +98   bytes left in the tracked handshake record
    wbuf: [u8; INNER_BUF], // +100  inner-walk accumulation window
    wlen: usize,           // +360  bytes accumulated in `wbuf`
    tail: [u8; 5],         // +368  5-byte straddle window for TLS_MAGIC
    tlen: usize,           // +373  filled bytes of `tail`

    err: i32, // +376  last unpadding error code
}

impl Vision {
    /// `VLESS_VISION_new` — initial qwords `+20 = 0x100000001`
    /// (`uuid_expect`/`unpad_on`), `+56 = 1` (`filtering`),
    /// `+68..76 = 0x800000001` (`emit_uuid`, `budget = 8`).
    pub fn new(uuid: [u8; 16]) -> Self {
        Vision {
            uuid,
            uuid_pos: 0,
            uuid_expect: true,
            unpad_on: true,
            dlen: 0,
            plen: 0,
            cmd: 0,
            direct_read: false,
            hdr: [0; 5],
            hdr_pos: 0,
            filtering: true,
            direct_write: false,
            pending_direct: false,
            emit_uuid: true,
            budget: FILTER_BUDGET,
            is_tls: false,
            sh_seen: false,
            xtls_on: false,
            client: false,
            peer_tls13: false,
            cipher: 0,
            rec_rem: 0,
            wbuf: [0; INNER_BUF],
            wlen: 0,
            tail: [0; 5],
            tlen: 0,
            err: 0,
        }
    }

    /// `VLESS_VISION_set_enable_xtls` (+84) — the binary sets it from
    /// `VLESS_STREAM` flags bit0, which `vlessStreamInit` raises to 1.
    pub fn set_enable_xtls(&mut self, v: bool) {
        self.xtls_on = v;
    }

    /// `VLESS_VISION_set_is_tls` (+76) — presets the inner-TLS verdict.
    pub fn set_is_tls(&mut self, v: bool) {
        self.is_tls = v;
    }

    /// `VLESS_VISION_set_client` (+88 = a2, +20/+68 forced to 1 — both are
    /// already 1 from `new`, kept for parity).
    pub fn set_client(&mut self, v: bool) {
        self.client = v;
        self.uuid_expect = true;
        self.emit_uuid = true;
    }

    /// `VLESS_VISION_is_direct_read` (+40).
    pub fn is_direct_read(&self) -> bool {
        self.direct_read
    }

    /// `VLESS_VISION_is_direct_write` (+60).
    pub fn is_direct_write(&self) -> bool {
        self.direct_write
    }

    /// `VLESS_VISION_is_pending_direct_write` (+64).
    pub fn is_pending_direct_write(&self) -> bool {
        self.pending_direct
    }

    /// `VLESS_VISION_is_read_passthrough` — `!+24 && !+40`.
    pub fn is_read_passthrough(&self) -> bool {
        !self.unpad_on && !self.direct_read
    }

    /// `VLESS_VISION_is_write_passthrough` — `!+56 && !+60 && +64 == 0`.
    pub fn is_write_passthrough(&self) -> bool {
        !self.filtering && !self.direct_write && !self.pending_direct
    }

    /// `+376` — the binary stores the last unpadding error here.
    pub fn error(&self) -> i32 {
        self.err
    }

    /// `sub_1004CF0E4` — feed stream bytes to the inner-TLS tracker. While a
    /// ServerHello record is mid-flight it consumes directly; otherwise data
    /// accumulates in the 256-byte window until at least 6 bytes sit there.
    fn inner_walk(&mut self, data: &[u8]) {
        if self.budget <= 0 {
            self.wlen = 0;
            return;
        }
        if self.rec_rem != 0 && self.sh_seen {
            self.inner_step(data);
            return;
        }
        let take = data.len().min(INNER_BUF - self.wlen);
        self.wbuf[self.wlen..self.wlen + take].copy_from_slice(&data[..take]);
        self.wlen += take;
        if self.wlen >= 6 {
            let buf = self.wbuf[..self.wlen].to_vec();
            self.inner_step(&buf);
            if self.rec_rem != 0 && self.cipher == 0 && self.wlen <= 0x4F {
                self.budget += 1;
            } else {
                self.wlen = 0;
            }
        }
    }

    /// `sub_1004CF658` — one tracker step. Costs one budget point up front;
    /// parses a record head for the TLS/ServerHello flags, then scans the
    /// tracked record body for the `supported_versions` TLS 1.3 magic. The
    /// 5-byte `tail` catches the magic when it straddles two chunks.
    fn inner_step(&mut self, src: &[u8]) {
        if self.budget - 1 < 0 {
            return;
        }
        self.budget -= 1;
        if src.len() >= 6 {
            if let Some((t, blen)) = record_head(src) {
                if t == 22 {
                    if src[2] == 3 {
                        self.is_tls = true;
                        if src[5] == 2 {
                            // ServerHello — track the record and lift the
                            // cipher suite from offset 44 + session_id_len.
                            self.rec_rem = blen + 5;
                            self.sh_seen = true;
                            if src.len() >= 0x2C {
                                let sid = src[43] as usize;
                                if sid <= 0x20
                                    && sid + 46 <= src.len()
                                    && sid + 46 <= self.rec_rem as usize
                                {
                                    self.cipher =
                                        u16::from_be_bytes([src[sid + 44], src[sid + 45]]);
                                }
                            }
                        }
                    } else if !self.is_tls && !self.client && src[5] == 1 {
                        self.is_tls = true;
                    }
                } else if !self.is_tls && !self.client && src[5] == 1 {
                    self.is_tls = true;
                }
            }
        }
        let rem = self.rec_rem;
        if rem == 0 {
            return;
        }
        let consumed = (rem as usize).min(src.len());
        self.rec_rem = rem.saturating_sub(src.len() as u16);
        // Scan the consumed region (plus the straddling tail) for TLS_MAGIC.
        let mut found = false;
        if !src.is_empty() && self.tlen > 0 {
            let add = consumed.min(6);
            let mut win = [0u8; 11];
            win[..self.tlen].copy_from_slice(&self.tail[..self.tlen]);
            win[self.tlen..self.tlen + add].copy_from_slice(&src[..add]);
            if self.tlen + add >= 6 {
                found = win[..self.tlen + add - 5]
                    .windows(6)
                    .any(|w| w == TLS_MAGIC);
            }
        }
        if !found && consumed >= 6 {
            found = src[..consumed - 5].windows(6).any(|w| w == TLS_MAGIC);
        }
        // Maintain the 5-byte trailing window on the consumed region.
        if consumed < 5 {
            let total = self.tlen + consumed;
            if total >= 6 {
                let drop = total - 5;
                self.tail.copy_within(drop..self.tlen, 0);
                self.tlen -= drop;
            }
            self.tail[self.tlen..self.tlen + consumed].copy_from_slice(&src[..consumed]);
            self.tlen += consumed;
        } else {
            self.tail.copy_from_slice(&src[consumed - 5..consumed]);
            self.tlen = 5;
        }
        if found {
            if (4865..=4868).contains(&self.cipher) {
                self.peer_tls13 = true;
            }
        } else if self.rec_rem != 0 {
            return;
        }
        self.tlen = 0;
        self.budget = 0;
    }

    /// `VLESS_VISION_padding` — frame `src` into `out`, returning how many
    /// input bytes were consumed. The raw arms (`direct_write`,
    /// `pending_direct`, `!filtering`) copy through untouched. `Err(-7)` for
    /// frames that would exceed 0x10000 data bytes.
    pub fn pad(&mut self, src: &[u8], out: &mut Vec<u8>) -> Result<usize, i32> {
        if self.direct_write {
            out.extend_from_slice(src);
            return Ok(src.len());
        }
        if self.pending_direct {
            self.direct_write = true;
            out.extend_from_slice(src);
            return Ok(src.len());
        }
        if !self.filtering {
            out.extend_from_slice(src);
            return Ok(src.len());
        }
        if !src.is_empty() {
            self.inner_walk(src);
        }
        let mut n = src.len();
        if n >= 6 && self.is_tls {
            if let Some(k) = appdata_off(&src[..n]) {
                if k > 0 {
                    n = k;
                }
            }
        }
        let cmd;
        let starts_appdata = self.is_tls
            && record_head(&src[..n])
                .map(|(t, _)| t == 23)
                .unwrap_or(false);
        if starts_appdata {
            // Application data — the splice frame. `+92` upgrades it to the
            // direct marker; either way filtering ends after this frame.
            if self.xtls_on && self.peer_tls13 {
                self.pending_direct = true;
                cmd = 2;
            } else {
                cmd = 1;
            }
            self.filtering = false;
        } else if self.sh_seen || self.budget > 1 {
            cmd = 0;
        } else {
            cmd = 1;
            self.filtering = false;
        }
        if n >= MAX_RECORD {
            return Err(-7);
        }
        let padlen: u16 = if n <= 899 {
            let r = rand16();
            if self.is_tls {
                (r.swap_bytes() % PAD_TARGET_SPAN + PAD_TARGET_MIN) - n as u16
            } else {
                r >> 8
            }
        } else {
            0
        };
        if self.emit_uuid {
            out.extend_from_slice(&self.uuid);
            self.emit_uuid = false;
        }
        out.push(cmd);
        out.extend_from_slice(&(n as u16).to_be_bytes());
        out.extend_from_slice(&padlen.to_be_bytes());
        out.extend_from_slice(&src[..n]);
        let mut pad = vec![0u8; padlen as usize];
        rand_fill(&mut pad);
        out.extend_from_slice(&pad);
        Ok(n)
    }

    /// `VLESS_VISION_unpadding` — de-frame `src` into `out`, producing at
    /// most `cap` bytes and returning how much input was consumed. Mirrors
    /// the C state order: open `dlen`, then `plen`, then cmd/uuid/header
    /// acquisition. `Err(-5)` uuid mismatch, `Err(-6)` cmd >= 3.
    pub fn unpad(&mut self, src: &[u8], out: &mut Vec<u8>, cap: usize) -> Result<usize, i32> {
        if src.is_empty() {
            return Ok(0);
        }
        if self.direct_read || !self.unpad_on {
            let n = cap.min(src.len());
            out.extend_from_slice(&src[..n]);
            return Ok(n);
        }
        let mut pos = 0usize;
        let mut produced = 0usize;
        loop {
            if self.dlen > 0 {
                if cap - produced < 1 {
                    return Ok(pos);
                }
                let mut take = (self.dlen as usize)
                    .min(src.len() - pos)
                    .min(cap - produced);
                if src.len() - pos >= 1 {
                    self.inner_walk(&src[pos..pos + take]);
                }
                out.extend_from_slice(&src[pos..pos + take]);
                produced += take;
                pos += take;
                self.dlen -= take as u32;
                if self.dlen > 0 {
                    return Ok(pos);
                }
                if self.plen > 0 {
                    take = (self.plen as usize).min(src.len() - pos);
                    pos += take;
                    self.plen -= take as u32;
                    if self.plen > 0 {
                        return Ok(pos);
                    }
                }
            } else if self.plen > 0 {
                let take = (self.plen as usize).min(src.len() - pos);
                pos += take;
                self.plen -= take as u32;
                if self.plen > 0 {
                    return Ok(pos);
                }
            } else {
                // LABEL_60 — a whole frame drained: apply the command.
                if self.cmd == 1 {
                    self.unpad_on = false;
                } else if self.cmd == 2 {
                    self.direct_read = true;
                } else if self.cmd > 2 {
                    self.err = -6;
                    return Err(-6);
                }
                // uuid echo, frame header, then the tail copy fall through.
                if self.cmd == 1 || self.cmd == 2 {
                    let n = (cap - produced).min(src.len() - pos);
                    out.extend_from_slice(&src[pos..pos + n]);
                    pos += n;
                    return Ok(pos);
                }
            }
            if self.uuid_expect {
                while self.uuid_pos < 16 && pos < src.len() {
                    if src[pos] != self.uuid[self.uuid_pos] {
                        self.err = -5;
                        return Err(-5);
                    }
                    self.uuid_pos += 1;
                    pos += 1;
                }
                if self.uuid_pos < 16 {
                    return Ok(pos);
                }
                self.uuid_expect = false;
            }
            // Frame header acquisition — five bytes at +44.
            let need = 5 - self.hdr_pos;
            let take = need.min(src.len() - pos);
            self.hdr[self.hdr_pos..self.hdr_pos + take].copy_from_slice(&src[pos..pos + take]);
            self.hdr_pos += take;
            pos += take;
            if self.hdr_pos < 5 {
                return Ok(pos);
            }
            let cmd = self.hdr[0];
            self.dlen = u16::from_be_bytes([self.hdr[1], self.hdr[2]]) as u32;
            self.plen = u16::from_be_bytes([self.hdr[3], self.hdr[4]]) as u32;
            self.cmd = cmd;
            self.hdr_pos = 0;
            if cmd >= 3 {
                self.err = -6;
                return Err(-6);
            }
            if self.dlen | self.plen == 0 {
                continue;
            }
            if pos >= src.len() {
                return Ok(pos);
            }
        }
    }

    /// `VLESS_STREAM_write`'s chunk loop — splits at the last
    /// `17 03 03` record boundary inside `[21, 8171]` when the remainder is
    /// `>= 0x1FEB`, else a flat 4096; frames each chunk through `pad`.
    pub fn pad_write(&mut self, src: &[u8], out: &mut Vec<u8>) -> Result<usize, i32> {
        let mut off = 0usize;
        while off < src.len() {
            let rem = src.len() - off;
            let n = if rem >= 0x1FEB {
                let mut split: i64 = -1;
                for i in 0..rem - 2 {
                    if src[off + i] == 23 && src[off + i + 1] == 3 && src[off + i + 2] == 3 {
                        split = i as i64;
                    }
                }
                if split.wrapping_sub(8172) as u64 <= 0xFFFF_FFFF_FFFF_E028 {
                    4096
                } else {
                    split as usize
                }
            } else {
                rem
            };
            match self.pad(&src[off..off + n], out) {
                Ok(used) => off += used,
                Err(e) => {
                    if off > 0 {
                        return Ok(off);
                    }
                    return Err(e);
                }
            }
        }
        Ok(off)
    }
}

/// The `VLESS_STREAM`/`GCDAsyncSocket` integration point as a `Stream`:
/// outbound app data goes through `pad_write` onto the transport, inbound
/// wire bytes feed `unpad` into the app's buffer. The inner stream is the
/// post-head pipe — for VLESS that's `VlessStream` (the 2-byte response
/// head the binary's `GCDAsyncSocketXTLSReadOffset = 2` skips), sitting on
/// the TLS transport. `dup` shares the one `Vision` since its read and
/// write halves touch disjoint state, which is also what the binary's
/// shared reader/writer contexts do.
pub struct VisionStream {
    inner: Box<dyn crate::io_util::Stream>,
    v: std::sync::Arc<std::sync::Mutex<Vision>>,
    wire: Vec<u8>,
    wire_off: usize,
    out_buf: Vec<u8>,
    out_off: usize,
}

impl VisionStream {
    /// `VLESS_STREAM_new` + `enable_vision` + `set_client(1)` +
    /// `set_enable_xtls(1)` — the `vlessStreamInit` xtls==2 arm.
    pub fn new(inner: Box<dyn crate::io_util::Stream>, uuid: [u8; 16]) -> VisionStream {
        let mut v = Vision::new(uuid);
        v.set_enable_xtls(true);
        v.set_client(true);
        VisionStream {
            inner,
            v: std::sync::Arc::new(std::sync::Mutex::new(v)),
            wire: Vec::new(),
            wire_off: 0,
            out_buf: Vec::new(),
            out_off: 0,
        }
    }
}

impl std::io::Read for VisionStream {
    fn read(&mut self, out: &mut [u8]) -> std::io::Result<usize> {
        if out.is_empty() {
            return Ok(0);
        }
        let mut v = self.v.lock().expect("vision");
        loop {
            if self.out_off < self.out_buf.len() {
                let n = out.len().min(self.out_buf.len() - self.out_off);
                out[..n].copy_from_slice(&self.out_buf[self.out_off..self.out_off + n]);
                self.out_off += n;
                if self.out_off == self.out_buf.len() {
                    self.out_buf.clear();
                    self.out_off = 0;
                }
                return Ok(n);
            }
            if self.wire_off < self.wire.len() {
                let start = self.out_buf.len();
                let consumed = v
                    .unpad(&self.wire[self.wire_off..], &mut self.out_buf, usize::MAX)
                    .map_err(|e| {
                        std::io::Error::new(
                            std::io::ErrorKind::InvalidData,
                            format!("xtls vision unpad error {e}"),
                        )
                    })?;
                self.wire_off += consumed;
                if self.wire_off == self.wire.len() {
                    self.wire.clear();
                    self.wire_off = 0;
                }
                if self.out_buf.len() > start {
                    continue;
                }
            }
            let mut buf = [0u8; 8192];
            let n = self.inner.read(&mut buf)?;
            if n == 0 {
                return Ok(0);
            }
            self.wire.extend_from_slice(&buf[..n]);
        }
    }
}

impl std::io::Write for VisionStream {
    fn write(&mut self, buf: &[u8]) -> std::io::Result<usize> {
        let mut framed = Vec::with_capacity(buf.len() + 32);
        self.v
            .lock()
            .expect("vision")
            .pad_write(buf, &mut framed)
            .map_err(|e| {
                std::io::Error::new(
                    std::io::ErrorKind::InvalidData,
                    format!("xtls vision pad error {e}"),
                )
            })?;
        self.inner.write_all(&framed)?;
        Ok(buf.len())
    }

    fn flush(&mut self) -> std::io::Result<()> {
        self.inner.flush()
    }
}

impl crate::io_util::Stream for VisionStream {
    fn dup(&self) -> std::io::Result<Box<dyn crate::io_util::Stream>> {
        Ok(Box::new(VisionStream {
            inner: self.inner.dup()?,
            v: std::sync::Arc::clone(&self.v),
            wire: Vec::new(),
            wire_off: 0,
            out_buf: Vec::new(),
            out_off: 0,
        }))
    }

    fn set_nonblocking(&self, on: bool) -> std::io::Result<()> {
        self.inner.set_nonblocking(on)
    }

    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        self.inner.poll_events(readable, writable)
    }

    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> std::io::Result<()> {
        self.inner.poll_stream_set(out, readable, writable)
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.inner.poll_socket()
    }

    fn wants_write(&self) -> bool {
        self.inner.wants_write()
    }

    fn shareable_across_threads(&self) -> bool {
        false
    }

    fn shutdown_write(&self) -> std::io::Result<()> {
        self.inner.shutdown_write()
    }

    /// Whole-flow teardown must reach the socket, not stop at a FIN: the
    /// default `kill` only forwarded `shutdown_write`, which left the
    /// read side of a duplicated pump parked inside `inner` forever.
    fn kill(&self) -> std::io::Result<()> {
        self.inner.kill()
    }
}

/// `arc4random_buf` stand-ins — the binary uses it for pad bytes and the
/// pad-length draw. Two separate draws are kept so the lengths match.
fn rand16() -> u16 {
    let mut b = [0u8; 2];
    rand_fill(&mut b);
    u16::from_ne_bytes(b)
}

fn rand_fill(buf: &mut [u8]) {
    use std::time::{SystemTime, UNIX_EPOCH};
    // xorshift64* seeded per call — pad bytes only need to be unpredictable,
    // not crypto-strong (the binary uses arc4random, but the server ignores
    // pad contents entirely).
    let seed = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .map(|d| d.as_nanos() as u64)
        .unwrap_or(0x9E3779B97F4A7C15)
        ^ (buf.as_ptr() as usize as u64).wrapping_mul(0x9E3779B97F4A7C15);
    let mut x = seed | 1;
    for b in buf.iter_mut() {
        x ^= x >> 12;
        x ^= x << 25;
        x ^= x >> 27;
        *b = (x.wrapping_mul(0x2545F4914F6CDD1D) >> 56) as u8;
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::Read;

    /// `d0fc3f51` audit arm: `VisionStream::kill` must reach the inner
    /// socket (whole-flow teardown), not default to `shutdown_write`'s
    /// FIN — a sibling read parked on the `dup`'d half wakes.
    #[test]
    fn vision_stream_kill_reaches_the_inner_socket() {
        use crate::io_util::{Stream, TcpStreamBox};
        let listener = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let client = std::net::TcpStream::connect(listener.local_addr().unwrap()).unwrap();
        let (_peer, _) = listener.accept().unwrap();
        let vs = VisionStream::new(Box::new(TcpStreamBox::new(client)), uuid());
        let mut rd = vs.dup().unwrap();
        let parked = std::thread::spawn(move || {
            let mut b = [0u8; 16];
            rd.read(&mut b)
        });
        std::thread::sleep(std::time::Duration::from_millis(100));
        vs.kill().unwrap();
        let r = parked.join().unwrap();
        assert!(matches!(r, Ok(0) | Err(_)), "parked read still blocked");
    }

    fn uuid() -> [u8; 16] {
        let mut u = [0u8; 16];
        for (i, b) in u.iter_mut().enumerate() {
            *b = i as u8;
        }
        u
    }

    #[test]
    fn first_frame_carries_uuid_then_framed_data() {
        let mut v = Vision::new(uuid());
        v.set_enable_xtls(true);
        v.set_client(true);
        let mut out = Vec::new();
        let used = v.pad(b"hello", &mut out).unwrap();
        assert_eq!(used, 5);
        assert_eq!(&out[..16], &uuid());
        // Non-TLS inner traffic frames as cmd 0 while the walk budget is
        // still > 1 — the binary splices only after it drains.
        assert_eq!(out[16], 0);
        let dlen = u16::from_be_bytes([out[17], out[18]]) as usize;
        assert_eq!(dlen, 5);
        assert_eq!(&out[21..26], b"hello");
        let plen = u16::from_be_bytes([out[19], out[20]]) as usize;
        assert_eq!(out.len(), 21 + 5 + plen);
        // Subsequent frames keep cmd 0 (no uuid re-emit) until the budget
        // hits 1, then a final cmd-1 frame and raw writes.
        let mut last_cmd = 0;
        for _ in 0..16 {
            out.clear();
            v.pad(b"chunk!", &mut out).unwrap();
            if !v.filtering {
                last_cmd = out[0];
                break;
            }
            assert_eq!(out[0], 0);
        }
        assert_eq!(last_cmd, 1, "budget drain ends with a cmd-1 frame");
        out.clear();
        let used = v.pad(b"raw", &mut out).unwrap();
        assert_eq!(used, 3);
        assert_eq!(out, b"raw");
    }

    #[test]
    fn handshake_records_frame_as_cmd0_until_budget_runs() {
        // inner TLS: first write is a handshake record — cmd 0, uuid frame.
        let mut v = Vision::new(uuid());
        v.set_enable_xtls(true);
        v.set_client(true);
        let mut hs = vec![22, 3, 3, 0, 5, 1, 2, 3, 4, 5];
        let mut out = Vec::new();
        v.pad(&hs, &mut out).unwrap();
        assert_eq!(out[16], 0, "handshake write frames as cmd 0");
        assert!(v.is_tls);
        // An application_data record ends filtering with cmd 1 (peer not
        // yet proven TLS 1.3).
        out.clear();
        hs.extend_from_slice(&[23, 3, 3, 0, 3, 9, 9, 9]);
        let used = v.pad(&hs[10..], &mut out).unwrap();
        assert_eq!(used, 8);
        assert_eq!(out[0], 1, "appdata write emits cmd 1 without +92");
        out.clear();
        v.pad(b"x", &mut out).unwrap();
        assert_eq!(out, b"x", "post-splice writes are raw");
    }

    #[test]
    fn tls13_serverhello_triggers_cmd2_and_direct() {
        let mut v = Vision::new(uuid());
        v.set_enable_xtls(true);
        v.set_client(true);
        // Downlink: a minimal TLS1.3 ServerHello — record head, hs type 2,
        // then body with cipher 0x1301 at the right offset and the magic.
        let mut sh_body = vec![0u8; 70];
        sh_body[0] = 2; // ServerHello hs type at src[5]
                        // record head lands at src[0..5]; body starts at src[5].
        let mut sh = vec![22, 3, 3, 0, 0];
        sh.extend_from_slice(&sh_body);
        let body_len = (sh.len() - 5) as u16;
        sh[3] = (body_len >> 8) as u8;
        sh[4] = body_len as u8;
        // session_id_len at src[43] = 0 → cipher at src[44..46].
        sh[44] = 0x13;
        sh[45] = 0x01;
        // supported_versions ext magic somewhere in the body.
        sh[50..56].copy_from_slice(&TLS_MAGIC);
        // Feed it through unpad as post-splice raw (direct_read off, unpad_on
        // on but frames needed... use inner_walk path via pad-side data).
        // Simpler: exercise the walk directly through pad's data arm.
        v.inner_walk(&sh);
        assert!(v.sh_seen, "ServerHello tracked");
        assert!(v.peer_tls13, "TLS 1.3 cipher + ext magic set +92");
        let mut out = Vec::new();
        v.pad(&[23, 3, 3, 0, 2, 7, 7], &mut out).unwrap();
        assert_eq!(out[16], 2, "peer_tls13 appdata emits cmd 2");
        assert!(v.is_pending_direct_write());
        out.clear();
        v.pad(b"raw", &mut out).unwrap();
        assert_eq!(out, b"raw");
        assert!(v.is_direct_write());
    }

    #[test]
    fn unpad_frames_and_splices() {
        let mut v = Vision::new(uuid());
        v.set_client(true);
        // Server sends: uuid echo + cmd0 frame + cmd2 marker + raw tail.
        let mut wire = Vec::new();
        wire.extend_from_slice(&uuid());
        wire.extend_from_slice(&[0, 0, 3, 0, 2]); // cmd0 dlen3 plen2
        wire.extend_from_slice(b"abc");
        wire.extend_from_slice(&[0xEE, 0xEE]);
        wire.extend_from_slice(&[2, 0, 0, 0, 0]); // cmd2 empty — direct
        wire.extend_from_slice(b"RAWDATA");
        let mut out = Vec::new();
        let n = v.unpad(&wire, &mut out, usize::MAX).unwrap();
        assert_eq!(n, wire.len());
        assert_eq!(out, b"abcRAWDATA");
        assert!(v.is_direct_read());
    }

    #[test]
    fn unpad_uuid_mismatch_is_neg5() {
        let mut v = Vision::new(uuid());
        v.set_client(true);
        let mut wire = vec![0xFF; 16];
        wire.extend_from_slice(&[0, 0, 1, 0, 0, 9]);
        let mut out = Vec::new();
        let r = v.unpad(&wire, &mut out, usize::MAX);
        assert_eq!(r, Err(-5));
        assert_eq!(v.error(), -5);
    }

    #[test]
    fn unpad_cmd3_is_neg6() {
        let mut v = Vision::new(uuid());
        v.set_client(true);
        let mut wire = Vec::new();
        wire.extend_from_slice(&uuid());
        wire.extend_from_slice(&[3, 0, 0, 0, 0]);
        let mut out = Vec::new();
        assert_eq!(v.unpad(&wire, &mut out, usize::MAX), Err(-6));
    }

    #[test]
    fn pad_write_chunks_large_buffers() {
        let mut v = Vision::new(uuid());
        v.set_enable_xtls(true);
        v.set_client(true);
        // A >= 0x1FEB non-TLS buffer: first pad() call ends filtering, but
        // the chunk split still applies on the first frame.
        let big = vec![0x55; 9000];
        let mut out = Vec::new();
        let used = v.pad_write(&big, &mut out).unwrap();
        assert_eq!(used, 9000);
        // First frame: uuid + hdr + data + pad, then raw remainder.
        assert_eq!(&out[..16], &uuid());
        let dlen = u16::from_be_bytes([out[17], out[18]]) as usize;
        assert!(dlen <= 899 || dlen == 4096, "dlen was {dlen}");
    }
}
