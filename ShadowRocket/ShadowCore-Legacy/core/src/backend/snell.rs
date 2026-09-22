//! Snell as a backend: `crate::snell`'s record layer over a node connection.
//!
//! `dial` connects to the node, seals the request as the first record, and hands back a stream that
//! seals and opens records, so the relay above sees a byte stream - the shape `DLWSnellBackend` has,
//! where `backendWriteData:` encrypts and `backendReadData:state:` decrypts and hides the framing
//! from everything above it.
//!
//! What the engine has and this does not, each refused **by name** where a node asks for it rather
//! than at the first byte of a flow:
//!
//! - `proto=1`, which is the engine's *default*: the v1-v3 path is a different cipher stack that this
//!   kernel has neither an implementation of nor a peer to check one against (`sing-snell` implements
//!   v4/v5/v6 and no more), so a node that does not say which version it speaks is refused instead of
//!   guessed at. `proto=4` and `proto=5` are the ones that work, and v5 is the one with a peer;
//! - `proto=6`: all three of its modes are here - `unshaped` and `unsafe-raw` through `snell_v6`, and
//!   the shaped `default` through `snell_v6_shaped`, which is the one a node gets by saying nothing;
//! - `mux=1`: the engine turns the record layer *off* for a mux node, which is not sing-box's reuse
//!   and is not something this kernel speaks either way;
//! - UDP (the `0x06` command) and TLS: Snell has its own obfuscation, and a node that asks for TLS on
//!   top is asking for a layer the protocol does not have.
//!
//! `obfs=http` and `obfs=tls` *are* here (`snell_obfs`), as a wrapper under this one; a mode that is
//! neither is refused, because only those two exist.
//!
//! The peer this was written against is sing-box 1.14.1's `snell` inbound, which is what
//! `scripts/interop.sh`'s snell section runs: version 5 once per obfuscation mode, then version 6 once
//! per mode of its own, the shaped default included.

use std::io::{self, Read, Write};
use std::sync::{Arc, Mutex};
use std::time::Duration;

use super::front::Front;
use super::snell_obfs::{self, Obfs};
use super::{Backend, Server};
use crate::io_util::{Stream, TcpStreamBox};
use crate::snell;
use crate::snell_v6;
use crate::snell_v6_shaped;

/// The versions this backend serves: v4 and v5 through `crate::snell` (they share that layer down to
/// the constants), and v6 through `crate::snell_v6` in the two modes that do not shape. v5 and v6 are
/// the ones with a peer; `snellv4` has no server in `sing-snell`, so v4's evidence is the layer it
/// shares with v5.
const SUPPORTED_VERSIONS: [u8; 3] = [4, 5, 6];

/// How much one read pulls off the socket. Records are at most `MAX_PAYLOAD` + overhead, and a waking
/// that finds several of them queued should take them all.
const READ_CHUNK: usize = 64 * 1024;

pub struct Snell {
    host: String,
    port: u16,
    password: String,
    front: Option<Front>,
    /// The version the node was configured with, already checked against [`SUPPORTED_VERSIONS`].
    version: u8,
    /// The v6 mode, when the node is a v6 one. All three are here, the shaped `default` included.
    v6: Option<snell_v6::Mode>,
    /// The obfuscation the node asked for, if any: a wrapper under this layer, applied in `dial`.
    obfs: Option<snell_obfs::Mode>,
}

/// The version a node asks for, as the engine reads it: `proto` is a *string*, and the reference
/// client defaults it to `"1"`.
fn version_of(srv: &Server) -> Result<u8, String> {
    let asked = srv.proto.trim();
    let version =
        match asked {
            "" => return Err(
                "Snell needs proto=4 or proto=5: the reference client's default is proto=1, whose \
                 cipher stack this kernel has no implementation or peer for, so it will not guess"
                    .to_string(),
            ),
            other => other
                .parse::<u8>()
                .map_err(|_| format!("Snell proto={other:?} is not a version number"))?,
        };
    if !SUPPORTED_VERSIONS.contains(&version) {
        return Err(format!(
            "Snell proto={version} is not implemented: this kernel speaks {:?} (v5 is the one a peer \
             has been run against)",
            SUPPORTED_VERSIONS
        ));
    }
    Ok(version)
}

pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    if srv.password.is_empty() {
        return Err("Snell needs password=<psk>: it is the whole credential".to_string());
    }
    let version = version_of(srv)?;
    // v6 has a setting of its own, and its own reason for each refusal: nothing said is the shaped
    // default, which is a layer over the records and the mode its profile belongs to.
    let v6 = match version {
        6 => Some(snell_v6::Mode::parse(&srv.v6_mode)?),
        _ => None,
    };
    if srv.tls {
        return Err(
            "Snell over TLS is not a thing: the protocol carries its own obfuscation".to_string(),
        );
    }
    if srv.kcp {
        return Err("Snell over mKCP is not implemented".to_string());
    }
    if srv.mux {
        return Err(
            "Snell with mux=1 is not implemented: the engine turns the record layer off for a mux \
             node, and what it puts there instead is not this layer"
                .to_string(),
        );
    }
    if version == 6 && !srv.obfs.trim().is_empty() && srv.obfs.trim() != "none" {
        return Err(
            "Snell v6 has no obfs: its records carry their own shape, and none of its three modes \
             obfuscates"
                .to_string(),
        );
    }
    let obfs = snell_obfs::mode_of(srv)?;
    Ok(Box::new(Snell {
        host: srv.host.clone(),
        port: srv.port,
        password: srv.password.clone(),
        front: srv.front.clone(),
        version,
        v6,
        obfs,
    }))
}

impl Backend for Snell {
    fn name(&self) -> &str {
        "Snell"
    }

    fn dial(&self, target: &str, timeout: Duration) -> io::Result<Box<dyn Stream>> {
        let (host, port) = split_target(target)?;
        let request = snell::request(&host, port).map_err(invalid)?;
        let stream =
            crate::backend::connect_to_node(self.front.as_ref(), &self.host, self.port, timeout)?;
        stream.set_nodelay(true).ok();
        // Both timeouts before the handshake, so a node that accepts and then says nothing fails here
        // rather than holding the caller until the operating system gives up.
        stream.set_read_timeout(Some(timeout)).ok();
        stream.set_write_timeout(Some(timeout)).ok();
        // The obfuscation, when the node asked for one. It wraps the transport rather than being a
        // layer of its own: the salt and every record travel *inside* it, which is the order the
        // reference client builds too.
        let mut transport: Box<dyn Stream> = match &self.obfs {
            Some(mode) => Box::new(Obfs::new(Box::new(TcpStreamBox(stream)), mode.clone())),
            None => Box::new(TcpStreamBox(stream)),
        };

        // The handshake is one record: a fresh salt, the key derived from it, and the request behind
        // the connection's padding. It goes out blocking - there is nobody to poll yet - and the
        // stream goes non-blocking afterwards, because the relay drives it from a poll loop.
        let mut salt = [0u8; snell::SALT];
        getrandom::fill(&mut salt).map_err(|e| io::Error::other(e.to_string()))?;
        let mut seal = match self.v6 {
            // `unsafe-raw` has no key at all, so there is nothing to derive for it and nothing to
            // hide behind a salt either.
            Some(snell_v6::Mode::UnsafeRaw) => Seal::V6(Box::new(
                snell_v6::Writer::new(snell_v6::Mode::UnsafeRaw, &[0u8; 16]).map_err(invalid)?,
            )),
            // The shaped writer takes the *psk* and the salt: the block the salt hides in is shaped
            // from the profile the psk derives, so it cannot be built from a key alone.
            Some(snell_v6::Mode::Shaped) => Seal::V6Shaped(Box::new(
                snell_v6_shaped::ShapedWriter::new(self.password.as_bytes(), &salt)
                    .map_err(invalid)?,
            )),
            v6 => {
                let key = snell::derive_key(self.password.as_bytes(), &salt)
                    .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
                match v6 {
                    Some(mode) => Seal::V6(Box::new(
                        snell_v6::Writer::new(mode, &key).map_err(invalid)?,
                    )),
                    None => {
                        let padding = snell::draw_initial_padding()
                            .map_err(|e| io::Error::other(e.to_string()))?;
                        let mut seed = [0u8; 8];
                        getrandom::fill(&mut seed).map_err(|e| io::Error::other(e.to_string()))?;
                        Seal::V5(Box::new(
                            snell::Sealer::new(&key, padding, u64::from_le_bytes(seed))
                                .map_err(invalid)?,
                        ))
                    }
                }
            }
        };
        // The reply direction's reader is built on the first read, from the salt the peer sends - and
        // not at all for `unsafe-raw`, which sends none.
        let kind = match self.v6 {
            Some(snell_v6::Mode::Shaped) => OpenKind::V6Shaped,
            Some(mode) => OpenKind::V6(mode),
            None => OpenKind::V5,
        };

        let mut wire = Vec::with_capacity(snell::SALT + 512 + request.len());
        seal.seal_first(&mut wire, &salt, &request, now_secs())
            .map_err(invalid)?;
        transport.write_all(&wire)?;
        transport.flush()?;
        transport.set_nonblocking(true)?;

        Ok(Box::new(SnellStream {
            transport,
            w: Arc::new(Mutex::new(WriteSide {
                seal,
                out: Vec::new(),
                out_off: 0,
                ended: false,
            })),
            r: Arc::new(Mutex::new(ReadSide {
                opener: match kind {
                    // The shaped reader is built now rather than on the salt: what it needs is the
                    // psk, and what it waits for is the *block* the salt hides in, whose length only
                    // the profile knows - so it is asked, not told.
                    OpenKind::V6Shaped => Some(Open::V6Shaped(Box::new(
                        snell_v6_shaped::ShapedReader::new(self.password.as_bytes()),
                    ))),
                    // Nothing to open with until the peer's salt arrives - except in `unsafe-raw`,
                    // whose records are in clear and whose reader needs no key at all.
                    kind if kind.needs_salt() => None,
                    kind => Some(kind.build(&[0u8; 16]).map_err(invalid)?),
                },
                kind,
                psk: self.password.clone().into_bytes(),
                salt_pending: kind.needs_salt(),
                buf: Vec::new(),
                filled: 0,
                plain: Vec::new(),
                off: 0,
                eof: false,
                reply: Reply::Pending,
            })),
        }))
    }
}

/// The record layer a stream runs. A node's version changes the records and not how they are carried,
/// so the stream above asks this rather than knowing which version it is.
enum Seal {
    V5(Box<snell::Sealer>),
    V6(Box<snell_v6::Writer>),
    /// The shaped default. It carries its own salt (inside a block) and derives its own profile, so it
    /// is built with the psk rather than the key the other arms are handed.
    V6Shaped(Box<snell_v6_shaped::ShapedWriter>),
}

impl Seal {
    /// Whether the first record is preceded by a salt of this side's own.
    fn needs_salt(&self) -> bool {
        match self {
            Seal::V5(_) => true,
            Seal::V6(writer) => writer.needs_salt(),
            Seal::V6Shaped(writer) => writer.needs_salt(),
        }
    }

    fn seal_first(
        &mut self,
        out: &mut Vec<u8>,
        salt: &[u8; snell::SALT],
        payload: &[u8],
        now: u64,
    ) -> Result<(), String> {
        match self {
            Seal::V5(sealer) => {
                sealer.seal_first(out, salt, payload, now);
                Ok(())
            }
            Seal::V6(writer) => {
                writer.seal_first(out, salt, payload, now);
                Ok(())
            }
            // The salt is already this writer's own: it was handed it when it was built, because the
            // profile it is hidden by comes from the same key.
            Seal::V6Shaped(writer) => writer.seal(out, payload),
        }
    }

    fn seal(&mut self, out: &mut Vec<u8>, payload: &[u8], now: u64) -> Result<(), String> {
        match self {
            Seal::V5(sealer) => {
                sealer.seal(out, payload, now);
                Ok(())
            }
            Seal::V6(writer) => {
                writer.seal(out, payload, now);
                Ok(())
            }
            Seal::V6Shaped(writer) => writer.seal(out, payload),
        }
    }

    fn seal_end(&mut self, out: &mut Vec<u8>, now: u64) -> Result<(), String> {
        match self {
            Seal::V5(sealer) => {
                sealer.seal_end(out, now);
                Ok(())
            }
            Seal::V6(writer) => {
                writer.seal_end(out, now);
                Ok(())
            }
            Seal::V6Shaped(writer) => writer.seal_end(out),
        }
    }
}

/// One record's shape, as the reader above needs it: how many bytes it takes, and how much of that is
/// payload (zero being the peer's end of the stream).
enum Shape {
    V5(snell::Record),
    V6(snell_v6::Record, bool),
    V6Shaped(snell_v6_shaped::Record),
}

impl Shape {
    fn total(&self) -> usize {
        match self {
            Shape::V5(record) => record.total(),
            Shape::V6(record, sealed) => record.total(*sealed),
            Shape::V6Shaped(record) => record.total(),
        }
    }
}

/// The reading half's records, and how to build them once the reply's key is in hand.
#[derive(Clone, Copy)]
enum OpenKind {
    V5,
    V6(snell_v6::Mode),
    /// The shaped default, whose reader is built with the psk instead of a key.
    V6Shaped,
}

impl OpenKind {
    /// Whether the reply direction carries a salt of its own - every mode but `unsafe-raw` does, and
    /// the shaped one's salt is a block rather than sixteen bytes.
    fn needs_salt(&self) -> bool {
        match self {
            OpenKind::V5 => true,
            OpenKind::V6(mode) => mode.sealed(),
            OpenKind::V6Shaped => true,
        }
    }

    fn build(&self, key: &[u8; 16]) -> Result<Open, String> {
        match self {
            OpenKind::V5 => Ok(Open::V5(Box::new(snell::Opener::new(key)?))),
            OpenKind::V6(mode) => match mode {
                snell_v6::Mode::Unshaped => Ok(Open::V6(snell_v6::Reader::unshaped(key)?)),
                snell_v6::Mode::UnsafeRaw => Ok(Open::V6(snell_v6::Reader::raw())),
                snell_v6::Mode::Shaped => {
                    Err("snell: the shaped reader is built with the psk, not a key".to_string())
                }
            },
            OpenKind::V6Shaped => {
                Err("snell: the shaped reader is built with the psk, not a key".to_string())
            }
        }
    }
}

/// The reading half: whichever layer the version put under it.
enum Open {
    /// Boxed: this variant is an order of magnitude larger than the other one, and the enum travels
    /// through the read path on every record.
    V5(Box<snell::Opener>),
    V6(snell_v6::Reader),
    /// Boxed for the same reason, and it holds a whole profile.
    V6Shaped(Box<snell_v6_shaped::ShapedReader>),
}

impl Open {
    fn peek(&mut self, buf: &[u8]) -> Result<Option<Shape>, String> {
        match self {
            Open::V5(opener) => Ok(opener.peek(buf)?.map(Shape::V5)),
            Open::V6(reader) => {
                let sealed = reader.mode().sealed();
                Ok(reader.peek(buf)?.map(|record| Shape::V6(record, sealed)))
            }
            Open::V6Shaped(reader) => Ok(reader.peek(buf)?.map(Shape::V6Shaped)),
        }
    }

    fn open(&mut self, buf: &mut [u8], shape: Shape) -> Result<std::ops::Range<usize>, String> {
        match (self, shape) {
            (Open::V5(opener), Shape::V5(record)) => opener.open(buf, record),
            (Open::V6(reader), Shape::V6(record, _)) => reader.open(buf, record),
            (Open::V6Shaped(reader), Shape::V6Shaped(record)) => reader.open(buf, record),
            // The shape came from this same reader, so this cannot happen; saying so beats a panic.
            _ => Err("snell: a record was described by another layer".to_string()),
        }
    }
}

/// One direction's sending state.
struct WriteSide {
    seal: Seal,
    /// Ciphertext the socket would not take yet, and how much of it is gone.
    out: Vec<u8>,
    out_off: usize,
    /// Whether the end-of-stream record has gone out, so a second shutdown does not add another.
    ended: bool,
}

/// What the server's first payload began with.
enum Reply {
    /// Nothing has come back yet.
    Pending,
    /// The first byte was the tunnel's and has been taken off.
    Tunnel,
}

/// The receiving side: the opener for the reply direction, the bytes on the wire, and the plaintext
/// that has not been handed over yet.
struct ReadSide {
    /// Built on the first read, from the salt the peer sends: **the two directions do not share a
    /// key** - each derives its own from a salt it generates and carries in front of its first record.
    opener: Option<Open>,
    kind: OpenKind,
    psk: Vec<u8>,
    /// Whether the peer's salt is still to be taken off the wire - false for `unsafe-raw`, which has
    /// none to send.
    salt_pending: bool,
    buf: Vec<u8>,
    filled: usize,
    plain: Vec<u8>,
    off: usize,
    eof: bool,
    reply: Reply,
}

impl ReadSide {
    /// How long the peer's salt is, while one is still to be taken off the wire.
    ///
    /// Sixteen bytes for every layer that derives its key from a salt, and a *block* for the shaped
    /// one - whose length only the profile knows, so the reader that holds it is asked rather than the
    /// number being written down here.
    fn salt_len(&self) -> Option<usize> {
        if !self.salt_pending {
            return None;
        }
        match &self.opener {
            Some(Open::V6Shaped(reader)) => Some(reader.salt_block_len()),
            _ => Some(snell::SALT),
        }
    }
}

pub struct SnellStream {
    transport: Box<dyn Stream>,
    w: Arc<Mutex<WriteSide>>,
    r: Arc<Mutex<ReadSide>>,
}

impl Read for SnellStream {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        if out.is_empty() {
            return Ok(0);
        }
        let mut guard = self.r.lock().expect("read side");
        // Through a direct reference so the opener and the buffer can be borrowed at the same time.
        let r: &mut ReadSide = &mut guard;
        loop {
            // Anything already opened goes back before the socket is touched.
            if r.off < r.plain.len() {
                let n = out.len().min(r.plain.len() - r.off);
                out[..n].copy_from_slice(&r.plain[r.off..r.off + n]);
                r.off += n;
                return Ok(n);
            }
            // The reply direction's salt comes first, and the key that opens the reply is derived
            // from it - except in the shaped mode, where the block *is* the salt's carriage and the
            // reader that is already here takes it.
            if let Some(need) = r.salt_len() {
                if r.filled >= need {
                    let block = r.buf[..need].to_vec();
                    r.buf.copy_within(need..r.filled, 0);
                    r.filled -= need;
                    match r.opener.as_mut() {
                        Some(Open::V6Shaped(reader)) => {
                            reader.begin(&r.psk, &block).map_err(invalid)?
                        }
                        _ => {
                            let mut salt = [0u8; snell::SALT];
                            salt.copy_from_slice(&block[..snell::SALT]);
                            let key = snell::derive_key(&r.psk, &salt).map_err(invalid)?;
                            r.opener = Some(r.kind.build(&key).map_err(invalid)?);
                        }
                    }
                    r.salt_pending = false;
                    continue;
                }
            }
            if !r.salt_pending {
                // A whole record in hand is opened here, and its plaintext is what goes back.
                let record = r
                    .opener
                    .as_mut()
                    .expect("the salt was taken off")
                    .peek(&r.buf[..r.filled])
                    .map_err(invalid)?;
                if let Some(record) = record {
                    let total = record.total();
                    if r.filled >= total {
                        let opener = r.opener.as_mut().expect("the salt was taken off");
                        let range = opener.open(&mut r.buf[..total], record).map_err(invalid)?;
                        let mut payload = r.buf[range].to_vec();
                        r.buf.copy_within(total..r.filled, 0);
                        r.filled -= total;
                        if payload.is_empty() {
                            // A record with no payload is the peer saying it is done.
                            r.eof = true;
                            continue;
                        }
                        if matches!(r.reply, Reply::Pending) {
                            r.reply = Reply::Tunnel;
                            let first = payload[0];
                            payload.remove(0);
                            match first {
                                snell::REPLY_TUNNEL => {}
                                snell::REPLY_ERROR => return Err(reply_error(&payload)),
                                other => {
                                    return Err(invalid(format!(
                                        "snell: the node's first byte is {other:#04x}, which is \
                                         neither the tunnel's nor an error's"
                                    )))
                                }
                            }
                        }
                        if payload.is_empty() {
                            // The reply byte was all that record carried.
                            continue;
                        }
                        r.plain = payload;
                        r.off = 0;
                        continue;
                    }
                }
            }
            // Nothing whole is in hand. If the peer has already ended, then this is either the end
            // or a record that never finished - and a node's last word can arrive with its FIN, so
            // the end is only declared once nothing openable is left.
            if r.eof {
                if r.filled == 0 {
                    return Ok(0);
                }
                return Err(invalid(
                    "snell: the stream ended inside a record".to_string(),
                ));
            }
            // Not enough for a whole record yet.
            let want = r.filled + READ_CHUNK;
            if r.buf.len() < want {
                r.buf.resize(want, 0);
            }
            let spare = r.buf.len() - r.filled;
            match self.transport.read(&mut r.buf[r.filled..r.filled + spare]) {
                Ok(0) => {
                    // The peer ended. Go round again so a record that is already complete in hand is
                    // still opened rather than read as a truncation.
                    r.eof = true;
                    continue;
                }
                Ok(n) => r.filled += n,
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    return Err(io::ErrorKind::WouldBlock.into())
                }
                Err(ref e) if e.kind() == io::ErrorKind::Interrupted => continue,
                Err(e) => return Err(e),
            }
        }
    }
}

/// Push queued ciphertext. A partial write keeps the tail rather than losing a record that only half
/// fits.
fn write_pending(transport: &mut dyn Stream, out: &mut Vec<u8>, off: &mut usize) -> io::Result<()> {
    while *off < out.len() {
        match transport.write(&out[*off..]) {
            Ok(0) => {
                return Err(io::Error::new(
                    io::ErrorKind::WriteZero,
                    "snell: the node closed",
                ))
            }
            Ok(n) => *off += n,
            Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => return Ok(()),
            Err(e) => return Err(e),
        }
    }
    out.clear();
    *off = 0;
    Ok(())
}

/// The node's refusal: `code | length | message` behind the reply byte, and nothing after it (the
/// reference client rejects a frame with trailing data, and so does this).
fn reply_error(payload: &[u8]) -> io::Error {
    if payload.len() < 2 {
        return invalid("snell: the node's error reply is truncated".to_string());
    }
    let code = payload[0];
    let len = payload[1] as usize;
    let message = payload.get(2..2 + len).unwrap_or(&[]);
    invalid(format!(
        "snell: the node refused the request ({code}): {}",
        String::from_utf8_lossy(message)
    ))
}

impl Write for SnellStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        let mut guard = self.w.lock().expect("write side");
        let w: &mut WriteSide = &mut guard;
        // Whatever is still queued goes first; if it cannot, the caller keeps its plaintext and the
        // order is preserved.
        if !w.out.is_empty() {
            write_pending(&mut *self.transport, &mut w.out, &mut w.out_off)?;
            if !w.out.is_empty() {
                return Ok(0);
            }
        }
        // Every byte handed over is sealed in one pass. How it is *split* is the shaping's decision,
        // not the caller's: the envelope decides how much a record may carry at this point in the
        // connection.
        let now = now_secs();
        w.seal.seal(&mut w.out, buf, now).map_err(invalid)?;
        write_pending(&mut *self.transport, &mut w.out, &mut w.out_off)?;
        Ok(buf.len())
    }

    fn flush(&mut self) -> io::Result<()> {
        let mut guard = self.w.lock().expect("write side");
        let w: &mut WriteSide = &mut guard;
        write_pending(&mut *self.transport, &mut w.out, &mut w.out_off)
    }
}

impl Stream for SnellStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(SnellStream {
            transport: self.transport.dup()?,
            w: Arc::clone(&self.w),
            r: Arc::clone(&self.r),
        }))
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.transport.set_nonblocking(on)
    }

    fn shareable_across_threads(&self) -> bool {
        // The two directions have a lock each, so what decides is the transport underneath - the same
        // answer `ss.rs` gives for the same reason.
        self.transport.shareable_across_threads()
    }

    #[cfg(unix)]
    fn socket(&self) -> Option<crate::poller::Socket> {
        // The framing is ours; the descriptor is the node's socket, and that is what a poll loop
        // watches.
        self.transport.socket()
    }

    fn wants_write(&self) -> bool {
        match self.w.lock() {
            Ok(w) => !w.out.is_empty(),
            Err(_) => false,
        }
    }

    fn shutdown_write(&self) -> io::Result<()> {
        // A zero-payload record is how this side says it is done, and then the FIN: the peer reads an
        // end rather than a cut. Blocking comes first, so that the record is on the wire before the
        // socket is shut rather than left queued behind it.
        let _ = self.transport.set_nonblocking(false);
        if let Ok(mut guard) = self.w.lock() {
            let w: &mut WriteSide = &mut guard;
            if !w.ended {
                let now = now_secs();
                w.seal.seal_end(&mut w.out, now).map_err(invalid)?;
                w.ended = true;
            }
            if let Ok(mut transport) = self.transport.dup() {
                let _ = write_pending(&mut *transport, &mut w.out, &mut w.out_off);
            }
        }
        self.transport.shutdown_write()
    }
}

/// Wall-clock seconds, which is what the framing envelope is measured in: the peer resets its own
/// envelope every thirty-one seconds, so both ends have to be measuring the same thing.
fn now_secs() -> u64 {
    std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .map(|d| d.as_secs())
        .unwrap_or(0)
}

/// `host:port` as the relay writes it, with an IPv6 literal's brackets taken off: the request carries
/// the address string a server parses, and `[::1]` is not one.
fn split_target(target: &str) -> io::Result<(String, u16)> {
    let (host, port) = target.rsplit_once(':').ok_or_else(|| {
        io::Error::new(
            io::ErrorKind::InvalidInput,
            format!("{target} is not host:port"),
        )
    })?;
    let port: u16 = port.parse().map_err(|_| {
        io::Error::new(io::ErrorKind::InvalidInput, format!("{port} is not a port"))
    })?;
    let host = host
        .trim_start_matches('[')
        .trim_end_matches(']')
        .to_string();
    Ok((host, port))
}

fn invalid(e: String) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, e)
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::net::{TcpListener, TcpStream};

    fn node(proto: &str, password: &str) -> Server {
        Server {
            kind: "Snell".into(),
            host: "127.0.0.1".into(),
            port: 0,
            password: password.into(),
            proto: proto.into(),
            ..Server::default()
        }
    }

    /// One record, read the way the layer's reader expects it: the header first, then the rest, then
    /// open it in place.
    fn read_record(sock: &mut TcpStream, opener: &mut snell::Opener) -> io::Result<Vec<u8>> {
        let mut buf = vec![0u8; snell::HEADER_CIPHER];
        sock.read_exact(&mut buf)?;
        let record = opener
            .peek(&buf)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidData, e))?
            .ok_or_else(|| io::Error::new(io::ErrorKind::InvalidData, "snell: no header"))?;
        buf.resize(record.total(), 0);
        sock.read_exact(&mut buf[snell::HEADER_CIPHER..])?;
        let range = opener
            .open(&mut buf, record)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidData, e))?;
        Ok(buf[range].to_vec())
    }

    /// Everything this backend cannot speak is refused where the node is built, and the version the
    /// reference client *defaults* to is called out by name: that is the one a guess would get wrong.
    #[test]
    fn it_builds_the_versions_it_speaks_and_refuses_the_rest_by_name() {
        assert_eq!(
            super::new(&node("5", "psk")).expect("v5 builds").name(),
            "Snell"
        );
        assert!(super::new(&node("4", "psk")).is_ok(), "v4 shares the layer");
        assert!(
            super::new(&node("", "psk")).is_err(),
            "nothing said is the reference default, and that is refused"
        );
        assert!(
            super::new(&node("1", "psk")).is_err(),
            "v1 is a different stack"
        );
        assert!(
            super::new(&node("6", "psk")).is_ok(),
            "v6 is here, and a node that says nothing gets its shaped default"
        );
        let mut shaped = node("6", "psk");
        shaped.v6_mode = "default".into();
        assert!(super::new(&shaped).is_ok(), "the shaped default is here");
        let mut unshaped = node("6", "psk");
        unshaped.v6_mode = "unshaped".into();
        assert!(super::new(&unshaped).is_ok(), "and so is unshaped");
        let mut raw = node("6", "psk");
        raw.v6_mode = "unsafe-raw".into();
        assert!(super::new(&raw).is_ok(), "and unsafe-raw");
        let mut bad_mode = node("6", "psk");
        bad_mode.v6_mode = "quic".into();
        assert!(super::new(&bad_mode).is_err(), "but there are three modes");
        let mut obfuscated = node("6", "psk");
        obfuscated.obfs = "http".into();
        assert!(
            super::new(&obfuscated).is_err(),
            "v6 shapes itself and does not obfuscate"
        );
        assert!(
            super::new(&node("5", "")).is_err(),
            "the psk is the credential"
        );

        let mut tls = node("5", "psk");
        tls.tls = true;
        assert!(super::new(&tls).is_err(), "Snell has no TLS layer");
        let mut mux = node("5", "psk");
        mux.mux = true;
        assert!(super::new(&mux).is_err(), "mux is not the record layer");
        let mut obfs = node("5", "psk");
        obfs.obfs = "http".into();
        assert!(super::new(&obfs).is_ok(), "http obfs is here");
        let mut tls_obfs = node("5", "psk");
        tls_obfs.obfs = "tls".into();
        assert!(super::new(&tls_obfs).is_ok(), "and so is the tls one");
        let mut wrong = node("5", "psk");
        wrong.obfs = "quic".into();
        assert!(super::new(&wrong).is_err(), "but there are only two modes");
        let mut kcp = node("5", "psk");
        kcp.kcp = true;
        assert!(super::new(&kcp).is_err(), "mKCP is a transport, not this");
    }

    /// What the in-process node leaves behind: the client's bytes, the request it read, and whether
    /// the record that ends the stream arrived.
    type NodeResult = (Vec<u8>, Vec<u8>, bool);

    /// A node that speaks the records this layer writes, in process: it takes the request's salt,
    /// opens the request, and answers behind a salt and a key of its own. What it is for is the half
    /// a peer cannot reach in a unit test - the reply byte, the reply direction's own salt, and the
    /// end record - which are this *stream's* business rather than the layer's.
    fn node_speaking_snell(psk: &str, answer: &[u8]) -> (u16, std::thread::JoinHandle<NodeResult>) {
        let listener = TcpListener::bind("127.0.0.1:0").expect("bind");
        let port = listener.local_addr().expect("addr").port();
        let psk = psk.to_string();
        let answer = answer.to_vec();
        let handle = std::thread::spawn(move || {
            let (mut sock, _) = listener.accept().expect("accept");
            let mut salt = [0u8; snell::SALT];
            sock.read_exact(&mut salt).expect("the request's salt");
            let key = snell::derive_key(psk.as_bytes(), &salt).expect("the kdf");
            let mut opener = snell::Opener::new(&key).expect("opener");
            let request = read_record(&mut sock, &mut opener).expect("the request");

            // The reply direction is its own salt and its own key.
            let reply_salt = [0x11u8; snell::SALT];
            let reply_key = snell::derive_key(psk.as_bytes(), &reply_salt).expect("the kdf");
            let mut sealer = snell::Sealer::new(&reply_key, 0, 1).expect("sealer");
            let mut body = vec![snell::REPLY_TUNNEL];
            body.extend_from_slice(&answer);
            let mut wire = Vec::new();
            sealer.seal_first(&mut wire, &reply_salt, &body, 0);
            sock.write_all(&wire).expect("the answer");

            // Then whatever the client says, up to the record that ends it.
            let mut seen = Vec::new();
            let mut ended = false;
            loop {
                match read_record(&mut sock, &mut opener) {
                    Ok(payload) if payload.is_empty() => {
                        ended = true;
                        break;
                    }
                    Ok(payload) => seen.extend_from_slice(&payload),
                    Err(_) => break,
                }
            }
            (seen, request, ended)
        });
        (port, handle)
    }

    /// The whole client: the request goes out as the first record, the reply's own salt is taken off,
    /// its reply byte is dropped, the data goes both ways, and a zero-payload record ends the stream.
    #[test]
    fn the_request_and_the_records_reach_a_node_that_speaks_them() {
        let (port, server) = node_speaking_snell("interop-psk", b"SHADOWCORE_SNELL_OK");
        let mut srv = node("5", "interop-psk");
        srv.port = port;
        let backend = super::new(&srv).expect("builds");
        let mut conn = backend
            .dial("example.com:443", Duration::from_secs(5))
            .expect("dial");

        // A non-blocking stream in a test: take what is there, and wait a little when it is not.
        let mut got = Vec::new();
        let mut sent = false;
        let mut buf = [0u8; 64];
        for _ in 0..200 {
            if !sent {
                conn.write_all(b"hello from the client").expect("write");
                conn.flush().expect("flush");
                sent = true;
            }
            match conn.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => got.extend_from_slice(&buf[..n]),
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    std::thread::sleep(Duration::from_millis(5));
                }
                Err(e) => panic!("read: {e}"),
            }
            if got.len() >= b"SHADOWCORE_SNELL_OK".len() {
                break;
            }
        }
        assert_eq!(
            got, b"SHADOWCORE_SNELL_OK",
            "the reply byte came off and the body came back"
        );

        conn.shutdown_write().expect("shutdown");
        let (body, request, ended) = server.join().expect("the node's thread");
        assert_eq!(
            request,
            snell::request("example.com", 443).expect("a request"),
            "the target arrived as the request it was dialled with"
        );
        assert_eq!(
            body, b"hello from the client",
            "and the client's bytes came through"
        );
        assert!(ended, "the end record went out before the FIN");
    }

    /// A node that refuses answers with the error byte and its message, and that is a dial-time
    /// error for the flow rather than a stream that reads as data.
    #[test]
    fn a_refusal_is_an_error_and_not_a_body() {
        let listener = TcpListener::bind("127.0.0.1:0").expect("bind");
        let port = listener.local_addr().expect("addr").port();
        let handle = std::thread::spawn(move || {
            let (mut sock, _) = listener.accept().expect("accept");
            let mut salt = [0u8; snell::SALT];
            sock.read_exact(&mut salt).expect("salt");
            let key = snell::derive_key(b"interop-psk", &salt).expect("kdf");
            let mut opener = snell::Opener::new(&key).expect("opener");
            let _ = read_record(&mut sock, &mut opener);
            // `ReplyError(0x02) | code | length | message`.
            let message = b"bad psk";
            let mut body = vec![snell::REPLY_ERROR, 2, message.len() as u8];
            body.extend_from_slice(message);
            let reply_salt = [0x11u8; snell::SALT];
            let reply_key = snell::derive_key(b"interop-psk", &reply_salt).expect("kdf");
            let mut sealer = snell::Sealer::new(&reply_key, 0, 1).expect("sealer");
            let mut wire = Vec::new();
            sealer.seal_first(&mut wire, &reply_salt, &body, 0);
            sock.write_all(&wire).expect("the refusal");
        });

        let mut srv = node("5", "interop-psk");
        srv.port = port;
        let mut conn = super::new(&srv)
            .expect("builds")
            .dial("example.com:443", Duration::from_secs(5))
            .expect("dial");
        let mut buf = [0u8; 32];
        let mut e = None;
        for _ in 0..200 {
            match conn.read(&mut buf) {
                Ok(n) => panic!("a refusal is not {n} bytes of body"),
                Err(ref err) if err.kind() == io::ErrorKind::WouldBlock => {
                    std::thread::sleep(Duration::from_millis(5));
                }
                Err(err) => {
                    e = Some(err);
                    break;
                }
            }
        }
        let e = e.expect("the refusal arrived");
        let text = e.to_string();
        assert!(
            text.contains("bad psk"),
            "the node's message is in it: {text}"
        );
        let _ = handle.join();
    }

    /// The whole road, as the interop section drives it: a request up to a node this project did not
    /// write, and a body back down.
    ///
    /// The unit tests above drive a node written in this repository, which is one author reading the
    /// same notes twice. What settles whether two implementations of these records are the *same*
    /// records is a node nobody here wrote: sing-box's `snell` inbound. Nothing in this crate links or
    /// imports it - it is a peer, the way Xray is the peer for mKCP.
    ///
    /// The harness runs this once per version and mode: `SHADOWCORE_SNELL_PROTO` and
    /// `SHADOWCORE_SNELL_V6_MODE` are what it sets, and v5 with no v6 mode is what they default to.
    #[test]
    #[ignore = "needs a node: run scripts/interop.sh"]
    fn snell_carries_a_body_both_ways_through_a_node() {
        let addr = std::env::var("SHADOWCORE_SNELL_INTEROP")
            .expect("set SHADOWCORE_SNELL_INTEROP=host:port");
        let psk = std::env::var("SHADOWCORE_SNELL_PSK").expect("set the node's psk");
        let target = std::env::var("SHADOWCORE_INTEROP_TARGET").expect("set the origin address");
        let (host, port) = addr.split_once(':').expect("host:port");

        // The harness runs this per version and mode; v5 with no obfs is the default.
        let proto = std::env::var("SHADOWCORE_SNELL_PROTO").unwrap_or_else(|_| "5".to_string());
        let v6_mode = std::env::var("SHADOWCORE_SNELL_V6_MODE").unwrap_or_default();
        let obfs = std::env::var("SHADOWCORE_SNELL_OBFS").unwrap_or_else(|_| "none".to_string());
        let backend = super::new(&Server {
            kind: "Snell".into(),
            host: host.into(),
            port: port.parse().expect("port"),
            password: psk,
            proto,
            v6_mode,
            obfs,
            ..Server::default()
        })
        .expect("the backend builds");

        // Twice, so the second round runs over a connection whose framing envelope has been through
        // a round trip rather than only the first record's opening state.
        for round in 1..=2 {
            let mut conn = backend
                .dial(&target, Duration::from_secs(10))
                .expect("dial");
            conn.write_all(format!("GET / HTTP/1.0\r\nHost: {target}\r\n\r\n").as_bytes())
                .expect("request");
            conn.flush().expect("flush");
            let mut got = Vec::new();
            let mut buf = [0u8; 4096];
            // The origin's body, which the harness passes in: every section asserts the same marker,
            // so a body from another section cannot be mistaken for this one's.
            let mark = std::env::var("SHADOWCORE_INTEROP_MARK")
                .unwrap_or_else(|_| "SHADOWCORE_SS_OK".to_string());
            let marker = mark.as_bytes();
            loop {
                match conn.read(&mut buf) {
                    Ok(0) => break,
                    Ok(n) => {
                        got.extend_from_slice(&buf[..n]);
                        if got.windows(marker.len()).any(|w| w == marker) {
                            break;
                        }
                    }
                    // A non-blocking stream says so; a stream test has no poll loop, so it waits a
                    // little and asks again.
                    Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                        std::thread::sleep(Duration::from_millis(5));
                    }
                    Err(e) => panic!("round {round}: read through the node: {e}"),
                }
            }
            assert!(
                got.windows(marker.len()).any(|w| w == marker),
                "round {round}: the body never arrived; {} bytes came back",
                got.len()
            );
        }
    }
}
