//! Record layer — `wa_sudoku_record_*` clone.
//!
//! Wire: `BE16(body_len) ‖ BE32(epoch) ‖ BE64(seq) ‖ AEAD(ct+tag16)` where
//! `body_len = 12 + plaintext + 16`. Nonce = AAD = the 12-byte epoch‖seq
//! (the length prefix is neither nonce nor AAD). Method 0 = chacha20-poly1305
//! (ietf), 1 = none (raw passthrough, no framing), 2 = aes-128-gcm.
//!
//! Sender: random non-{0,MAX} epoch+seq at init; seq increments per record;
//! after `bytes >= 32MiB * (updates+1)` → epoch++ and a fresh random seq.
//! Receiver (transactional — any failure rolls output and state back):
//! reject epoch < cur, same-epoch seq != expected, epoch jump > 8; a new
//! epoch adopts the wire seq + 1; incomplete tail is a soft "need more".

use aes_gcm::aead::{Aead, KeyInit, Payload};
use aes_gcm::{Aes128Gcm, Nonce as AesNonce};
use chacha20poly1305::{ChaCha20Poly1305, Nonce as CNonce};

use super::crypto::epoch_key;

/// `record_encrypt`'s internal chunk cap (`0xFFE3`).
pub(crate) const MAX_RECORD_PLAINTEXT: usize = 65507;
/// `client_encrypt`'s write-path chunk (`0x7FE2`).
pub(crate) const WRITE_CHUNK: usize = 32738;
const TAG: usize = 16;
const HDR: usize = 14; // len16 + epoch32 + seq64
const REKEY_STEP: u64 = 32 * 1024 * 1024;

#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub(crate) enum Method {
    Chacha20Poly1305 = 0,
    None = 1,
    Aes128Gcm = 2,
}

impl Method {
    pub fn from_name(s: &str) -> Option<Method> {
        // `wa_sudoku_settings_new` — case-insensitive, default chacha.
        if s.is_empty() || s.eq_ignore_ascii_case("chacha20-poly1305") {
            Some(Method::Chacha20Poly1305)
        } else if s.eq_ignore_ascii_case("none") {
            Some(Method::None)
        } else if s.eq_ignore_ascii_case("aes-128-gcm") {
            Some(Method::Aes128Gcm)
        } else {
            None
        }
    }
    pub fn name(self) -> &'static str {
        match self {
            Method::Chacha20Poly1305 => "chacha20-poly1305",
            Method::None => "none",
            Method::Aes128Gcm => "aes-128-gcm",
        }
    }
    fn key_len(self) -> usize {
        match self {
            Method::Aes128Gcm => 16,
            _ => 32,
        }
    }
}

fn random_not_edge_u32() -> u32 {
    loop {
        let mut b = [0u8; 4];
        crate::ssr::rand_bytes(&mut b);
        let v = u32::from_be_bytes(b);
        // `while ((v + 1) < 2)` unsigned → reject 0 and u32::MAX.
        if v.wrapping_add(1) >= 2 {
            return v;
        }
    }
}

fn random_not_edge_u64() -> u64 {
    loop {
        let mut b = [0u8; 8];
        crate::ssr::rand_bytes(&mut b);
        let v = u64::from_be_bytes(b);
        if v.wrapping_add(1) >= 2 {
            return v;
        }
    }
}

/// `record_init` state: directional bases, send epoch/seq (random), bytes
/// sent in the current epoch chain, rekey-update count, recv epoch/seq.
pub(crate) struct Record {
    c2s: [u8; 32],
    s2c: [u8; 32],
    send_epoch: u32,
    send_seq: u64,
    send_bytes: u64,
    updates: u32,
    recv_epoch: u32,
    recv_seq: u64,
    have_recv: bool,
    method: Method,
}

impl Record {
    /// `wa_sudoku_record_init` — bases copied, state zeroed, send epoch/seq
    /// randomized to non-edge values.
    pub fn new(c2s: [u8; 32], s2c: [u8; 32]) -> Record {
        Record {
            c2s,
            s2c,
            send_epoch: random_not_edge_u32(),
            send_seq: random_not_edge_u64(),
            send_bytes: 0,
            updates: 0,
            recv_epoch: 0,
            recv_seq: 0,
            have_recv: false,
            method: Method::Chacha20Poly1305,
        }
    }

    /// `wa_sudoku_record_set_method` — ids {0,1,2} only.
    pub fn set_method(&mut self, m: Method) {
        self.method = m;
    }

    /// `wa_sudoku_record_rekey` — swap both directional bases and reset all
    /// counters (fresh random epoch/seq like init); the method survives
    /// because `client_feed` calls `record_set_method` right after rekey.
    pub fn rekey(&mut self, c2s: [u8; 32], s2c: [u8; 32]) {
        let m = self.method;
        *self = Record::new(c2s, s2c);
        self.method = m;
    }

    fn seal(key: &[u8], method: Method, nonce: &[u8; 12], pt: &[u8]) -> Option<Vec<u8>> {
        let n = *nonce;
        match method {
            Method::Chacha20Poly1305 => {
                let c = ChaCha20Poly1305::new_from_slice(&key[..32]).ok()?;
                c.encrypt(
                    &CNonce::from(n),
                    Payload {
                        msg: pt,
                        aad: nonce,
                    },
                )
                .ok()
            }
            Method::Aes128Gcm => {
                let c = Aes128Gcm::new_from_slice(&key[..16]).ok()?;
                c.encrypt(
                    &AesNonce::from(n),
                    Payload {
                        msg: pt,
                        aad: nonce,
                    },
                )
                .ok()
            }
            Method::None => None,
        }
    }

    fn open(key: &[u8], method: Method, nonce: &[u8; 12], ct: &[u8]) -> Option<Vec<u8>> {
        let n = *nonce;
        match method {
            Method::Chacha20Poly1305 => {
                let c = ChaCha20Poly1305::new_from_slice(&key[..32]).ok()?;
                c.decrypt(
                    &CNonce::from(n),
                    Payload {
                        msg: ct,
                        aad: nonce,
                    },
                )
                .ok()
            }
            Method::Aes128Gcm => {
                let c = Aes128Gcm::new_from_slice(&key[..16]).ok()?;
                c.decrypt(
                    &AesNonce::from(n),
                    Payload {
                        msg: ct,
                        aad: nonce,
                    },
                )
                .ok()
            }
            Method::None => None,
        }
    }

    /// `wa_sudoku_record_encrypt` — chunks at 65507, per-record
    /// `BE16(12+pt+16) ‖ epoch ‖ seq++ ‖ seal`. Failure restores every
    /// counter (epoch/seq/bytes/updates snapshotted at entry).
    pub fn encrypt(&mut self, pt: &[u8], out: &mut Vec<u8>) -> bool {
        if self.method == Method::None {
            out.extend_from_slice(pt);
            return true;
        }
        if pt.is_empty() {
            return true; // binary: `if (!a3) return 1` — no empty record
        }
        let (e0, s0, b0, u0) = (
            self.send_epoch,
            self.send_seq,
            self.send_bytes,
            self.updates,
        );
        let mut at = 0usize;
        while at < pt.len() {
            let n = (pt.len() - at).min(MAX_RECORD_PLAINTEXT);
            let mut hdr = [0u8; 12];
            hdr[..4].copy_from_slice(&self.send_epoch.to_be_bytes());
            hdr[4..].copy_from_slice(&self.send_seq.to_be_bytes());
            self.send_seq = self.send_seq.wrapping_add(1);
            let key = epoch_key(&self.c2s, self.method.name(), self.send_epoch);
            let Some(ct) = Self::seal(
                &key[..self.method.key_len()],
                self.method,
                &hdr,
                &pt[at..at + n],
            ) else {
                self.send_epoch = e0;
                self.send_seq = s0;
                self.send_bytes = b0;
                self.updates = u0;
                return false;
            };
            out.extend_from_slice(&((n + 12 + TAG) as u16).to_be_bytes());
            out.extend_from_slice(&hdr);
            out.extend_from_slice(&ct);
            self.send_bytes = self.send_bytes.saturating_add(n as u64);
            if self.send_bytes >= (self.updates as u64 + 1) * REKEY_STEP {
                self.send_epoch = self.send_epoch.wrapping_add(1);
                self.updates += 1;
                self.send_seq = random_not_edge_u64();
            }
            at += n;
        }
        true
    }

    /// `wa_sudoku_record_decrypt` — consumes complete records from `data`.
    /// Returns `Ok(consumed)` — 0 means "need more bytes"; `Err(())` is a
    /// hard failure (malformed/replay/AEAD) after a full state rollback.
    pub fn decrypt(&mut self, data: &[u8], out: &mut Vec<u8>) -> Result<usize, ()> {
        if self.method == Method::None {
            out.extend_from_slice(data);
            return Ok(data.len());
        }
        let out0 = out.len();
        let (re0, rs0, hv0) = (self.recv_epoch, self.recv_seq, self.have_recv);
        let rollback = |s: &mut Self, out: &mut Vec<u8>| -> Result<usize, ()> {
            out.truncate(out0);
            s.recv_epoch = re0;
            s.recv_seq = rs0;
            s.have_recv = hv0;
            Err(())
        };
        let mut at = 0usize;
        loop {
            let rem = data.len() - at;
            if rem <= 1 {
                break;
            }
            let body = u16::from_be_bytes([data[at], data[at + 1]]) as usize;
            if body < 28 {
                return rollback(self, out);
            }
            if rem < body + 2 {
                break; // incomplete record — soft stop
            }
            let epoch = u32::from_be_bytes(data[at + 2..at + 6].try_into().unwrap());
            let seq = u64::from_be_bytes(data[at + 6..at + 14].try_into().unwrap());
            if self.have_recv {
                if epoch < self.recv_epoch {
                    return rollback(self, out);
                }
                if epoch == self.recv_epoch && self.recv_seq != seq {
                    return rollback(self, out);
                }
                let jump = epoch - self.recv_epoch;
                if jump > 8 {
                    return rollback(self, out);
                }
            }
            let mut nonce = [0u8; 12];
            nonce[..4].copy_from_slice(&epoch.to_be_bytes());
            nonce[4..].copy_from_slice(&seq.to_be_bytes());
            let key = epoch_key(&self.s2c, self.method.name(), epoch);
            let ct = &data[at + HDR..at + 2 + body];
            match Self::open(&key[..self.method.key_len()], self.method, &nonce, ct) {
                Some(pt) => {
                    out.extend_from_slice(&pt);
                    self.recv_epoch = epoch;
                    self.recv_seq = seq.wrapping_add(1);
                    self.have_recv = true;
                    at += 2 + body;
                }
                None => return rollback(self, out),
            }
        }
        Ok(at)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn pair(method: Method) -> (Record, Record) {
        let c2s = [1u8; 32];
        let s2c = [2u8; 32];
        let mut c = Record::new(c2s, s2c);
        let mut s = Record::new(s2c, c2s); // server view: swapped directions
        c.set_method(method);
        s.set_method(method);
        (c, s)
    }

    #[test]
    fn roundtrip_both_aeads() {
        for m in [Method::Chacha20Poly1305, Method::Aes128Gcm] {
            let (mut c, mut s) = pair(m);
            let mut wire = Vec::new();
            assert!(c.encrypt(b"hello sudoku", &mut wire));
            assert!(c.encrypt(b"second record", &mut wire));
            // Record framing: len16 + 12-byte hdr + ct+tag.
            let body = u16::from_be_bytes([wire[0], wire[1]]) as usize;
            assert_eq!(body, 12 + 12 + 16);
            let mut out = Vec::new();
            assert_eq!(s.decrypt(&wire, &mut out), Ok(wire.len()));
            assert_eq!(out, b"hello sudokusecond record");
        }
    }

    #[test]
    fn method_none_is_passthrough() {
        let (mut c, mut s) = pair(Method::None);
        let mut wire = Vec::new();
        assert!(c.encrypt(b"raw", &mut wire));
        assert_eq!(wire, b"raw");
        let mut out = Vec::new();
        assert_eq!(s.decrypt(&wire, &mut out), Ok(3));
        assert_eq!(out, b"raw");
    }

    #[test]
    fn incomplete_record_is_soft() {
        let (mut c, mut s) = pair(Method::Chacha20Poly1305);
        let mut wire = Vec::new();
        c.encrypt(b"payload", &mut wire);
        let mut out = Vec::new();
        // Half a record: consumed 0, no error, nothing emitted.
        assert_eq!(s.decrypt(&wire[..wire.len() / 2], &mut out), Ok(0));
        assert!(out.is_empty());
    }

    #[test]
    fn tamper_rejected_and_state_intact() {
        let (mut c, mut s) = pair(Method::Chacha20Poly1305);
        let mut wire = Vec::new();
        c.encrypt(b"good", &mut wire);
        let mut bad = wire.clone();
        let last = bad.len() - 1;
        bad[last] ^= 0x40;
        let mut out = Vec::new();
        assert!(s.decrypt(&bad, &mut out).is_err());
        // State rolled back — the same valid record still decrypts.
        assert_eq!(s.decrypt(&wire, &mut out), Ok(wire.len()));
        assert_eq!(out, b"good");
    }

    #[test]
    fn replay_rejected() {
        let (mut c, mut s) = pair(Method::Chacha20Poly1305);
        let mut wire = Vec::new();
        c.encrypt(b"once", &mut wire);
        let mut out = Vec::new();
        assert_eq!(s.decrypt(&wire, &mut out), Ok(wire.len()));
        assert!(s.decrypt(&wire, &mut out).is_err());
    }

    #[test]
    fn epoch_jump_over_eight_rejected() {
        let (mut c, mut s) = pair(Method::Chacha20Poly1305);
        let mut w1 = Vec::new();
        c.encrypt(b"base", &mut w1);
        let mut out = Vec::new();
        assert!(s.decrypt(&w1, &mut out).is_ok());
        c.send_epoch += 9;
        let mut w2 = Vec::new();
        c.encrypt(b"jump", &mut w2);
        assert!(s.decrypt(&w2, &mut out).is_err());
    }

    #[test]
    fn same_epoch_seq_skip_rejected() {
        let (mut c, mut s) = pair(Method::Chacha20Poly1305);
        let mut w1 = Vec::new();
        c.encrypt(b"r1", &mut w1);
        let mut out = Vec::new();
        assert!(s.decrypt(&w1, &mut out).is_ok());
        // Skip one seq inside the same epoch — the receiver demands exact.
        c.send_seq += 1;
        let mut w2 = Vec::new();
        c.encrypt(b"r2", &mut w2);
        assert!(s.decrypt(&w2, &mut out).is_err());
    }

    #[test]
    fn epoch_bump_on_new_epoch_adopts_wire_seq() {
        let (mut c, mut s) = pair(Method::Chacha20Poly1305);
        let mut w1 = Vec::new();
        c.encrypt(b"base", &mut w1);
        let mut out = Vec::new();
        assert!(s.decrypt(&w1, &mut out).is_ok());
        // New epoch: receiver adopts wire seq + 1 — skips don't matter.
        c.send_epoch += 1;
        c.send_seq = 999;
        let mut w2 = Vec::new();
        c.encrypt(b"e2", &mut w2);
        out.clear();
        assert_eq!(s.decrypt(&w2, &mut out), Ok(w2.len()));
        assert_eq!(out, b"e2");
        // Next record must be seq 1000.
        let mut w3 = Vec::new();
        c.encrypt(b"e2b", &mut w3);
        out.clear();
        assert_eq!(s.decrypt(&w3, &mut out), Ok(w3.len()));
        assert_eq!(out, b"e2b");
    }

    #[test]
    fn rekey_resets_and_roundtrips() {
        let (mut c, mut s) = pair(Method::Chacha20Poly1305);
        c.rekey([7u8; 32], [8u8; 32]);
        s.rekey([8u8; 32], [7u8; 32]);
        let mut wire = Vec::new();
        assert!(c.encrypt(b"session", &mut wire));
        let mut out = Vec::new();
        assert_eq!(s.decrypt(&wire, &mut out), Ok(wire.len()));
        assert_eq!(out, b"session");
    }

    #[test]
    fn write_chunk_constant() {
        assert_eq!(MAX_RECORD_PLAINTEXT, 65507);
        assert_eq!(WRITE_CHUNK, 32738);
    }
}
