//! `DLWMuxSession`'s smux layer — `parseMuxBuffer:length:` +
//! `writePayload:streamId:number:isDatagram:` — xtaci/smux framing:
//!
//!   `[version u8][cmd u8][length u16 LE][sid u32 LE][payload]`
//!
//!   cmd 0 SYN · 1 FIN · 2 PSH · 3 NOP · 4 UPD(v2)
//!   versions must equal the session's; cmd < 5; violations close the
//!   session (`notifyProtoError`).
//!
//! v2 sliding window (xtaci smux `stream.go`):
//!   `peerWindow` starts at `initialPeerWindow` = 262144;
//!   `inflight = numWritten - peerConsumed` (u32 modular);
//!   `win = peerWindow - inflight`; sends are `min(len, win)` split at
//!   `MaxFrameSize` (32768);
//!   received data drives `numRead`/`incr` — a cmdUPD
//!   `[consumed u32][window u32 = MaxStreamBuffer]` goes out when
//!   `incr >= MaxStreamBuffer/2` (32768) or on the stream's first read;
//!   a received UPD stores `peerConsumed`/`peerWindow`.
//!
//! Client-side only (Shadowrocket never accepts smux streams); sid
//! allocation follows the binary's `DLWMuxManager` — starts at 1, +1 per
//! stream as a u16 — NOT upstream smux's `+2`.

/// Maximum payload of one PSH frame (`MaxFrameSize`).
pub(crate) const SMUX_FRAME_SIZE: usize = 32768;
/// xtaci smux `MaxStreamBuffer`.
pub(crate) const SMUX_STREAM_BUFFER: u32 = 65536;
/// `initialPeerWindow` — the write window before the first UPD arrives.
pub(crate) const SMUX_INITIAL_PEER_WINDOW: u32 = 262144;

pub(crate) const CMD_SYN: u8 = 0;
pub(crate) const CMD_FIN: u8 = 1;
pub(crate) const CMD_PSH: u8 = 2;
pub(crate) const CMD_NOP: u8 = 3;
pub(crate) const CMD_UPD: u8 = 4;

const HDR_LEN: usize = 8;

#[derive(Debug)]
pub(crate) enum Frame {
    Syn {
        sid: u32,
    },
    Fin {
        sid: u32,
    },
    Psh {
        sid: u32,
        data: Vec<u8>,
    },
    Nop,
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
    /// caller closes the session.
    pub fn feed(&mut self, version: u8, data: &[u8]) -> Result<Vec<Frame>, ParseError> {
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
            if ver != version || ver >= 3 {
                return Err(ParseError::BadVersion);
            }
            if cmd >= 5 {
                return Err(ParseError::BadCommand);
            }
            if self.buf.len() < HDR_LEN + len {
                break;
            }
            let payload = self.buf[HDR_LEN..HDR_LEN + len].to_vec();
            self.buf.drain(..HDR_LEN + len);
            match cmd {
                CMD_SYN => out.push(Frame::Syn { sid }),
                CMD_FIN => out.push(Frame::Fin { sid }),
                CMD_PSH => {
                    if !payload.is_empty() {
                        out.push(Frame::Psh { sid, data: payload });
                    }
                }
                CMD_NOP => out.push(Frame::Nop),
                CMD_UPD => {
                    if payload.len() != 8 {
                        return Err(ParseError::BadCommand);
                    }
                    let consumed = u32::from_le_bytes(payload[0..4].try_into().unwrap());
                    let window = u32::from_le_bytes(payload[4..8].try_into().unwrap());
                    out.push(Frame::Upd {
                        sid,
                        consumed,
                        window,
                    });
                }
                _ => unreachable!(),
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

    /// Record `n` freshly-read bytes; returns `Some(consumed)` when a UPD
    /// frame should go out (`incr >= threshold` or the first read).
    pub fn note_read(&mut self, n: usize) -> Option<u32> {
        self.num_read = self.num_read.wrapping_add(n as u32);
        self.incr = self.incr.wrapping_add(n as u32);
        if self.incr >= SMUX_STREAM_BUFFER / 2 || self.num_read == n as u32 {
            let c = self.num_read;
            self.incr = 0;
            Some(c)
        } else {
            None
        }
    }

    /// A received UPD: `peerConsumed`/`peerWindow` update.
    pub fn update(&mut self, consumed: u32, window: u32) {
        self.peer_consumed = consumed;
        self.peer_window = window;
    }
}
