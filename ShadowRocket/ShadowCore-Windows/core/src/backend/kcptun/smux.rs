//! `DLWMuxSession`'s smux layer — `parseMuxBuffer:length:` +
//! `writePayload:streamId:number:isDatagram:` — xtaci/smux framing:
//!
//!   `[version u8][cmd u8][length u16 LE][sid u32 LE][payload]`
//!
//!   cmd 0 SYN · 1 FIN · 2 PSH · 3 NOP · 4 UPD(v2); version < 3, cmd < 5 —
//!   violations close the session (`closeWithReason:`). The parser never
//!   compares the version byte to the negotiated session version. Every
//!   non-UPD frame with a non-zero length is delivered as stream data
//!   regardless of cmd; a zero-length FIN disconnects.
//!
//! v2 sliding window (`doWriteData`/`kcpConsume:`/`parseMuxBuffer:`):
//!   `peerWindow` starts at `initialPeerWindow` = 0x40000;
//!   `inflight = numWritten - peerConsumed` (u32 modular; negative →
//!   close "peer consumed more than sent"); `win = peerWindow - inflight`;
//!   sends are `min(len, win)` split at 0x8000 (nocomp) / 32752 (snappy);
//!   `numRead`/`increment` bump on wire ARRIVAL — a cmdUPD
//!   `[consumed=numRead u32][window=0x200000 u32]` goes out once per
//!   buffer for the last data stream when `increment >= 0x100000` or on
//!   the stream's first delivery; a received UPD stores
//!   `peerConsumed`/`peerWindow` (ignored entirely on v1).
//!
//! Client-side only (Shadowrocket never accepts smux streams); sid
//! allocation follows the binary's `DLWMuxManager` — starts at 1, +1 per
//! stream as a u16 — NOT upstream smux's `+2`.

/// `DLWKcpStream init` — the write window before the first UPD arrives.
pub(crate) const SMUX_INITIAL_PEER_WINDOW: u32 = 0x40000;
/// `kcpConsume:`'s advertised window — the binary hardcodes 0x200000.
pub(crate) const SMUX_UPD_WINDOW: u32 = 0x200000;
/// `parseMuxBuffer:`'s UPD trigger — `increment >= 0x100000`, or a
/// stream's first delivery (`numRead == increment`).
pub(crate) const SMUX_UPD_THRESHOLD: u32 = 0x100000;

pub(crate) const CMD_SYN: u8 = 0;
pub(crate) const CMD_FIN: u8 = 1;
pub(crate) const CMD_PSH: u8 = 2;
pub(crate) const CMD_NOP: u8 = 3;
pub(crate) const CMD_UPD: u8 = 4;

const HDR_LEN: usize = 8;

/// `parseMuxBuffer:` emits exactly these: any non-UPD frame with a
/// non-zero length delivers its bytes as stream data (cmd makes no
/// difference — SYN/NOP payloads are delivered too, FIN-with-payload is
/// data not disconnect); a zero-length cmd1 disconnects; cmd4 carries
/// the v2 consumed/window pair.
#[derive(Debug)]
pub(crate) enum Frame {
    Fin {
        sid: u32,
    },
    Psh {
        sid: u32,
        data: Vec<u8>,
    },
    Upd {
        sid: u32,
        consumed: u32,
        window: u32,
    },
}

/// Incremental smux parser — `parseMuxBuffer:length:`. Feed arbitrary byte
/// slices; `parse` drains complete frames.
#[derive(Default)]
pub(crate) struct MuxParser {
    buf: Vec<u8>,
}

#[derive(Debug, PartialEq)]
pub(crate) enum ParseError {
    BadVersion,
    BadCommand,
}

impl MuxParser {
    /// Feed bytes; returns parsed frames. `Err` → protocol violation → the
    /// caller closes the session. The binary checks only `version < 3` and
    /// `cmd < 5` — it never compares the version byte to the session's.
    pub fn feed(&mut self, data: &[u8]) -> Result<Vec<Frame>, ParseError> {
        self.buf.extend_from_slice(data);
        let mut out = Vec::new();
        loop {
            if self.buf.len() < HDR_LEN {
                break;
            }
            let ver = self.buf[0];
            let cmd = self.buf[1];
            let len = u16::from_le_bytes([self.buf[2], self.buf[3]]) as usize;
            let sid = u32::from_le_bytes(self.buf[4..8].try_into().unwrap());
            if ver >= 3 {
                return Err(ParseError::BadVersion);
            }
            if cmd >= 5 {
                return Err(ParseError::BadCommand);
            }
            // cmd4 reads the two u32s at the payload start unconditionally
            // (`*(u32*)p`, `*((u32*)p+1)`) — a shorter `len` reads into the
            // following frame's bytes. Require 8 buffered bytes there so we
            // see the same values the binary's overread would see.
            let need = if cmd == CMD_UPD {
                (HDR_LEN + len).max(HDR_LEN + 8)
            } else {
                HDR_LEN + len
            };
            if self.buf.len() < need {
                break;
            }
            if cmd == CMD_UPD {
                let consumed = u32::from_le_bytes(self.buf[8..12].try_into().unwrap());
                let window = u32::from_le_bytes(self.buf[12..16].try_into().unwrap());
                self.buf.drain(..HDR_LEN + len);
                out.push(Frame::Upd {
                    sid,
                    consumed,
                    window,
                });
                continue;
            }
            let payload = self.buf[HDR_LEN..HDR_LEN + len].to_vec();
            self.buf.drain(..HDR_LEN + len);
            if cmd == CMD_FIN && len == 0 {
                out.push(Frame::Fin { sid });
            } else if !payload.is_empty() {
                out.push(Frame::Psh { sid, data: payload });
            }
        }
        Ok(out)
    }
}

/// Emit a headerless-control or data frame.
pub(crate) fn frame(version: u8, cmd: u8, sid: u32, payload: &[u8], out: &mut Vec<u8>) {
    out.push(version);
    out.push(cmd);
    out.extend_from_slice(&(payload.len() as u16).to_le_bytes());
    out.extend_from_slice(&sid.to_le_bytes());
    out.extend_from_slice(payload);
}

/// Per-stream state for the client side.
pub(crate) struct SmuxStream {
    pub sid: u32,
    /// Decoded application bytes pending the caller's `read`.
    pub rx: VecDeque<u8>,
    /// Queued PSH payloads not yet sent (v2 window-limited).
    pub tx: VecDeque<u8>,
    /// v2: bytes this peer has consumed of our stream.
    pub peer_consumed: u32,
    /// v2: bytes we've written onto the wire.
    pub num_written: u32,
    /// v2: the peer's advertised window (init 262144).
    pub peer_window: u32,
    /// v2: bytes we've read since the last UPD.
    pub incr: u32,
    /// v2: total bytes we've read.
    pub num_read: u32,
    /// peer sent FIN — EOF for reads.
    pub fin: bool,
    /// we sent FIN — write side closed.
    pub closed: bool,
}

use std::collections::VecDeque;

impl SmuxStream {
    pub fn new(sid: u32) -> SmuxStream {
        SmuxStream {
            sid,
            rx: VecDeque::new(),
            tx: VecDeque::new(),
            peer_consumed: 0,
            num_written: 0,
            peer_window: SMUX_INITIAL_PEER_WINDOW,
            incr: 0,
            num_read: 0,
            fin: false,
            closed: false,
        }
    }

    /// `writeV2`'s modular window math: remaining send window in bytes.
    pub fn send_window(&self) -> u32 {
        let inflight = self.num_written.wrapping_sub(self.peer_consumed) as i32;
        if inflight < 0 {
            return 0; // ErrConsumed — malformed peer accounting
        }
        (self.peer_window as i32 - inflight).max(0) as u32
    }

    /// `parseMuxBuffer:`'s bookkeeping — counts bytes as they ARRIVE from
    /// the wire (the binary bumps `numRead`/`increment` where it calls
    /// `didReadData`, not where the app reads).
    pub fn note_arrival(&mut self, n: usize) {
        self.num_read = self.num_read.wrapping_add(n as u32);
        self.incr = self.incr.wrapping_add(n as u32);
    }

    /// `parseMuxBuffer:`'s post-buffer UPD check: the stream's first
    /// delivery (`num_read == incr`) or `incr >= 0x100000` sends one
    /// `kcpConsume(numRead)` and resets `increment`.
    pub fn upd_due(&self) -> bool {
        self.incr != 0 && (self.num_read == self.incr || self.incr >= SMUX_UPD_THRESHOLD)
    }

    /// A received UPD: `peerConsumed`/`peerWindow` update.
    pub fn update(&mut self, consumed: u32, window: u32) {
        self.peer_consumed = consumed;
        self.peer_window = window;
    }
}
