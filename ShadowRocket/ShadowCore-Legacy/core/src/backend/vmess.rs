//! U2: the VMess and VLESS backends - one registry entry, two protocols.
//!
//! The author has one class here too (`DLWVmessBackend`), which is why the
//! registry's two type strings share one builder. Below the class the engine
//! keeps one C object per protocol, and the wrappers here are their shape: the
//! head goes out once through `backendWriteVmessData` / `backendWriteVlessData`,
//! and the read side is a state machine - the author's `backendReadData:state:`
//! - rather than a chain of readers.
//!
//! Each wrapper owns its buffers, which is not a style choice: a chunk that
//! arrives in pieces has to be reassembled rather than decoded twice, because the
//! socket is non-blocking on purpose. That is the same contract `SsStream` keeps,
//! and it is what lets `poll_pipe` drive one of these.

use super::{Backend, Server};
use crate::backend::vless_enc;
use crate::io_util::{Stream, TcpStreamBox};
use crate::tls;
use crate::vmess::{self, Chunked, Keys, CMD_MUX, CMD_TCP, RESP_LEN_RECORD};
use std::io::{self, Read, Write};
use std::sync::{Arc, Mutex};
use std::time::Duration;

/// Plaintext one chunk carries. The format's length field is sixteen bits; 16 KiB
/// is what the record codecs elsewhere use and it keeps a chunk inside one
/// segment.
const MAX_CHUNK: usize = 16 * 1024;

/// How much one read may pull off the socket.
const READ_CHUNK: usize = 16 * 1024;

/// A 16-byte authentication tag, which is what every sealed record here adds.
const TAG: usize = 16;

fn invalid(e: String) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, e)
}

/// The current time as the protocol counts it.
fn now_secs() -> i64 {
    std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .map(|d| d.as_secs() as i64)
        .unwrap_or(0)
}

/// The socket a node speaks through, before any of this backend's framing touches
/// it. TLS is opened here rather than later so the handshake is complete before
/// the relay can hand the stream to a poll loop, which is the same contract the
/// Trojan backend keeps.
/// Whether a dial target is the XUDP name rather than a destination.
///
/// A datagram flow is asked for by dialling `v1.mux.cool:666` (`crate::xudp`), which is the same trick the
/// UoT framings use with their own name: the caller says what it wants by the name it dials, and the
/// backend is what has to notice. What differs is the command byte - `Mux` rather than `TCP` - and
/// without that the node would try to open a *connection* to a name that is not an address.
/// Whether this dial is asking for a mux connection rather than for a host.
///
/// The name is the discriminator both Xray and v2ray use, and the port is what a server switches on, so
/// a target that starts with the magic name is a stream to open on the node's own mux session - which is
/// what `backend/mux.rs` dials when a node is configured with `mux=1`.
pub fn xudp_target(target: &str) -> bool {
    target.starts_with(crate::xudp::MAGIC)
}

/// A conversation id for one mKCP connection.
///
/// Xray does the same thing and for the same reason: the listener demultiplexes by this number
/// (`listener.go` reads it off the first segment), so it only has to be different from the other
/// connections a client has open at the same moment - a counter, truncated to the sixteen bits the
/// field has. Xray's own client reaches it with `atomic.AddUint32(&globalConv, 1)`.
fn next_conversation() -> u16 {
    use std::sync::atomic::{AtomicU32, Ordering};
    static CONV: AtomicU32 = AtomicU32::new(1);
    (CONV.fetch_add(1, Ordering::Relaxed) & 0xFFFF) as u16
}

fn open_socket(srv: &Server, timeout: Duration) -> io::Result<Box<dyn Stream>> {
    // mKCP is a datagram transport: there is no TCP connect to make, and what the caller gets back
    // is the reliable layer over a UDP socket. A node that asks for TLS *over* mKCP is refused by
    // name rather than silently losing one of the two: `tls::connect` takes a socket, so the layer
    // order would have to be mKCP below TLS rather than above it, and this kernel has no such shape
    // yet. Xray writes it as `network: "kcp"` with `security: "tls"`.
    if srv.kcp {
        if srv.tls {
            return Err(io::Error::new(
                io::ErrorKind::Unsupported,
                "mKCP with TLS over it is not implemented: TLS would have to sit above this stream, \
                 and the kernel has no transport chain that can do that yet",
            ));
        }
        let conv = next_conversation();
        let tune = crate::mkcp_conn::Tune {
            // The node's own `kcpSettings`, plus the two keys its FEC is asked for under.
            datashard: srv.datashard,
            parityshard: srv.parityshard,
            ..srv.kcp_tune.clone()
        };
        // The shard counts the node asks for are checked here rather than ignored: `mkcp_fec` is the one
        // answer to whether a pair can be made at all.
        if let Some((data, parity)) = tune.shards() {
            crate::mkcp_fec::Encoder::new(data, parity)
                .and_then(|_| crate::mkcp_fec::Decoder::new(data, parity))
                .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        }
        // And so is the header's name: a shape this kernel has no obfuscation for is refused rather than
        // leaving the connection bare, which is the failure that would matter - the peer would be looking
        // for a header and find a KCP packet.
        tune.obfs()
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        return Ok(Box::new(crate::backend::mkcp::MkcpStream::connect(
            &srv.host, srv.port, conv, tune,
        )?));
    }
    let tcp = crate::backend::connect_to_node(srv.front.as_ref(), &srv.host, srv.port, timeout)?;
    tcp.set_nodelay(true).ok();
    // The handshake is completed here, so both timeouts are set first: a node that accepts and then says
    // nothing fails here rather than holding the caller.
    tcp.set_read_timeout(Some(timeout)).ok();
    tcp.set_write_timeout(Some(timeout)).ok();
    if !srv.tls {
        return Ok(Box::new(TcpStreamBox(tcp)));
    }
    let sni = if srv.sni.is_empty() {
        srv.host.clone()
    } else {
        srv.sni.clone()
    };
    let roots = Arc::new(tls::pinned_roots(&srv.cert)?);
    Ok(Box::new(tls::connect(tcp, &sni, roots)?))
}

/// Push queued ciphertext. A partial write keeps the tail rather than losing a
/// record that only half fits.
fn write_pending(inner: &mut dyn Stream, out: &mut Vec<u8>, off: &mut usize) -> io::Result<()> {
    while *off < out.len() {
        match inner.write(&out[*off..]) {
            // Not an error: a session whose own buffer is full accepts nothing
            // rather than reporting would-block, and the caller must back off.
            Ok(0) => return Ok(()),
            Ok(n) => *off += n,
            Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => return Ok(()),
            Err(e) => return Err(e),
        }
    }
    out.clear();
    *off = 0;
    Ok(())
}

/// Drop consumed bytes once nothing ahead of the cursor is needed. Every cursor
/// here moves as bytes are consumed, so this is always safe to call.
fn compact(wire: &mut Vec<u8>, off: &mut usize) {
    if *off == 0 {
        return;
    }
    if *off == wire.len() {
        wire.clear();
    } else {
        wire.drain(..*off);
    }
    *off = 0;
}

/// Registry entry for both type strings this class serves.
pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    if srv.host.is_empty() || srv.port == 0 {
        return Err(format!("{} needs a host and a port", srv.kind));
    }
    if srv.tls && srv.cert.is_empty() {
        return Err(format!(
            "{} over TLS needs a pinned certificate (cert= or \"cert\"); public roots are not \
             bundled yet",
            srv.kind
        ));
    }
    // A uuid is this backend's credential, and this subset of DLWServer has one
    // credential field, so it lives where the other backends keep theirs. A real
    // Shadowrocket config spells the field `uuid`; widening the subset is its own
    // change and is not smuggled in here.
    let uuid = vmess::parse_uuid(&srv.password)?;
    match srv.kind.as_str() {
        "Vmess" => {
            let security = if srv.method.is_empty() {
                "aes-128-gcm"
            } else {
                srv.method.as_str()
            };
            if security != "aes-128-gcm" {
                return Err(format!(
                    "VMess security {security:?} is not implemented; aes-128-gcm is, and the others \
                     (chacha20-poly1305, none) each need their own chunk transform rather than a \
                     different key"
                ));
            }
            Ok(Box::new(Vmess {
                srv: srv.clone(),
                uuid,
            }))
        }
        "VLESS" => {
            // The encryption layer is built once per node and not once per flow: a ticket it earns is
            // the node's, and a fresh one per dial would spend a handshake on every request.
            let enc = if srv.encryption.trim().is_empty() {
                None
            } else {
                Some(Arc::new(vless_enc::Client::new(&srv.encryption)?))
            };
            Ok(Box::new(Vless {
                srv: srv.clone(),
                uuid,
                enc,
            }))
        }
        other => Err(format!(
            "{other} is not one of the two protocols this backend serves"
        )),
    }
}

struct Vmess {
    srv: Server,
    uuid: [u8; 16],
}

impl Backend for Vmess {
    fn name(&self) -> &str {
        "Vmess"
    }

    fn dial(&self, target: &str, timeout: Duration) -> io::Result<Box<dyn Stream>> {
        let command = if xudp_target(target) {
            CMD_MUX
        } else {
            CMD_TCP
        };
        let (head, keys) =
            vmess::request_header_with(&self.uuid, target, now_secs(), command).map_err(invalid)?;
        let mut inner = open_socket(&self.srv, timeout)?;
        // The header is the first thing on the wire, and the body's first chunk
        // follows it without a gap - which is what the author's
        // `backendEncodePacketWithBuffer:` plus `backendWriteVmessData` produce.
        inner.write_all(&head)?;
        inner.flush()?;
        Ok(Box::new(VmessStream::new(inner, keys).map_err(invalid)?))
    }
}

struct Vless {
    srv: Server,
    uuid: [u8; 16],
    /// The encryption layer, when the configuration names one (VLESS Encryption, §6.2 corrected).
    ///
    /// Shared rather than owned because the ticket it caches belongs to the node, so every flow
    /// through the node reaches the same instance even though `Backend` is not cloneable.
    enc: Option<Arc<vless_enc::Client>>,
}

impl Backend for Vless {
    fn name(&self) -> &str {
        "VLESS"
    }

    fn dial(&self, target: &str, timeout: Duration) -> io::Result<Box<dyn Stream>> {
        let command = if xudp_target(target) {
            CMD_MUX
        } else {
            CMD_TCP
        };
        let head = crate::vless::request_head_with(&self.uuid, target, command).map_err(invalid)?;
        let inner = open_socket(&self.srv, timeout)?;
        // The encryption handshake runs *before* the VLESS head, which is the whole point of the
        // layer: what the head carries - the uuid and the target - is what it hides.
        let mut out: Box<dyn Stream> = match &self.enc {
            Some(enc) => Box::new(enc.handshake(inner)?),
            None => inner,
        };
        out.write_all(&head)?;
        out.flush()?;
        Ok(Box::new(VlessStream::new(out)))
    }
}

/// The write direction: a chunk sender and the ciphertext that has not reached
/// the socket yet.
struct WriteSide {
    sender: Chunked,
    out: Vec<u8>,
    out_off: usize,
}

/// Where the read side is. This is `backendReadData:state:` written down: the
/// response head arrives in two sealed pieces and the body arrives as sealed
/// chunks, so what comes next is known before it is read.
enum In {
    HeadLen,
    HeadPayload(usize),
    Body,
}

struct ReadSide {
    keys: Keys,
    state: In,
    receiver: Chunked,
    /// Bytes read but not yet consumed as a whole record.
    wire: Vec<u8>,
    wire_off: usize,
    /// Set once a chunk's length is decoded, so a payload split across reads is
    /// reassembled instead of a second length being expected.
    awaiting: Option<usize>,
    /// Decrypted bytes not yet handed to the caller.
    plain: Vec<u8>,
    off: usize,
}

/// A VMess connection. `dup` shares the state because a relay uses each half in
/// one direction only, so the locks are uncontended.
pub struct VmessStream {
    inner: Box<dyn Stream>,
    w: Arc<Mutex<WriteSide>>,
    r: Arc<Mutex<ReadSide>>,
}

/// What one pass over the read side produced.
enum Decoded {
    /// A payload is waiting in `plain`.
    Plain,
    /// More bytes are needed before anything can be decoded.
    Need,
}

impl VmessStream {
    fn new(inner: Box<dyn Stream>, keys: Keys) -> Result<VmessStream, String> {
        let sender = Chunked::new(keys.body_key, keys.body_iv)?;
        let receiver = Chunked::new(keys.resp_key, keys.resp_iv)?;
        Ok(VmessStream {
            inner,
            w: Arc::new(Mutex::new(WriteSide {
                sender,
                out: Vec::new(),
                out_off: 0,
            })),
            r: Arc::new(Mutex::new(ReadSide {
                keys,
                state: In::HeadLen,
                receiver,
                wire: Vec::new(),
                wire_off: 0,
                awaiting: None,
                plain: Vec::new(),
                off: 0,
            })),
        })
    }
}

/// Take one record as far as the bytes in hand allow.
fn try_decode(r: &mut ReadSide) -> Result<Decoded, String> {
    loop {
        match r.state {
            In::HeadLen => {
                if r.wire.len() - r.wire_off < RESP_LEN_RECORD {
                    compact(&mut r.wire, &mut r.wire_off);
                    return Ok(Decoded::Need);
                }
                let mut rec = [0u8; RESP_LEN_RECORD];
                rec.copy_from_slice(&r.wire[r.wire_off..r.wire_off + RESP_LEN_RECORD]);
                r.wire_off += RESP_LEN_RECORD;
                let len = vmess::open_response_len(&r.keys, &rec)?;
                r.state = In::HeadPayload(len);
            }
            In::HeadPayload(len) => {
                let need = len + TAG;
                if r.wire.len() - r.wire_off < need {
                    compact(&mut r.wire, &mut r.wire_off);
                    return Ok(Decoded::Need);
                }
                let rec = r.wire[r.wire_off..r.wire_off + need].to_vec();
                r.wire_off += need;
                // This is the one check the protocol offers that the node read
                // *this* request rather than merely accepting a connection.
                vmess::open_response_head(&r.keys, &rec)?;
                r.state = In::Body;
                compact(&mut r.wire, &mut r.wire_off);
            }
            In::Body => {
                let len = match r.awaiting {
                    Some(n) => n,
                    None => {
                        if r.wire.len() - r.wire_off < 2 {
                            compact(&mut r.wire, &mut r.wire_off);
                            return Ok(Decoded::Need);
                        }
                        let n = u16::from_be_bytes([r.wire[r.wire_off], r.wire[r.wire_off + 1]])
                            as usize;
                        r.wire_off += 2;
                        r.awaiting = Some(n);
                        n
                    }
                };
                // A body chunk's prefix already counts the tag, unlike the response
                // head's length record, whose decrypted value counts the plaintext.
                let need = len;
                if r.wire.len() - r.wire_off < need {
                    compact(&mut r.wire, &mut r.wire_off);
                    return Ok(Decoded::Need);
                }
                let rec = r.wire[r.wire_off..r.wire_off + need].to_vec();
                r.wire_off += need;
                r.awaiting = None;
                let plain = r.receiver.open(&rec)?;
                r.plain.clear();
                r.plain.extend_from_slice(&plain);
                r.off = 0;
                compact(&mut r.wire, &mut r.wire_off);
                if r.plain.is_empty() {
                    // A zero-length chunk carries nothing; keep reading rather
                    // than reporting an end that has not happened.
                    continue;
                }
                return Ok(Decoded::Plain);
            }
        }
    }
}

fn fill(r: &mut ReadSide, inner: &mut dyn Stream) -> io::Result<usize> {
    let mut buf = [0u8; READ_CHUNK];
    let n = inner.read(&mut buf)?;
    r.wire.extend_from_slice(&buf[..n]);
    Ok(n)
}

impl Read for VmessStream {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        if out.is_empty() {
            return Ok(0);
        }
        let mut r = self.r.lock().expect("read side");
        loop {
            if r.off < r.plain.len() {
                let n = out.len().min(r.plain.len() - r.off);
                out[..n].copy_from_slice(&r.plain[r.off..r.off + n]);
                r.off += n;
                return Ok(n);
            }
            match try_decode(&mut r).map_err(invalid)? {
                Decoded::Plain => continue,
                Decoded::Need => {}
            }
            match fill(&mut r, &mut *self.inner) {
                Ok(0) => {
                    // Clean only if nothing is half-read; a record that stops
                    // mid-way is a cut stream, not an end.
                    if r.wire.len() == r.wire_off {
                        return Ok(0);
                    }
                    return Err(invalid("stream ended inside a record".into()));
                }
                Ok(_) => {}
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    return Err(io::ErrorKind::WouldBlock.into());
                }
                Err(e) => return Err(e),
            }
        }
    }
}

impl Write for VmessStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        let mut guard = self.w.lock().expect("write side");
        let w: &mut WriteSide = &mut guard;
        // Anything still queued goes first. If it cannot, the caller keeps its
        // plaintext (the F5 layer retains it) and the order is preserved.
        if !w.out.is_empty() {
            write_pending(&mut *self.inner, &mut w.out, &mut w.out_off)?;
            if !w.out.is_empty() {
                return Ok(0);
            }
        }
        let n = buf.len().min(MAX_CHUNK);
        // Sealed straight into the queue, so a chunk costs no allocation.
        w.sender.seal_into(&buf[..n], &mut w.out).map_err(invalid)?;
        write_pending(&mut *self.inner, &mut w.out, &mut w.out_off)?;
        // The plaintext is ours now: the ciphertext is queued or already gone.
        Ok(n)
    }

    fn flush(&mut self) -> io::Result<()> {
        let mut guard = self.w.lock().expect("write side");
        let w: &mut WriteSide = &mut guard;
        write_pending(&mut *self.inner, &mut w.out, &mut w.out_off)
    }
}

impl Stream for VmessStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(VmessStream {
            inner: self.inner.dup()?,
            w: Arc::clone(&self.w),
            r: Arc::clone(&self.r),
        }))
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.inner.set_nonblocking(on)
    }

    #[cfg(unix)]
    fn socket(&self) -> Option<crate::poller::Socket> {
        // The framing is ours; the descriptor is the node's socket (or the TLS
        // session's), and that is what a poll loop has to watch.
        self.inner.socket()
    }

    fn wants_write(&self) -> bool {
        let queued = match self.w.lock() {
            Ok(w) => !w.out.is_empty(),
            Err(_) => false,
        };
        queued || self.inner.wants_write()
    }

    fn shutdown_write(&self) -> io::Result<()> {
        // Half-close is the end of the body here: the protocol has no end marker
        // for a stream transfer, so the FIN is what says the request is over. The
        // queue is pushed first, or the peer would see a cut mid-chunk.
        if let Ok(mut guard) = self.w.lock() {
            let w: &mut WriteSide = &mut guard;
            if let Ok(mut same) = self.inner.dup() {
                let _ = write_pending(&mut *same, &mut w.out, &mut w.out_off);
            }
        }
        self.inner.shutdown_write()
    }
}

/// How much of the response head has been consumed. VLESS puts a head on the wire
/// too, and it has to be gone before the caller sees a body byte.
enum Head {
    /// `[version][addons length]`: the length is only known once both are in.
    Length,
    /// The addons block itself, which this implementation never sends but must
    /// still skip if a node does.
    Addons(u8),
    Done,
}

struct VlessRead {
    state: Head,
    wire: Vec<u8>,
    off: usize,
}

/// A VLESS connection: the head is a prefix on the way in, and the body is the
/// transport's business.
pub struct VlessStream {
    inner: Box<dyn Stream>,
    r: Arc<Mutex<VlessRead>>,
}

impl VlessStream {
    fn new(inner: Box<dyn Stream>) -> VlessStream {
        VlessStream {
            inner,
            r: Arc::new(Mutex::new(VlessRead {
                state: Head::Length,
                wire: Vec::new(),
                off: 0,
            })),
        }
    }
}

/// Consume the response head, reading from the peer as needed. Would-block is the
/// caller's to handle, which is why it is not swallowed here.
fn strip_head(r: &mut VlessRead, inner: &mut dyn Stream) -> io::Result<()> {
    while !matches!(r.state, Head::Done) {
        let need = match r.state {
            Head::Length => 2,
            Head::Addons(n) => n as usize,
            Head::Done => break,
        };
        if r.wire.len() - r.off < need {
            let mut buf = [0u8; READ_CHUNK];
            let n = inner.read(&mut buf)?;
            if n == 0 {
                return Err(invalid("the peer closed before its response head".into()));
            }
            r.wire.extend_from_slice(&buf[..n]);
            continue;
        }
        match r.state {
            Head::Length => {
                let addons = r.wire[r.off + 1];
                r.off += 2;
                r.state = if addons == 0 {
                    Head::Done
                } else {
                    Head::Addons(addons)
                };
            }
            Head::Addons(_) => {
                r.off += need;
                r.state = Head::Done;
            }
            Head::Done => {}
        }
    }
    compact(&mut r.wire, &mut r.off);
    Ok(())
}

impl Read for VlessStream {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        if out.is_empty() {
            return Ok(0);
        }
        let mut guard = self.r.lock().expect("read side");
        // A reborrow so the two fields below can be borrowed one at a time: field
        // splitting does not reach through a guard's `DerefMut`.
        let r: &mut VlessRead = &mut guard;
        strip_head(r, &mut *self.inner)?;
        if r.off < r.wire.len() {
            let n = out.len().min(r.wire.len() - r.off);
            out[..n].copy_from_slice(&r.wire[r.off..r.off + n]);
            r.off += n;
            compact(&mut r.wire, &mut r.off);
            return Ok(n);
        }
        // Nothing buffered: from here the body is a pass-through, which is what
        // an identity transform means.
        self.inner.read(out)
    }
}

impl Write for VlessStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        self.inner.write(buf)
    }

    fn flush(&mut self) -> io::Result<()> {
        self.inner.flush()
    }
}

impl Stream for VlessStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(VlessStream {
            inner: self.inner.dup()?,
            r: Arc::clone(&self.r),
        }))
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.inner.set_nonblocking(on)
    }

    #[cfg(unix)]
    fn socket(&self) -> Option<crate::poller::Socket> {
        self.inner.socket()
    }

    fn wants_write(&self) -> bool {
        self.inner.wants_write()
    }

    fn shutdown_write(&self) -> io::Result<()> {
        self.inner.shutdown_write()
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// The body the origin serves, asserted on rather than counted.
    const MARKER: &[u8] = b"SHADOWCORE_SS_OK";

    fn node(kind: &str) -> Server {
        Server {
            kind: kind.into(),
            host: "127.0.0.1".into(),
            port: 1080,
            password: "de305d54-75b4-431b-adb2-eb6b9e546014".into(),
            ..Server::default()
        }
    }

    /// One request up and a body back down, through a node this project did not
    /// write.
    ///
    /// That the peer is independent is the whole point: these two protocols carry
    /// their own crypto, and a server built from the same notes as the client would
    /// agree with a shared misunderstanding. Xray is a production implementation
    /// nobody here wrote, and it is a peer rather than a dependency - nothing under
    /// `core/` links or imports it.
    fn reaches_through(kind: &str, env_var: &str) {
        let addr = std::env::var(env_var).unwrap_or_else(|_| panic!("set {env_var}=host:port"));
        let uuid = std::env::var("SHADOWCORE_INTEROP_UUID").expect("set the node's uuid");
        let target = std::env::var("SHADOWCORE_INTEROP_TARGET").expect("set the origin address");
        let (host, port) = addr.split_once(':').expect("host:port");

        let mut srv = node(kind);
        srv.host = host.into();
        srv.port = port.parse().expect("port");
        srv.password = uuid;
        let backend = new(&srv).expect("backend");

        let mut conn = backend.dial(&target, Duration::from_secs(5)).expect("dial");
        conn.write_all(format!("GET / HTTP/1.0\r\nHost: {target}\r\n\r\n").as_bytes())
            .expect("request");
        conn.flush().expect("flush");

        // Exit on the marker, never on a byte count: a count once reported a lost
        // packet that had not been lost, because the response head is longer than
        // the body it was counting.
        let mut got = Vec::new();
        let mut buf = [0u8; 4096];
        loop {
            match conn.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    got.extend_from_slice(&buf[..n]);
                    if got.windows(MARKER.len()).any(|w| w == MARKER) {
                        break;
                    }
                }
                Err(e) => panic!("{kind}: read through the node: {e}"),
            }
        }
        assert!(
            got.windows(MARKER.len()).any(|w| w == MARKER),
            "{kind}: the body never arrived; {} bytes came back",
            got.len()
        );
    }

    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn vless_carries_a_body_both_ways_through_a_node() {
        reaches_through("VLESS", "SHADOWCORE_VLESS_INTEROP");
    }

    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn vmess_carries_a_body_both_ways_through_a_node() {
        reaches_through("Vmess", "SHADOWCORE_VMESS_INTEROP");
    }

    /// VLESS Encryption against Xray - the implementation the construction comes from, so this is
    /// the only thing that can say whether §6.2's corrected form was built right.
    ///
    /// Two rounds on purpose. The first does the full forward-secrecy handshake and earns a ticket;
    /// the second is asked to resume from it, which reads the node's random half where the first
    /// read its padding. One round would leave that whole path unexercised, and it is the one path a
    /// client keeps using after its first connection.
    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn vless_enc_carries_a_body_both_ways_through_a_node() {
        let addr = std::env::var("SHADOWCORE_VLESS_ENC_INTEROP").expect("set it to host:port");
        let key = std::env::var("SHADOWCORE_VLESS_ENC_KEY").expect("set the client's key");
        let uuid = std::env::var("SHADOWCORE_INTEROP_UUID").expect("set the node's uuid");
        let target = std::env::var("SHADOWCORE_INTEROP_TARGET").expect("set the origin address");
        let (host, port) = addr.split_once(':').expect("host:port");

        let mut srv = node("VLESS");
        srv.host = host.into();
        srv.port = port.parse().expect("port");
        srv.password = uuid;
        srv.encryption = format!("{}.native.0rtt.{key}", crate::backend::vless_enc::PREFIX);
        let backend = new(&srv).expect("backend");

        for round in 1..=2 {
            let mut conn = backend
                .dial(&target, Duration::from_secs(10))
                .expect("dial");
            conn.write_all(format!("GET / HTTP/1.0\r\nHost: {target}\r\n\r\n").as_bytes())
                .expect("request");
            conn.flush().expect("flush");
            let mut got = Vec::new();
            let mut buf = [0u8; 4096];
            loop {
                match conn.read(&mut buf) {
                    Ok(0) => break,
                    Ok(n) => {
                        got.extend_from_slice(&buf[..n]);
                        if got.windows(MARKER.len()).any(|w| w == MARKER) {
                            break;
                        }
                    }
                    Err(e) => panic!("round {round}: read through the encrypted node: {e}"),
                }
            }
            assert!(
                got.windows(MARKER.len()).any(|w| w == MARKER),
                "round {round}: the body never arrived; {} bytes came back",
                got.len()
            );
        }
    }

    /// Both type strings are served by this one builder, which is the registry's
    /// aliasing claim made concrete.
    #[test]
    fn one_builder_serves_both_type_strings() {
        assert_eq!(new(&node("Vmess")).unwrap().name(), "Vmess");
        assert_eq!(new(&node("VLESS")).unwrap().name(), "VLESS");
    }

    #[test]
    fn a_node_without_a_credential_is_refused() {
        let mut s = node("VLESS");
        s.password = String::new();
        assert!(new(&s).err().expect("refused").contains("32 hex digits"));

        let mut s = node("Vmess");
        s.password = "not-a-uuid".into();
        assert!(new(&s).is_err());

        assert!(new(&node("Vmess")).is_ok());
    }

    /// A security this backend does not implement is named rather than silently
    /// treated as the default, because a wrong byte here is a broken connection, not
    /// a slower one.
    #[test]
    fn an_unimplemented_vmess_security_is_named() {
        let mut s = node("Vmess");
        s.method = "chacha20-poly1305".into();
        let e = new(&s).err().expect("refused");
        assert!(e.contains("chacha20-poly1305"), "got: {e}");

        // An empty method means the modern default rather than an error.
        let mut s = node("Vmess");
        s.method = String::new();
        assert!(new(&s).is_ok());
    }

    #[test]
    fn an_incomplete_node_and_a_foreign_type_are_refused() {
        let mut s = node("VLESS");
        s.host = String::new();
        assert!(new(&s).is_err());
        let mut s = node("VLESS");
        s.port = 0;
        assert!(new(&s).is_err());

        let e = new(&node("Trojan")).err().expect("refused");
        assert!(e.contains("not one of the two protocols"), "got: {e}");
    }

    /// TLS without a pinned anchor is refused rather than downgraded to a default
    /// trust store, which would be a different promise than the config asked for.
    #[test]
    fn tls_without_an_anchor_is_refused() {
        let mut s = node("VLESS");
        s.tls = true;
        let e = new(&s).err().expect("refused");
        assert!(e.contains("pinned certificate"), "got: {e}");
        s.cert = "/nonexistent/node.der".into();
        assert!(new(&s).is_ok());
    }
}
