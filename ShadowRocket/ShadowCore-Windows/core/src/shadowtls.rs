//! `GCDShadowTLSParser` — the `plugin=shadow-tls` record transform (v2/v3).
//!
//! Binary contract (`-[GCDShadowTLSParser *]` 0x1002353xx–0x1002366xx,
//! `-[GCDAsyncSocket ssl_shadowtls_handshake]` 0x100220930,
//! `-[DLWConfigReader parseProxyWithName:value:]` 0x100108614):
//!
//! - Config: `shadow-tls-password` selects `plugin=shadow-tls`; `pluginParam`
//!   is `{version: shadow-tls-version|"2", host: shadow-tls-sni|"",
//!   password: …}`. The mimic handshake's peer comes from
//!   `pluginTLSPeerWithAllowInsecure:` — `pluginParam.peer` first, then
//!   `pluginParam.host`, and `pluginParam.allowInsecure` is a separate flag
//!   scoped to the plugin TLS session.
//! - The socket performs a real client TLS handshake to the mimic host with
//!   the parser interposed on the record stream (`config|=0x100`); after the
//!   handshake the TLS session is camouflage — all application bytes ride
//!   forged `[0x17 03 03]` records through the parser (`handshake` →
//!   `handshake_state=2`).
//! - v3 (`initWithSocket:… version:3`): a SHA256 mask stream and two chained
//!   HMAC-SHA1 transcripts are derived when the ServerHello record arrives
//!   (`handshake3`): `rx = HMAC(pw)||server_random` (pre-switch verify,
//!   bodies only), `tx = HMAC(pw)||server_random||"C"` (client writes,
//!   body+tag), `pad = SHA256(pw||server_random)` repeated mod 32. `read3`
//!   requires TLS 1.3 (`data[10]&1` set by `supportsTLS13` or a verified
//!   frame); a failed verify emits `sendTLSAlert` (`0x1A131315` little-end-
//!   ian + 27 random bytes) and resets the connection.
//! - v3 inbound frames during the handshake are `[hdr5][tag4][XOR(body)]`
//!   (the record's own length covers tag+body); verify is
//!   `trunc4(rx(XORbody)) == tag` — the tag is NOT fed back pre-switch —
//!   then the body is un-XORed and the record is fed to the TLS session
//!   with its length rewritten to `len-4`.
//! - After the switch the server tags every frame under a second context
//!   re-seeded as `HMAC(pw)||server_random||"S"`, chaining body then tag
//!   (`verifyApplicationData(1)`). The first post-hello frame that does NOT
//!   verify under the pre-switch context closes the filter window
//!   (`data[10] &= ~4`) and is itself verified under `"S"`.
//! - v3 outbound data frames are `[17 03 03 len+4][tag4][payload]` with
//!   `tag = trunc4(tx(payload))`, then `tx` fed the tag; payload chunks are
//!   capped at 0x4000.
//! - v3 ClientHello gets a forged session id (`generateSessionId`):
//!   `sid = rand28 || trunc4(HMAC(pw, hello[0..39] || rand28 || 0000 ||
//!   hello[71..]))` — the HMAC input reads the hello with the sid slot
//!   equal to `rand28||0000`.
//! - v2: `var1 = HMAC(pw)` fed every byte the server sends during the
//!   handshake (`parse:length:inRead:`, `version==2 && state!=2` arm), and
//!   the first data write is `[17 03 03 n+8][trunc8(hmac)][payload]`;
//!   subsequent writes are `[17 03 03 n][payload]`. Reads strip 5-byte
//!   record headers.
//! - In either version, once a ChangeCipherSpec record is seen in the
//!   client's outbound stream (`parse` sees type 20 at state 0), that
//!   record and every following handshake-phase write are swallowed
//!   (`ssl_record.mac[18]=6`), and a literal `[14 03 03 00 01 01]` record
//!   is replayed ahead of the first data write (`unk_1005C94B8`).

use crate::io_util::Stream;
use hmac::{Hmac, Mac};
use sha1::Sha1;
use sha2::{Digest, Sha256};
use std::collections::VecDeque;
use std::io::{self, Read, Write};

type HmacSha1 = Hmac<Sha1>;

/// `hmac_sha1_init` — key the context with the password (`hmac 0.13` puts
/// `new_from_slice` on `KeyInit`).
fn hmac_keyed(pw: &[u8]) -> HmacSha1 {
    use hmac::KeyInit;
    <HmacSha1 as KeyInit>::new_from_slice(pw).expect("hmac accepts any key length")
}

const HANDSHAKE: u8 = 22;
const APPDATA: u8 = 23;
const CCS: u8 = 20;

/// `[unk_1005C94B8]` — the literal ChangeCipherSpec record replayed ahead of
/// the first data write once the client's own CCS record was swallowed.
const CCS_RECORD: [u8; 6] = [0x14, 0x03, 0x03, 0x00, 0x01, 0x01];

/// `sendTLSAlert`'s fixed prefix — `__buf = 437457685` (`0x1A131315`) stored
/// little-endian, then 27 random bytes.
const ALERT_PREFIX: [u8; 4] = [0x15, 0x13, 0x13, 0x1A];

/// `pluginParam` for `plugin=shadow-tls` — the mimic-side handshake and the
/// parser's own parameters.
#[derive(Clone, Debug)]
pub struct ShadowTlsCfg {
    /// `pluginParam.version` — `2` or `3` (`shadow-tls-version`, default 2).
    pub version: u8,
    /// `pluginTLSPeerWithAllowInsecure:` result — `pluginParam.peer` first,
    /// then `pluginParam.host` (`shadow-tls-sni`).
    pub peer: String,
    /// `pluginParam.password` (`shadow-tls-password`).
    pub password: String,
    /// `pluginParam.allowInsecure` — scoped to the mimic handshake.
    pub allow_insecure: bool,
    /// `GCDAsyncSocketShadowTLSALPNProtocols` — the mimic handshake's ALPN
    /// list when the caller supplied one.
    pub alpn: Vec<Vec<u8>>,
}

/// Non-destructive `hmac_sha1_sum` — clone the context, finalize, truncate.
fn hmac_sum(h: &HmacSha1, n: usize) -> [u8; 8] {
    let mut tag = [0u8; 8];
    tag[..n].copy_from_slice(&h.clone().finalize().into_bytes()[..n]);
    tag
}

#[derive(Clone, Copy, PartialEq)]
enum Phase {
    /// `handshake_state != 2` — records pass through with interception.
    Handshake,
    /// `handshake_state == 2` — the framed data plane.
    Data,
}

/// The `Read`/`Write` record transform. Wrap the TCP stream, run a rustls
/// client handshake over it to the mimic peer, then call `data_phase()`
/// once the TLS session reports complete — the mimic session is
/// camouflage; application bytes framed by this wrapper are the payload.
pub struct ShadowTlsStream<S> {
    io: S,
    v3: bool,
    pw: Vec<u8>,
    phase: Phase,

    // ---- inbound ----
    /// Current record's header bytes: 5 in handshake/v2-data, 9 in v3-data
    /// (the 4 tag bytes sit in `hdr[5..9]` — `readFrame`'s `v11 = 9`).
    hdr: [u8; 9],
    hdr_have: usize,
    /// Body accumulator for the record currently being read.
    body: Vec<u8>,
    body_have: usize,
    body_need: usize,
    /// Bytes owed to the caller — records during the handshake, verified
    /// payload in the data plane.
    out: Vec<u8>,
    out_off: usize,

    /// `var1` — `HMAC(pw)||server_random` while the filter window is open
    /// (bodies only, `verifyApplicationData(0)`), re-seeded to
    /// `HMAC(pw)||server_random||"S"` on the first non-match (body+tag,
    /// `verifyApplicationData(1)`).
    rx: Option<HmacSha1>,
    srand: [u8; 32],
    has_srand: bool,
    /// The pre-switch filter window (`data[10] & 4`): frames verified under
    /// the srand context are consumed; a non-match closes the window.
    filtering: bool,
    /// `data[10] & 1` — TLS 1.3 confirmed or a tagged frame verified.
    tls13: bool,
    /// `SHA256(pw||server_random)` mask for pre-switch frames.
    xor_pad: Option<[u8; 32]>,

    /// `var2` — `HMAC(pw)||server_random||"C"`, chained body+tag per frame.
    tx: Option<HmacSha1>,
    /// v2 server transcript — `HMAC(pw)` fed every inbound byte while the
    /// handshake lasts; the first data write carries its 8-byte prefix.
    rx_v2: Option<HmacSha1>,
    hmac_sent: bool,

    // ---- outbound ----
    /// Fully formed wire bytes owed to the socket (`pending_write`).
    wq: VecDeque<u8>,
    /// Handshake-phase outbound accumulator — records are inspected whole.
    wrec: Vec<u8>,
    /// The client's CCS record was swallowed (`ssl_record.mac[18]`); replay
    /// a literal one ahead of the first data frame.
    ccs_pending: bool,
    /// ClientHello already rewritten.
    sid_done: bool,
    /// Data-phase input not yet framed (`pending_parse`).
    wpend: Vec<u8>,
    wpend_off: usize,
}

impl<S: Read + Write> ShadowTlsStream<S> {
    pub fn new(io: S, cfg: &ShadowTlsCfg) -> Self {
        ShadowTlsStream {
            io,
            v3: cfg.version == 3,
            pw: cfg.password.as_bytes().to_vec(),
            phase: Phase::Handshake,
            hdr: [0u8; 9],
            hdr_have: 0,
            body: Vec::new(),
            body_have: 0,
            body_need: 0,
            out: Vec::new(),
            out_off: 0,
            rx: None,
            srand: [0u8; 32],
            has_srand: false,
            filtering: false,
            tls13: false,
            xor_pad: None,
            tx: None,
            rx_v2: if cfg.version == 3 {
                None
            } else {
                Some(hmac_keyed(cfg.password.as_bytes()))
            },
            hmac_sent: false,
            wq: VecDeque::new(),
            wrec: Vec::new(),
            ccs_pending: false,
            sid_done: false,
            wpend: Vec::new(),
            wpend_off: 0,
        }
    }

    /// `handshake` — the socket's TLS handshake reported complete; switch to
    /// the framed data plane.
    pub fn data_phase(&mut self) {
        self.phase = Phase::Data;
        self.hdr_have = 0;
        self.body_have = 0;
        self.body_need = 0;
    }

    pub fn get_ref(&self) -> &S {
        &self.io
    }
    pub fn get_mut(&mut self) -> &mut S {
        &mut self.io
    }
    pub fn into_inner(self) -> S {
        self.io
    }

    fn hmac_keyed(&self) -> HmacSha1 {
        hmac_keyed(&self.pw)
    }

    /// Header bytes the current record needs: 9 once v3 data frames carry
    /// an inline tag, 5 otherwise (`readFrame`'s `v11` switch).
    fn hdr_need(&self) -> usize {
        if self.v3 && self.phase == Phase::Data {
            9
        } else {
            5
        }
    }

    // ------------------------------------------------------------------
    // inbound record framing
    // ------------------------------------------------------------------

    /// Pull bytes until the header and body are buffered. Returns false on
    /// WouldBlock mid-record.
    fn fill_record(&mut self) -> io::Result<bool> {
        let need = self.hdr_need();
        while self.hdr_have < need {
            match self.io.read(&mut self.hdr[self.hdr_have..need]) {
                Ok(0) => return Err(eof()),
                Ok(n) => self.hdr_have += n,
                Err(ref e) if e.kind() == io::ErrorKind::Interrupted => continue,
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => return Ok(false),
                Err(e) => return Err(e),
            }
        }
        if self.body_need == 0 && self.body_have == 0 {
            // The wire length covers the tag bytes too when they were read
            // as part of the header — the body is `len - (need - 5)`.
            let len = usize::from(u16::from_be_bytes([self.hdr[3], self.hdr[4]]));
            self.body_need = len.saturating_sub(need - 5);
            self.body = vec![0u8; self.body_need];
        }
        while self.body_have < self.body_need {
            match self.io.read(&mut self.body[self.body_have..self.body_need]) {
                Ok(0) => return Err(eof()),
                Ok(n) => self.body_have += n,
                Err(ref e) if e.kind() == io::ErrorKind::Interrupted => continue,
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => return Ok(false),
                Err(e) => return Err(e),
            }
        }
        Ok(true)
    }

    fn reset_frame(&mut self) {
        self.hdr_have = 0;
        self.body_have = 0;
        self.body_need = 0;
    }

    // ------------------------------------------------------------------
    // handshake-phase inbound (`handshake3`)
    // ------------------------------------------------------------------

    /// `handshake3`'s ServerHello arm: `body[6..38]` is the server random;
    /// seeds `rx`/`tx`, the XOR pad, and the TLS 1.3 flag. One-shot like
    /// sing-shadowtls (`readHMAC == nil`): a TLS 1.3 HelloRetryRequest is
    /// also a `serverHello` record and must not re-seed.
    fn server_hello(&mut self) {
        if self.has_srand || self.body.len() < 0x27 || self.body[0] != 2 {
            return;
        }
        self.srand.copy_from_slice(&self.body[6..38]);
        self.has_srand = true;
        self.filtering = true;

        let mut rx = self.hmac_keyed();
        rx.update(&self.srand);
        self.rx = Some(rx);

        let mut c = Sha256::new();
        c.update(&self.pw);
        c.update(&self.srand);
        self.xor_pad = Some(c.finalize().into());

        if supports_tls13(&self.body) {
            self.tls13 = true;
            let mut tx = self.hmac_keyed();
            tx.update(&self.srand);
            tx.update(b"C");
            self.tx = Some(tx);
        }
    }

    /// `handshake3`'s appdata arm — verify `trunc4(rx(body[4..])) == body[..4]`,
    /// then un-XOR the body and rewrite the record length to `len-4`.
    fn verify_and_decode(&mut self) -> bool {
        if !self.filtering || self.body.len() < 5 {
            return false;
        }
        let rx = match self.rx.as_mut() {
            Some(r) => r,
            None => return false,
        };
        rx.update(&self.body[4..]);
        if hmac_sum(rx, 4)[..4] != self.body[..4] {
            if std::env::var_os("SC_STLS_TRACE").is_some() {
                eprintln!(
                    "stls: tag mismatch, hdr={:02x?} body[0..16]={:02x?}",
                    &self.hdr[..5],
                    &self.body[..self.body.len().min(16)]
                );
            }
            return false;
        }
        let pad = match self.xor_pad {
            Some(p) => p,
            None => return false,
        };
        for i in 4..self.body.len() {
            self.body[i] ^= pad[(i - 4) & 0x1F];
        }
        if std::env::var_os("SC_STLS_TRACE").is_some() {
            eprintln!(
                "stls: decoded {}B srand={:02x?} pad0={:02x?} body0={:02x?}",
                self.body.len(),
                &self.srand[..4],
                &pad[..4],
                &self.body[4..self.body.len().min(12)]
            );
        }
        self.body.drain(..4);
        let l = (self.body.len() as u16).to_be_bytes();
        self.hdr[3] = l[0];
        self.hdr[4] = l[1];
        // `data[10] |= 1` — a tagged frame proved the server.
        self.tls13 = true;
        true
    }

    /// One handshake-phase record → bytes owed to the TLS session.
    fn pump_handshake(&mut self) -> io::Result<bool> {
        if !self.fill_record()? {
            return Ok(false);
        }
        if std::env::var_os("SC_STLS_TRACE").is_some() {
            eprintln!(
                "stls: hs frame type={:#04x} len={} body0={:#04x}",
                self.hdr[0],
                self.body_need,
                self.body.first().copied().unwrap_or(0)
            );
        }
        match self.hdr[0] {
            HANDSHAKE => {
                if self.v3 {
                    self.server_hello();
                }
                self.emit_frame();
            }
            APPDATA if self.v3 => {
                // `data[10] &= ~1` happens on every handshake-phase appdata
                // frame; a successful tagged-frame verify sets it again.
                self.tls13 = false;
                self.verify_and_decode();
                self.emit_frame();
            }
            _ => self.emit_frame(),
        }
        self.reset_frame();
        Ok(true)
    }

    /// v3 handshake tail — consume server records until one masked appdata
    /// frame verifies. The mimic flight's plaintext is camouflage only and
    /// is never delivered upward: rustls cannot complete this handshake
    /// anyway because `forge_hello` rewrote the ClientHello's session id
    /// *on the wire*, after rustls already hashed it into the handshake
    /// transcript (PacketTunnel's `generateSessionId:` is an OpenSSL
    /// hello-construction callback — the forged sid lands inside the
    /// hashed bytes; rustls has no such hook). The v3 switch does not need
    /// the mimic handshake to finish: the server only requires the forged
    /// sid plus a correctly chained tagged frame.
    fn wait_authorized(&mut self) -> io::Result<()> {
        loop {
            if !self.fill_record()? {
                return Err(io::Error::from(io::ErrorKind::WouldBlock));
            }
            if std::env::var_os("SC_STLS_TRACE").is_some() {
                eprintln!(
                    "stls: auth frame type={:#04x} len={} body0={:#04x}",
                    self.hdr[0],
                    self.body_need,
                    self.body.first().copied().unwrap_or(0)
                );
            }
            match self.hdr[0] {
                HANDSHAKE => self.server_hello(),
                CCS => {}
                APPDATA => {
                    if self.verify_and_decode() {
                        self.reset_frame();
                        return Ok(());
                    }
                    self.reset_frame();
                    // An unmasked/failed-verify flight means the server
                    // fell back (bad password, non-v3 peer) — reset like
                    // the binary's `sendTLSAlert` path.
                    return Err(self.alert_and_reset());
                }
                _ => {
                    self.reset_frame();
                    return Err(io::Error::from(io::ErrorKind::ConnectionReset));
                }
            }
            self.reset_frame();
        }
    }

    /// Forward the buffered record to the caller; v2 also feeds the
    /// challenge transcript with every inbound byte (`parse` inRead arm).
    fn emit_frame(&mut self) {
        if let Some(h) = self.rx_v2.as_mut() {
            h.update(&self.hdr[..5]);
            h.update(&self.body);
        }
        self.out.extend_from_slice(&self.hdr[..5]);
        self.out.extend_from_slice(&self.body);
    }

    // ------------------------------------------------------------------
    // data-phase inbound (`read3` / v2 `parse` stripping)
    // ------------------------------------------------------------------

    /// `sendTLSAlert` + `ECONNRESET` — write the fake alert then fail the
    /// read like the binary's `*__error() = 54; return -1`.
    fn alert_and_reset(&mut self) -> io::Error {
        let mut buf = Vec::with_capacity(0x1F);
        buf.extend_from_slice(&ALERT_PREFIX);
        let mut rnd = [0u8; 27];
        let _ = getrandom::fill(&mut rnd);
        buf.extend_from_slice(&rnd);
        let _ = self.io.write_all(&buf);
        let _ = self.io.flush();
        io::Error::from(io::ErrorKind::ConnectionReset)
    }

    /// `read3` — verify one data frame and queue its payload. Returns false
    /// on WouldBlock mid-frame.
    fn pump_data3(&mut self) -> io::Result<bool> {
        if !self.tls13 {
            // `data[10] & 1` never got set — a TLS 1.2 mimic cannot be a v3
            // peer; the binary hard-resets here (errno 54).
            return Err(io::Error::from(io::ErrorKind::ConnectionReset));
        }
        if !self.fill_record()? {
            return Ok(false);
        }
        if self.filtering {
            let rx = self.rx.as_mut().expect("srand ctx");
            rx.update(&self.body);
            if hmac_sum(rx, 4)[..4] == self.hdr[5..9] {
                // Verified under the pre-switch context — a leftover
                // handshake-phase frame; consume it and keep filtering
                // (`data[10]|0x40` loop).
                self.reset_frame();
                return Ok(true);
            }
            // First non-match — the window closes for good and `var1` is
            // re-seeded as `HMAC(pw)||srand||"S"`.
            self.filtering = false;
            let mut rx = self.hmac_keyed();
            rx.update(&self.srand);
            rx.update(b"S");
            self.rx = Some(rx);
        }
        let body = std::mem::take(&mut self.body);
        let rx = self.rx.as_mut().expect("S ctx");
        rx.update(&body);
        let tag = hmac_sum(rx, 4);
        if tag[..4] != self.hdr[5..9] {
            self.body = body;
            return Err(self.alert_and_reset());
        }
        rx.update(&self.hdr[5..9]);
        self.out.extend_from_slice(&body);
        self.reset_frame();
        Ok(true)
    }

    /// v2 data read — `[hdr5][payload]` records; strip the header.
    fn pump_data2(&mut self) -> io::Result<bool> {
        if !self.fill_record()? {
            return Ok(false);
        }
        let body = std::mem::take(&mut self.body);
        self.out.extend_from_slice(&body);
        self.reset_frame();
        Ok(true)
    }

    // ------------------------------------------------------------------
    // outbound
    // ------------------------------------------------------------------

    /// Handshake-phase write: buffer until a whole record sits in `wrec`,
    /// forge the session id on the first ClientHello, swallow the CCS
    /// flight, forward everything else raw.
    fn write_handshake(&mut self, buf: &[u8]) -> io::Result<usize> {
        self.wrec.extend_from_slice(buf);
        while self.wrec.len() >= 5 {
            let len = usize::from(u16::from_be_bytes([self.wrec[3], self.wrec[4]]));
            if self.wrec.len() < 5 + len {
                break;
            }
            let mut rec: Vec<u8> = self.wrec.drain(..5 + len).collect();
            if rec[0] == HANDSHAKE && !self.sid_done && self.v3 && rec.len() > 5 && rec[5] == 1 {
                self.sid_done = true;
                if std::env::var_os("SC_STLS_TRACE").is_some() {
                    let sid_len = rec.get(5 + 38).copied().unwrap_or(255);
                    eprintln!("stls: clienthello sid_len={sid_len} rec_len={}", rec.len());
                }
                rec = self.forge_hello(rec);
            }
            if rec[0] == CCS {
                // `ssl_record.mac[18] = 6` — swallow this record and every
                // following handshake-phase write; a literal CCS record is
                // replayed before the first data frame.
                self.ccs_pending = true;
                continue;
            }
            if self.ccs_pending {
                continue; // swallowed
            }
            self.wq.extend(rec);
        }
        self.flush_wq()?;
        Ok(buf.len())
    }

    /// `generateSessionId:hello:length:` — OpenSSL's TLS 1.3 ClientHello
    /// callback; it overwrites the existing 32-byte session-id slot in
    /// place (`*(a4+39) = __buf; *(a4+55) = v16`), so the record length is
    /// unchanged. The tag is `trunc4(HMAC(pw, hello[0..39] || rand28 ||
    /// 0000 || hello[71..]))` over the original hello bytes. A hello
    /// without a 32-byte sid passes through — the binary's callback only
    /// exists because TLS 1.3 compat mode always carries one.
    fn forge_hello(&mut self, mut rec: Vec<u8>) -> Vec<u8> {
        if rec.len() < 5 + 71 || rec[5 + 38] != 32 {
            return rec;
        }
        let body = &mut rec[5..];
        let mut rand28 = [0u8; 28];
        let _ = getrandom::fill(&mut rand28);
        let mut h = self.hmac_keyed();
        h.update(&body[..39]);
        h.update(&rand28);
        h.update(&[0u8; 4]);
        h.update(&body[71..]);
        let tag = h.finalize().into_bytes();
        body[39..67].copy_from_slice(&rand28);
        body[67..71].copy_from_slice(&tag[..4]);
        rec
    }

    /// Data-phase write — `write:buffer:length:` with `handshake_state == 2`.
    fn write_data(&mut self, buf: &[u8]) -> io::Result<usize> {
        self.wpend.extend_from_slice(buf);
        while self.wpend_off < self.wpend.len() {
            let n = (self.wpend.len() - self.wpend_off).min(0x4000);
            let chunk: Vec<u8> = self.wpend[self.wpend_off..self.wpend_off + n].to_vec();
            self.wpend_off += n;
            if self.ccs_pending {
                self.ccs_pending = false;
                self.wq.extend(CCS_RECORD);
            }
            if self.v3 {
                let tx = match self.tx.as_mut() {
                    Some(t) => t,
                    // TLS 1.2 left `var2` uninitialised in the binary — v3
                    // is only valid against TLS 1.3 anyway.
                    None => return Err(io::Error::from(io::ErrorKind::ConnectionReset)),
                };
                tx.update(&chunk);
                let tag = hmac_sum(tx, 4);
                tx.update(&tag[..4]);
                self.wq.extend([APPDATA, 0x03, 0x03]);
                self.wq.extend(((n + 4) as u16).to_be_bytes());
                self.wq.extend(&tag[..4]);
                self.wq.extend(&chunk);
            } else if self.hmac_sent {
                self.wq.extend([APPDATA, 0x03, 0x03]);
                self.wq.extend((n as u16).to_be_bytes());
                self.wq.extend(&chunk);
            } else {
                // First v2 data write: `[hdr][hmac8][payload]` — the hmac
                // answers the server-bytes transcript challenge.
                let rx = self.rx_v2.as_mut().expect("v2 transcript");
                let tag = hmac_sum(rx, 8);
                self.wq.extend([APPDATA, 0x03, 0x03]);
                self.wq.extend(((n + 8) as u16).to_be_bytes());
                self.wq.extend(&tag);
                self.wq.extend(&chunk);
                self.hmac_sent = true;
            }
        }
        self.wpend.clear();
        self.wpend_off = 0;
        self.flush_wq()?;
        Ok(buf.len())
    }

    /// Push queued wire bytes out; partial writes stay queued so a later
    /// call resumes where it stopped (`pending_write`).
    fn flush_wq(&mut self) -> io::Result<()> {
        while !self.wq.is_empty() {
            match self.io.write(self.wq.make_contiguous()) {
                Ok(0) => return Err(io::Error::from(io::ErrorKind::WriteZero)),
                Ok(n) => {
                    self.wq.drain(..n);
                }
                Err(ref e) if e.kind() == io::ErrorKind::Interrupted => continue,
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => return Ok(()),
                Err(e) => return Err(e),
            }
        }
        Ok(())
    }
}

fn eof() -> io::Error {
    io::Error::from(io::ErrorKind::UnexpectedEof)
}

impl<S: Read + Write> Read for ShadowTlsStream<S> {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        loop {
            if self.out_off < self.out.len() {
                let n = (self.out.len() - self.out_off).min(buf.len());
                buf[..n].copy_from_slice(&self.out[self.out_off..self.out_off + n]);
                self.out_off += n;
                if self.out_off == self.out.len() {
                    self.out.clear();
                    self.out_off = 0;
                }
                return Ok(n);
            }
            let progressed = match self.phase {
                Phase::Handshake => self.pump_handshake()?,
                Phase::Data if self.v3 => self.pump_data3()?,
                Phase::Data => self.pump_data2()?,
            };
            if !progressed {
                return Err(io::Error::from(io::ErrorKind::WouldBlock));
            }
        }
    }
}

impl<S: Read + Write> Write for ShadowTlsStream<S> {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        match self.phase {
            Phase::Handshake => self.write_handshake(buf),
            Phase::Data => self.write_data(buf),
        }
    }

    fn flush(&mut self) -> io::Result<()> {
        self.flush_wq()?;
        self.io.flush()
    }
}

/// `Stream` adapter — the parser session lives behind one lock so `dup`
/// produces a second handle the same way `TlsStream` shares its session;
/// `shareable_across_threads` stays false (`poll_pipe` is the only driver
/// that may interleave the directions).
pub struct StlsBox<S> {
    inner: std::sync::Arc<std::sync::Mutex<ShadowTlsStream<S>>>,
}

impl<S> StlsBox<S> {
    pub fn new(s: ShadowTlsStream<S>) -> Self {
        StlsBox {
            inner: std::sync::Arc::new(std::sync::Mutex::new(s)),
        }
    }
}

impl<S: Read + Write> Read for StlsBox<S> {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        self.inner.lock().expect("stls session").read(buf)
    }
}
impl<S: Read + Write> Write for StlsBox<S> {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        self.inner.lock().expect("stls session").write(buf)
    }
    fn flush(&mut self) -> io::Result<()> {
        self.inner.lock().expect("stls session").flush()
    }
}
impl<S: Stream + 'static> Stream for StlsBox<S> {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(StlsBox {
            inner: std::sync::Arc::clone(&self.inner),
        }))
    }
    fn shutdown_write(&self) -> io::Result<()> {
        self.inner.lock().expect("stls session").io.shutdown_write()
    }
    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.inner
            .lock()
            .expect("stls session")
            .io
            .set_nonblocking(on)
    }
    fn shareable_across_threads(&self) -> bool {
        false
    }
    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        let s = self.inner.lock().expect("stls session");
        s.io.poll_events(readable, writable || !s.wq.is_empty())
    }

    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> io::Result<()> {
        let s = self.inner.lock().expect("stls session");
        s.io.poll_stream_set(out, readable, writable || !s.wq.is_empty())
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.inner.lock().expect("stls session").io.poll_socket()
    }
    fn wants_write(&self) -> bool {
        !self.inner.lock().expect("stls session").wq.is_empty()
    }
    fn set_read_timeout(&self, d: Option<std::time::Duration>) -> io::Result<()> {
        self.inner
            .lock()
            .expect("stls session")
            .io
            .set_read_timeout(d)
    }
}

/// `ssl_shadowtls_handshake` — run the real client TLS handshake to the
/// mimic `cfg.peer` over the parser-wrapped socket, then switch the parser
/// to the data plane. The returned stream is what the backend speaks on;
/// the mimic session is camouflage only (`maybeStartTLS` arms a second,
/// inner TLS session when the backend type is TLS-bearing — the caller
/// performs that with its own `connect_over*`).
pub fn connect(
    sock: std::net::TcpStream,
    cfg: &ShadowTlsCfg,
) -> io::Result<StlsBox<crate::io_util::TcpStreamBox>> {
    use crate::io_util::TcpStreamBox;
    use rustls::{ClientConfig, ClientConnection, StreamOwned};
    use std::sync::Arc;

    let mut stls = ShadowTlsStream::new(TcpStreamBox::new(sock), cfg);
    if cfg.peer.is_empty() {
        // `pluginTLSPeerWithAllowInsecure:` yields an empty peer only when
        // neither `peer` nor `host` was configured — shadow-tls cannot
        // mimic anything then.
        return Err(io::Error::new(
            io::ErrorKind::InvalidInput,
            "shadow-tls requires a mimic peer (shadow-tls-sni)",
        ));
    }
    let peer = cfg.peer.as_str();
    let (name, name_off) = crate::tls::resolve_peer_name(peer, peer);
    let mut config = if cfg.allow_insecure {
        crate::tls::insecure_config()
    } else {
        let builder = ClientConfig::builder();
        let mut c = if name_off {
            let inner =
                rustls::client::WebPkiServerVerifier::builder(Arc::new(crate::tls::public_roots()))
                    .build()
                    .map_err(|e| io::Error::new(io::ErrorKind::InvalidData, e.to_string()))?;
            builder
                .dangerous()
                .with_custom_certificate_verifier(Arc::new(crate::tls::NameOffVerify(inner)))
                .with_no_client_auth()
        } else {
            builder
                .with_root_certificates(crate::tls::public_roots())
                .with_no_client_auth()
        };
        // `GCDAsyncSocketUseSessionReused` — the mimic session reuses
        // tickets like every other TLS session.
        c.resumption = rustls::client::Resumption::store(crate::tls::shared_session_cache());
        c
    };
    config.alpn_protocols = cfg.alpn.clone();
    let name = rustls::pki_types::ServerName::try_from(name.to_string()).map_err(|e| {
        io::Error::new(
            io::ErrorKind::InvalidInput,
            format!("bad peer {peer:?}: {e}"),
        )
    })?;
    let mut conn = ClientConnection::new(Arc::new(config), name)
        .map_err(|e| io::Error::new(io::ErrorKind::InvalidData, e.to_string()))?;
    if cfg.version == 3 {
        // The forged session id only exists on the wire — rustls hashed the
        // original hello — so the mimic handshake's encrypted flight can
        // never authenticate for us. Per the v3 protocol that is fine: the
        // server switches on the forged sid plus the chained tagged frame,
        // not on the mimic handshake completing. Generate the ClientHello
        // through rustls (`write_tls` emits just the pending first flight),
        // then drive the parser until the server's masked frame verifies.
        conn.write_tls(&mut stls)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidData, format!("handshake: {e}")))?;
        drop(conn);
        stls.wait_authorized()?;
    } else {
        let mut owned = StreamOwned::new(conn, &mut stls);
        while owned.conn.is_handshaking() {
            owned.conn.complete_io(&mut owned.sock).map_err(|e| {
                io::Error::new(io::ErrorKind::InvalidData, format!("handshake: {e}"))
            })?;
        }
        // The mimic session has served its purpose; dropping it also drops
        // any rustls-side resumption bookkeeping cleanly.
    }
    stls.data_phase();
    Ok(StlsBox::new(stls))
}

/// `supportsTLS13` — walk the ServerHello body (`body[38]` is the session id
/// length; cipher+compression+extensions follow) for a `supported_versions`
/// extension whose selected version is `0x0304`.
fn supports_tls13(body: &[u8]) -> bool {
    if body.len() < 0x2A {
        return false;
    }
    let sid_len = body[38] as usize;
    if body.len() < 44 + sid_len {
        return false;
    }
    let mut off = 39 + sid_len + 2 + 1;
    if off + 2 > body.len() {
        return false;
    }
    let ext_end = off + 2 + usize::from(u16::from_be_bytes([body[off], body[off + 1]]));
    off += 2;
    let end = ext_end.min(body.len());
    while off + 4 <= end {
        let et = u16::from_be_bytes([body[off], body[off + 1]]);
        let el = usize::from(u16::from_be_bytes([body[off + 2], body[off + 3]]));
        off += 4;
        if off + el > end {
            break;
        }
        // The binary accepts only `len == 2 && value == 0x0304` — a
        // longer supported_versions extension is not a TLS 1.3 signal.
        if et == 43 && el == 2 && u16::from_be_bytes([body[off], body[off + 1]]) == 0x0304 {
            return true;
        }
        off += el;
    }
    false
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::Cursor;
    use std::sync::{Arc, Mutex};

    /// Shared-capture pipe: `rd` feeds server-side bytes, `wire` captures
    /// everything the parser emitted.
    struct Pipe {
        wire: Arc<Mutex<Vec<u8>>>,
        rd: Cursor<Vec<u8>>,
    }
    impl Pipe {
        fn new(feed: &[u8]) -> (Self, Arc<Mutex<Vec<u8>>>) {
            let wire = Arc::new(Mutex::new(Vec::new()));
            (
                Self {
                    wire: Arc::clone(&wire),
                    rd: Cursor::new(feed.to_vec()),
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

    fn cfg(version: u8) -> ShadowTlsCfg {
        ShadowTlsCfg {
            version,
            peer: "m.example.com".into(),
            password: "test-pw".into(),
            allow_insecure: false,
            alpn: vec![],
        }
    }

    fn record(t: u8, body: &[u8]) -> Vec<u8> {
        let mut r = vec![t, 0x03, 0x03];
        r.extend_from_slice(&(body.len() as u16).to_be_bytes());
        r.extend_from_slice(body);
        r
    }

    /// A ServerHello handshake message body carrying `srand` and a
    /// `supported_versions = 0x0304` extension.
    fn server_hello(srand: &[u8; 32], sid_len: usize, tls13: bool) -> Vec<u8> {
        let mut b = vec![2, 0, 0, 0, 0x03, 0x03];
        b.extend_from_slice(srand);
        b.push(sid_len as u8);
        b.extend_from_slice(&vec![0xAB; sid_len]);
        b.extend_from_slice(&[0x13, 0x01]); // TLS_AES_128_GCM
        b.push(0); // compression
        let mut exts = Vec::new();
        if tls13 {
            exts.extend_from_slice(&[0x00, 0x2b, 0x00, 0x02, 0x03, 0x04]);
        } else {
            exts.extend_from_slice(&[0x00, 0x05, 0x00, 0x00]);
        }
        b.extend_from_slice(&(exts.len() as u16).to_be_bytes());
        b.extend_from_slice(&exts);
        let mlen = (b.len() - 4) as u32;
        b[1..4].copy_from_slice(&mlen.to_be_bytes()[1..4]);
        b
    }

    /// A ClientHello handshake message body with a `sid_len`-byte session id.
    fn client_hello(sid_len: usize) -> Vec<u8> {
        let mut b = vec![1, 0, 0, 0, 0x03, 0x03];
        b.extend_from_slice(&[0x42; 32]);
        b.push(sid_len as u8);
        b.extend_from_slice(&vec![0xEE; sid_len]);
        b.extend_from_slice(&[0x13, 0x01, 0x00]);
        let mlen = (b.len() - 4) as u32;
        b[1..4].copy_from_slice(&mlen.to_be_bytes()[1..4]);
        b
    }

    fn read_all(s: &mut ShadowTlsStream<Pipe>, n: usize) -> Vec<u8> {
        let mut out = vec![0u8; n];
        let mut got = 0;
        while got < n {
            got += s.read(&mut out[got..]).unwrap();
        }
        out
    }

    /// v3 stream that has already consumed a ServerHello through the
    /// handshake path.
    fn authed_v3(srand: &[u8; 32]) -> (ShadowTlsStream<Pipe>, Arc<Mutex<Vec<u8>>>) {
        let feed = record(HANDSHAKE, &server_hello(srand, 0, true));
        let (pipe, wire) = Pipe::new(&feed);
        let mut s = ShadowTlsStream::new(pipe, &cfg(3));
        // The ServerHello record is delivered verbatim to the TLS session.
        let got = read_all(&mut s, feed.len());
        assert_eq!(got, feed);
        assert!(s.tls13 && s.tx.is_some() && s.rx.is_some());
        s.data_phase();
        (s, wire)
    }

    #[test]
    fn server_hello_seeds_contexts() {
        let srand = [7u8; 32];
        let (s, _w) = authed_v3(&srand);
        assert_eq!(s.srand, srand);
        assert!(s.filtering);
        assert!(s.xor_pad.is_some());
        // pad = SHA256(pw || srand)
        let mut c = Sha256::new();
        c.update(b"test-pw");
        c.update(srand);
        assert_eq!(s.xor_pad.unwrap(), c.finalize().as_slice());
    }

    #[test]
    fn forge_hello_rewrites_session_id() {
        // A hello without a 32-byte session-id slot passes through
        // verbatim — `generateSessionId` overwrites in place, it cannot
        // resize the record.
        {
            let (_pipe, wire) = Pipe::new(&[]);
            let mut s = ShadowTlsStream::new(
                Pipe {
                    wire: Arc::clone(&wire),
                    rd: Cursor::new(vec![]),
                },
                &cfg(3),
            );
            let hello = record(HANDSHAKE, &client_hello(0));
            s.write_handshake(&hello).unwrap();
            assert_eq!(&*wire.lock().unwrap(), &hello);
        }
        // With the TLS 1.3 compat sid present, `body[39..71]` becomes
        // rand28 || trunc4(HMAC(pw, hello[..39] || rand28 || 0000 ||
        // hello[71..])) — the record length is unchanged.
        {
            let (_pipe, wire) = Pipe::new(&[]);
            let mut s = ShadowTlsStream::new(
                Pipe {
                    wire: Arc::clone(&wire),
                    rd: Cursor::new(vec![]),
                },
                &cfg(3),
            );
            let hello = record(HANDSHAKE, &client_hello(32));
            s.write_handshake(&hello).unwrap();
            let w = wire.lock().unwrap();
            assert_eq!(w.len(), hello.len());
            assert_eq!(w[0], HANDSHAKE);
            assert_eq!(&w[..5], &hello[..5]);
            let body = &w[5..];
            let orig = &hello[5..];
            assert_eq!(body[0], 1);
            assert_eq!(&body[..39], &orig[..39]); // head incl. sid_len=32
            assert_eq!(&body[71..], &orig[71..]); // tail
            let sid = &body[39..71];
            assert_ne!(&sid[..28], &orig[39..67]); // randomised
            let mut h = hmac_keyed(b"test-pw");
            h.update(&body[..39]);
            h.update(&sid[..28]);
            h.update(&[0u8; 4]);
            h.update(&body[71..]);
            let want = h.finalize().into_bytes();
            assert_eq!(&sid[28..32], &want[..4]);
        }
    }

    #[test]
    fn handshake_appdata_decodes_tagged_frame() {
        let srand = [9u8; 32];
        // Pre-build the ServerHello feed AND a tagged+XORed appdata frame.
        let payload = b"\x17\x03\x03\x00\x10inner-record";
        let pad: [u8; 32] = {
            let mut c = Sha256::new();
            c.update(b"test-pw");
            c.update(srand);
            c.finalize().into()
        };
        let xored: Vec<u8> = payload
            .iter()
            .enumerate()
            .map(|(i, b)| b ^ pad[i & 0x1F])
            .collect();
        // tag = trunc4(HMAC(pw)||srand updated with the XORed body)
        let mut rx = hmac_keyed(b"test-pw");
        rx.update(&srand);
        rx.update(&xored);
        let tag = hmac_sum(&rx, 4);
        let mut frame_body = tag[..4].to_vec();
        frame_body.extend_from_slice(&xored);

        let mut feed = record(HANDSHAKE, &server_hello(&srand, 0, true));
        feed.extend_from_slice(&record(APPDATA, &frame_body));
        let (pipe, _wire) = Pipe::new(&feed);
        let mut s = ShadowTlsStream::new(pipe, &cfg(3));

        let sh_len = 5 + server_hello(&srand, 0, true).len();
        let got = read_all(&mut s, sh_len);
        assert_eq!(&got[..5], &feed[..5]);
        // The appdata record arrives decoded: [hdr len=payload][payload].
        let got = read_all(&mut s, 5 + payload.len());
        assert_eq!(&got[..3], &[APPDATA, 0x03, 0x03]);
        assert_eq!(&got[3..5], &(payload.len() as u16).to_be_bytes());
        assert_eq!(&got[5..], payload);
    }

    #[test]
    fn data_write_v3_frames() {
        let srand = [3u8; 32];
        let (mut s, wire) = authed_v3(&srand);
        s.write(b"ping").unwrap();
        s.write(b"pong").unwrap();
        let w = wire.lock().unwrap();
        // Frame 1: [17 03 03 8][tag4]["ping"]
        assert_eq!(&w[..5], &[0x17, 0x03, 0x03, 0x00, 0x08]);
        let mut tx = hmac_keyed(b"test-pw");
        tx.update(&srand);
        tx.update(b"C");
        tx.update(b"ping");
        let tag1 = hmac_sum(&tx, 4);
        assert_eq!(&w[5..9], &tag1[..4]);
        assert_eq!(&w[9..13], b"ping");
        tx.update(&tag1[..4]);
        // Frame 2 chained off the first tag.
        assert_eq!(&w[13..18], &[0x17, 0x03, 0x03, 0x00, 0x08]);
        tx.update(b"pong");
        let tag2 = hmac_sum(&tx, 4);
        assert_eq!(&w[18..22], &tag2[..4]);
        assert_eq!(&w[22..26], b"pong");
    }

    #[test]
    fn data_read_v3_verifies_and_switches() {
        let srand = [5u8; 32];
        // "S"-ctx frame carrying "data!"; also a pre-switch srand frame to drop.
        let mut feed = record(HANDSHAKE, &server_hello(&srand, 0, true));
        let mut rx_s = hmac_keyed(b"test-pw");
        rx_s.update(&srand);
        let dropped = b"leftover";
        rx_s.update(dropped);
        let tag0 = hmac_sum(&rx_s, 4);
        let mut f0 = vec![APPDATA, 0x03, 0x03];
        f0.extend_from_slice(&((dropped.len() + 4) as u16).to_be_bytes());
        f0.extend_from_slice(&tag0[..4]);
        f0.extend_from_slice(dropped);
        feed.extend_from_slice(&f0);

        let mut rx_switched = hmac_keyed(b"test-pw");
        rx_switched.update(&srand);
        rx_switched.update(b"S");
        let data = b"data!";
        rx_switched.update(data);
        let tag1 = hmac_sum(&rx_switched, 4);
        let mut f1 = vec![APPDATA, 0x03, 0x03];
        f1.extend_from_slice(&((data.len() + 4) as u16).to_be_bytes());
        f1.extend_from_slice(&tag1[..4]);
        f1.extend_from_slice(data);
        feed.extend_from_slice(&f1);

        let (pipe, _wire) = Pipe::new(&feed);
        let mut s = ShadowTlsStream::new(pipe, &cfg(3));
        let sh_len = 5 + server_hello(&srand, 0, true).len();
        let _ = read_all(&mut s, sh_len);
        s.data_phase();
        // The srand-tagged frame is consumed silently; the "S" frame yields.
        let got = read_all(&mut s, data.len());
        assert_eq!(&got, data);
        assert!(!s.filtering);
    }

    #[test]
    fn data_read_v3_bad_tag_alerts() {
        let srand = [6u8; 32];
        let mut feed = record(HANDSHAKE, &server_hello(&srand, 0, true));
        // A frame that fails BOTH the srand ctx and the "S" ctx.
        let mut f = vec![APPDATA, 0x03, 0x03, 0x00, 0x09];
        f.extend_from_slice(&[0xde, 0xad, 0xbe, 0xef]);
        f.extend_from_slice(b"bogus");
        feed.extend_from_slice(&f);
        let (pipe, wire) = Pipe::new(&feed);
        let mut s = ShadowTlsStream::new(pipe, &cfg(3));
        let sh_len = 5 + server_hello(&srand, 0, true).len();
        let _ = read_all(&mut s, sh_len);
        s.data_phase();
        let mut buf = [0u8; 8];
        let e = s.read(&mut buf).unwrap_err();
        assert_eq!(e.kind(), io::ErrorKind::ConnectionReset);
        let w = wire.lock().unwrap();
        assert_eq!(w.len(), 0x1F);
        assert_eq!(&w[..4], &ALERT_PREFIX);
    }

    #[test]
    fn v2_write_first_carries_hmac8() {
        let srand_rec = record(HANDSHAKE, &server_hello(&[8u8; 32], 0, false));
        let (pipe, wire) = Pipe::new(&srand_rec);
        let mut s = ShadowTlsStream::new(pipe, &cfg(2));
        let got = read_all(&mut s, srand_rec.len());
        assert_eq!(got, srand_rec);
        s.data_phase();
        s.write(b"hi").unwrap();
        s.write(b"yo").unwrap();
        let w = wire.lock().unwrap();
        // First frame: [17 03 03 10][hmac8]["hi"]
        assert_eq!(&w[..5], &[0x17, 0x03, 0x03, 0x00, 0x0A]);
        let mut rx = hmac_keyed(b"test-pw");
        rx.update(&srand_rec);
        let tag = hmac_sum(&rx, 8);
        assert_eq!(&w[5..13], &tag);
        assert_eq!(&w[13..15], b"hi");
        // Second: plain [17 03 03 2]["yo"]
        assert_eq!(&w[15..20], &[0x17, 0x03, 0x03, 0x00, 0x02]);
        assert_eq!(&w[20..22], b"yo");
    }

    #[test]
    fn v2_read_strips_record_headers() {
        let mut feed = record(HANDSHAKE, &server_hello(&[1u8; 32], 0, false));
        feed.extend_from_slice(&record(APPDATA, b"chunk-one"));
        feed.extend_from_slice(&record(APPDATA, b"two"));
        let (pipe, _wire) = Pipe::new(&feed);
        let mut s = ShadowTlsStream::new(pipe, &cfg(2));
        let sh_len = 5 + server_hello(&[1u8; 32], 0, false).len();
        let _ = read_all(&mut s, sh_len);
        s.data_phase();
        let got = read_all(&mut s, 9 + 3);
        assert_eq!(&got, b"chunk-onetwo");
    }

    #[test]
    fn ccs_swallowed_and_replayed() {
        let srand = [4u8; 32];
        let feed = record(HANDSHAKE, &server_hello(&srand, 0, true));
        let (pipe, wire) = Pipe::new(&feed);
        let mut s = ShadowTlsStream::new(pipe, &cfg(3));
        let _ = read_all(&mut s, feed.len());
        // ClientHello, then a CCS record, then the (suppressed) Finished flight.
        s.write_handshake(&record(HANDSHAKE, &client_hello(32)))
            .unwrap();
        s.write_handshake(&record(CCS, &[0x01])).unwrap();
        s.write_handshake(&record(APPDATA, b"enc-finished"))
            .unwrap();
        {
            let w = wire.lock().unwrap();
            // Only the ClientHello went out; CCS+Finished were swallowed.
            let hello_len = 5 + client_hello(32).len();
            assert_eq!(w.len(), hello_len);
        }
        s.data_phase();
        s.write(b"x").unwrap();
        let w = wire.lock().unwrap();
        let hello_len = 5 + client_hello(32).len();
        // Literal CCS record precedes the first data frame.
        assert_eq!(&w[hello_len..hello_len + 6], &CCS_RECORD);
        assert_eq!(&w[hello_len + 6..hello_len + 9], &[APPDATA, 0x03, 0x03]);
    }

    #[test]
    fn supports_tls13_ext_walk() {
        assert!(supports_tls13(&server_hello(&[0u8; 32], 0, true)));
        assert!(!supports_tls13(&server_hello(&[0u8; 32], 0, false)));
        assert!(supports_tls13(&server_hello(&[0u8; 32], 32, true)));
        assert!(!supports_tls13(&[0u8; 10]));
    }
}
