//! The `VLESS_STREAM` object — PacketTunnel's buffer-pump that binds a
//! `VLESS_ENC` engine to the VLESS head (`_VLESS_STREAM_*` corpus). This
//! ports the encryption arm: `set_enc_ctx`/`handshake`/`write`/
//! `feed_network`/`get_plaintext`/`get_ciphertext`/`consume_*` and the
//! flag + error-pair contract at `a1+40`/`a1+48`/`a1+52`.
//!
//! Struct layout decoded from the binary (a1 offsets): +0 vision, +8 enc
//! ctx, +16 enc engine, +32 ssl, +40 flags, +44/45/46 response-head
//! parser, +48/+52 error pair, +56 extra plaintext-skip budget, +64/+72
//! write callback + arg, +104/+112/+120/+128 plaintext out buffer,
//! +152/+160/+168/+176 pending ciphertext-in, +184/+192/+200/+208
//! ciphertext out ring, +216/+224 read scratch. The vision and
//! borrowed-SSL slots are absent in this arm; the flag bits they drive
//! are still maintained where the binary maintains them.

use crate::vless_enc::{
    build_client_flight, client_consume_server_flight, ClientFlight, EncCtx, EncSession,
};
use crate::xtls::Vision;
use std::collections::VecDeque;

// ---------------------------------------------------------------- flags (+40)

/// `set_enable_xtls(1)` — vision arm selected by the caller.
const F_XTLS: u32 = 0x1;
/// `set_client(1)` — forwarded to VISION when vision exists.
const F_CLIENT: u32 = 0x4;
/// bit 3 — set by `sub_1004CD064` after the vision object is freed on
/// the direct-splice; pairs with bit 4 in the `+40 & 0x18` "vision
/// retired" tests and with bit 5 in `+40 & 0x28`.
const F_VISION_GONE: u32 = 0x8;
/// bit 4 — set by `reclaim_memory` when the vision object goes
/// passthrough and is freed; stays clear here (no vision object).
const F_VISION_RETIRED: u32 = 0x10;
/// bit 5 — vision/direct-read arm (paired with bit 3 in `+40 & 0x28`).
const F_DIR_RD: u32 = 0x20;
/// bit 6 — vision/direct-write arm (`+40 & 0x40` before `write`).
const F_DIR_WR: u32 = 0x40;
/// bit 8 — `set_vless_enable(1)`: parse the VLESS response head.
const F_VLESS: u32 = 0x100;
/// bit 9 — `set_vless_enable(0)` marks "not vless"; the response-head
/// parser also latches it when the head finishes (0x300 becomes !=0x100).
const F_NOT_VLESS: u32 = 0x200;
/// bit 10 — response-head parse error latched (-4 already reported).
const F_HEAD_ERR: u32 = 0x400;
/// bit 11 — cleared by `set_enc_ctx` (`&= 0xFFFF77FF` clears 0x8800).
const F_800: u32 = 0x800;
/// bit 12 — `set_direct_ciphertext(1)`: `get_ciphertext` drains the
/// engine's wbio zero-copy instead of the ring (CDFE8's condition).
const F_DIRECT_CT: u32 = 0x1000;
/// bit 13 — `set_compact_memory(1)`: `reclaim_memory` runs after writes.
const F_COMPACT: u32 = 0x2000;
/// bit 14 — the ring's contents are direct-write-tagged; mixing kinds
/// into one non-empty ring is the -3 "invalid state" error.
const F_RING_KIND: u32 = 0x4000;
/// bit 15 — second bit cleared by `set_enc_ctx`.
const F_8000: u32 = 0x8000;
/// bit 16 — `VLESS_ENC_set_enable_padding_gap_timer` source.
const F_GAP_TIMER: u32 = 0x10000;

const ERR_ARG: i64 = -1;
const ERR_MEM: i64 = -2;
const ERR_STATE: i64 = -3;
const ERR_BAD_RSP: i64 = -4;
const ERR_VISION: i64 = -5;
const ERR_ENC: i64 = -6;
const ERR_TLS: i64 = -7;
const ERR_SINK: i64 = -8;
const ERR_WOULD_BLOCK: i64 = -9;

/// `VLESS_STREAM_error_string` — `off_100734E00[a1 + 9]`, -9..=0 mapped,
/// anything else is "unknown error".
pub fn error_string(code: i64) -> &'static str {
    match code {
        -9 => "would block",
        -8 => "write callback error",
        -7 => "tls error",
        -6 => "enc error",
        -5 => "vision error",
        -4 => "invalid vless response",
        -3 => "invalid state",
        -2 => "out of memory",
        -1 => "invalid argument",
        0 => "no error",
        _ => "unknown error",
    }
}

// ------------------------------------------------------------ buffers

/// `sub_1004CCE10` — ensure capacity: `max(need, grain)` rounded up to a
/// 1024 boundary; callers pass grain = 4096.
fn grow_cap(need: usize) -> usize {
    (need.max(4096) + 1023) & !1023
}

/// The linear buffers at +104 and +152: `ptr / head / len / cap` —
/// appends compact by memmove when the head has advanced and the tail
/// can't hold the new bytes.
struct Lin {
    b: Vec<u8>,
    head: usize,
    len: usize,
}

impl Lin {
    fn new() -> Self {
        Lin {
            b: Vec::new(),
            head: 0,
            len: 0,
        }
    }
    fn data(&self) -> &[u8] {
        &self.b[self.head..self.head + self.len]
    }
    fn ensure(&mut self, n: usize) {
        if self.b.len() - (self.head + self.len) < n {
            if self.head != 0 {
                self.b.copy_within(self.head..self.head + self.len, 0);
                self.head = 0;
            }
            let need = self.head + self.len + n;
            if self.b.len() < need {
                self.b.resize(grow_cap(need), 0);
            }
        }
    }
    fn append(&mut self, d: &[u8]) {
        if d.is_empty() {
            return;
        }
        self.ensure(d.len());
        let w = self.head + self.len;
        self.b[w..w + d.len()].copy_from_slice(d);
        self.len += d.len();
    }
    fn advance(&mut self, n: usize) {
        if n >= self.len {
            self.head = 0;
            self.len = 0;
        } else {
            self.head += n;
            self.len -= n;
        }
    }
    /// `free` arm of `reclaim_memory`/`CBFD4`/`CCF1C` — the buffer
    /// leaves only once it is fully drained; the caller applies the
    /// capacity/compact gate for its own path.
    fn free_if_empty(&mut self) {
        if self.len == 0 && !self.b.is_empty() {
            self.b = Vec::new();
            self.head = 0;
        }
    }
}

/// The ciphertext ring at +184/192/200/208. Appends wrap; a read past
/// `head + len > cap` linearizes into a fresh buffer exactly like
/// `get_ciphertext` does.
struct Ring {
    b: Vec<u8>,
    head: usize,
    len: usize,
}

impl Ring {
    fn new() -> Self {
        Ring {
            b: Vec::new(),
            head: 0,
            len: 0,
        }
    }
    fn contiguous(&mut self) -> &[u8] {
        if self.head + self.len > self.b.len() {
            // a1[23] realloc: copy ring order into a flat buffer.
            let first = (self.b.len() - self.head).min(self.len);
            let mut nb = vec![0u8; self.b.len()];
            nb[..first].copy_from_slice(&self.b[self.head..self.head + first]);
            if first < self.len {
                let rest = self.len - first;
                nb[first..first + rest].copy_from_slice(&self.b[..rest]);
            }
            self.b = nb;
            self.head = 0;
        }
        &self.b[self.head..self.head + self.len]
    }
    /// `sub_1004CE6CC` — append `d` with a 1024-grain grow; the head
    /// contents copy in ring order when a grow happens.
    fn push(&mut self, d: &[u8]) -> Result<(), ()> {
        if d.is_empty() {
            return Ok(());
        }
        let need = self.len + d.len();
        if self.b.len() < need {
            let cap = grow_cap(need);
            let mut nb = vec![0u8; cap];
            let first = (self.b.len().max(self.head) - self.head).min(self.len);
            if !self.b.is_empty() {
                nb[..first].copy_from_slice(&self.b[self.head..self.head + first]);
                if first < self.len {
                    let rest = self.len - first;
                    nb[first..first + rest].copy_from_slice(&self.b[..rest]);
                }
            }
            self.b = nb;
            self.head = 0;
        }
        let w = (self.head + self.len) % self.b.len();
        let first = (self.b.len() - w).min(d.len());
        self.b[w..w + first].copy_from_slice(&d[..first]);
        if first < d.len() {
            self.b[..d.len() - first].copy_from_slice(&d[first..]);
        }
        self.len += d.len();
        Ok(())
    }
    fn advance(&mut self, n: usize) {
        if n >= self.len {
            self.head = 0;
            self.len = 0;
        } else {
            self.head = (self.head + n) % self.b.len();
            self.len -= n;
        }
    }
    fn free_if_empty(&mut self) {
        if self.len == 0 && !self.b.is_empty() {
            self.b = Vec::new();
            self.head = 0;
        }
    }
    /// `get_ciphertext_sg`'s ring arm — the two-segment scatter view
    /// `[head, head+min(len, cap-head))` + `[0, len-first)`. No
    /// linearization: the caller consumes the wrap directly.
    fn sg(&self) -> [&[u8]; 2] {
        if self.len == 0 {
            return [&[], &[]];
        }
        let first = (self.b.len() - self.head).min(self.len);
        if first == self.len {
            [&self.b[self.head..self.head + self.len], &[]]
        } else {
            [
                &self.b[self.head..self.head + first],
                &self.b[..self.len - first],
            ]
        }
    }
}

// ------------------------------------------------------- the enc engine

/// Handshake states (+40): the client flight sits in the wbio while the
/// server flight accumulates in `inb`. `Live` is `+32 == 2`; the 0-RTT
/// arm lands here immediately — `is_init_finished` is true as soon as
/// the resumed flight is out, and the server's seed+tail is a read-side
/// matter (`+1008`/`+40` states inside the read path).
enum St {
    Connect { flight: ClientFlight, inb: Vec<u8> },
    Live(EncSession),
}

/// `VLESS_ENC*` — the engine objected created by `set_enc_ctx` holding
/// rbio/wbio semantics. `wbio` is ciphertext pending drain into the
/// stream ring (or returned raw by `get_ciphertext` in direct mode).
pub struct EncEngine {
    ctx: EncCtx,
    aes: bool,
    st: St,
    wbio: Vec<u8>,
    /// a1+944 — plaintext records decrypted but not yet consumed.
    pt_q: VecDeque<Vec<u8>>,
    /// a1+36 — inner sub-error (`get_error`/`+52`).
    inner_err: i32,
    /// The handshake ticket (16B blob + expiry) for ctx_store, and a
    /// pending "clear" when the server sent TTL 0 (`*(ctx+36)` arm).
    ticket: Option<([u8; 16], u64)>,
    clear_ticket: bool,
}

impl EncEngine {
    /// `VLESS_ENC_new` + `set_bio` + the first `VLESS_ENC_connect`: the
    /// flight (already built by the caller — the binary builds it inside
    /// connect; hoisting it keeps the RNG seam explicit) lands in wbio.
    pub fn new(ctx: EncCtx, flight: ClientFlight, aes: bool) -> Result<Self, String> {
        let zero_rtt = flight.early_aead.is_some();
        let wbio = flight.bytes.clone();
        let st = if zero_rtt {
            St::Live(EncSession::from_0rtt_flight(flight, &ctx, aes)?)
        } else {
            St::Connect {
                flight,
                inb: Vec::new(),
            }
        };
        Ok(EncEngine {
            ctx,
            aes,
            st,
            wbio,
            pt_q: VecDeque::new(),
            inner_err: 0,
            ticket: None,
            clear_ticket: false,
        })
    }

    /// `VLESS_ENC_connect` — +32==2 → 1; +40 handshake states waiting on
    /// rbio input → -2 (BIO want-read); sub-errors propagate via +36.
    pub fn connect(&mut self) -> i64 {
        match self.st {
            St::Live(_) => 1,
            St::Connect { .. } => {
                if self.inner_err != 0 {
                    self.inner_err as i64
                } else {
                    -2
                }
            }
        }
    }

    /// `VLESS_ENC_has_pending` — +944, decrypted plaintext not yet
    /// consumed by the stream layer.
    pub fn has_pending(&self) -> bool {
        !self.pt_q.is_empty()
    }

    /// `VLESS_ENC_has_transport_pending` — any BIO-level output still
    /// pending (our model: wbio not yet drained into the ring).
    pub fn has_transport_pending(&self) -> bool {
        !self.wbio.is_empty()
    }

    pub fn is_init_finished(&self) -> bool {
        matches!(self.st, St::Live(_))
    }

    /// `VLESS_ENC_write` — ciphertext lands in wbio; returns pt len.
    /// Before init is finished the binary makes the caller retry (-7).
    pub fn write(&mut self, pt: &[u8]) -> i64 {
        match &mut self.st {
            St::Live(s) => match s.encode_write(pt) {
                Ok(ct) => {
                    self.wbio.extend_from_slice(&ct);
                    pt.len() as i64
                }
                Err(_) => {
                    self.inner_err = -8;
                    -8
                }
            },
            St::Connect { .. } => -7,
        }
    }

    /// rbio pump: feed ciphertext, queue decrypted records. Errors map
    /// to the connect/read sub-error space (-4 +36, -8 tag, -11 header).
    pub fn feed(&mut self, ct: &[u8]) -> Result<(), i64> {
        match &mut self.st {
            St::Connect { flight, inb } => {
                inb.extend_from_slice(ct);
                match client_consume_server_flight(&self.ctx, flight, self.aes, inb) {
                    Ok(None) => Ok(()),
                    Ok(Some(hs)) => {
                        let rest = inb.split_off(hs.consumed);
                        if let Some((t, exp)) = hs.ticket {
                            self.ticket = Some((t, exp));
                        }
                        let mut s = EncSession::from_handshake(hs, self.aes);
                        match s.feed(&rest) {
                            Ok(pts) => {
                                self.pt_q.extend(pts);
                                self.st = St::Live(s);
                                Ok(())
                            }
                            Err(e) => {
                                self.inner_err = e;
                                Err(-4)
                            }
                        }
                    }
                    Err(_) => {
                        self.inner_err = -8;
                        Err(-4)
                    }
                }
            }
            St::Live(s) => {
                if let Some((t, exp)) = s.take_ticket() {
                    self.ticket = Some((t, exp));
                }
                match s.feed(ct) {
                    Ok(pts) => {
                        self.pt_q.extend(pts);
                        Ok(())
                    }
                    Err(e) => {
                        self.inner_err = e;
                        Err(e as i64)
                    }
                }
            }
        }
    }

    fn drain_wb(&mut self, out: &mut Vec<u8>) {
        out.extend_from_slice(&self.wbio);
        self.wbio.clear();
    }
}

// --------------------------------------------------------- the stream

/// Sink callback (+64/+72): `sink(contig_ring_bytes, kind_bit14) -> n`;
/// `n < 0` is ERR_SINK (-8), `0` means blocked (CE880 returns 0).
type Sink = Box<dyn FnMut(&[u8], bool) -> i64 + Send>;

/// `vless_stream_st` — the enc arm. `flags` keeps the +40 dword so the
/// vision/ssl bits behave the same when those slots arrive.
pub struct VlessStream {
    vision: Option<Vision>, // +0
    enc: Option<EncEngine>,
    flags: u32,
    err: (i32, i32),
    rsp_ver: u8,   // +44 — response version byte (nonzero → -4)
    rsp_state: u8, // +45 — 0 want ver, 1 want alen, 2 skipping addons
    rsp_left: u8,  // +46 — addon bytes still to skip
    pt_skip: u32,  // +56 — extra caller-seeded plaintext skip budget
    sink: Option<Sink>,
    pt_out: Lin,        // +104/112/120/128
    vision_in: Vec<u8>, // +80/+88 — plaintext spilled past the unpadding
    // horizon (carried until the next get_plaintext or, once vision is
    // retired, appended raw per the CD0DC arm)
    in_pend: Lin, // +152/160/168/176
    ring: Ring,   // +184/192/200/208
}

impl Default for VlessStream {
    fn default() -> Self {
        Self::new()
    }
}

impl VlessStream {
    /// `VLESS_STREAM_new` — `a1[10] = 512` (flags = F_NOT_VLESS).
    pub fn new() -> Self {
        VlessStream {
            vision: None,
            enc: None,
            flags: F_NOT_VLESS,
            err: (0, 0),
            rsp_ver: 0,
            rsp_state: 0,
            rsp_left: 0,
            pt_skip: 0,
            sink: None,
            pt_out: Lin::new(),
            vision_in: Vec::new(),
            in_pend: Lin::new(),
            ring: Ring::new(),
        }
    }

    pub fn set_client(&mut self, on: bool) {
        // result[10] = result[10] & 0xFFFFFF83 | 4*(a2!=0) — clears
        // bits 2..6 and bit 0, keeps the rest.
        self.flags = self.flags & 0xFFFFFF83 | if on { F_CLIENT } else { 0 };
        if let Some(v) = self.vision.as_mut() {
            v.set_client(on);
        }
    }

    pub fn set_enable_xtls(&mut self, on: bool) {
        // &= 0xFFFFFF86 (clears bits 0..6), then ++ when on.
        self.flags = self.flags & 0xFFFFFF86 | if on { F_XTLS } else { 0 };
        if let Some(v) = self.vision.as_mut() {
            v.set_enable_xtls(on);
        }
    }

    /// Bit 1 of +40 — read by `enable_vision` to arm `is_tls`. No
    /// dedicated setter exists in the binary; the ObjC init pokes the
    /// flags word, which this mirrors.
    pub fn set_is_tls(&mut self, on: bool) {
        self.flags = self.flags & !0x2 | if on { 0x2 } else { 0 };
        if let Some(v) = self.vision.as_mut() {
            v.set_is_tls(on);
        }
    }

    /// `VLESS_STREAM_enable_vision` — clears the vision-state bits
    /// (mask 0xFFFFFF87), drops any old object, installs a fresh
    /// `VLESS_VISION_new(uuid)` and applies xtls/is_tls/client from
    /// flag bits 0/1/2.
    pub fn enable_vision(&mut self, uuid: [u8; 16]) -> i64 {
        self.err = (0, 0);
        self.flags &= 0xFFFFFF87;
        self.vision = None;
        let mut v = Vision::new(uuid);
        v.set_enable_xtls(self.flags & F_XTLS != 0);
        v.set_is_tls(self.flags & 0x2 != 0);
        v.set_client(self.flags & F_CLIENT != 0);
        self.vision = Some(v);
        0
    }

    pub fn set_direct_ciphertext(&mut self, on: bool) {
        self.flags = self.flags & !F_DIRECT_CT | if on { F_DIRECT_CT } else { 0 };
    }

    /// `set_compact_memory` — bit 13; when set, `reclaim_memory` runs
    /// right away and after every successful write (byte41 & 0x20 arm).
    pub fn set_compact_memory(&mut self, on: bool) {
        self.flags = self.flags & !F_COMPACT | if on { F_COMPACT } else { 0 };
        if on {
            self.lazy_reclaim();
        }
    }

    /// `set_vless_enable` — bits 8/9 as {vless, !vless}; resets the
    /// response-head parser (+44/+45/+46) and the +56 skip budget.
    pub fn set_vless_enable(&mut self, on: bool) {
        self.flags = self.flags & !(F_VLESS | F_NOT_VLESS) | if on { F_VLESS } else { F_NOT_VLESS };
        self.pt_skip = 0;
        self.rsp_ver = 0;
        self.rsp_state = 0;
        self.rsp_left = 0;
    }

    /// The +56 budget — written by the caller in the binary (no STREAM
    /// function sets it), applied as an extra plaintext skip after the
    /// response-head parser.
    pub fn set_plaintext_skip(&mut self, n: u32) {
        self.pt_skip = n;
    }

    /// `set_enc_ctx` — builds the engine, runs the first connect, clears
    /// the 0x8800 flag pair, records the (-6, sub) pair on hard errors.
    /// `aes_hw` is `*(ctx+44)`; `gap_timer` is HIWORD(flags) & 1.
    pub fn set_enc_ctx(&mut self, ctx: EncCtx, aes_hw: bool) -> i64 {
        self.err = (0, 0);
        self.flags &= !(F_800 | F_8000);
        let gap = self.flags & F_GAP_TIMER != 0;
        let flight = match build_client_flight(&ctx, aes_hw, gap) {
            Ok(f) => f,
            Err(_) => {
                self.err = (ERR_ENC as i32, 0);
                return ERR_ENC;
            }
        };
        let mut e = match EncEngine::new(ctx, flight, aes_hw) {
            Ok(e) => e,
            Err(_) => {
                self.err = (ERR_ENC as i32, 0);
                return ERR_ENC;
            }
        };
        let v11 = e.connect();
        self.enc = Some(e);
        // (v11+12) <= 0xD && mask 0x2601 → success-still-running.
        if (-12..=1).contains(&v11) && (1i64 << (v11 + 12)) & 0x2601 != 0 {
            return 0;
        }
        self.enc = None;
        self.err = (ERR_ENC as i32, v11 as i32);
        v11
    }

    /// The registered network sink (+64). With one present the ring is
    /// eagerly flushed after every write; without one, ciphertext is
    /// pulled via `get_ciphertext`.
    pub fn set_write_callback<F>(&mut self, f: F)
    where
        F: FnMut(&[u8], bool) -> i64 + Send + 'static,
    {
        self.sink = Some(Box::new(f));
    }

    /// `VLESS_STREAM_is_enc_finished` — engine finished (or absent).
    pub fn is_enc_finished(&self) -> bool {
        self.enc
            .as_ref()
            .map(|e| e.is_init_finished())
            .unwrap_or(true)
    }

    /// `CDFE8` — manual-drain mode: direct_ciphertext && no sink &&
    /// !vision && !(flags & 8) && engine present.
    fn manual_drain(&self) -> bool {
        self.flags & F_DIRECT_CT != 0
            && self.sink.is_none()
            && self.vision.is_none()
            && self.flags & F_VISION_GONE == 0
            && self.enc.is_some()
    }

    /// `sub_1004CC9F8` — drain wbio → ring (skipped in manual mode), then
    /// push the ring through the sink (`sub_1004CE880`).
    fn flush_engine(&mut self) -> i64 {
        if self.enc.is_none() {
            return 1;
        }
        if !self.manual_drain() {
            let enc = self.enc.as_mut().unwrap();
            if !enc.wbio.is_empty() {
                let mut ct = Vec::new();
                enc.drain_wb(&mut ct);
                if self.append_ring(&ct, false).is_err() {
                    return ERR_STATE;
                }
            }
        }
        self.flush_sink()
    }

    /// `CE6CC` — ring append with the kind-tag rule: a non-empty ring of
    /// the opposite kind is -3.
    fn append_ring(&mut self, d: &[u8], kind: bool) -> Result<(), i64> {
        if d.is_empty() {
            return Ok(());
        }
        if self.ring.len > 0 && ((self.flags & F_RING_KIND != 0) != kind) {
            self.err = (ERR_STATE as i32, 0);
            return Err(ERR_STATE);
        }
        if self.ring.push(d).is_err() {
            self.err = (ERR_MEM as i32, 0);
            return Err(ERR_MEM);
        }
        if kind {
            self.flags |= F_RING_KIND;
        } else {
            self.flags &= !F_RING_KIND;
        }
        Ok(())
    }

    /// `CE880` — push the ring through the sink; partial writes advance
    /// the head and return 0 (would-block, non-fatal to callers).
    fn flush_sink(&mut self) -> i64 {
        if self.sink.is_none() {
            return 1;
        }
        if self.ring.len == 0 {
            return 1;
        }
        let kind = self.flags & F_RING_KIND != 0;
        let n = {
            let data = self.ring.contiguous();
            (self.sink.as_mut().unwrap())(data, kind)
        };
        if n < 0 {
            self.err = (ERR_SINK as i32, n as i32);
            return ERR_ARG;
        }
        if n == 0 {
            return 0;
        }
        let n = n as usize;
        if self.ring.len > n {
            self.ring.advance(n);
            return 0;
        }
        self.ring.advance(self.ring.len);
        self.flags &= !F_RING_KIND;
        1
    }

    /// `VLESS_STREAM_handshake` — pump the engine then drain wbio → ring
    /// → sink. -12/-3/-2 are "keep going" → 0; +1 done.
    pub fn handshake(&mut self) -> i64 {
        self.err = (0, 0);
        let v3 = match self.enc.as_mut() {
            Some(e) => e.connect(),
            None => 1,
        };
        if self.flush_engine() < 0 {
            return ERR_ARG;
        }
        if (-12..=0).contains(&v3) && (1i64 << (v3 + 12)) & 0x601 != 0 {
            return 0;
        }
        if v3 < 0 {
            let c = if self.enc.is_some() { ERR_ENC } else { ERR_TLS };
            self.err = (c as i32, v3 as i32);
        }
        v3
    }

    /// `VLESS_ENC_write` + head-flush — used by `write` and
    /// `write_handshake` on the enc arm.
    fn enc_write(&mut self, pt: &[u8]) -> i64 {
        let v8 = match self.enc.as_mut() {
            Some(e) => e.write(pt),
            None => {
                if self.append_ring(pt, false).is_err() {
                    -1
                } else {
                    pt.len() as i64
                }
            }
        };
        if v8 >= 1 && self.flush_engine() >= 0 {
            // LABEL_80 — CBFD4 is gated on `+41 & 0x20` (compact) here.
            if self.flags & F_COMPACT != 0 {
                self.lazy_reclaim();
            }
            pt.len() as i64
        } else {
            ERR_ARG
        }
    }

    /// `VLESS_STREAM_write` — auto-handshake, then dispatch: no vision
    /// && bit3 clear → the ENC arm; vision live → the frame loop.
    /// Returns the consumed plaintext length or a negative code.
    pub fn write(&mut self, pt: &[u8]) -> i64 {
        self.err = (0, 0);
        if self.enc.is_some() && !self.is_enc_finished() {
            let r = self.handshake();
            if r < 1 {
                return r;
            }
        }
        if self.vision.is_none() && self.flags & F_VISION_GONE == 0 {
            return self.enc_write(pt);
        }
        self.write_vision(pt)
    }

    /// The vision arm of `VLESS_STREAM_write` — chunk the plaintext at
    /// TLS-appdata boundaries (`[23,3,3]` last match in [21,8171], else
    /// 4096), run `VLESS_VISION_padding`, and emit each frame through
    /// enc (must consume all), or the ring kind=1 once direct-write
    /// latches. A pending direct-write with a non-empty ring flushes
    /// the sink first.
    fn write_vision(&mut self, pt: &[u8]) -> i64 {
        let mut v10 = 0usize;
        if pt.is_empty() {
            self.lazy_reclaim();
            return 0;
        }
        while self.vision.is_some() {
            if self.flags & F_VISION_GONE == 0
                && self.vision.as_ref().unwrap().is_pending_direct_write()
                && self.ring.len > 0
            {
                if self.sink.is_none() {
                    return v10 as i64;
                }
                if self.flush_sink() < 0 {
                    return self.vision_rc(v10, -1);
                }
                if self.ring.len > 0 {
                    return v10 as i64;
                }
            }
            let mut v11 = pt.len() - v10;
            if v11 >= 0x1FEB {
                let base = &pt[v10..v10 + v11];
                let mut last: i64 = -1;
                for i in 0..base.len().saturating_sub(2) {
                    if base[i] == 23 && base[i + 1] == 3 && base[i + 2] == 3 {
                        last = i as i64;
                    }
                }
                // v11 - 8172 <= 0xFFFFE028 → last ∈ [21, 8171] keeps the
                // boundary; anything else falls back to a 4 KiB frame.
                v11 = if (21..=8171).contains(&last) {
                    last as usize
                } else {
                    4096
                };
            }
            let mut frame = Vec::new();
            let consumed = {
                let v = self.vision.as_mut().unwrap();
                match v.pad(&pt[v10..v10 + v11], &mut frame) {
                    Ok(c) => c,
                    Err(c) => {
                        self.err = (ERR_VISION as i32, c);
                        return self.vision_rc(v10, c as i64);
                    }
                }
            };
            if consumed == 0 && frame.is_empty() {
                break;
            }
            if self.vision.as_ref().unwrap().is_direct_write() {
                if self.append_ring(&frame, true).is_err() {
                    return self.vision_rc(v10, -1);
                }
                if self.sink.is_some() && self.flush_sink() < 0 {
                    return self.vision_rc(v10, -1);
                }
            } else {
                let n = match self.enc.as_mut() {
                    Some(e) => e.write(&frame),
                    None => {
                        if self.append_ring(&frame, false).is_err() {
                            -1
                        } else {
                            frame.len() as i64
                        }
                    }
                };
                if n < 1 || n != frame.len() as i64 {
                    return self.vision_rc(v10, -1);
                }
                if self.flush_engine() < 0 {
                    return self.vision_rc(v10, -1);
                }
            }
            v10 += consumed;
            if v10 >= pt.len() {
                break;
            }
        }
        if self.vision.is_none() {
            self.err = (ERR_STATE as i32, 0);
        }
        self.lazy_reclaim();
        if v10 == 0 {
            -1
        } else {
            v10 as i64
        }
    }

    /// `LABEL_73` — a vision-loop error returns the bytes already
    /// consumed when any progress was made, else the error.
    fn vision_rc(&self, consumed: usize, code: i64) -> i64 {
        if consumed == 0 {
            code
        } else {
            consumed as i64
        }
    }

    /// `VLESS_STREAM_write_handshake` — the head goes through the same
    /// ENC_write arm (the head travels *inside* the tunnel).
    pub fn write_handshake(&mut self, pt: &[u8]) -> i64 {
        self.err = (0, 0);
        if self.enc.is_some() && !self.is_enc_finished() {
            let r = self.handshake();
            if r < 1 {
                return r;
            }
        }
        self.enc_write(pt)
    }

    /// `VLESS_STREAM_feed_network` — push ciphertext into the engine;
    /// overflow that the engine cannot take yet stays in +152. A re-run
    /// of `handshake` completes a pending init.
    pub fn feed_network(&mut self, ct: &[u8]) -> i64 {
        if ct.is_empty() {
            return 0;
        }
        self.err = (0, 0);
        let was_unfinished = !self.is_enc_finished();
        if let Some(e) = self.enc.as_mut() {
            if let Err(code) = e.feed(ct) {
                self.err = (ERR_ENC as i32, code as i32);
                return ERR_ARG;
            }
        } else {
            // No engine: the raw arm keeps the bytes in +152 pending-in.
            self.in_pend.append(ct);
        }
        if was_unfinished {
            let r = self.handshake();
            if r < 0 {
                return r;
            }
        }
        ct.len() as i64
    }

    /// `VLESS_STREAM_get_plaintext` — drain decrypted records through the
    /// response-head parser and +56 skip into +104, then hand back the
    /// linear buffer. `consume_plaintext` advances it.
    pub fn get_plaintext(&mut self) -> Result<&[u8], i64> {
        self.err = (0, 0);
        let mut chunks: Vec<Vec<u8>> = Vec::new();
        if let Some(e) = self.enc.as_mut() {
            while let Some(p) = e.pt_q.pop_front() {
                chunks.push(p);
            }
        }
        for chunk in chunks {
            let mut view: &[u8] = &chunk;
            let owned: Vec<u8>;
            if self.flags & (F_VLESS | F_NOT_VLESS) == F_VLESS {
                // sub_1004CDC8C — streamed [ver][alen][addons] strip.
                match self.head_strip(view) {
                    Ok(rest) => {
                        owned = rest;
                        view = &owned;
                    }
                    Err(v) => {
                        self.flags |= F_HEAD_ERR;
                        self.err = (ERR_BAD_RSP as i32, v as i32);
                        return Err(ERR_ARG);
                    }
                }
            }
            if self.pt_skip > 0 {
                let n = (self.pt_skip as usize).min(view.len());
                view = &view[n..];
                self.pt_skip -= n as u32;
            }
            if view.is_empty() {
                continue;
            }
            if self.vision.is_some() {
                // LABEL_60 arm — `VLESS_VISION_unpadding` consumes a
                // prefix; whatever it leaves waits in +80/+88 and leads
                // the next chunk.
                let mut buf = std::mem::take(&mut self.vision_in);
                buf.extend_from_slice(view);
                let mut out = Vec::new();
                match self
                    .vision
                    .as_mut()
                    .unwrap()
                    .unpad(&buf, &mut out, usize::MAX)
                {
                    Ok(used) => {
                        self.pt_out.append(&out);
                        self.vision_in = buf.split_off(used.min(buf.len()));
                    }
                    Err(v) => {
                        self.err = (ERR_VISION as i32, v);
                        return Err(v as i64);
                    }
                }
            } else {
                self.pt_out.append(view);
            }
        }
        // LABEL_100 arm — pending +88 data with the vision object goes
        // out raw once the splice's drained conditions hold (CD0DC).
        if !self.vision_in.is_empty() && self.vision.is_some() && self.cd0dc() {
            let spill = std::mem::take(&mut self.vision_in);
            self.pt_out.append(&spill);
        }
        Ok(self.pt_out.data())
    }

    /// The streamed response-head parser (`sub_1004CDC8C`): byte 0 is the
    /// version (nonzero → -4 with the byte as sub-code), byte 1 the addon
    /// length, then that many addon bytes skip — state survives across
    /// chunks at +44/45/46.
    fn head_strip(&mut self, view: &[u8]) -> Result<Vec<u8>, u8> {
        let mut i = 0usize;
        loop {
            match self.rsp_state {
                0 => {
                    if i >= view.len() {
                        break;
                    }
                    self.rsp_ver = view[i];
                    self.rsp_state = 1;
                    i += 1;
                }
                1 => {
                    if i >= view.len() {
                        break;
                    }
                    self.rsp_left = view[i];
                    if self.rsp_ver != 0 {
                        return Err(self.rsp_ver);
                    }
                    self.rsp_state = 2;
                    i += 1;
                    if self.rsp_left == 0 {
                        self.flags |= F_NOT_VLESS;
                        break;
                    }
                }
                _ => {
                    let take = (self.rsp_left as usize).min(view.len() - i);
                    i += take;
                    self.rsp_left -= take as u8;
                    if self.rsp_left == 0 {
                        // +40 |= 0x200 — head done; parser idles.
                        self.flags |= F_NOT_VLESS;
                        break;
                    }
                }
            }
        }
        Ok(view[i..].to_vec())
    }

    /// `CD0DC` — the raw-read splice conditions: ssl drained (n/a in
    /// this arm), no pending engine plaintext, +88 empty; reached either
    /// via the retired/latched flag pair or `vision.is_direct_read`.
    fn cd0dc(&self) -> bool {
        let drained =
            self.enc.as_ref().map_or(true, |e| !e.has_pending()) && self.vision_in.is_empty();
        if self.flags & (F_VISION_GONE | F_DIR_RD) != 0 {
            return drained;
        }
        match self.vision.as_ref() {
            Some(v) => v.is_direct_read() && drained,
            None => false,
        }
    }

    /// `CECB8` — transport output still pending anywhere upstream.
    fn transport_pending(&self) -> bool {
        self.enc
            .as_ref()
            .map_or(false, |e| e.has_transport_pending())
    }

    /// `CFA4` — both direct latches set and every buffer empty → drop
    /// the enc engine (+16) and the ctx slot (+8, folded into the
    /// engine); the borrowed-ssl bit clears with it.
    fn maybe_free_stack(&mut self) {
        if self.flags & 0x60 != 0x60
            || self.in_pend.len != 0
            || self.pt_out.len != 0
            || !self.vision_in.is_empty()
            || self.ring.len != 0
            || !self.cd0dc()
            || self.transport_pending()
        {
            return;
        }
        self.enc = None;
        self.flags &= !0x80;
    }

    /// `CD064` — once both directions are direct and all buffers
    /// drained, the vision object is freed and bit 3 stands in for it.
    fn free_vision(&mut self) {
        if self.vision.is_none()
            || self.flags & 0x60 != 0x60
            || self.in_pend.len != 0
            || self.pt_out.len != 0
            || !self.vision_in.is_empty()
            || self.ring.len != 0
            || self.transport_pending()
        {
            return;
        }
        self.vision = None;
        self.flags |= F_VISION_GONE;
    }

    /// Read-side settle (`CCF1C` + `CFA4` + `CD064`).
    fn direct_read_settle(&mut self) {
        self.pt_out.free_if_empty();
        self.in_pend.free_if_empty();
        if self.vision_in.is_empty() {
            self.vision_in = Vec::new();
        }
        self.maybe_free_stack();
        self.free_vision();
    }

    /// Write-side settle (`CE2CC` + `CFA4` + `CD064`).
    fn direct_write_settle(&mut self) {
        if self.ring.len == 0 && !self.ring.b.is_empty() {
            self.ring.b = Vec::new();
            self.flags &= !F_RING_KIND;
        }
        self.maybe_free_stack();
        self.free_vision();
    }

    /// `VLESS_STREAM_is_direct_read` — the read splice is live once the
    /// latch is set or `CD0DC` holds; requires in_pend, pt_out and +88
    /// fully drained before settling.
    pub fn is_direct_read(&mut self) -> bool {
        if self.flags & F_DIR_RD == 0 {
            if self.in_pend.len != 0 || self.pt_out.len != 0 || !self.vision_in.is_empty() {
                return false;
            }
            if !self.cd0dc() {
                return false;
            }
            self.flags |= F_DIR_RD;
        } else if self.in_pend.len != 0 || self.pt_out.len != 0 || !self.vision_in.is_empty() {
            return false;
        }
        self.direct_read_settle();
        true
    }

    /// `VLESS_STREAM_is_direct_write` — the write splice needs an empty
    /// ring plus the vision direct-write latch (or the retired bit).
    pub fn is_direct_write(&mut self) -> bool {
        if self.flags & F_DIR_WR == 0 {
            if self.ring.len != 0 {
                return false;
            }
            let ok = self.flags & F_VISION_GONE != 0
                || self.vision.as_ref().map_or(false, |v| v.is_direct_write());
            if !ok {
                return false;
            }
            self.flags |= F_DIR_WR;
        } else if self.ring.len != 0 {
            return false;
        }
        self.direct_write_settle();
        true
    }

    /// `VLESS_STREAM_consume_plaintext` — advance +104 by `n`, then run
    /// reclaim (CBFD4 is called unconditionally by the binary here).
    pub fn consume_plaintext(&mut self, n: usize) {
        // a2 == 0 returns early in the binary — CBFD4 never runs.
        if n == 0 {
            return;
        }
        self.pt_out.advance(n);
        self.lazy_reclaim();
    }

    /// `VLESS_STREAM_get_ciphertext` — ring contents first (linearized),
    /// else in manual mode the engine's wbio zero-copy.
    pub fn get_ciphertext(&mut self) -> &[u8] {
        self.err = (0, 0);
        if self.ring.len > 0 {
            return self.ring.contiguous();
        }
        if self.manual_drain() {
            if let Some(e) = self.enc.as_mut() {
                if !e.wbio.is_empty() {
                    return &e.wbio;
                }
            }
        }
        &[]
    }

    /// `VLESS_STREAM_get_ciphertext_sg` — the scatter view. With ring
    /// bytes the wrap is returned as two segments (never linearized);
    /// otherwise the manual-drain arm degrades to the single
    /// `get_ciphertext` segment. `sg[0]` empty means no ciphertext.
    pub fn get_ciphertext_sg(&mut self) -> [&[u8]; 2] {
        if self.ring.len > 0 {
            self.ring.sg()
        } else if self.manual_drain() {
            if let Some(e) = self.enc.as_mut() {
                if !e.wbio.is_empty() {
                    return [&e.wbio, &[]];
                }
            }
            [&[], &[]]
        } else {
            [&[], &[]]
        }
    }

    /// `VLESS_STREAM_get_plaintext_sg` — a one-segment wrapper over
    /// `get_plaintext` (`n = 1` whenever plaintext exists).
    pub fn get_plaintext_sg(&mut self) -> Result<[&[u8]; 2], i64> {
        self.get_plaintext().map(|p| [p, &[][..]])
    }

    /// `VLESS_STREAM_consume_ciphertext` — ring advance, or drop from
    /// the wbio in manual mode.
    pub fn consume_ciphertext(&mut self, n: usize) {
        if n != 0 && self.ring.len > 0 {
            self.ring.advance(n);
            if self.ring.len == 0 {
                self.flags &= !F_RING_KIND;
            }
        } else if n != 0 && self.manual_drain() {
            if let Some(e) = self.enc.as_mut() {
                let n = n.min(e.wbio.len());
                e.wbio.drain(..n);
            }
        }
        self.lazy_reclaim();
    }

    /// `VLESS_STREAM_consume_buf(a3)` — drain by length: a3 != 0 →
    /// ciphertext, 0 → plaintext.
    pub fn consume_buf(&mut self, n: usize, ciphertext: bool) {
        if ciphertext {
            self.consume_ciphertext(n);
        } else {
            self.consume_plaintext(n);
        }
    }

    /// `has_pending` — plaintext queued inside the engine (+944 model).
    pub fn has_pending(&self) -> bool {
        self.enc
            .as_ref()
            .map(|e| !e.pt_q.is_empty())
            .unwrap_or(false)
    }

    /// The response-head version byte once read (+44).
    pub fn response_version(&self) -> Option<u8> {
        if self.rsp_state > 0 {
            Some(self.rsp_ver)
        } else {
            None
        }
    }

    /// `(+48, +52)` — error code and inner sub-code.
    pub fn error(&self) -> (i32, i32) {
        self.err
    }

    pub fn get_error_string(&self) -> &'static str {
        error_string(self.err.0 as i64)
    }

    /// `VLESS_STREAM_reclaim_memory(1)` — the aggressive arm: every
    /// drained buffer is freed outright (no capacity gate), and the
    /// ring free clears the manual-drain bit like the binary's
    /// `~0x4000` update. External memory-pressure callers use this.
    pub fn reclaim_memory(&mut self) {
        self.pt_out.free_if_empty();
        if self.vision_in.is_empty() {
            self.vision_in = Vec::new();
        }
        self.in_pend.free_if_empty();
        if self.ring.len == 0 {
            self.ring.free_if_empty();
            self.flags &= !F_RING_KIND;
        }
    }

    /// `sub_1004CBFD4` — the lazy reclaim invoked unconditionally from
    /// `write`, `write_handshake`, `consume_ciphertext`, and
    /// `consume_plaintext`. In compact mode every drained buffer goes;
    /// otherwise a buffer leaves only when it is empty *and* oversized
    /// (or the matching direct-latch/sink condition holds). The shared
    /// tail retires a fully-passthrough vision object and sets bit 4.
    fn lazy_reclaim(&mut self) {
        let compact = self.flags & F_COMPACT != 0;
        // v3: `+40 & 0x28` or `vision.is_direct_read` — lets the +80
        // scratch and +152 pend buffers leave early during the
        // read-side transition.
        let dir_rd =
            self.flags & 0x28 != 0 || self.vision.as_ref().map_or(false, |v| v.is_direct_read());
        // +104 pt_out: empty && (compact || cap > 0x1000)
        if compact || self.pt_out.b.len() > 0x1000 {
            self.pt_out.free_if_empty();
        }
        // +80 vision scratch: empty && (compact || v3 || cap >= 0x401)
        if self.vision_in.is_empty() && (compact || dir_rd || self.vision_in.capacity() >= 0x401) {
            self.vision_in = Vec::new();
        }
        // +152 in_pend: empty && (compact || v3 || cap > 0x1000)
        if compact || dir_rd || self.in_pend.b.len() > 0x1000 {
            self.in_pend.free_if_empty();
        }
        // +184 ring: empty && (compact || a1[8] sink || cap > 0x1000);
        // freeing clears the manual-drain flag.
        if self.ring.len == 0 && (compact || self.sink.is_some() || self.ring.b.len() > 0x1000) {
            self.ring.free_if_empty();
            self.flags &= !F_RING_KIND;
        }
        // LABEL_55 — both directions passthrough and every buffer
        // drained: retire the vision object, latch bit 4.
        if self.vision.as_ref().map_or(false, |v| {
            v.is_read_passthrough() && v.is_write_passthrough()
        }) && self.vision_in.is_empty()
            && self.pt_out.len == 0
            && self.ring.len == 0
            && !self.transport_pending()
        {
            self.vision = None;
            self.flags |= F_VISION_RETIRED;
        }
    }

    /// The stored handshake ticket (0-RTT cache source): (blob16, exp).
    pub fn cached_ticket(&self) -> Option<([u8; 16], u64)> {
        self.enc.as_ref().and_then(|e| e.ticket)
    }

    /// Attach a pre-built engine — the same wiring `set_enc_ctx`
    /// performs, but with the flight already fixed (tests drive the
    /// server side against the very flight the client emitted).
    pub fn attach_engine(&mut self, e: EncEngine) {
        self.enc = Some(e);
    }
}

// ------------------------------------------------------------------ tests

#[cfg(test)]
mod tests {
    use super::*;
    use crate::vless::request_head;
    use crate::vless_enc::session_tests::{b64_key, server_open_flight};
    use crate::vless_enc::{x25519_keypair, CtrMask, EncAead, EncSession};
    use crate::vmess::CMD_TCP;
    use std::sync::{Arc, Mutex};

    fn ctx_for(auth: &str, srv_pub: &[u8; 32]) -> EncCtx {
        EncCtx::parse(&format!(
            "mlkem768x25519plus.{}.1rtt.{}",
            auth,
            b64_key(srv_pub)
        ))
        .unwrap()
        .unwrap()
    }

    const UUID: [u8; 16] = [7u8; 16];

    /// A server-side EncSession mirror (same construction the enc tests
    /// use): write ctx = server blob, read ctx = client blob.
    fn server_session(
        sw: EncAead,
        sr: EncAead,
        keymat: [u8; 96],
        auth_random: bool,
        siv: [u8; 16],
        client_seed: [u8; 16],
    ) -> EncSession {
        EncSession {
            write_aead: sw,
            read_aead: Some(sr),
            keymat,
            aes_hardware: true,
            write_ctr: auth_random.then(|| CtrMask::new(&keymat, &siv)),
            read_ctr: auth_random.then(|| CtrMask::new(&keymat, &client_seed)),
            hdr: [0; 5],
            hdr_have: 0,
            expect: -1,
            ct: Vec::new(),
            pending: Vec::new(),
            seed_left: 0,
            seed: [0; 16],
            alert_once: false,
            done: false,
            tail_stage: 3,
            tail_ticket: None,
        }
    }

    /// End to end for the enc arm: flight out via get_ciphertext, server
    /// flight back via feed_network, vless head + body through the tunnel,
    /// response-head strip on the way in. Runs all three auth modes.
    fn stream_enc_roundtrip(auth: &str) {
        let (srv_pub, srv_priv) = x25519_keypair();
        let ctx = ctx_for(auth, &srv_pub);

        let flight = build_client_flight(&ctx, true, true).unwrap();
        let client_seed = flight.seed;
        let random = ctx.auth == crate::vless_enc::Auth::Random;
        let (swire, sw, sr, keymat, siv) = server_open_flight(&ctx, &flight, &[&srv_priv]);

        let mut st = VlessStream::new();
        st.set_vless_enable(true);
        st.set_direct_ciphertext(true);
        st.attach_engine(EncEngine::new(ctx.clone(), flight, true).unwrap());
        assert!(!st.is_enc_finished());
        assert_eq!(st.handshake(), 0, "engine wants the server flight");

        // Client flight went out through the wbio (manual drain).
        let flight_wire = st.get_ciphertext().to_vec();
        assert!(!flight_wire.is_empty());
        st.consume_ciphertext(flight_wire.len());
        assert!(st.get_ciphertext().is_empty());

        // Server flight in — engine finishes and the tail is consumed.
        assert_eq!(st.feed_network(&swire), swire.len() as i64);
        assert!(st.is_enc_finished());
        let (c1, _) = st.error();
        assert_eq!(c1, 0, "{}", st.get_error_string());

        // The VLESS head travels inside the tunnel: write_handshake →
        // ENC_write → wbio → get_ciphertext; the server decrypts it as
        // ordinary records.
        let head = request_head(&UUID, CMD_TCP, "example.com:443", 0).unwrap();
        let mut srv = server_session(sw, sr, keymat, random, siv, client_seed);
        assert_eq!(st.write_handshake(&head), head.len() as i64);
        let wire = st.get_ciphertext().to_vec();
        st.consume_ciphertext(wire.len());
        let got = srv.feed(&wire).unwrap();
        assert_eq!(got.concat(), head, "head rides inside the enc tunnel");

        // Body writes chunk the same way.
        assert_eq!(st.write(b"ping"), 4);
        let wire = st.get_ciphertext().to_vec();
        st.consume_ciphertext(wire.len());
        let got = srv.feed(&wire).unwrap();
        assert_eq!(got.concat(), b"ping");

        // Server replies: [vless rsp head][payload]; the stream strips
        // the 2-byte head and surfaces only the payload.
        let mut rsp = vec![0u8, 0u8]; // version 0, addons 0
        rsp.extend_from_slice(b"pong-data");
        let wire = srv.encode_write(&rsp).unwrap();
        assert_eq!(st.feed_network(&wire), wire.len() as i64);
        assert!(st.has_pending());
        let pt = st.get_plaintext().unwrap().to_vec();
        assert_eq!(pt, b"pong-data");
        st.consume_plaintext(pt.len());
        assert!(st.get_plaintext().unwrap().is_empty());
    }

    /// A nonzero response-version byte is the -4 error with the byte as
    /// the sub-code — checked once, on the first post-head plaintext
    /// (CDC8C latches F_NOT_VLESS when the head finishes).
    #[test]
    fn stream_rejects_bad_response_version() {
        let (srv_pub, srv_priv) = x25519_keypair();
        let ctx = ctx_for("native", &srv_pub);
        let flight = build_client_flight(&ctx, true, true).unwrap();
        let client_seed = flight.seed;
        let (swire, sw, sr, keymat, siv) = server_open_flight(&ctx, &flight, &[&srv_priv]);
        let mut st = VlessStream::new();
        st.set_vless_enable(true);
        st.set_direct_ciphertext(true);
        st.attach_engine(EncEngine::new(ctx.clone(), flight, true).unwrap());
        let fw = st.get_ciphertext().to_vec();
        st.consume_ciphertext(fw.len());
        assert_eq!(st.feed_network(&swire), swire.len() as i64);
        assert!(st.is_enc_finished());

        let mut srv = server_session(sw, sr, keymat, false, siv, client_seed);
        let wire = srv.encode_write(&[9u8, 0u8]).unwrap();
        assert_eq!(st.feed_network(&wire), wire.len() as i64);
        assert!(st.get_plaintext().is_err());
        assert_eq!(st.error(), (ERR_BAD_RSP as i32, 9));
    }

    /// Vision over enc: `enable_vision` after the flag setters, the
    /// VLESS head still plain-in-tunnel, the body vision-framed inside
    /// the tunnel; a server-side `Vision` unpads it, and a framed reply
    /// comes back through the stream's unpadding arm.
    #[test]
    fn stream_vision_over_enc_roundtrip() {
        let (srv_pub, srv_priv) = x25519_keypair();
        let ctx = ctx_for("native", &srv_pub);
        let flight = build_client_flight(&ctx, true, true).unwrap();
        let client_seed = flight.seed;
        let (swire, sw, sr, keymat, siv) = server_open_flight(&ctx, &flight, &[&srv_priv]);

        let mut st = VlessStream::new();
        st.set_client(true);
        st.set_enable_xtls(true);
        assert_eq!(st.enable_vision(UUID), 0);
        st.set_vless_enable(true);
        st.set_direct_ciphertext(true);
        st.attach_engine(EncEngine::new(ctx.clone(), flight, true).unwrap());
        // With vision attached `manual_drain` is off — the flight
        // reaches the ring via handshake's wbio flush (CC9F8).
        assert_eq!(st.handshake(), 0);
        let fw = st.get_ciphertext().to_vec();
        st.consume_ciphertext(fw.len());
        assert_eq!(st.feed_network(&swire), swire.len() as i64);
        assert!(st.is_enc_finished());

        let head = request_head(&UUID, CMD_TCP, "example.com:443", 0).unwrap();
        let mut srv = server_session(sw, sr, keymat, false, siv, client_seed);
        assert_eq!(st.write_handshake(&head), head.len() as i64);
        let wire = st.get_ciphertext().to_vec();
        st.consume_ciphertext(wire.len());
        assert_eq!(srv.feed(&wire).unwrap().concat(), head);

        // Body → vision frame → enc records.
        assert_eq!(st.write(b"vision-body"), 11);
        let wire = st.get_ciphertext().to_vec();
        st.consume_ciphertext(wire.len());
        let frames = srv.feed(&wire).unwrap().concat();

        let mut sv = Vision::new(UUID);
        sv.set_client(true);
        let mut out = Vec::new();
        let used = sv.unpad(&frames, &mut out, usize::MAX).unwrap();
        assert_eq!(used, frames.len());
        assert_eq!(out, b"vision-body");

        // Framed reply rides back through the stream's unpadding arm.
        let mut rsp_frame = Vec::new();
        sv.pad(b"pong-vision", &mut rsp_frame).unwrap();
        let mut rsp = vec![0u8, 0u8];
        rsp.extend_from_slice(&rsp_frame);
        let wire = srv.encode_write(&rsp).unwrap();
        assert_eq!(st.feed_network(&wire), wire.len() as i64);
        let pt = st.get_plaintext().unwrap().to_vec();
        assert_eq!(pt, b"pong-vision");
    }

    #[test]
    fn stream_enc_roundtrip_native() {
        stream_enc_roundtrip("native");
    }

    #[test]
    fn stream_enc_roundtrip_xorpub() {
        stream_enc_roundtrip("xorpub");
    }

    #[test]
    fn stream_enc_roundtrip_random() {
        stream_enc_roundtrip("random");
    }

    /// Ring (not manual) mode: no sink, no direct_ciphertext — output
    /// drains through the ring buffer with the same bytes.
    #[test]
    fn stream_ring_mode_basics() {
        let (srv_pub, srv_priv) = x25519_keypair();
        let ctx = ctx_for("native", &srv_pub);
        let flight = build_client_flight(&ctx, true, true).unwrap();
        let (swire, _sw, _sr, _km, _siv) = server_open_flight(&ctx, &flight, &[&srv_priv]);
        let mut st = VlessStream::new();
        st.set_vless_enable(true);
        st.attach_engine(EncEngine::new(ctx, flight, true).unwrap());
        // Not manual mode: handshake drains wbio → ring.
        assert_eq!(st.handshake(), 0);
        let flight_wire = st.get_ciphertext().to_vec();
        assert!(!flight_wire.is_empty());
        st.consume_ciphertext(flight_wire.len());
        assert_eq!(st.feed_network(&swire), swire.len() as i64);
        assert!(st.is_enc_finished());
    }

    /// The write callback (+64) pushes ciphertext as it is produced —
    /// the ring stays empty.
    #[test]
    fn stream_sink_callback_drains() {
        let (srv_pub, _p) = x25519_keypair();
        let ctx = ctx_for("native", &srv_pub);
        let flight = build_client_flight(&ctx, true, true).unwrap();
        let mut st = VlessStream::new();
        st.set_vless_enable(true);
        st.attach_engine(EncEngine::new(ctx, flight, true).unwrap());
        let acc = Arc::new(Mutex::new(Vec::new()));
        let acc2 = acc.clone();
        st.set_write_callback(move |buf, _kind| {
            acc2.lock().unwrap().extend_from_slice(buf);
            buf.len() as i64
        });
        st.handshake();
        assert!(st.get_ciphertext().is_empty());
        assert!(!acc.lock().unwrap().is_empty(), "sink saw the flight");
    }

    /// `get_ciphertext_sg` — the wrap comes out as two segments with no
    /// linearizing copy; `get_plaintext_sg` is the one-segment wrapper.
    #[test]
    fn stream_ciphertext_sg_exposes_the_wrap() {
        let mut st = VlessStream::new();
        // Grow the ring to its 4KiB grain, then drain into the middle
        // so the next push wraps the tail around the front.
        st.ring.push(&[0xAA; 3000]).unwrap();
        st.ring.advance(2000); // head=2000, len=1000, cap=4096
        st.ring.push(&[0xBB; 3000]).unwrap(); // wraps: no grow (4000<=4096)
        assert_eq!(st.ring.len, 4000);

        let sg = st.get_ciphertext_sg();
        assert_eq!(sg[0].len(), 2096, "head..cap segment");
        assert_eq!(sg[1].len(), 1904, "wrapped tail segment");
        let mut flat = sg[0].to_vec();
        flat.extend_from_slice(sg[1]);
        assert!(flat[..1000].iter().all(|&b| b == 0xAA));
        assert!(flat[1000..].iter().all(|&b| b == 0xBB));

        // A non-wrapped ring is one segment.
        st.consume_ciphertext(4000);
        st.ring.push(&[0xCC; 64]).unwrap();
        let sg = st.get_ciphertext_sg();
        assert_eq!(sg[0].len(), 64);
        assert!(sg[1].is_empty());
        assert!(sg[0].iter().all(|&b| b == 0xCC));
        st.consume_ciphertext(64);
        assert!(st.get_ciphertext_sg()[0].is_empty());
    }

    /// `get_plaintext_sg` mirrors `get_plaintext` as a 1-element sg.
    #[test]
    fn stream_plaintext_sg_is_one_segment() {
        let (srv_pub, srv_priv) = x25519_keypair();
        let ctx = ctx_for("native", &srv_pub);
        let flight = build_client_flight(&ctx, true, true).unwrap();
        let client_seed = flight.seed;
        let (swire, sw, sr, km, siv) = server_open_flight(&ctx, &flight, &[&srv_priv]);
        let mut st = VlessStream::new();
        st.set_vless_enable(true);
        st.attach_engine(EncEngine::new(ctx, flight, true).unwrap());
        st.handshake();
        let fw = st.get_ciphertext().to_vec();
        st.consume_ciphertext(fw.len());
        st.feed_network(&swire);
        // Server → client plaintext through the session mirror. The
        // response head is `[ver=0][addons_len=0]` + body.
        let mut srv = server_session(sw, sr, km, false, siv, client_seed);
        let wire = srv.encode_write(&[0, 0, b'p', b'o', b'n', b'g']).unwrap();
        assert_eq!(st.feed_network(&wire), wire.len() as i64);
        let sg = st.get_plaintext_sg().unwrap();
        assert!(!sg[0].is_empty() && sg[1].is_empty());
        assert_eq!(sg[0], b"pong");
    }
}
