//! `VLESS_VISION` — the XTLS Vision padding layer (`_VLESS_VISION_*`
//! corpus), the object `VLESS_STREAM_enable_vision` hangs off +0.
//!
//! Wire format per frame (`VLESS_VISION_padding`):
//!   `[cmd u8][len BE16][pad_len BE16][payload len][pad pad_len]`
//! plus the 16-byte UUID inline before the first frame's header (the
//! `+68` prepend flag — the reader matches it byte-wise, a mismatch is
//! the -5 "invalid state" error).
//!
//! cmd: 0 = passthrough frame (non-TLS or sniffing tolerance exceeded),
//!      1 = XTLS padding (normal records),
//!      2 = direct switch — after this the stream is raw (`+40`).
//!
//! Zero-length command frames on the read side (`VLESS_VISION_
//! unpadding`): cmd 1 latches vision-off (+24→0, bytes flow raw), cmd 2
//! latches permanent passthrough (+40=1); cmd ≥ 3 is error -6.
//!
//! The plaintext itself is TLS: a side analyzer (`sub_1004CF0E4` →
//! `sub_1004CF658`, fed while payload bytes are unpadded and once on the
//! write path for the sniff buffer) walks TLS records — handshake(22)
//! ClientHello/ServerHello detection sets is_tls (+76); a ServerHello
//! carrying the `03 04` TLS-1.3 marker arms direct-write (+92), after
//! which the writer emits cmd 2 and goes raw (`+64`).

/// `sub_1004CF248` — TLS record probe: type 20..24, major 3, minor ≤4;
/// length ≤ 18432 for application-data (23), ≤ 16384 otherwise.
fn tls_probe(rec: &[u8]) -> Option<(u8, u16)> {
    if rec.len() < 5 {
        return None;
    }
    let t = rec[0];
    if !(20..=24).contains(&t) || rec[1] != 3 || rec[2] > 4 {
        return None;
    }
    let len = u16::from_be_bytes([rec[3], rec[4]]);
    let cap = if t == 23 { 18432 } else { 16384 };
    (len <= cap).then_some((t, len))
}

/// `sub_1004CF1AC` — walk TLS records; return the offset of the first
/// application-data record, -1 when the stream breaks its record chain.
fn first_appdata(src: &[u8]) -> Option<usize> {
    if src.len() < 5 {
        return None;
    }
    let mut off = 0usize;
    loop {
        let (t, len) = tls_probe(&src[off..])?;
        if t == 23 {
            return Some(off);
        }
        let len = len as usize;
        if src.len() - off - 5 < len {
            return None;
        }
        off += len + 5;
        if off + 5 > src.len() {
            return None;
        }
    }
}

/// `vless_vision_st` — field layout follows the binary's +offset map.
pub struct Vision {
    uuid: [u8; 16],
    // ---- read-side frame parser ----
    uuid_pos: i32,      // +16 — uuid bytes matched so far
    uuid_pending: bool, // +20
    vision_on: bool,    // +24 — cleared by a cmd-1 empty frame
    pay_left: i32,      // +28
    pad_left: i32,      // +32
    last_cmd: u8,       // +36
    raw: bool,          // +40 — cmd-2 passthrough latch
    hdr: [u8; 5],       // +44 — frame header accumulator
    hdr_have: i32,      // +52
    // ---- write side ----
    need_first: bool, // +56 — cleared after the first cmd>=1 frame;
    // a clear +56 makes every later write passthrough raw
    direct_write: bool,   // +60 — is_direct_write (raw latch)
    direct_pending: bool, // +64 — is_pending_direct_write (cmd2 emitted)
    uuid_prepend: bool,   // +68
    // ---- TLS analyzer ----
    budget: i32, // +72 — analyzer invocations left (init 1; +1 per
    // sniffed non-appdata record, 0 stops analysis)
    is_tls: bool,       // +76 — handshake content seen/caller-set
    srv_hello: bool,    // +80
    xtls: bool,         // +84 — set_enable_xtls
    client: bool,       // +88 — set_client
    direct_ready: bool, // +92 — TLS 1.3 marker seen
    cipher_hint: u16,   // +96 — the 2 bytes after the ServerHello session id
    rec_left: u16,      // +98 — bytes to the current TLS record's end
    sniff: Vec<u8>,     // +100 — ≤256B analysis buffer (+360 fill)
    tail: [u8; 5],      // +368/+372 — trailing bytes of the in-flight record
    tail_have: u8,      // +373
    err: i64,           // +376
    // rolling 6-byte window for the `00 04 00 02 03 04` scan
    marker_buf: [u8; 6],
    marker_hit: bool,
}

impl Vision {
    /// `VLESS_VISION_new` — +20/+24/+56/+68/+72 all start set.
    pub fn new(uuid: [u8; 16]) -> Self {
        Vision {
            uuid,
            uuid_pos: 0,
            uuid_pending: true,
            vision_on: true,
            pay_left: 0,
            pad_left: 0,
            last_cmd: 0,
            raw: false,
            hdr: [0; 5],
            hdr_have: 0,
            need_first: true,
            direct_write: false,
            direct_pending: false,
            uuid_prepend: true,
            budget: 1,
            is_tls: false,
            srv_hello: false,
            xtls: false,
            client: false,
            direct_ready: false,
            cipher_hint: 0,
            rec_left: 0,
            sniff: Vec::new(),
            tail: [0; 5],
            tail_have: 0,
            err: 0,
            marker_buf: [0; 6],
            marker_hit: false,
        }
    }

    pub fn set_enable_xtls(&mut self, on: bool) {
        self.xtls = on;
    }
    pub fn set_is_tls(&mut self, on: bool) {
        self.is_tls = on;
    }
    /// `set_client` — also re-arms the first-frame uuid and pending bit.
    pub fn set_client(&mut self, on: bool) {
        self.client = on;
        self.uuid_pending = true;
        self.uuid_prepend = true;
    }

    pub fn is_direct_read(&self) -> bool {
        self.raw
    }
    /// +60 — the write side went raw (latched the call after cmd 2).
    pub fn is_direct_write(&self) -> bool {
        self.direct_write
    }
    /// +64 — a cmd-2 frame was emitted; the next write latches +60.
    pub fn is_pending_direct_write(&self) -> bool {
        self.direct_pending
    }
    /// `!+24 && !+40` — vision off (cmd-1 frame) and not in cmd-2 raw.
    pub fn is_read_passthrough(&self) -> bool {
        !self.vision_on && !self.raw
    }
    /// `!+56 && !+60 && !+64` — framing done with no direct mode armed.
    pub fn is_write_passthrough(&self) -> bool {
        !self.need_first && !self.direct_write && !self.direct_pending
    }

    /// `sub_1004CF658` — the TLS analyzer: consume one plaintext slice.
    /// Budget (+72) decrements per call; when it hits 0 the analyzer is
    /// done for the connection.
    fn analyze(&mut self, src: &[u8]) {
        self.budget -= 1;
        if self.budget < 0 {
            self.budget = 0;
            return;
        }
        if src.len() >= 6 {
            if let Some((t, len)) = tls_probe(src) {
                if t == 22 {
                    if src[2] == 3 {
                        self.is_tls = true;
                        if src[5] == 2 {
                            // ServerHello: remember record bound and the
                            // 2 bytes past the session-id (cipher suite).
                            self.rec_left = len + 5;
                            self.srv_hello = true;
                            if src.len() >= 0x2C && self.rec_left >= 0x2C {
                                let sid = src[43] as usize;
                                if sid <= 0x20
                                    && sid + 46 <= src.len()
                                    && sid + 46 <= self.rec_left as usize
                                {
                                    self.cipher_hint =
                                        u16::from_be_bytes([src[sid + 44], src[sid + 45]]);
                                }
                            }
                        }
                    } else if !self.is_tls && !self.client && src[5] == 1 {
                        self.is_tls = true;
                    }
                }
            }
        }
        // Tail-5 tracker: keep the last 5 bytes of the record (spanning
        // calls) so the marker scan works across chunk boundaries.
        if self.rec_left > 0 {
            let left = self.rec_left as usize;
            let take = left.min(src.len());
            self.rec_left = (left - take) as u16;
            self.scan_marker(&src[..take]);
        } else {
            self.scan_marker(src);
        }
    }

    /// The `00 04 00 02 03 04` marker scan — the binary searches the
    /// record's rolling 5-byte tail (chunked across calls) for that
    /// pattern: a ServerHello selected_version of TLS 1.3 (`03 04`) in
    /// its supported_versions reply. On a hit, `cipher_hint` in the
    /// 0x1301..0x1304 range (TLS 1.3 suites) latches +92 direct_ready,
    /// the tail tracker resets, and the analysis budget closes.
    fn scan_marker(&mut self, src: &[u8]) {
        const PAT: [u8; 6] = [0x00, 0x04, 0x00, 0x02, 0x03, 0x04];
        for &b in src {
            self.tail.copy_within(1.., 0);
            self.tail[4] = b;
            self.marker_buf.copy_within(1.., 0);
            self.marker_buf[5] = b;
            if self.tail_have < 5 {
                self.tail_have += 1;
            }
            if self.marker_buf == PAT {
                self.marker_hit = true;
            }
        }
        if self.marker_hit && (4865..=4868).contains(&self.cipher_hint) {
            self.direct_ready = true;
        }
        if self.marker_hit || self.rec_left == 0 {
            self.tail_have = 0;
        }
        if self.marker_hit {
            self.budget = 0;
        }
    }

    /// `VLESS_VISION_padding` — emit one vision frame for `src`.
    /// `dst_cap` mirrors `*a3` (the binary errors -7 when the caller's
    /// buffer can't hold the frame). Returns (frame, consumed).
    pub fn padding(&mut self, src: &[u8], dst_cap: usize) -> Result<(Vec<u8>, usize), i64> {
        if src.is_empty() {
            return Ok((Vec::new(), 0));
        }
        // +60 → passthrough; +64 latches it; !+56 → passthrough — the
        // one-shot splice: once the first real frame went out, writes
        // are raw forever after.
        if self.direct_write || self.direct_pending || !self.need_first {
            if self.direct_pending {
                self.direct_write = true;
            }
            if src.len() > dst_cap {
                return Err(-7);
            }
            return Ok((src.to_vec(), src.len()));
        }
        // +56 — while framing is live the plaintext feeds the analyzer.
        if self.budget > 0 {
            self.sniff_feed(src);
        }

        // TLS content: bound the frame at the first appdata record.
        let mut body = src;
        if self.is_tls && src.len() >= 6 {
            if let Some(off) = first_appdata(src) {
                body = &src[..off.max(1)];
            }
        }

        let appdata = self.is_tls && matches!(tls_probe(body), Some((23, _)));
        let cmd: u8 = if appdata {
            self.need_first = false;
            if self.xtls && self.direct_ready {
                self.direct_pending = true; // +64
                2
            } else {
                1
            }
        } else if self.srv_hello || self.budget > 1 {
            // +80 || +72 > 1 — non-TLS / still-sniffing passthrough.
            0
        } else {
            self.need_first = false;
            1
        };

        let v15 = body.len();
        if v15 >= 0x10000 {
            return Err(-7);
        }
        // pad: ≤899B bodies get a pad (TLS gets the 900..1400 profile).
        let mut pad_len = 0usize;
        if v15 <= 899 {
            let mut rb = [0u8; 2];
            getrandom::fill(&mut rb).expect("getrandom");
            let r16 = u16::from_be_bytes(rb) as usize;
            pad_len = r16 >> 8;
            if self.is_tls {
                pad_len = (r16 % 500 + 900).saturating_sub(v15);
            }
        }
        let mut out = Vec::with_capacity(v15 + pad_len + 21);
        if self.uuid_prepend {
            out.extend_from_slice(&self.uuid); // +68: first frame inlines it
            self.uuid_prepend = false;
        }
        out.push(cmd);
        out.extend_from_slice(&(v15 as u16).to_be_bytes());
        out.extend_from_slice(&(pad_len as u16).to_be_bytes());
        out.extend_from_slice(&body[..v15]);
        if pad_len > 0 {
            let mut pad = vec![0u8; pad_len];
            getrandom::fill(&mut pad).expect("getrandom");
            out.extend_from_slice(&pad);
        }
        if out.len() > dst_cap {
            return Err(-7);
        }
        Ok((out, src.len()))
    }

    /// `VLESS_VISION_unpadding` — parse frames: uuid inline first, then
    /// `[cmd][len][padlen]` headers; zero-length frames carry commands
    /// (1 → vision off, 2 → permanent passthrough). Errors: -5 uuid
    /// mismatch, -6 cmd ≥ 3, -7 dst too small.
    pub fn unpadding(&mut self, src: &[u8], dst_cap: usize) -> Result<(Vec<u8>, usize), i64> {
        let mut out = Vec::new();
        if src.is_empty() {
            return Ok((out, 0));
        }
        if self.raw || !self.vision_on {
            let n = dst_cap.min(src.len());
            out.extend_from_slice(&src[..n]);
            return Ok((out, n));
        }
        let mut i = 0usize;
        loop {
            if self.pay_left > 0 {
                if out.len() >= dst_cap {
                    return Ok((out, i));
                }
                let take = (self.pay_left as usize)
                    .min(src.len() - i)
                    .min(dst_cap - out.len());
                if take > 0 {
                    if self.budget > 0 {
                        self.sniff_feed(&src[i..i + take]);
                    }
                    out.extend_from_slice(&src[i..i + take]);
                    self.pay_left -= take as i32;
                    i += take;
                }
                if self.pay_left > 0 {
                    return Ok((out, i));
                }
            }
            if self.pad_left > 0 {
                let take = (self.pad_left as usize).min(src.len() - i);
                self.pad_left -= take as i32;
                i += take;
                if self.pad_left > 0 {
                    return Ok((out, i));
                }
            }
            if self.uuid_pending {
                while self.uuid_pos < 16 {
                    if i >= src.len() {
                        return Ok((out, i));
                    }
                    if src[i] != self.uuid[self.uuid_pos as usize] {
                        self.err = -5;
                        return Err(-5);
                    }
                    self.uuid_pos += 1;
                    i += 1;
                }
                self.uuid_pending = false;
            }
            while self.hdr_have < 5 {
                if i >= src.len() {
                    return Ok((out, i));
                }
                self.hdr[self.hdr_have as usize] = src[i];
                self.hdr_have += 1;
                i += 1;
            }
            self.hdr_have = 0;
            let v13 = u16::from_be_bytes([self.hdr[1], self.hdr[2]]) as i32;
            let v32 = u16::from_be_bytes([self.hdr[3], self.hdr[4]]) as i32;
            let cmd = self.hdr[0];
            self.pay_left = v13;
            self.pad_left = v32;
            self.last_cmd = cmd;
            if cmd >= 3 {
                self.err = -6;
                return Err(-6);
            }
            if v13 | v32 == 0 {
                match cmd {
                    1 => self.vision_on = false,
                    2 => self.raw = true,
                    _ => {}
                }
                let n = (dst_cap - out.len()).min(src.len() - i);
                out.extend_from_slice(&src[i..i + n]);
                return Ok((out, i + n));
            }
            if i >= src.len() {
                return Ok((out, i));
            }
        }
    }

    /// `sub_1004CF0E4` — buffer ≤256B of early plaintext, analyze once
    /// ≥6 bytes accumulate; a sniffed non-appdata record grows +72.
    fn sniff_feed(&mut self, src: &[u8]) {
        if self.budget <= 0 {
            self.sniff.clear();
            return;
        }
        let need = 256usize.saturating_sub(self.sniff.len());
        let take = need.min(src.len());
        self.sniff.extend_from_slice(&src[..take]);
        if self.sniff.len() >= 6 {
            let buf = self.sniff.clone();
            self.analyze(&buf);
            if self.sniff_hit_nonappdata(&buf) && buf.len() <= 0x4F {
                self.budget += 1;
            }
        }
    }

    fn sniff_hit_nonappdata(&self, buf: &[u8]) -> bool {
        matches!(tls_probe(buf), Some((t, _)) if t != 23)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    const UUID: [u8; 16] = [0xAA; 16];

    /// Wire loop: pad a TLS-looking plaintext, unpad on the other side,
    /// get the uuid + payload back exactly.
    #[test]
    fn padding_unpadding_roundtrip() {
        let mut w = Vision::new(UUID);
        let mut r = Vision::new(UUID);
        w.set_client(true);
        r.set_is_tls(false);

        let pt = b"hello vision";
        let (frame, consumed) = w.padding(pt, 4096).unwrap();
        assert_eq!(consumed, pt.len());
        assert_eq!(&frame[..16], &UUID, "uuid precedes the first frame");
        let (out, used) = r.unpadding(&frame, 4096).unwrap();
        assert_eq!(used, frame.len());
        assert_eq!(out, pt);
    }

    /// A uuid mismatch on the first frame is the -5 error.
    #[test]
    fn uuid_mismatch_is_state_error() {
        let mut w = Vision::new(UUID);
        w.set_client(true);
        let (frame, _) = w.padding(b"x", 4096).unwrap();
        let mut r = Vision::new([0xBB; 16]);
        assert_eq!(r.unpadding(&frame, 4096), Err(-5));
        assert_eq!(r.err, -5);
    }

    /// Zero-length command frames drive the mode switches: a cmd-2
    /// frame latches permanent passthrough on the read side.
    #[test]
    fn command_frames_switch_modes() {
        let mut w = Vision::new(UUID);
        w.set_client(true);
        let mut r = Vision::new(UUID);
        // data frame then a cmd-2 empty frame then raw bytes
        let (f1, _) = w.padding(b"abc", 4096).unwrap();
        let (o1, u1) = r.unpadding(&f1, 4096).unwrap();
        assert_eq!((o1.as_slice(), u1), (&b"abc"[..], f1.len()));
        // inject a cmd-2 empty frame then raw tail
        let mut tail = vec![2u8, 0, 0, 0, 0];
        tail.extend_from_slice(b"raw-tail");
        let (o2, u2) = r.unpadding(&tail, 4096).unwrap();
        assert_eq!(o2, b"raw-tail");
        assert_eq!(u2, tail.len());
        assert!(r.is_direct_read());
        // now everything passes through verbatim
        let (o3, _) = r.unpadding(b"verbatim", 64).unwrap();
        assert_eq!(o3, b"verbatim");
    }

    /// Bad cmd (>=3) is the -6 error.
    #[test]
    fn bad_command_is_error() {
        let mut r = Vision::new(UUID);
        r.uuid_pending = false; // pretend uuid already matched
        let frame = [9u8, 0, 0, 0, 0];
        assert_eq!(r.unpadding(&frame, 64), Err(-6));
    }
}
