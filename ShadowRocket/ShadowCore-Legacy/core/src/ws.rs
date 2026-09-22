//! U5: the WebSocket obfs (`obfs=ws` / `obfs=wss`), RFC 6455 as a client.
//!
//! The engine reaches this through `backendConnectWithHost:onPort:isConnect:`: `obfs=ws` sets flag
//! `0x20` (§2.8), the handshake sends `websocketWriteHandshake`, and from then on every write is
//! wrapped by `websocketBinaryFrame` and every read is unwrapped by `websocketParse` (§2.8's
//! send/receive transcripts). Two things follow from that, and both are the spec's rather than a
//! choice made here:
//!
//! - **The frame is applied to the ciphertext, not to the plaintext.** The write transcript is
//!   `encrypt in place` then `websocketBinaryFrame`; the read transcript is `websocketParse` and
//!   *then* decryption. So this sits **between** the cipher and the socket, which is why it wraps a
//!   `Stream` and is handed to the backend as its transport rather than sitting above it.
//! - **It is a byte stream, not a message stream.** The obfs carries one connection's bytes, so a
//!   frame boundary means nothing to the caller: the payloads of data frames are concatenated and
//!   handed out in order. Control frames are answered on the way past.
//!
//! `wss` is `ws` with the TLS wrap underneath (flags `0x20 | 0x80`), and the engine builds that at
//! the connection level (`websocketChainWithBackend:usingTLS:`, §3.2), so here it composes: give
//! `connect` a TLS stream instead of a socket.
//!
//! What is not here: extensions (`permessage-deflate` and friends). None are offered, and a server
//! that answers with one anyway is refused rather than guessed at, because a compressed frame we
//! did not agree to decompress is not a frame we can read.

use crate::io_util::Stream;
use sha1::{Digest, Sha1};
use std::io::{self, Read, Write};
use std::sync::{Arc, Mutex};
use std::time::Duration;

/// The magic value RFC 6455 §1.3 appends to the key before hashing it.
pub const GUID: &str = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";

/// Opcodes (§5.2), the ones a client of this transport sends or has to understand.
pub const OPCODE_CONTINUATION: u8 = 0x0;
pub const OPCODE_TEXT: u8 = 0x1;
pub const OPCODE_BINARY: u8 = 0x2;
pub const OPCODE_CLOSE: u8 = 0x8;
pub const OPCODE_PING: u8 = 0x9;
pub const OPCODE_PONG: u8 = 0xA;

/// The largest frame this reader will take.
///
/// The length field can name 2^63 bytes, and a reader that believed it would allocate whatever the
/// peer asked for. Nothing in this transport needs a frame this large - the record layers above
/// hand it tens of kilobytes - so the guard is a bound on damage rather than a protocol limit, and
/// it says so instead of quietly truncating.
const MAX_FRAME: usize = 16 * 1024 * 1024;

/// The header this reader will take before deciding a handshake is not coming.
const MAX_HANDSHAKE: usize = 16 * 1024;

/// The reverse, for the one place a *config* carries base64: an ECH config list arrives as the `ech`
/// parameter of an HTTPS record, which is base64 because a DNS record is text (see `tls::ech_config`).
///
/// Padding is accepted and not required (the record may have had it stripped), whitespace is refused
/// rather than skipped - a value with a stray newline in it is a config that means something else -
/// and anything that is not the alphabet is an error rather than a byte quietly dropped.
pub fn unbase64(text: &str) -> Result<Vec<u8>, String> {
    let mut out = Vec::with_capacity(text.len() / 4 * 3);
    let mut bits = 0u32;
    let mut have = 0u32;
    let mut seen_padding = false;
    for byte in text.bytes() {
        if byte == b'=' {
            seen_padding = true;
            continue;
        }
        if seen_padding {
            return Err("base64 has data after its padding".into());
        }
        let value = match byte {
            b'A'..=b'Z' => byte - b'A',
            b'a'..=b'z' => byte - b'a' + 26,
            b'0'..=b'9' => byte - b'0' + 52,
            b'+' => 62,
            b'/' => 63,
            other => {
                return Err(format!(
                    "base64 carries {other:?}, which is not in the alphabet (whitespace is not skipped)"
                ))
            }
        };
        bits = (bits << 6) | u32::from(value);
        have += 6;
        if have >= 8 {
            have -= 8;
            out.push((bits >> have) as u8);
        }
    }
    // A trailing group of fewer than two characters cannot encode a byte: `A` alone is not a value.
    if have >= 6 {
        return Err("base64 ends in a character that carries no whole byte".into());
    }
    Ok(out)
}

/// base64 (RFC 4648 §4), because the handshake's key and answer are base64 and the alternative is a
/// dependency for twenty-eight characters.
pub fn base64(input: &[u8]) -> String {
    const ALPHABET: &[u8; 64] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    let mut out = String::with_capacity(input.len().div_ceil(3) * 4);
    for chunk in input.chunks(3) {
        let b = [
            chunk[0],
            chunk.get(1).copied().unwrap_or(0),
            chunk.get(2).copied().unwrap_or(0),
        ];
        let bits = ((b[0] as u32) << 16) | ((b[1] as u32) << 8) | b[2] as u32;
        out.push(ALPHABET[(bits >> 18) as usize & 63] as char);
        out.push(ALPHABET[(bits >> 12) as usize & 63] as char);
        out.push(if chunk.len() > 1 {
            ALPHABET[(bits >> 6) as usize & 63] as char
        } else {
            '='
        });
        out.push(if chunk.len() > 2 {
            ALPHABET[bits as usize & 63] as char
        } else {
            '='
        });
    }
    out
}

/// `base64(SHA1(key ‖ GUID))`: what the server has to answer with, and what a client must check.
///
/// Checking it is not a formality - it is the only thing that says the peer understood the upgrade
/// rather than echoing an HTTP body - which is why it is a function here and not a decoded field.
pub fn accept_key(key: &str) -> String {
    let mut hasher = Sha1::new();
    hasher.update(key.as_bytes());
    hasher.update(GUID.as_bytes());
    base64(&hasher.finalize())
}

/// The 16 random bytes a client offers, base64'd: RFC 6455 §4.1's `Sec-WebSocket-Key`.
pub fn secret() -> Result<String, String> {
    let mut bytes = [0u8; 16];
    getrandom::fill(&mut bytes).map_err(|e| e.to_string())?;
    Ok(base64(&bytes))
}

/// The upgrade request, in the order the engine's own template writes the lines (§6.14).
///
/// `path` is what the node's `path` option asks for and `host` is its `obfsHost` (or the node's own
/// host), which is why both are parameters: a node behind a CDN is reached by a name that is not the
/// one it dials.
pub fn handshake_request(host: &str, path: &str, key: &str) -> Vec<u8> {
    format!(
        "GET {path} HTTP/1.1\r\n\
         Host: {host}\r\n\
         User-Agent: Mozilla/5.0\r\n\
         Sec-WebSocket-Key: {key}\r\n\
         Sec-WebSocket-Version: 13\r\n\
         Connection: Upgrade\r\n\
         Upgrade: websocket\r\n\r\n"
    )
    .into_bytes()
}

/// A frame header: `FIN` and the opcode, the mask bit and the length in the shortest of its three
/// forms (§5.2), then the masking key when there is one.
pub fn header(opcode: u8, len: usize, mask: Option<[u8; 4]>) -> Vec<u8> {
    let mut out = Vec::with_capacity(14);
    out.push(0x80 | opcode);
    let mask_bit = if mask.is_some() { 0x80 } else { 0x00 };
    if len < 126 {
        out.push(mask_bit | len as u8);
    } else if len <= u16::MAX as usize {
        out.push(mask_bit | 126);
        out.extend_from_slice(&(len as u16).to_be_bytes());
    } else {
        out.push(mask_bit | 127);
        out.extend_from_slice(&(len as u64).to_be_bytes());
    }
    if let Some(key) = mask {
        out.extend_from_slice(&key);
    }
    out
}

/// XOR the payload with the key, starting `offset` bytes into it.
///
/// The offset is not optional bookkeeping: a caller that frames into a scratch buffer whose head is
/// the header would otherwise restart the key at the payload and mask the whole frame wrong.
pub fn mask_in_place(payload: &mut [u8], key: [u8; 4], offset: usize) {
    for (i, byte) in payload.iter_mut().enumerate() {
        *byte ^= key[(offset + i) % 4];
    }
}

fn invalid(e: String) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, e)
}

/// A handshake step that ran into the dial allowance is reported as silence, the same way the SOCKS5
/// backend reports it: "the node had nothing to say in time" is the diagnosis, and a bare
/// `WouldBlock` out of a handshake would send a reader looking for a bug in the poll loop.
fn silent(timeout: Duration, e: io::Error) -> io::Error {
    if matches!(
        e.kind(),
        io::ErrorKind::WouldBlock | io::ErrorKind::TimedOut
    ) {
        io::Error::new(
            io::ErrorKind::TimedOut,
            format!("the WebSocket node said nothing within {timeout:?}"),
        )
    } else {
        e
    }
}

/// Read the upgrade's answer and check that it is one.
///
/// The header is read a byte at a time on purpose: any byte the server sends past the blank line is
/// the first byte of the framed stream, and a buffered read would swallow it. A handshake is once per
/// connection, so the syscalls are not the cost that matters.
pub fn read_handshake_response(s: &mut dyn Read, key: &str) -> io::Result<()> {
    let mut head = Vec::with_capacity(256);
    let mut byte = [0u8; 1];
    loop {
        match s.read(&mut byte) {
            Ok(0) => return Err(invalid("the node closed during the handshake".into())),
            Ok(_) => head.push(byte[0]),
            Err(e) => return Err(e),
        }
        if head.ends_with(b"\r\n\r\n") {
            break;
        }
        if head.len() > MAX_HANDSHAKE {
            return Err(invalid(
                "the node's handshake never ended: no blank line in 16 KiB".into(),
            ));
        }
    }
    let text = String::from_utf8_lossy(&head).to_string();
    let mut lines = text.split("\r\n");
    let status = lines.next().unwrap_or("");
    let mut parts = status.split(' ');
    let _version = parts.next().unwrap_or("");
    if parts.next() != Some("101") {
        return Err(invalid(format!(
            "the node did not switch protocols: {status:?}"
        )));
    }

    let mut accept: Option<String> = None;
    for line in lines {
        let Some((name, value)) = line.split_once(':') else {
            continue;
        };
        let (name, value) = (name.trim().to_ascii_lowercase(), value.trim());
        match name.as_str() {
            "sec-websocket-accept" => accept = Some(value.to_string()),
            // We offered no extension and no subprotocol, so a node that names one is answering a
            // different request than the one that was sent.
            "sec-websocket-extensions" if !value.is_empty() => {
                return Err(invalid(format!(
                    "the node chose an extension that was not offered: {value:?}"
                )))
            }
            "sec-websocket-protocol" if !value.is_empty() => {
                return Err(invalid(format!(
                    "the node chose a subprotocol that was not offered: {value:?}"
                )))
            }
            _ => {}
        }
    }
    match accept {
        None => Err(invalid(
            "the node's answer carried no Sec-WebSocket-Accept".into(),
        )),
        Some(got) if got == accept_key(key) => Ok(()),
        Some(got) => Err(invalid(format!(
            "the node's Sec-WebSocket-Accept was {got:?}, which is not what this key asks for"
        ))),
    }
}

/// The framed connection: the transport below, the bytes queued for it, and the frame state.
struct Ws {
    inner: Box<dyn Stream>,
    /// This connection's masking key. A client must mask every frame it sends, and the key is
    /// per-connection rather than per-frame (§5.3).
    mask: [u8; 4],
    /// Wire bytes that have not reached the transport yet: a frame's tail, a pong, a close.
    out: Vec<u8>,
    out_off: usize,
    /// Transport bytes that are not yet whole frames.
    wire: Vec<u8>,
    wire_off: usize,
    /// Frame payloads waiting for the caller.
    ready: Vec<u8>,
    ready_off: usize,
    /// Whether a fragmented message is in progress, so a continuation with nothing to continue is
    /// refused rather than read as a fresh message.
    in_message: bool,
    /// Set once a close frame has been read or written.
    closed: bool,
}

impl Ws {
    fn new(inner: Box<dyn Stream>, mask: [u8; 4]) -> Ws {
        Ws {
            inner,
            mask,
            out: Vec::new(),
            out_off: 0,
            wire: Vec::new(),
            wire_off: 0,
            ready: Vec::new(),
            ready_off: 0,
            in_message: false,
            closed: false,
        }
    }

    /// Hand over decoded bytes, if there are any.
    fn drain(&mut self, out: &mut [u8]) -> Option<usize> {
        if self.ready_off >= self.ready.len() {
            return None;
        }
        let n = out.len().min(self.ready.len() - self.ready_off);
        out[..n].copy_from_slice(&self.ready[self.ready_off..self.ready_off + n]);
        self.ready_off += n;
        if self.ready_off == self.ready.len() {
            self.ready.clear();
            self.ready_off = 0;
        }
        Some(n)
    }

    /// Queue a whole frame: header, then the payload masked with this connection's key.
    fn queue_frame(&mut self, opcode: u8, payload: &[u8]) {
        self.out
            .extend_from_slice(&header(opcode, payload.len(), Some(self.mask)));
        let at = self.out.len();
        self.out.extend_from_slice(payload);
        mask_in_place(&mut self.out[at..], self.mask, 0);
    }

    /// Push queued wire bytes. `Ok(false)` is a would-block: what is left stays queued, which is what
    /// `wants_write` is read for.
    fn drain_out(&mut self) -> io::Result<bool> {
        while self.out_off < self.out.len() {
            match self.inner.write(&self.out[self.out_off..]) {
                Ok(0) => return Err(io::Error::new(io::ErrorKind::WriteZero, "the peer closed")),
                Ok(n) => self.out_off += n,
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => return Ok(false),
                Err(e) => return Err(e),
            }
        }
        self.out.clear();
        self.out_off = 0;
        Ok(true)
    }

    /// Pull bytes off the transport into the frame buffer.
    fn fill(&mut self) -> io::Result<usize> {
        // Drop what has been consumed so the buffer cannot grow with the connection's lifetime.
        if self.wire_off > 0 {
            if self.wire_off == self.wire.len() {
                self.wire.clear();
                self.wire_off = 0;
            } else if self.wire_off >= 4096 {
                self.wire.drain(..self.wire_off);
                self.wire_off = 0;
            }
        }
        let mut chunk = [0u8; 16 * 1024];
        let n = self.inner.read(&mut chunk)?;
        self.wire.extend_from_slice(&chunk[..n]);
        Ok(n)
    }

    /// How many transport bytes are held but not consumed as a whole frame.
    fn partial(&self) -> usize {
        self.wire.len() - self.wire_off
    }

    /// Turn every complete frame in the buffer into payload, pongs and state.
    ///
    /// A frame that is only partly here is left alone: the reader is not asked to guess at a payload
    /// it does not have, and coming back never means re-reading what was already taken.
    fn parse(&mut self) -> io::Result<()> {
        loop {
            let avail = self.partial();
            if avail < 2 {
                return Ok(());
            }
            let b0 = self.wire[self.wire_off];
            let b1 = self.wire[self.wire_off + 1];
            if b0 & 0x70 != 0 {
                return Err(invalid(format!(
                    "a frame with reserved bits set ({b0:#04x}) that no extension was agreed for"
                )));
            }
            let fin = b0 & 0x80 != 0;
            let opcode = b0 & 0x0F;
            if b1 & 0x80 != 0 {
                // §5.1: a server must not mask, and a client that accepted one could not tell a
                // payload from a key.
                return Err(invalid("a masked frame from a server".into()));
            }
            let len7 = (b1 & 0x7F) as usize;
            let mut at = 2;
            let len = match len7 {
                126 => {
                    if avail < at + 2 {
                        return Ok(());
                    }
                    let v = u16::from_be_bytes([
                        self.wire[self.wire_off + at],
                        self.wire[self.wire_off + at + 1],
                    ]);
                    at += 2;
                    v as usize
                }
                127 => {
                    if avail < at + 8 {
                        return Ok(());
                    }
                    let mut bytes = [0u8; 8];
                    bytes.copy_from_slice(&self.wire[self.wire_off + at..self.wire_off + at + 8]);
                    at += 8;
                    u64::from_be_bytes(bytes) as usize
                }
                n => n,
            };
            if avail < at + len {
                return Ok(());
            }
            if len > MAX_FRAME {
                return Err(invalid(format!(
                    "a {len}-byte frame, past this reader's {MAX_FRAME}-byte guard"
                )));
            }
            let payload = self.wire[self.wire_off + at..self.wire_off + at + len].to_vec();
            self.wire_off += at + len;

            // §5.5: a control frame is a whole one, and never carries more than 125 bytes.
            let control = opcode & 0x8 != 0;
            if control && (!fin || len > 125) {
                return Err(invalid(format!(
                    "a fragmented or oversized control frame (opcode {opcode:#04x}, {len} bytes)"
                )));
            }

            match opcode {
                OPCODE_BINARY => {
                    if self.in_message {
                        return Err(invalid(
                            "a new data frame while a fragmented message was still open".into(),
                        ));
                    }
                    self.in_message = !fin;
                    self.ready.extend_from_slice(&payload);
                }
                OPCODE_CONTINUATION => {
                    if !self.in_message {
                        return Err(invalid(
                            "a continuation frame with no message to continue".into(),
                        ));
                    }
                    self.in_message = !fin;
                    self.ready.extend_from_slice(&payload);
                }
                OPCODE_TEXT => {
                    // This transport carries bytes; the engine's obfs wraps binary frames, and a
                    // text frame is a peer that thinks it is talking to something else.
                    return Err(invalid(
                        "a text frame, where this transport carries binary frames".into(),
                    ));
                }
                OPCODE_PING => self.queue_frame(OPCODE_PONG, &payload),
                OPCODE_PONG => {}
                OPCODE_CLOSE => {
                    // Answer the close, then report end of stream: the two directions end together
                    // in WebSocket, so there is nothing left to read either way.
                    if !self.closed {
                        self.queue_frame(OPCODE_CLOSE, &payload);
                        self.closed = true;
                    }
                    let _ = self.drain_out()?;
                }
                other => {
                    return Err(invalid(format!("a frame with opcode {other:#04x}")));
                }
            }
        }
    }
}

/// The framed stream. One object under one lock, like a TLS session and for the same reason: a frame
/// is assembled and masked as a unit, so two threads cannot each hold half of it.
pub struct WsStream {
    shared: Arc<Mutex<Ws>>,
}

/// Upgrade `inner` to a WebSocket and hand back the framed stream.
///
/// The handshake happens here, on a blocking transport with the dial's timeouts still in place, so
/// the caller can switch the socket to non-blocking afterwards and never meet a half-done upgrade.
pub fn connect(
    inner: Box<dyn Stream>,
    host: &str,
    path: &str,
    timeout: Duration,
) -> io::Result<Box<dyn Stream>> {
    let key = secret().map_err(io::Error::other)?;
    let request = handshake_request(host, path, &key);
    let mut inner = inner;
    inner.write_all(&request).map_err(|e| silent(timeout, e))?;
    inner.flush().map_err(|e| silent(timeout, e))?;
    read_handshake_response(&mut *inner, &key).map_err(|e| silent(timeout, e))?;

    let mut mask = [0u8; 4];
    getrandom::fill(&mut mask).map_err(|e| io::Error::other(e.to_string()))?;
    Ok(Box::new(WsStream {
        shared: Arc::new(Mutex::new(Ws::new(inner, mask))),
    }))
}

impl Read for WsStream {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        if out.is_empty() {
            return Ok(0);
        }
        let mut s = self.shared.lock().expect("websocket");
        loop {
            if let Some(n) = s.drain(out) {
                return Ok(n);
            }
            if s.closed {
                return Ok(0);
            }
            // A pong queued by the last parse goes out before we wait for more: a node that pings to
            // check liveness is answered without needing a write to happen for another reason.
            if s.out_off < s.out.len() {
                let _ = s.drain_out()?;
            }
            s.parse()?;
            if !s.ready.is_empty() || s.closed {
                continue;
            }
            match s.fill() {
                Ok(0) => {
                    // A clean end only if no frame was cut in half.
                    if s.partial() == 0 {
                        return Ok(0);
                    }
                    return Err(invalid("the socket ended inside a frame".into()));
                }
                Ok(_) => {}
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    return Err(io::ErrorKind::WouldBlock.into())
                }
                Err(e) => return Err(e),
            }
        }
    }
}

impl Write for WsStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        let mut s = self.shared.lock().expect("websocket");
        // Anything queued goes first - a pong, or the tail of a frame - and a would-block there is
        // not the caller's problem: the bytes are still ours, and `wants_write` reports them so the
        // poll loop comes back for them.
        if s.out_off < s.out.len() {
            let _ = s.drain_out()?;
        }
        if buf.is_empty() {
            return Ok(0);
        }
        s.queue_frame(OPCODE_BINARY, buf);
        let _ = s.drain_out()?;
        Ok(buf.len())
    }

    fn flush(&mut self) -> io::Result<()> {
        let mut s = self.shared.lock().expect("websocket");
        s.drain_out().map(|_| ())
    }
}

impl Stream for WsStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(WsStream {
            shared: Arc::clone(&self.shared),
        }))
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.shared
            .lock()
            .expect("websocket")
            .inner
            .set_nonblocking(on)
    }

    fn shareable_across_threads(&self) -> bool {
        // One framed session, both directions, under one lock. A blocking read on one thread would
        // hold that lock while the other waits to write - the deadlock a TLS session has, for the
        // same reason - so this is driven by `poll_pipe` and not by two threads.
        false
    }

    #[cfg(unix)]
    fn socket(&self) -> Option<crate::poller::Socket> {
        self.shared.lock().expect("websocket").inner.socket()
    }

    fn wants_write(&self) -> bool {
        // A frame that only half fitted, or a pong queued by a read, is output the poll loop has to
        // be told about: without this it would wait on readability alone and never retry the send.
        let s = self.shared.lock().expect("websocket");
        s.out_off < s.out.len()
    }

    fn shutdown_write(&self) -> io::Result<()> {
        let mut s = self.shared.lock().expect("websocket");
        // WebSocket has no half-close: a close frame ends the connection for both directions, which
        // is what the protocol offers in place of a FIN. It goes out before the transport's own
        // shutdown so the peer reads an end rather than a cut.
        if !s.closed {
            s.queue_frame(OPCODE_CLOSE, &[]);
            s.closed = true;
        }
        let _ = s.drain_out()?;
        s.inner.shutdown_write()
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::net::{TcpListener, TcpStream};

    /// RFC 6455 §1.3 works this key through by hand; it is the answer every implementation's
    /// handshake has to arrive at, which makes it the one vector that says the SHA-1 and the GUID
    /// are both right.
    #[test]
    fn the_accept_key_is_the_rfcs_own_example() {
        assert_eq!(
            accept_key("dGhlIHNhbXBsZSBub25jZQ=="),
            "s3pPLMBiTxaQ9kYGzzhZRbK+xOo="
        );
    }

    /// The key is 16 random bytes in base64: 24 characters, and two draws differ.
    #[test]
    fn the_key_is_sixteen_random_bytes_in_base64() {
        let a = secret().expect("random");
        let b = secret().expect("random");
        assert_eq!(a.len(), 24, "16 bytes in base64 with padding: {a}");
        assert!(a.ends_with("=="), "16 bytes leave one byte of padding: {a}");
        assert_ne!(a, b);
        // And the alphabet is base64's, not something that merely looks like it.
        assert!(a
            .trim_end_matches('=')
            .bytes()
            .all(|b| b.is_ascii_alphanumeric() || b == b'+' || b == b'/'));
    }

    #[test]
    fn base64_is_rfc_4648() {
        assert_eq!(base64(b""), "");
        assert_eq!(base64(b"f"), "Zg==");
        assert_eq!(base64(b"fo"), "Zm8=");
        assert_eq!(base64(b"foo"), "Zm9v");
        assert_eq!(base64(b"foob"), "Zm9vYg==");
        assert_eq!(base64(b"fooba"), "Zm9vYmE=");
        assert_eq!(base64(b"foobar"), "Zm9vYmFy");
        // The bytes RFC 6455 §1.3 hashes, which is the same table one layer up.
        assert_eq!(
            base64(&Sha1::digest(b"")[..]),
            "2jmj7l5rSw0yVb/vlWAYkK/YBwk="
        );
    }

    /// The frame header, against §5.7's own examples: 125 and below in one byte, 126 in three, and
    /// everything above in nine.
    #[test]
    fn the_frame_header_is_the_rfcs_own_layout() {
        // A masked text frame of "Hello", key 0x37fa213d: 0x81, 0x85, then the key.
        assert_eq!(
            header(OPCODE_TEXT, 5, Some([0x37, 0xfa, 0x21, 0x3d])),
            vec![0x81, 0x85, 0x37, 0xfa, 0x21, 0x3d]
        );
        // The same frame unmasked, which is what a server sends.
        assert_eq!(header(OPCODE_TEXT, 5, None), vec![0x81, 0x05]);
        // A 256-byte binary frame: the 16-bit form.
        assert_eq!(
            header(OPCODE_BINARY, 256, None),
            vec![0x82, 0x7E, 0x01, 0x00]
        );
        // 64 KiB: the 64-bit form.
        assert_eq!(
            header(OPCODE_BINARY, 65536, None),
            vec![0x82, 0x7F, 0, 0, 0, 0, 0, 0x01, 0x00, 0x00]
        );
        // A control frame carries FIN and a small length, and no mask unless one is asked for.
        assert_eq!(header(OPCODE_PING, 0, None), vec![0x89, 0x00]);
        assert_eq!(header(OPCODE_CLOSE, 2, None), vec![0x88, 0x02]);
    }

    /// §5.7's masked "Hello" is the header's key applied to the plaintext - so this is the vector
    /// that says the mask is applied at the right offset and with the right key.
    #[test]
    fn the_mask_is_the_rfcs_own_example() {
        let mut payload = *b"Hello";
        mask_in_place(&mut payload, [0x37, 0xfa, 0x21, 0x3d], 0);
        assert_eq!(payload, [0x7f, 0x9f, 0x4d, 0x51, 0x58]);
        // And the same bytes mask back, which is what makes it a cipher rather than a hash.
        mask_in_place(&mut payload, [0x37, 0xfa, 0x21, 0x3d], 0);
        assert_eq!(&payload, b"Hello");
        // An offset starts the key later, which is what an in-place frame with a header needs.
        let mut tail = *b"lo";
        mask_in_place(&mut tail, [0x37, 0xfa, 0x21, 0x3d], 3);
        assert_eq!(tail, [0x51, 0x58]);
    }

    #[test]
    fn the_request_is_the_shape_the_engine_writes() {
        let text = String::from_utf8(handshake_request("node.example", "/ws", "KEY")).unwrap();
        assert!(text.starts_with("GET /ws HTTP/1.1\r\n"), "{text:?}");
        assert!(text.contains("\r\nHost: node.example\r\n"), "{text:?}");
        assert!(text.contains("\r\nSec-WebSocket-Key: KEY\r\n"), "{text:?}");
        assert!(
            text.contains("\r\nSec-WebSocket-Version: 13\r\n"),
            "{text:?}"
        );
        assert!(text.contains("\r\nConnection: Upgrade\r\n"), "{text:?}");
        assert!(text.ends_with("\r\nUpgrade: websocket\r\n\r\n"), "{text:?}");
    }

    /// A node on a port of its own, driven by `serve`, which is handed the accepted socket.
    fn listening<F>(serve: F) -> (String, std::thread::JoinHandle<()>)
    where
        F: FnOnce(TcpStream) + Send + 'static,
    {
        let listener = TcpListener::bind("127.0.0.1:0").expect("bind");
        let addr = listener.local_addr().expect("addr").to_string();
        let handle = std::thread::spawn(move || {
            let (socket, _) = listener.accept().expect("accept");
            socket
                .set_read_timeout(Some(Duration::from_secs(5)))
                .expect("read timeout");
            serve(socket);
        });
        (addr, handle)
    }

    /// Read the upgrade request and check it, returning the client's key.
    fn read_request(s: &mut TcpStream) -> String {
        let mut head = Vec::new();
        let mut byte = [0u8; 1];
        while !head.ends_with(b"\r\n\r\n") {
            s.read_exact(&mut byte).expect("request");
            head.push(byte[0]);
        }
        let text = String::from_utf8(head).expect("ascii");
        assert!(text.starts_with("GET /ws HTTP/1.1\r\n"), "{text:?}");
        let key = text
            .lines()
            .find_map(|line| line.strip_prefix("Sec-WebSocket-Key: "))
            .expect("a key")
            .trim()
            .to_string();
        key
    }

    /// Answer the upgrade the way a server does, with the accept the key asks for.
    fn accept(s: &mut TcpStream, key: &str) {
        let answer = format!(
            "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n\
             Sec-WebSocket-Accept: {}\r\n\r\n",
            accept_key(key)
        );
        s.write_all(answer.as_bytes()).expect("answer");
        s.flush().expect("flush");
    }

    /// A server frame: unmasked, which is what a server must send.
    fn server_frame(opcode: u8, payload: &[u8], fin: bool) -> Vec<u8> {
        let mut out = header(opcode, payload.len(), None);
        if !fin {
            out[0] &= 0x7F;
        }
        out.extend_from_slice(payload);
        out
    }

    /// Read one client frame off the wire and unmask it, so a test can assert on what went out
    /// rather than on what the client says it sent.
    fn client_frame(s: &mut TcpStream) -> (u8, Vec<u8>) {
        let mut head = [0u8; 2];
        s.read_exact(&mut head).expect("frame head");
        assert_eq!(head[0] & 0x70, 0, "reserved bits are clear");
        assert_eq!(head[1] & 0x80, 0x80, "a client frame is masked");
        let mut key = [0u8; 4];
        s.read_exact(&mut key).expect("mask");
        let len = (head[1] & 0x7F) as usize;
        let len = match len {
            126 => {
                let mut b = [0u8; 2];
                s.read_exact(&mut b).expect("length");
                u16::from_be_bytes(b) as usize
            }
            127 => {
                let mut b = [0u8; 8];
                s.read_exact(&mut b).expect("length");
                u64::from_be_bytes(b) as usize
            }
            n => n,
        };
        let mut payload = vec![0u8; len];
        s.read_exact(&mut payload).expect("payload");
        mask_in_place(&mut payload, key, 0);
        (head[0] & 0x0F, payload)
    }

    /// Dial through the framing layer against a node built here, and hand the connection back.
    fn connected<F>(serve: F) -> (Box<dyn Stream>, std::thread::JoinHandle<()>)
    where
        F: FnOnce(TcpStream) + Send + 'static,
    {
        let (addr, server) = listening(serve);
        let tcp = TcpStream::connect(&addr).expect("connect");
        tcp.set_read_timeout(Some(Duration::from_secs(5))).unwrap();
        tcp.set_write_timeout(Some(Duration::from_secs(5))).unwrap();
        let ws = connect(
            Box::new(crate::io_util::TcpStreamBox(tcp)),
            "node.example",
            "/ws",
            Duration::from_secs(5),
        )
        .expect("the handshake completes");
        (ws, server)
    }

    /// The whole upgrade, and then a payload in both directions: what the caller writes is one masked
    /// binary frame, and what the node frames back arrives as bytes.
    #[test]
    fn the_handshake_and_a_payload_both_directions() {
        let (ws, server) = connected(|mut s| {
            let key = read_request(&mut s);
            accept(&mut s, &key);
            let (opcode, payload) = client_frame(&mut s);
            assert_eq!(opcode, OPCODE_BINARY, "the obfs wraps in binary frames");
            assert_eq!(payload, b"ping");
            // Answer in two frames, the second a continuation, to check both are concatenated.
            s.write_all(&server_frame(OPCODE_BINARY, b"po", false))
                .unwrap();
            s.write_all(&server_frame(OPCODE_CONTINUATION, b"ng", true))
                .unwrap();
            s.flush().unwrap();
        });

        let mut ws = ws;
        ws.write_all(b"ping").expect("write");
        ws.flush().expect("flush");
        let mut got = [0u8; 4];
        ws.read_exact(&mut got).expect("read");
        assert_eq!(&got, b"pong", "the two frames are one byte stream");
        server.join().expect("the node thread");
    }

    /// A node that answers the upgrade with the wrong accept is refused: that value is the only proof
    /// the peer understood the upgrade, and a client that skipped it would read a body as frames.
    #[test]
    fn a_wrong_accept_is_refused() {
        let (addr, server) = listening(|mut s| {
            let _ = read_request(&mut s);
            s.write_all(
                b"HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n\
                  Connection: Upgrade\r\nSec-WebSocket-Accept: nope\r\n\r\n",
            )
            .unwrap();
            s.flush().unwrap();
        });
        let tcp = TcpStream::connect(&addr).expect("connect");
        let e = connect(
            Box::new(crate::io_util::TcpStreamBox(tcp)),
            "h",
            "/ws",
            Duration::from_secs(5),
        )
        .err()
        .expect("refused");
        assert!(e.to_string().contains("Sec-WebSocket-Accept"), "got: {e}");
        server.join().expect("the node thread");
    }

    /// A node that refuses the upgrade, or answers with an extension that was never offered, is
    /// named rather than read as frames.
    #[test]
    fn a_refusal_and_an_unoffered_extension_are_named() {
        let (addr, server) = listening(|mut s| {
            let _ = read_request(&mut s);
            s.write_all(b"HTTP/1.1 403 Forbidden\r\nContent-Length: 0\r\n\r\n")
                .unwrap();
            s.flush().unwrap();
        });
        let tcp = TcpStream::connect(&addr).expect("connect");
        let e = connect(
            Box::new(crate::io_util::TcpStreamBox(tcp)),
            "h",
            "/ws",
            Duration::from_secs(5),
        )
        .err()
        .expect("refused");
        assert!(
            e.to_string().contains("did not switch protocols"),
            "got: {e}"
        );
        server.join().expect("the node thread");

        let (addr, server) = listening(|mut s| {
            let key = read_request(&mut s);
            let answer = format!(
                "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n\
                 Sec-WebSocket-Extensions: permessage-deflate\r\n\
                 Sec-WebSocket-Accept: {}\r\n\r\n",
                accept_key(&key)
            );
            s.write_all(answer.as_bytes()).unwrap();
            s.flush().unwrap();
        });
        let tcp = TcpStream::connect(&addr).expect("connect");
        let e = connect(
            Box::new(crate::io_util::TcpStreamBox(tcp)),
            "h",
            "/ws",
            Duration::from_secs(5),
        )
        .err()
        .expect("refused");
        assert!(e.to_string().contains("not offered"), "got: {e}");
        server.join().expect("the node thread");
    }

    /// A ping is answered with a pong carrying the same payload, and neither the ping nor the pong
    /// becomes part of the byte stream (§5.5 allows a control frame to sit between data frames).
    #[test]
    fn a_ping_is_answered_without_disturbing_the_stream() {
        let (ws, server) = connected(|mut s| {
            let key = read_request(&mut s);
            accept(&mut s, &key);
            s.write_all(&server_frame(OPCODE_BINARY, b"a", true))
                .unwrap();
            s.write_all(&server_frame(OPCODE_PING, b"hi", true))
                .unwrap();
            s.write_all(&server_frame(OPCODE_BINARY, b"b", true))
                .unwrap();
            s.flush().unwrap();
            // The answer is a frame the client sends, so only the node can see it: a masked pong
            // carrying the ping's payload back.
            let (opcode, payload) = client_frame(&mut s);
            assert_eq!(opcode, OPCODE_PONG, "a ping is answered with a pong");
            assert_eq!(payload, b"hi", "and the payload comes back with it");
        });

        let mut ws = ws;
        let mut got = Vec::new();
        let mut byte = [0u8; 1];
        while got.len() < 2 {
            ws.read_exact(&mut byte).expect("read");
            got.push(byte[0]);
        }
        assert_eq!(got, b"ab", "the ping's payload is not part of the stream");
        // The pong was queued when the ping was read, not sent from inside the read: this stream is
        // driven by a poll loop, and a read that answered a ping by writing would block a flow whose
        // socket is momentarily not writable. So it leaves on the next write or flush, and until then
        // `wants_write` is what tells the loop there is output owed.
        assert!(
            ws.wants_write(),
            "the queued pong is output the loop must wait for"
        );
        ws.flush().expect("flush");
        assert!(!ws.wants_write(), "and it is gone once it has gone");
        server.join().expect("the node thread");
    }

    /// A text frame, a masked server frame, and a frame with reserved bits are each refused: none of
    /// them is a byte stream's frame, and reading one as if it were would be guessing.
    #[test]
    fn frames_that_are_not_this_transports_are_refused() {
        for (name, frame, wanted) in [
            (
                "text",
                server_frame(OPCODE_TEXT, b"hello", true),
                "text frame",
            ),
            ("reserved bits", vec![0xC2u8, 0x01, 0x00], "reserved bits"),
            (
                "masked",
                vec![0x82, 0x81, 0x11, 0x22, 0x33, 0x44, 0x00],
                "masked frame",
            ),
            ("unknown opcode", vec![0x83, 0x00], "opcode 0x03"),
        ] {
            let (ws, server) = connected(move |mut s| {
                let key = read_request(&mut s);
                accept(&mut s, &key);
                s.write_all(&frame).unwrap();
                s.flush().unwrap();
            });
            let mut ws = ws;
            let mut byte = [0u8; 1];
            let e = ws.read_exact(&mut byte).expect_err("refused");
            assert!(
                e.to_string().contains(wanted),
                "{name}: expected {wanted:?}, got: {e}"
            );
            server.join().expect("the node thread");
        }
    }

    /// A close frame ends the stream: the reader reports end of stream rather than erroring, which is
    /// what "the peer is done" looks like in a protocol whose two directions end together.
    #[test]
    fn a_close_ends_the_stream() {
        let (ws, server) = connected(|mut s| {
            let key = read_request(&mut s);
            accept(&mut s, &key);
            s.write_all(&server_frame(OPCODE_BINARY, b"bye", true))
                .unwrap();
            s.write_all(&server_frame(OPCODE_CLOSE, &[], true)).unwrap();
            s.flush().unwrap();
        });
        let mut ws = ws;
        let mut got = [0u8; 3];
        ws.read_exact(&mut got)
            .expect("the payload before the close");
        assert_eq!(&got, b"bye");
        let mut byte = [0u8; 1];
        assert_eq!(ws.read(&mut byte).expect("clean end"), 0);
        server.join().expect("the node thread");
    }

    /// The framing is one session, so it cannot be split into two halves - and the flag that says so
    /// is what keeps the two-thread relay from ever asking.
    #[test]
    fn the_framing_is_not_split_across_threads() {
        let (ws, server) = connected(|mut s| {
            let key = read_request(&mut s);
            accept(&mut s, &key);
            // Hold the connection open so the stream exists while the flags are read.
            let mut byte = [0u8; 1];
            let _ = s.read(&mut byte);
        });
        assert!(
            !ws.shareable_across_threads(),
            "a framed session is driven by poll_pipe, not by two threads"
        );
        // It can still be duplicated - the halves share the session rather than copying it - which is
        // what the relay's single-threaded driver and the flush-on-drop path both need.
        let twin = ws.dup().expect("dup shares the session");
        assert!(!twin.shareable_across_threads());
        assert!(
            ws.socket().is_some(),
            "the descriptor is the inner transport's"
        );
        drop(twin);
        drop(ws);
        server.join().expect("the node thread");
    }

    /// A node that goes quiet is reported as silence within the dial's allowance, not left to the
    /// operating system's patience - the same window assertion the other outbounds use.
    #[test]
    fn a_silent_node_is_reported_as_silence() {
        let (addr, server) = listening(|s| {
            std::thread::sleep(Duration::from_secs(10));
            drop(s);
        });
        let tcp = TcpStream::connect(&addr).expect("connect");
        // The allowance is the socket's own read timeout here, because the handshake reads while the
        // socket is still blocking.
        tcp.set_read_timeout(Some(Duration::from_millis(300)))
            .unwrap();
        let started = std::time::Instant::now();
        let e = connect(
            Box::new(crate::io_util::TcpStreamBox(tcp)),
            "h",
            "/ws",
            Duration::from_millis(300),
        )
        .err()
        .expect("refused");
        let elapsed = started.elapsed();
        assert_eq!(e.kind(), io::ErrorKind::TimedOut, "got: {e}");
        assert!(e.to_string().contains("said nothing"), "got: {e}");
        assert!(
            elapsed >= Duration::from_millis(250),
            "it gave up in {elapsed:?}, before the allowance could have run out"
        );
        assert!(
            elapsed < Duration::from_secs(3),
            "it took {elapsed:?}, which is the operating system's patience rather than the allowance"
        );
        drop(server);
    }
}
