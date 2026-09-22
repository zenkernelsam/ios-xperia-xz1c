//! U5's connection pool: one node connection carrying many streams.
//!
//! `crate::mux` is the frame layer and `crate::mux_session` puts those frames on KCP (the kcptun path).
//! This is the third shape, and the one a configuration actually asks for: **smux directly on the
//! node's own connection**, so a second tunnel flow reuses a connection that is already handshaked
//! instead of paying a TCP connect and a protocol handshake again.
//!
//! The structure is the engine's, read out of `-[DLWMuxManager ...]` and its neighbours:
//!
//! - A **manager** (`DLWMuxManager`, a singleton) hands out stream ids from one counter and keeps the
//!   live streams in a dictionary. `-[DLWMuxManager nextStreamId]` is a `u16` from 1 incremented per
//!   *connection* - not per session - which is why that counter lives in the [`Pool`] rather than in a
//!   [`Session`].
//! - A **group** (`DLWMuxSessionGroup`) holds the sessions for one server: `-[DLWMuxConnection
//!   connectWithServer:address:]` takes the stream's session id from `server.uuid`, and
//!   `-[DLWMuxSessionGroup sessionWithServer:]` picks one of that server's sessions for a new stream.
//!   The group also carries the reuse policy - `reuseTimes` against `maxReuseTimes`, and an idle timer
//!   for a session nobody is using (`-[DLWMuxSessionGroup startIdleCleanupWithQueue:]`).
//! - A **session** (`DLWMuxSession`) is one node connection with smux on it. A stream is opened by a
//!   `SYN` with nothing in it, and **the target address is the stream's first bytes**: the frame layer
//!   refuses a `SYN` with a payload (`crate::mux::parse`, recovered from the corpus), and
//!   `-[DLWTrojanBackend backendHandshake]` is where it is settled from this side -
//!   `generateMuxData` (the address block) *replaces* the protocol's own handshake data, so it is the
//!   first thing the stream carries rather than something the connection's header does.
//!
//! What is not here: the idle cleanup timer (`-[DLWMuxSessionGroup
//! startIdleCleanupWithQueue:]` / `removeIdleSessionsBefore:`, which needs a last-used stamp on a
//! session) and the HTTP/2 variant of the same manager (`addHTTP2SessionWithSocket:queue:completion:`).
//! The `isSingleMode`/`isPoolMode` split **is** here, as [`Mode`]: those two flags are what the
//! engine's `-addSession:` reads to decide where a new session goes and whether there is a map at all.
//!
//! **A stream has to look like a socket to the relay.** `poll_pipe` drives a pair of `Stream`s by
//! descriptor, and a mux stream has no descriptor of its own - so each one is given one: `UnixStream::
//! pair()` gives the application a real fd to read and write, and a driver thread moves bytes between
//! that fd and the session's frames. That is what the engine does with `DLWMuxSocket` (one full
//! socket-shaped object per stream, over a shared session), and it is why this module has a thread in it.

use crate::io_util::Stream;
use crate::poller::{self, PollFd};
use crate::xudp::{self, Frame, Status, NETWORK_TCP, NETWORK_UDP};
use std::collections::{HashMap, VecDeque};
use std::io::{self, Read, Write};
use std::net::IpAddr;
use std::os::fd::AsRawFd;
use std::os::unix::net::UnixStream;
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::{Arc, Mutex, Weak};
use std::thread::JoinHandle;
use std::time::{Duration, Instant};

/// The address a mux connection is dialled with. Xray and v2ray both spell it this way, and the port
/// is the part a server switches on: it is the difference between "this is a mux" and "a request for
/// that host".
pub const MAGIC: &str = "v1.mux.cool";
pub const MAGIC_PORT: u16 = 666;

/// The most one frame carries.
///
/// The frame's own length field would take 65535, but the engine chunks at 0x2000 (`marshal`'s
/// `appendTodata:offset:length:` loop) and Xray's writer refuses anything whose length plus its overhead
/// does not fit an 8192-byte buffer - so this is what a peer sends, and what this sends back.
const MAX_PAYLOAD: usize = 0x2000;

/// How long the driver waits when there is nothing to do, before it looks at its own clock.
const TICK: Duration = Duration::from_millis(200);

/// How much the applications may owe before this session stops reading the node connection.
///
/// The receive window this session applies to the peer, and the one thing a mux has to do that a socket
/// does for free: with nothing here, a peer that talks faster than the applications read piles the whole
/// transfer up in memory - measured, it reaches whatever the peer can push rather than stopping. Past
/// this mark the node connection is simply not read, so the data waits in the transport's own buffers
/// and the peer's TCP window closes the way it would with any slow reader.
///
/// 256 KiB is about four of the engine's frames' worth of read-ahead, which is enough that an application
/// pausing to think does not stall the session, and small enough that fifty streams are not fifty
/// megabytes.
const QUEUE_LIMIT: usize = 256 * 1024;

/// How long a session with nothing on it is kept, which is the engine's idle cleanup.
const IDLE: Duration = Duration::from_secs(30);

/// What one `SYN` is followed by: the target, as `[0x01|0x03]` and then v2ray's address format.
///
/// The first byte is the engine's own tag (`-[DLWTrojanBackend generateMuxData]`, which appends it to
/// `wa_address` when the backend is datagram-capable and `\x01` when it is not), and the two values are
/// the only ones the corpus shows. What follows is the format `crate::xudp` also reads - a type where 1
/// is four bytes, 2 a length-prefixed name and 3 sixteen bytes, then the port big-endian.
///
/// This is the **stream's first bytes**, not the `SYN`'s payload: `generateMuxData` is what
/// `backendHandshake` sends *instead of* the protocol's own target header, and the frame layer refuses a
/// `SYN` carrying anything.
pub fn mux_data(target: &str, datagram: bool) -> Result<Vec<u8>, String> {
    let (host, port) = split_target(target)?;
    let mut out = Vec::with_capacity(4 + host.len() + 2);
    out.push(if datagram { 0x03 } else { 0x01 });
    match host.parse::<IpAddr>() {
        Ok(IpAddr::V4(v4)) => {
            out.push(1);
            out.extend_from_slice(&v4.octets());
        }
        Ok(IpAddr::V6(v6)) => {
            out.push(3);
            out.extend_from_slice(&v6.octets());
        }
        Err(_) => {
            let name = host.as_bytes();
            if name.len() > u8::MAX as usize {
                return Err(format!(
                    "a name of {} bytes is longer than the format carries",
                    name.len()
                ));
            }
            out.push(2);
            out.push(name.len() as u8);
            out.extend_from_slice(name);
        }
    }
    out.extend_from_slice(&port.to_be_bytes());
    Ok(out)
}

/// Read back what [`mux_data`] wrote, for the accepting side.
///
/// The type numbers are the frame layer's (`crate::xudp` reads 1/2/3), and the port comes **after** the
/// address - the same ordering rule the datagram frames have.
pub fn mux_target(data: &[u8]) -> Result<(String, u16, bool), String> {
    let mut at = 0usize;
    let tag = *data.first().ok_or("a mux header with nothing in it")?;
    at += 1;
    let datagram = match tag {
        0x01 => false,
        0x03 => true,
        other => {
            return Err(format!(
                "{other:#04x} is not a tag this mux opens streams with"
            ))
        }
    };
    let atyp = *data.get(at).ok_or("an address with no type")?;
    at += 1;
    let host = match atyp {
        1 => {
            let bytes = data
                .get(at..at + 4)
                .ok_or("a four-byte address that is not there")?;
            at += 4;
            IpAddr::from(<[u8; 4]>::try_from(bytes).expect("four bytes")).to_string()
        }
        3 => {
            let bytes = data
                .get(at..at + 16)
                .ok_or("a sixteen-byte address that is not there")?;
            at += 16;
            IpAddr::from(<[u8; 16]>::try_from(bytes).expect("sixteen bytes")).to_string()
        }
        2 => {
            let len = *data.get(at).ok_or("a name with no length")? as usize;
            at += 1;
            let name = data
                .get(at..at + len)
                .ok_or("a name shorter than its length")?;
            at += len;
            String::from_utf8(name.to_vec()).map_err(|e| format!("a name that is not text: {e}"))?
        }
        other => {
            return Err(format!(
                "address type {other} is not one this format defines"
            ))
        }
    };
    let port = u16::from_be_bytes(
        data.get(at..at + 2)
            .ok_or("an address with no port")?
            .try_into()
            .expect("two bytes"),
    );
    Ok((host, port, datagram))
}

fn split_target(target: &str) -> Result<(&str, u16), String> {
    let (host, port) = if let Some(rest) = target.strip_prefix('[') {
        let (host, port) = rest.split_once("]:").ok_or_else(|| bad_target(target))?;
        (host, port)
    } else {
        target.rsplit_once(':').ok_or_else(|| bad_target(target))?
    };
    let port: u16 = port.parse().map_err(|_| bad_target(target))?;
    if host.is_empty() {
        return Err(bad_target(target));
    }
    Ok((host, port))
}

fn bad_target(target: &str) -> String {
    format!("{target:?} is not a host and a port, and a mux stream opens to nothing else")
}

fn invalid(e: String) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidInput, e)
}

fn would_block(e: &io::Error) -> bool {
    matches!(
        e.kind(),
        io::ErrorKind::WouldBlock | io::ErrorKind::Interrupted
    )
}

/// What the driver and the pool both use: where frames go, and how to be woken for one that is queued.
struct Shared {
    /// The node connection, and the frames that have not fitted its buffer yet.
    send: Mutex<Send>,
    /// A pipe the pool writes one byte to when it has queued a frame, so a frame with no application
    /// data behind it still goes out at once instead of at the next tick.
    wake: UnixStream,
    closed: AtomicBool,
}

struct Send {
    outer: Box<dyn Stream>,
    out: Vec<u8>,
    off: usize,
    running: bool,
}

impl Send {
    /// Push what is queued, and report whether anything is left. A stream that takes nothing reports
    /// would-block rather than an error, and the residue waits for writability.
    fn flush(&mut self) -> bool {
        while self.off < self.out.len() && self.running {
            match self.outer.write(&self.out[self.off..]) {
                Ok(0) => break,
                Ok(n) => self.off += n,
                Err(ref e) if would_block(e) => break,
                Err(_) => {
                    self.running = false;
                    break;
                }
            }
        }
        if self.off == self.out.len() {
            self.out.clear();
            self.off = 0;
        }
        !self.out.is_empty()
    }
}

/// One stream, as the driver sees it: the driver's end of the application's socketpair, and what is
/// owed to it.
struct StreamState {
    /// The driver's end. The application holds the other end of this pair.
    mine: UnixStream,
    /// Payload the application has not taken yet.
    to_app: Vec<u8>,
    to_app_off: usize,
    /// The application has closed its write side, which is this stream's `End` frame.
    from_app_ended: bool,
    sent_fin: bool,
    /// The peer has ended its side, and whether its end has been passed on yet.
    ///
    /// Held rather than acted on at once: an `End` frame can arrive in the same read as the last bytes
    /// before it, so shutting the application's end here would cut those bytes off. The half-close
    /// happens once everything read has been handed over.
    peer_ended: bool,
    peer_shut: bool,
    /// The application's end is gone, so the stream is finished and can be dropped.
    gone: bool,
}

/// One mux session: a node connection, the streams running on it, and a thread driving both.
pub struct Session {
    shared: Arc<Shared>,
    streams: Mutex<HashMap<u32, StreamState>>,
    /// Bytes read from the peer that are not a whole frame yet.
    inbox: Mutex<Vec<u8>>,
    /// Streams the peer opened - id, the address it was for (the `New` frame's target), and the
    /// application's end of the socketpair - for a caller that accepts streams. The end is dropped by
    /// whoever takes it, and a session whose opener never takes one sees that stream end, which is the
    /// right answer for a mux with no inbound side.
    opened: Mutex<VecDeque<(u32, Option<xudp::Target>, UnixStream)>>,
    /// This session's own stream counter, for a caller with one session rather than a pool.
    local_next: Mutex<u32>,
    driver: Mutex<Option<JoinHandle<()>>>,
    finished: Arc<AtomicBool>,
    /// When this session was first seen with no streams on it, which is `-[DLWMuxSession idleSince]`
    /// as a poller can see it: the sweep stamps it and a stream opening clears it. `None` covers both
    /// of the engine's non-idle cases - it has streams, or nobody has said it is idle.
    idle_since: Mutex<Option<Instant>>,
}

/// One server's group policy, which is the engine's `isSingleMode`/`isPoolMode` pair.
///
/// `-[DLWMuxSessionGroup addSession:]` reads both in one expression: in single mode the group keeps
/// one session and replaces it, and otherwise it puts the new one in its ordered map
/// (`setObject:forKey:tail:`), where the `tail` argument *is* `isPoolMode`.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Mode {
    /// `isSingleMode`: one session, no map, no group ids - a replacement rather than an addition.
    Single,
    /// The map, with `isPoolMode` deciding where a new session goes: the tail of a pool (so the
    /// oldest is picked next) or the head of a plain group (so the newest is).
    Group { pool: bool },
}

/// The group's idle policy: the engine's `idleCheckInterval`, `idleSessionTimeout` and
/// `minIdleSession`, which arrive as one comma-separated string in
/// `-[DLWMuxSessionGroup setIdleOptionWithString:]` (the place a `keepalive`-derived option lands).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct IdleOptions {
    /// How often the group looks. Zero means nobody has told it to, and there is no timer here to run.
    pub check: Duration,
    /// How long a session with nothing on it is kept.
    pub timeout: Duration,
    /// Parsed and kept, but **nothing here applies it**: the corpus has both `performIdleCleanup` and
    /// `removeIdleSessionsBefore:` ignore it, and the place that reads it was not found.
    pub min_idle: usize,
}

impl IdleOptions {
    /// Nothing to do: no option string has been set, so there is no policy. (The engine would have
    /// drawn a random interval by now - see [`IdleOptions::parse`] - because it always runs a timer.)
    pub const OFF: IdleOptions = IdleOptions {
        check: Duration::from_secs(0),
        timeout: Duration::from_secs(0),
        min_idle: 0,
    };

    /// Read the engine's `"check,timeout,min"` string with the engine's own normalisation: a check
    /// under five seconds becomes a random fifteen to twenty-nine, the timeout falls back to the
    /// check, and the floor to one.
    pub fn parse(option: &str) -> IdleOptions {
        let mut parts = option.split(',');
        let field = |part: Option<&str>| {
            part.and_then(|value| value.trim().parse::<i64>().ok())
                .unwrap_or(0)
        };
        let check = field(parts.next());
        let timeout = field(parts.next());
        let min_idle = field(parts.next());
        let check = if check < 5 {
            Duration::from_secs(15 + rand_below(15))
        } else {
            Duration::from_secs(check as u64)
        };
        let timeout = if timeout < 5 {
            check
        } else {
            Duration::from_secs(timeout as u64)
        };
        IdleOptions {
            check,
            timeout,
            min_idle: if min_idle <= 0 { 1 } else { min_idle as usize },
        }
    }
}

/// `arc4random_uniform`, which is what the engine draws its default check interval with.
fn rand_below(n: u64) -> u64 {
    let mut bytes = [0u8; 8];
    match getrandom::fill(&mut bytes) {
        Ok(()) => u64::from_le_bytes(bytes) % n,
        Err(_) => 0,
    }
}

/// One engine for one server: the stream-id counter and the sessions that can be reused.
pub struct Pool {
    /// Which server this pool belongs to - the group's key, which is `server.uuid` in the engine.
    key: String,
    /// The manager's `nextStreamId`: a `u16` from 1, **not** per session, because the peer's dictionary
    /// of streams is keyed by it and two sessions of one server must not hand out the same id.
    next: Mutex<u32>,
    /// The group's sessions **in the order it prefers them**: the front is picked first, which is what
    /// makes [`Mode::Group::pool`] mean "the oldest goes first" without a second data structure.
    sessions: Mutex<Vec<Arc<Session>>>,
    /// Streams one session may carry before a new one is made, which is `maxReuseTimes`. Zero is no
    /// limit, which is what a group without a reuse policy has.
    max_reuse: u32,
    mode: Mode,
    /// The idle policy, in a lock because it is set on a pool that is already shared.
    idle: Mutex<IdleOptions>,
}

impl Pool {
    pub fn new(key: &str) -> Pool {
        Pool::with_mode(key, Mode::Group { pool: false }, 0)
    }

    /// A pool whose sessions are replaced after `max_reuse` streams each, or never when it is zero.
    pub fn with_reuse(key: &str, max_reuse: u32) -> Pool {
        Pool::with_mode(key, Mode::Group { pool: false }, max_reuse)
    }

    /// A pool with the group policy spelled out, which is what a server that asks for one gets.
    pub fn with_mode(key: &str, mode: Mode, max_reuse: u32) -> Pool {
        Pool {
            key: key.to_string(),
            next: Mutex::new(1),
            sessions: Mutex::new(Vec::new()),
            max_reuse,
            mode,
            idle: Mutex::new(IdleOptions::OFF),
        }
    }

    /// This pool's group policy.
    pub fn mode(&self) -> Mode {
        self.mode
    }

    pub fn key(&self) -> &str {
        &self.key
    }

    /// The next stream id, from the one counter the manager keeps.
    fn take_stream_id(&self) -> u32 {
        let mut next = self.next.lock().expect("the stream counter");
        let id = *next;
        // The field is a `u16` in the engine and it wraps: `(unsigned __int16)(v5 + 1)`. An id that is
        // still open when the counter comes round again is refused rather than reused, which is what
        // `open_with_id` checks - an id in flight belongs to the stream that has it.
        *next = if id >= u32::from(u16::MAX) { 1 } else { id + 1 };
        id
    }

    /// The sessions that have room, in the group's preference order: the front is tried first.
    fn candidates(&self) -> Vec<Arc<Session>> {
        let guard = self.sessions.lock().expect("the sessions");
        let mut out: Vec<Arc<Session>> = guard
            .iter()
            .filter(|s| !s.finished.load(Ordering::Acquire))
            .filter(|s| self.max_reuse == 0 || s.stream_count() < self.max_reuse)
            .cloned()
            .collect();
        // Single mode holds one session, so there is never more than one to try.
        if self.mode == Mode::Single {
            out.truncate(1);
        }
        out
    }

    /// Take a session that was just made into the group, which is `-addSession:`: it prunes what has
    /// ended, then puts the new session where this mode says.
    fn admit(&self, session: Arc<Session>) {
        let mut sessions = self.sessions.lock().expect("the sessions");
        sessions.retain(|s| !s.finished.load(Ordering::Acquire));
        match self.mode {
            // One session's slot, so the new one takes it. The old one is only ended here if it had
            // already gone: a session with live streams is left to its streams rather than cut off.
            Mode::Single => {
                for old in sessions.drain(..) {
                    if old.finished.load(Ordering::Acquire) {
                        old.close();
                    }
                }
                sessions.push(session);
            }
            Mode::Group { pool: true } => sessions.push(session),
            Mode::Group { pool: false } => sessions.insert(0, session),
        }
    }

    /// Move a session to the front of the order after a stream joined it, which is
    /// `-[DLWMuxSessionGroup bringSessionToHead:]` - and it is skipped in single mode, where the
    /// engine has no map to move anything in.
    fn prefer(&self, session: &Arc<Session>) {
        if self.mode == Mode::Single {
            return;
        }
        let mut sessions = self.sessions.lock().expect("the sessions");
        if let Some(at) = sessions.iter().position(|s| Arc::ptr_eq(s, session)) {
            let used = sessions.remove(at);
            sessions.insert(0, used);
        }
    }

    /// Drop a session from the group, saying whether it was there. This is what an idle sweep and a
    /// session that ended both bottom out in.
    fn forget(&self, session: &Arc<Session>) -> bool {
        let mut sessions = self.sessions.lock().expect("the sessions");
        match sessions.iter().position(|s| Arc::ptr_eq(s, session)) {
            Some(at) => {
                sessions.remove(at);
                true
            }
            None => false,
        }
    }

    /// The group's idle policy.
    pub fn idle_options(&self) -> IdleOptions {
        *self.idle.lock().expect("the idle options")
    }

    /// Set it from the engine's option string, which is `-setIdleOptionWithString:`.
    pub fn set_idle_option(&self, option: &str) {
        *self.idle.lock().expect("the idle options") = IdleOptions::parse(option);
    }

    /// The group's own cleanup, `-[DLWMuxSessionGroup performIdleCleanup]`: note what has streams,
    /// then take what has been idle past the timeout. A group with no policy does nothing, which is
    /// where a pool with no timer sits.
    pub fn perform_idle_cleanup(&self, now: Instant) -> usize {
        let options = self.idle_options();
        if options.check.is_zero() {
            return 0;
        }
        for session in self.sessions.lock().expect("the sessions").iter() {
            session.observe(now);
        }
        let cutoff = now.checked_sub(options.timeout).unwrap_or(now);
        self.remove_idle_before(cutoff)
    }

    /// Remove the sessions that have been idle since at or before `cutoff`, which is
    /// `-[DLWMuxSessionGroup removeIdleSessionsBefore:]`: one slot in single mode, the whole order
    /// otherwise, and the engine's own predicate - a session with streams, or one nobody has said is
    /// idle, is left alone.
    pub fn remove_idle_before(&self, cutoff: Instant) -> usize {
        let sessions: Vec<Arc<Session>> = self.sessions.lock().expect("the sessions").clone();
        let mut removed = 0;
        for session in sessions {
            if !session.idle_since().is_some_and(|since| since <= cutoff) {
                continue;
            }
            session.close();
            if self.forget(&session) {
                removed += 1;
            }
            if self.mode == Mode::Single {
                break;
            }
        }
        removed
    }

    /// One sweep with the clock read here, which is all the engine's timer handler does
    /// (`sub_10000AD40` calls `performIdleCleanup` and nothing else). It is a second entry point so a
    /// test can drive a tick without waiting for one.
    pub fn idle_tick(&self) -> usize {
        self.perform_idle_cleanup(Instant::now())
    }

    /// Start the group's cleanup timer, which is `-[DLWMuxSessionGroup startIdleCleanupWithQueue:]`: a
    /// first sweep after one check interval and then every interval, with the engine's one second of
    /// leeway, which for a thread that sleeps is the sleep itself.
    ///
    /// Two things that method does and this does too: it starts nothing at all unless both numbers are
    /// set (its own guard, which is [`IdleOptions::OFF`] here), and it holds the group **weakly** -
    /// the timer must not be what keeps a group alive, so the loop ends when the pool does. Call it
    /// once per pool: the engine's guard is `if (!self->_idleCleanupTimer [...]`, and a caller that
    /// builds one pool per node (as `backend::mux::pool_for` does) has that for free.
    pub fn start_idle_cleanup(self: &Arc<Self>) -> Option<JoinHandle<()>> {
        let check = self.idle_options().check;
        if check.is_zero() {
            return None;
        }
        let weak: Weak<Pool> = Arc::downgrade(self);
        std::thread::Builder::new()
            .name("mux-idle".into())
            .spawn(move || loop {
                std::thread::sleep(check);
                match weak.upgrade() {
                    Some(pool) => {
                        pool.idle_tick();
                    }
                    // The group is gone, so the timer has nothing to clean up: this is the engine's
                    // weak reference, one way.
                    None => return,
                }
            })
            .ok()
    }

    /// The order the group would try its sessions in, for a test that needs to see it - the engine's
    /// map is keyed by a group id and has no other observable.
    #[cfg(test)]
    fn order(&self) -> Vec<usize> {
        self.sessions
            .lock()
            .expect("the sessions")
            .iter()
            .map(|s| Arc::as_ptr(s) as usize)
            .collect()
    }

    /// Open a stream to `target` on this pool, dialling through `outer` when a session has to be made.
    ///
    /// `outer` is a function rather than a stream because the common case - a session already going -
    /// must dial nothing at all: the whole point of a pool is that the second flow pays no handshake.
    pub fn open(
        &self,
        target: &str,
        datagram: bool,
        outer: &dyn Fn() -> io::Result<Box<dyn Stream>>,
    ) -> io::Result<Box<dyn Stream>> {
        let data = mux_data(target, datagram).map_err(invalid)?;
        for session in self.candidates() {
            let id = self.take_stream_id();
            match session.open_with_id(id, &data) {
                Ok(stream) => {
                    self.prefer(&session);
                    return Ok(stream);
                }
                // The session died between the filter and here, or the id was already in flight: try
                // the next, and make a new session when there is none left.
                Err(_) => continue,
            }
        }
        let session = Session::spawn(outer()?)?;
        let id = self.take_stream_id();
        let stream = session.open_with_id(id, &data)?;
        self.admit(session);
        Ok(stream)
    }

    /// How many sessions are alive, for a caller that reports the pool rather than guessing at it.
    pub fn live_sessions(&self) -> usize {
        let sessions: Vec<Arc<Session>> = self.sessions.lock().expect("the sessions").clone();
        for session in &sessions {
            if session.finished.load(Ordering::Acquire) {
                self.forget(session);
            }
        }
        self.sessions.lock().expect("the sessions").len()
    }

    /// Drop every session, which ends the node connections under them.
    pub fn close(&self) {
        let mut sessions = self.sessions.lock().expect("the sessions");
        for session in sessions.drain(..) {
            session.close();
        }
    }
}

impl Session {
    /// Start a session on `outer`.
    ///
    /// `outer` must be the connection the node speaks on, already handshaked: the frames this session
    /// writes are that connection's payload, so whatever the backend did to get here - a VLESS request
    /// with `command=Mux` for the magic address, a Trojan header - is this session's transport.
    pub fn spawn(outer: Box<dyn Stream>) -> io::Result<Arc<Session>> {
        outer.set_nonblocking(true)?;
        let (wake, wake_peer) = UnixStream::pair()?;
        wake_peer.set_nonblocking(true)?;
        let shared = Arc::new(Shared {
            send: Mutex::new(Send {
                outer,
                out: Vec::new(),
                off: 0,
                running: true,
            }),
            wake: wake_peer,
            closed: AtomicBool::new(false),
        });
        let session = Arc::new(Session {
            shared: Arc::clone(&shared),
            streams: Mutex::new(HashMap::new()),
            inbox: Mutex::new(Vec::new()),
            opened: Mutex::new(VecDeque::new()),
            local_next: Mutex::new(1),
            driver: Mutex::new(None),
            finished: Arc::new(AtomicBool::new(false)),
            idle_since: Mutex::new(None),
        });
        let me = Arc::clone(&session);
        let handle = std::thread::Builder::new()
            .name("mux".into())
            .spawn(move || me.drive(wake))
            .map_err(|e| io::Error::other(format!("no thread for a mux session: {e}")))?;
        *session.driver.lock().expect("the driver handle") = Some(handle);
        Ok(session)
    }

    /// Open one stream, with `data` as the address block it opens to and `id` as its id.
    ///
    /// `data` is what `-[DLWTrojanBackend generateMuxData]` builds - the tag byte and then the address -
    /// and it becomes the `New` frame's **metadata**: the engine copies the address out of it
    /// (`marshal` reads the type at offset 2 and copies the block) and sends whatever follows as the
    /// frame's payload, which is why the address is not a payload here either.
    ///
    /// The application's end of a socketpair is returned; the driver keeps the other. The id is the
    /// caller's to allocate because the counter belongs to the pool rather than to this session.
    pub fn open_with_id(&self, id: u32, data: &[u8]) -> io::Result<Box<dyn Stream>> {
        let (host, port, datagram) = mux_target(data).map_err(invalid)?;
        let network = if datagram { NETWORK_UDP } else { NETWORK_TCP };
        let (app, mine) = UnixStream::pair()?;
        mine.set_nonblocking(true)?;
        self.take_stream(id, mine)?;
        let frame = Frame::opening(id as u16, xudp::Target::new(&host, port), network, None);
        self.send_frame(&frame)?;
        Ok(Box::new(MuxStream {
            app,
            shared: Arc::clone(&self.shared),
        }))
    }

    /// Open one stream, allocating the id from a counter of this session's own.
    ///
    /// A pool must use [`Pool::open`] instead, so that two sessions of one server cannot both hand out
    /// the same id - which is exactly what the engine's one counter exists to prevent.
    pub fn open(&self, data: &[u8]) -> io::Result<Box<dyn Stream>> {
        let id = {
            let mut guard = self.local_next.lock().expect("the local counter");
            let id = *guard;
            *guard = if id >= u32::from(u16::MAX) { 1 } else { id + 1 };
            id
        };
        self.open_with_id(id, data)
    }

    /// How many streams are running, which is what a reuse limit is about.
    pub fn stream_count(&self) -> u32 {
        self.streams.lock().expect("the streams").len() as u32
    }

    /// The moment this session became idle, which is `-[DLWMuxSession idleSince]`: `Some` only between
    /// being seen empty and either a stream opening or a sweep taking it. `None` is the engine's
    /// `idleSince <= 0`, and it is why a session nobody has looked at is never cleaned up.
    pub fn idle_since(&self) -> Option<Instant> {
        *self.idle_since.lock().expect("the idle stamp")
    }

    /// Take note of whether this session has streams, which is what starts and stops its idle clock.
    /// The engine stamps `idleSince` at the session's own stream transition; a group that polls (its
    /// cleanup *is* a timer, `-[DLWMuxSessionGroup performIdleCleanup]`) sees the same thing one check
    /// interval later, so a session goes at most one interval after the engine would have taken it.
    fn observe(&self, now: Instant) {
        let mut stamp = self.idle_since.lock().expect("the idle stamp");
        if self.stream_count() == 0 {
            stamp.get_or_insert(now);
        } else {
            *stamp = None;
        }
    }

    /// Whether the driver has given up: the peer went away, or the session was idle with nothing on it.
    pub fn finished(&self) -> bool {
        self.finished.load(Ordering::Acquire)
    }

    /// Bytes read from the peer that have not reached the applications yet.
    ///
    /// The instrument for the one thing a mux session has to get right about flow control: this side
    /// reads the node connection *whenever* it has room, so with nothing to stop it a peer that talks
    /// faster than the applications read can pile the whole transfer up here. A socket would apply
    /// back-pressure; this session has to do it itself.
    pub fn queued_bytes(&self) -> usize {
        self.backlog()
    }

    /// The same number, without the public name, for the driver's own pass.
    fn backlog(&self) -> usize {
        let streams = self.streams.lock().expect("the streams");
        let pending: usize = streams
            .values()
            .map(|state| state.to_app.len() - state.to_app_off)
            .sum();
        pending + self.inbox.lock().expect("the inbox").len()
    }

    /// The next stream the peer opened: its id, the address it was for, and the application's end of it.
    pub fn next_opened(&self) -> Option<(u32, Option<xudp::Target>, UnixStream)> {
        self.opened.lock().expect("the opens").pop_front()
    }

    /// Close the session's connection, and the streams on it with it.
    pub fn close(&self) {
        self.shared.closed.store(true, Ordering::Release);
        self.wake_driver();
    }

    fn wake_driver(&self) {
        let _ = self
            .shared
            .wake
            .try_clone()
            .and_then(|mut w| w.write_all(&[0]));
    }

    fn send_frame(&self, frame: &Frame) -> io::Result<()> {
        let bytes = frame.encode().map_err(invalid)?;
        let mut send = self.shared.send.lock().expect("the send side");
        if !send.running {
            return Err(io::Error::new(
                io::ErrorKind::BrokenPipe,
                "the session's connection is gone",
            ));
        }
        send.out.extend_from_slice(&bytes);
        let pending = send.flush();
        drop(send);
        if pending {
            // Queued rather than sent, so the driver has to be told: without the byte, a frame with no
            // application data behind it would wait for the next tick.
            self.wake_driver();
        }
        Ok(())
    }

    fn take_stream(&self, id: u32, mine: UnixStream) -> io::Result<()> {
        let mut streams = self.streams.lock().expect("the streams");
        if streams.contains_key(&id) {
            return Err(io::Error::new(
                io::ErrorKind::AddrInUse,
                format!("stream {id} is already open on this session"),
            ));
        }
        streams.insert(id, StreamState::new(mine));
        Ok(())
    }

    /// Take the frames the peer sent and put their bytes where they belong.
    ///
    /// The control frames are handled here rather than by a caller: a `SYN` for a stream nobody reads is
    /// still a stream the peer believes exists, and an `UPD` is the only thing that lets this side keep
    /// sending on a stream whose window has run out.
    fn ingest(&self, bytes: &[u8]) -> Result<(), String> {
        let mut inbox = self.inbox.lock().expect("the inbox");
        inbox.extend_from_slice(bytes);
        // `parse_all_any` rather than `parse_all`: a session's peer opens streams, and the client-side
        // reader refuses a `New` frame on principle.
        let (frames, used) = xudp::parse_all_any(&inbox)?;
        if used > 0 {
            inbox.drain(..used);
        }
        drop(inbox);
        for frame in frames {
            self.frame(frame)?;
        }
        Ok(())
    }

    fn frame(&self, frame: Frame) -> Result<(), String> {
        let id = u32::from(frame.session_id);
        match frame.status {
            Status::New => {
                // The application's end goes to whoever accepts the stream; the driver keeps its own and
                // starts moving bytes at once, so nothing sent after the `New` is lost while a caller is
                // deciding what to do with it. The address it was for is the frame's target.
                let (app, mine) = UnixStream::pair().map_err(|e| e.to_string())?;
                let _ = mine.set_nonblocking(true);
                self.take_stream(id, mine).map_err(|e| e.to_string())?;
                self.opened
                    .lock()
                    .expect("the opens")
                    .push_back((id, frame.target, app));
                Ok(())
            }
            Status::Keep | Status::KeepAlive => {
                let mut streams = self.streams.lock().expect("the streams");
                if let Some(state) = streams.get_mut(&id) {
                    state.to_app.extend_from_slice(&frame.payload);
                }
                Ok(())
            }
            Status::End => {
                let mut streams = self.streams.lock().expect("the streams");
                if let Some(state) = streams.get_mut(&id) {
                    state.peer_ended = true;
                }
                Ok(())
            }
        }
    }

    /// Pass the peer's end on to the application, once everything read has been handed over.
    ///
    /// In its own step because of the ordering: the last bytes and the `End` that follows them arrive in
    /// one read, so a half-close taken when the frame is seen would arrive before the bytes it belongs
    /// behind - and the application would read them as gone.
    fn settle_peer(&self, id: u32) {
        let mut streams = self.streams.lock().expect("the streams");
        let Some(state) = streams.get_mut(&id) else {
            return;
        };
        if state.peer_ended && !state.peer_shut && state.to_app_off == state.to_app.len() {
            state.peer_shut = true;
            // Half-close the application's end, so its next read sees the end rather than waiting for
            // bytes that are not coming.
            let _ = state.mine.shutdown(std::net::Shutdown::Write);
        }
    }

    /// One pass: poll the descriptors, then move whatever they reported.
    fn serve(&self, wait: libc::c_int) -> bool {
        let (mut fds, roles) = self.poll_set();
        if fds.is_empty() {
            return false;
        }
        let ret = poller::poll(&mut fds, wait);
        if ret.unwrap_or(0) == 0 {
            return false;
        }
        let mut moved = false;
        for (slot, role) in fds.iter().zip(roles.iter()) {
            if slot.revents == 0 {
                continue;
            }
            match *role {
                Role::Wake => {
                    self.drain_wake();
                    if self.shared.closed.load(Ordering::Acquire) {
                        return moved;
                    }
                }
                Role::Outer => {
                    if slot.revents & libc::POLLOUT != 0 {
                        let mut send = self.shared.send.lock().expect("the send side");
                        moved |= send.flush();
                    }
                    if slot.revents & libc::POLLIN != 0 {
                        moved |= self.read_outer();
                    }
                }
                Role::App(id) => {
                    if slot.revents & libc::POLLOUT != 0 {
                        moved |= self.push_to_app(id);
                    }
                    if slot.revents & libc::POLLIN != 0 {
                        moved |= self.pull_from_app(id);
                    }
                }
            }
        }
        // The peer's end goes on after its bytes have, for **every** stream and not only the ones this
        // pass had something to do for: an `End` can arrive on a quiet stream, and waiting for that
        // stream's own descriptor to say something is waiting forever.
        let ids: Vec<u32> = self
            .streams
            .lock()
            .expect("the streams")
            .keys()
            .copied()
            .collect();
        for id in ids {
            self.settle_peer(id);
        }
        self.reap();
        moved
    }

    /// The descriptors this session waits on, and what each one is for.
    fn poll_set(&self) -> (Vec<PollFd>, Vec<Role>) {
        let queued = {
            let send = self.shared.send.lock().expect("the send side");
            !send.out.is_empty() || !send.running
        };
        // Read the node connection only while the applications are keeping up: this is the back-pressure
        // the session owes (see [`QUEUE_LIMIT`]). The descriptors are rebuilt every pass, so the moment
        // the queue drains the read comes back.
        let backed_up = self.backlog() >= QUEUE_LIMIT;
        let mut fds = Vec::with_capacity(self.stream_count() as usize + 2);
        let mut roles = Vec::with_capacity(fds.capacity());
        fds.push(PollFd::new(
            poller::socket(&self.shared.wake),
            poller::POLLIN,
        ));
        roles.push(Role::Wake);
        // A connection that has failed is not waited on at all, which is what ends the session rather
        // than leaving it polling a dead descriptor.
        if let Some(fd) = self
            .shared
            .send
            .lock()
            .expect("the send side")
            .outer
            .socket()
        {
            let mut events = if queued { poller::POLLOUT } else { 0 };
            if !backed_up {
                events |= poller::POLLIN;
            }
            fds.push(PollFd::new(fd, events));
            roles.push(Role::Outer);
        }
        let streams = self.streams.lock().expect("the streams");
        for (id, state) in streams.iter() {
            // Readable while the application has not ended its side. There is no window to respect: this
            // frame has no flow control at all, which is the whole difference from the KCP carriage's
            // smux frames - the transport's own back-pressure is the only limit.
            let readable = !state.from_app_ended;
            let writable = state.to_app_off < state.to_app.len();
            if !readable && !writable {
                continue;
            }
            fds.push(PollFd::new(
                poller::socket(&state.mine),
                (if readable { poller::POLLIN } else { 0 })
                    | if writable { poller::POLLOUT } else { 0 },
            ));
            roles.push(Role::App(*id));
        }
        (fds, roles)
    }

    fn drain_wake(&self) {
        let mut sink = [0u8; 64];
        if let Ok(mut w) = self.shared.wake.try_clone() {
            while let Ok(n) = w.read(&mut sink) {
                if n == 0 {
                    break;
                }
            }
        }
    }

    /// What the peer said, taken in.
    fn read_outer(&self) -> bool {
        let mut buf = vec![0u8; 64 * 1024];
        let got = {
            let mut send = self.shared.send.lock().expect("the send side");
            match send.outer.read(&mut buf) {
                Ok(n) => n,
                Err(ref e) if would_block(e) => 0,
                Err(_) => {
                    send.running = false;
                    0
                }
            }
        };
        if got == 0 {
            if !self.shared.closed.load(Ordering::Acquire) {
                let running = self.shared.send.lock().expect("the send side").running;
                if !running {
                    // The connection failed: every stream on it is over.
                    self.shared.closed.store(true, Ordering::Release);
                    return true;
                }
            }
            return false;
        }
        if self.ingest(&buf[..got]).is_err() {
            self.shared.closed.store(true, Ordering::Release);
            return true;
        }
        true
    }

    /// Hand the application its bytes.
    ///
    /// No `UPD` goes back: this frame layer has no window for one to open. What a peer knows about this
    /// side's consumption is what the transport tells it, which is what the engine's own mux session has
    /// to work with too.
    fn push_to_app(&self, id: u32) -> bool {
        let mut streams = self.streams.lock().expect("the streams");
        let Some(state) = streams.get_mut(&id) else {
            return false;
        };
        let mut moved = false;
        while state.to_app_off < state.to_app.len() {
            match state.mine.write(&state.to_app[state.to_app_off..]) {
                Ok(0) => break,
                Ok(n) => {
                    state.to_app_off += n;
                    moved = true;
                }
                Err(ref e) if would_block(e) => break,
                Err(_) => {
                    // The application's end is gone, so the stream is finished.
                    state.gone = true;
                    break;
                }
            }
        }
        if state.to_app_off == state.to_app.len() {
            state.to_app.clear();
            state.to_app_off = 0;
        }
        moved
    }

    /// Take the application's bytes and frame them for the peer.
    fn pull_from_app(&self, id: u32) -> bool {
        let (payload, eof) = {
            let mut streams = self.streams.lock().expect("the streams");
            let Some(state) = streams.get_mut(&id) else {
                return false;
            };
            if state.from_app_ended {
                (Vec::new(), false)
            } else {
                let mut buf = vec![0u8; MAX_PAYLOAD];
                match state.mine.read(&mut buf) {
                    Ok(0) => {
                        state.from_app_ended = true;
                        (Vec::new(), true)
                    }
                    Ok(n) => {
                        buf.truncate(n);
                        (buf, false)
                    }
                    Err(ref e) if would_block(e) => (Vec::new(), false),
                    Err(_) => {
                        state.gone = true;
                        (Vec::new(), true)
                    }
                }
            }
        };
        let mut moved = false;
        if !payload.is_empty() {
            let frame = Frame::carrying(id as u16, &payload);
            match frame.encode() {
                Ok(_) => {
                    let _ = self.send_frame(&frame);
                    moved = true;
                }
                Err(_) => self.shared.closed.store(true, Ordering::Release),
            }
        }
        if eof {
            moved |= self.send_fin(id);
        }
        moved
    }

    /// Tell the peer this stream is done.
    fn send_fin(&self, id: u32) -> bool {
        let mut streams = self.streams.lock().expect("the streams");
        let Some(state) = streams.get_mut(&id) else {
            return false;
        };
        if state.sent_fin {
            return false;
        }
        state.sent_fin = true;
        drop(streams);
        let end = Frame::blank(id as u16, Status::End);
        let _ = self.send_frame(&end);
        true
    }

    /// Drop the streams whose application has gone.
    fn reap(&self) {
        let mut streams = self.streams.lock().expect("the streams");
        let dead: Vec<u32> = streams
            .iter()
            .filter(|(_, state)| state.gone)
            .map(|(id, _)| *id)
            .collect();
        for id in dead {
            streams.remove(&id);
        }
    }

    /// The driver: wait for a descriptor, move what it reported, and end when there is nothing left.
    fn drive(&self, _wake: UnixStream) {
        let mut idle_since = Instant::now();
        loop {
            if self.shared.closed.load(Ordering::Acquire) {
                break;
            }
            // A pass that moved something is worth another look before waiting: the descriptors may
            // still have bytes, and waiting on a socket that is already readable is a sleep, not a wait.
            let moved = self.serve(0);
            if moved {
                idle_since = Instant::now();
                continue;
            }
            if self.stream_count() == 0 && idle_since.elapsed() > IDLE {
                break;
            }
            let _ = self.serve(TICK.as_millis() as libc::c_int);
        }
        self.shared.closed.store(true, Ordering::Release);
        {
            let mut send = self.shared.send.lock().expect("the send side");
            send.running = false;
        }
        // The applications see the end of the connection as their ends are closed.
        self.streams.lock().expect("the streams").clear();
        self.finished.store(true, Ordering::Release);
    }
}

/// Which descriptor a slot in the driver's poll set is about.
enum Role {
    Wake,
    Outer,
    App(u32),
}

/// The driver's view of one stream, before it has anything owed to the application.
impl StreamState {
    fn new(mine: UnixStream) -> StreamState {
        StreamState {
            mine,
            to_app: Vec::new(),
            to_app_off: 0,
            from_app_ended: false,
            sent_fin: false,
            peer_ended: false,
            peer_shut: false,
            gone: false,
        }
    }
}

/// One mux stream, as the application sees it: a socket with a descriptor, under which a driver thread
/// is moving bytes to and from the session's frames.
pub struct MuxStream {
    app: UnixStream,
    shared: Arc<Shared>,
}

impl Read for MuxStream {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        self.app.read(buf)
    }
}

impl Write for MuxStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        self.app.write(buf)
    }

    fn flush(&mut self) -> io::Result<()> {
        self.app.flush()
    }
}

impl Stream for MuxStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(MuxStream {
            app: self.app.try_clone()?,
            shared: Arc::clone(&self.shared),
        }))
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.app.set_nonblocking(on)
    }

    /// One thread per direction is fine here: the two directions are two ends of a socketpair, so a
    /// blocking read on one cannot hold the other - which is the distinction from a TLS session, where
    /// both directions are one object under one lock.
    fn shareable_across_threads(&self) -> bool {
        true
    }

    fn socket(&self) -> Option<crate::poller::Socket> {
        Some(self.app.as_raw_fd())
    }

    fn shutdown_write(&self) -> io::Result<()> {
        // Half-close the application's end: the driver reads the end of it as this stream's FIN, so the
        // peer sees the same byte stream and then the end of it.
        self.app.shutdown(std::net::Shutdown::Write)
    }
}

impl Drop for MuxStream {
    fn drop(&mut self) {
        // Dropping one handle is not the end of the stream - a `dup`ed copy keeps the socket open - so
        // this shuts the descriptor down rather than closing it, and the driver's `FIN` follows when
        // the last handle has gone.
        let _ = self.app.shutdown(std::net::Shutdown::Both);
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::io_util::TcpStreamBox;
    use std::net::{TcpListener, TcpStream};

    /// Two sessions on a real socket, which is what the two ends of a node connection are.
    ///
    /// TCP rather than the socketpair the streams themselves use, because the thing under test is a
    /// session over a *connection*: a memory pair would not exercise the descriptor plumbing that the
    /// driver polls on.
    fn sessions() -> (Arc<Session>, Arc<Session>) {
        let listener = TcpListener::bind("127.0.0.1:0").expect("a port");
        let addr = listener.local_addr().expect("an address");
        let accepted = std::thread::spawn(move || listener.accept().expect("accept").0);
        let client = TcpStream::connect(addr).expect("connect");
        let node = accepted.join().expect("the accepting thread");
        (
            Session::spawn(Box::new(TcpStreamBox(client))).expect("the client's session"),
            Session::spawn(Box::new(TcpStreamBox(node))).expect("the node's session"),
        )
    }

    /// Wait for the driver to get somewhere, with a deadline rather than a sleep.
    fn wait<T>(what: &str, mut f: impl FnMut() -> Option<T>) -> T {
        let deadline = Instant::now() + Duration::from_secs(5);
        loop {
            if let Some(got) = f() {
                return got;
            }
            assert!(Instant::now() < deadline, "{what} never happened");
            std::thread::sleep(Duration::from_millis(2));
        }
    }

    /// Read from a socket that would rather block, so a test that is wrong fails rather than hangs.
    fn read_from(stream: &mut UnixStream, out: &mut [u8]) -> usize {
        stream
            .set_read_timeout(Some(Duration::from_secs(5)))
            .expect("a read timeout");
        stream.read(out).expect("a read")
    }

    /// Read exactly this many bytes, however many reads it takes.
    fn read_exactly(stream: &mut UnixStream, want: usize) -> Vec<u8> {
        stream
            .set_read_timeout(Some(Duration::from_secs(5)))
            .expect("a read timeout");
        let mut got = vec![0u8; want];
        let mut filled = 0;
        while filled < want {
            match stream.read(&mut got[filled..]) {
                Ok(0) => panic!("the stream ended after {filled} bytes and {want} were promised"),
                Ok(n) => filled += n,
                Err(e) => panic!("read: {e}"),
            }
        }
        got
    }

    /// The claim of the pool, end to end: a stream opens with a target on it, the two ends exchange
    /// bytes over the one connection, and the end of the stream is a half-close.
    #[test]
    fn a_stream_crosses_between_two_sessions() {
        let (client, node) = sessions();
        let data = mux_data("example.com:80", false).expect("the header");
        let mut out = client.open_with_id(1, &data).expect("open");

        // The peer sees the stream, which is what makes one connection serve many targets.
        let (id, target, mut inbound) = wait("the node to see the stream", || node.next_opened());
        assert_eq!(id, 1, "the id the opener allocated");
        // And where it was for: the address rides the `New` frame's metadata, which is where the engine's
        // own `marshal` copies it to (`payload[2]` is the type it reads).
        assert_eq!(
            target,
            Some(xudp::Target::new("example.com", 80)),
            "the opener's target, read off the frame"
        );

        // Up, then down: each direction is the other one's hand-off.
        out.write_all(b"the request").expect("write");
        out.flush().expect("flush");
        let mut got = [0u8; 32];
        let n = read_from(&mut inbound, &mut got);
        assert_eq!(&got[..n], b"the request");

        inbound.write_all(b"the reply").expect("write");
        inbound.flush().expect("flush");
        let mut back = [0u8; 32];
        let n = wait("the reply", || match out.read(&mut back) {
            Ok(0) => None,
            Ok(n) => Some(n),
            Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => None,
            Err(e) => panic!("read: {e}"),
        });
        assert_eq!(&back[..n], b"the reply");

        // Half-close: the node's end goes, and the client's read sees the end of the stream rather
        // than waiting for bytes that are not coming.
        inbound
            .shutdown(std::net::Shutdown::Write)
            .expect("half-close");
        let ended = wait("the end of the stream", || match out.read(&mut back) {
            Ok(0) => Some(true),
            Ok(_) => None,
            Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => None,
            Err(e) => panic!("read: {e}"),
        });
        assert!(
            ended,
            "the FIN has to reach the application as an end of file"
        );
    }

    /// A peer that talks faster than the application reads must not be able to grow a queue here.
    ///
    /// This is the flow control a mux session owes: the node connection is read whenever it has room, so
    /// without a limit the whole of a fast peer's transfer piles up in memory instead of waiting in the
    /// transport's own buffers. A socket does this for free; this has to do it on purpose.
    ///
    /// Both halves are asserted, because either one alone is easy to pass by doing nothing: the queue
    /// stays bounded *while* the data is arriving, and every byte of it arrives intact afterwards.
    #[test]
    fn a_peer_that_outruns_the_application_cannot_grow_an_unbounded_queue() {
        const PAYLOAD: usize = 8 * 1024 * 1024;
        /// Well under what the peer offers, and well over one frame: a bound, not a measurement.
        const BOUND: usize = 1024 * 1024;

        let (client, node) = sessions();
        let data = mux_data("example.com:80", false).expect("the header");
        let mut out = client.open_with_id(1, &data).expect("open");
        let (_id, _target, mut inbound) = wait("the node to see the stream", || node.next_opened());

        // The peer writes eight megabytes and the application reads nothing for a while.
        let writer = std::thread::spawn(move || {
            let chunk = vec![0xABu8; 64 * 1024];
            let mut sent = 0usize;
            while sent < PAYLOAD {
                match inbound.write(&chunk) {
                    Ok(0) => break,
                    Ok(n) => sent += n,
                    Err(_) => break,
                }
            }
            sent
        });

        // Let it move as much as it can, watching the queue rather than the clock.
        let deadline = std::time::Instant::now() + Duration::from_secs(5);
        let mut peak = 0usize;
        while std::time::Instant::now() < deadline {
            peak = peak.max(client.queued_bytes());
            if peak > BOUND {
                break;
            }
            std::thread::sleep(Duration::from_millis(5));
        }
        assert!(
            peak <= BOUND,
            "the session queued {peak} bytes while the application was not reading, and the bound is \
             {BOUND}: a peer that talks faster than the reader has to wait in the transport, not here"
        );

        // And now read it all: the transfer still has to be intact, which is the other half of not
        // dropping what the bound keeps out.
        let mut got = 0usize;
        let mut buf = vec![0u8; 64 * 1024];
        let deadline = std::time::Instant::now() + Duration::from_secs(30);
        while got < PAYLOAD && std::time::Instant::now() < deadline {
            match out.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    assert!(
                        buf[..n].iter().all(|b| *b == 0xAB),
                        "byte {} of the stream is not the peer's",
                        got + n
                    );
                    got += n;
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    std::thread::sleep(Duration::from_millis(2))
                }
                Err(e) => panic!("read: {e}"),
            }
        }
        let offered = writer.join().expect("the peer's thread");
        assert_eq!(got, offered, "every byte the peer managed to write arrived");
        assert_eq!(got, PAYLOAD, "and the peer managed to write all of them");
    }

    /// Several streams at once, interleaved, each with its own bytes: the thing a mux is *for*, and the
    /// shape where a per-stream mix-up hides.
    ///
    /// One stream's test cannot see it. A session that kept one queue for all of them would hand stream
    /// 1's bytes to whoever asked first, and a session whose ids were off by one would hand them to the
    /// wrong stream - both of which pass every single-stream test ever written.
    #[test]
    fn several_streams_carry_their_own_bytes_at_the_same_time() {
        const STREAMS: u32 = 4;
        const PER_STREAM: usize = 256 * 1024;
        let (client, node) = sessions();

        // Four streams, each opened by the client with its own target.
        let mut apps: Vec<(u32, Box<dyn Stream>)> = Vec::new();
        for id in 1..=STREAMS {
            let data = mux_data(&format!("host{id}.example:80"), false).expect("the header");
            let out = client.open_with_id(id, &data).expect("open");
            apps.push((id, out));
        }
        // The peer takes each one, and checks the address it was asked for - which is the other half of
        // "the ids are not off by one".
        let mut peers: Vec<(u32, UnixStream)> = Vec::new();
        for _ in 1..=STREAMS {
            let (id, target, inbound) = wait("the node to see each stream", || node.next_opened());
            let target = target.expect("an address");
            assert_eq!(
                target.host,
                format!("host{id}.example"),
                "the id and the target it was opened for have to agree"
            );
            peers.push((id, inbound));
        }

        // Everyone writes at once, in small pieces, while everyone reads: the session has to keep four
        // streams' bytes apart while they are all moving.
        let mut writers = Vec::new();
        for (id, mut inbound) in peers {
            writers.push(std::thread::spawn(move || {
                let piece = vec![id as u8; 1024];
                let mut sent = 0usize;
                while sent < PER_STREAM {
                    match inbound.write(&piece) {
                        Ok(0) => break,
                        Ok(n) => sent += n,
                        Err(_) => break,
                    }
                }
                sent
            }));
        }

        let mut got = vec![0usize; STREAMS as usize + 1];
        let mut buf = vec![0u8; 16 * 1024];
        let deadline = std::time::Instant::now() + Duration::from_secs(60);
        while got[1..].iter().any(|n| *n < PER_STREAM) && std::time::Instant::now() < deadline {
            let mut moved = false;
            for (id, out) in apps.iter_mut() {
                if got[*id as usize] >= PER_STREAM {
                    continue;
                }
                match out.read(&mut buf) {
                    Ok(0) => break,
                    Ok(n) => {
                        assert!(
                            buf[..n].iter().all(|b| *b == *id as u8),
                            "stream {id} received a byte that belongs to another stream"
                        );
                        got[*id as usize] += n;
                        moved = true;
                    }
                    Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {}
                    Err(e) => panic!("stream {id}: read: {e}"),
                }
            }
            if !moved {
                std::thread::sleep(Duration::from_millis(2));
            }
        }
        for writer in writers {
            let sent = writer.join().expect("the peer's thread");
            assert_eq!(sent, PER_STREAM, "the peer wrote all of its own stream");
        }
        for id in 1..=STREAMS {
            assert_eq!(
                got[id as usize], PER_STREAM,
                "stream {id} did not receive all of its bytes"
            );
        }
        assert!(
            client.queued_bytes() <= QUEUE_LIMIT + MAX_PAYLOAD,
            "and the session stayed inside the window it applies to the peer"
        );
    }

    /// The idle policy as the engine states it: the option string's three numbers with the engine's own
    /// normalisation, and a sweep that takes a session only once something has said it *is* idle and
    /// that was longer ago than the timeout.
    #[test]
    fn an_idle_session_goes_only_once_a_sweep_has_seen_it_idle_past_the_timeout() {
        let (a, b) = sessions();
        let pool = Pool::with_mode("a node", Mode::Group { pool: true }, 0);
        pool.admit(Arc::clone(&a));
        pool.admit(Arc::clone(&b));

        // No policy: a pool nobody gave an option string to does nothing.
        let now = Instant::now();
        assert_eq!(pool.perform_idle_cleanup(now), 0);
        assert_eq!(pool.live_sessions(), 2);

        // The engine's string, and the engine's normalisation of it.
        pool.set_idle_option("10,600,2");
        let options = pool.idle_options();
        assert_eq!(options.check, Duration::from_secs(10));
        assert_eq!(options.timeout, Duration::from_secs(600));
        assert_eq!(options.min_idle, 2);
        // The short ends of the same string are replaced rather than believed.
        let short = IdleOptions::parse("1,0,0");
        assert!(short.check >= Duration::from_secs(15) && short.check < Duration::from_secs(30));
        assert_eq!(short.timeout, short.check, "the timeout falls back");
        assert_eq!(short.min_idle, 1);

        // A session nobody has said is idle is not a candidate even with a cutoff in the future - the
        // engine's `idleSince <= 0` branch, and the sweep is what stamps them.
        assert_eq!(pool.remove_idle_before(now + Duration::from_secs(3600)), 0);
        assert_eq!(
            pool.perform_idle_cleanup(now),
            0,
            "600 seconds have not passed"
        );
        assert_eq!(pool.live_sessions(), 2);

        // Once they have, each goes, and only once.
        assert_eq!(pool.perform_idle_cleanup(now + Duration::from_secs(700)), 2);
        assert_eq!(pool.live_sessions(), 0);

        // Single mode has one slot, and the sweep takes it the same way.
        let single = Pool::with_mode("a node", Mode::Single, 0);
        single.set_idle_option("10,600,1");
        single.admit(a);
        assert_eq!(single.perform_idle_cleanup(now), 0);
        assert_eq!(
            single.perform_idle_cleanup(now + Duration::from_secs(700)),
            1
        );
        assert_eq!(single.live_sessions(), 0);
    }

    /// The engine's `isPoolMode` decides *where a session that was just made goes*, and
    /// `bringSessionToHead:` decides where a session that was just used goes. Both are one line in the
    /// group, and both are all a caller can see of its order.
    #[test]
    fn a_new_session_goes_to_the_tail_of_a_pool_and_the_head_of_a_group() {
        let (a, b) = sessions();
        let at = |s: &Arc<Session>| Arc::as_ptr(s) as usize;

        // A plain group: the newest is preferred, which is what this module did before either mode
        // existed - and what putting a new session at the head buys.
        let group = Pool::with_mode("a node", Mode::Group { pool: false }, 0);
        group.admit(Arc::clone(&a));
        group.admit(Arc::clone(&b));
        assert_eq!(group.order(), vec![at(&b), at(&a)], "the newest is first");

        // A pool: the oldest is preferred, so its sessions fill in the order they were made.
        let pool = Pool::with_mode("a node", Mode::Group { pool: true }, 0);
        pool.admit(Arc::clone(&a));
        pool.admit(Arc::clone(&b));
        assert_eq!(pool.order(), vec![at(&a), at(&b)], "the oldest is first");

        // Using one moves it to the front of either order.
        pool.prefer(&b);
        assert_eq!(pool.order(), vec![at(&b), at(&a)]);
        group.prefer(&a);
        assert_eq!(group.order(), vec![at(&a), at(&b)]);

        // Single mode has one slot: a second session replaces the first rather than joining an order.
        let single = Pool::with_mode("a node", Mode::Single, 0);
        single.admit(Arc::clone(&a));
        single.admit(Arc::clone(&b));
        assert_eq!(single.order(), vec![at(&b)]);
        single.prefer(&b);
        assert_eq!(single.order(), vec![at(&b)], "there is no order to move in");
        assert!(single.forget(&b));
        assert!(!single.forget(&b), "and it is gone only once");
        assert_eq!(single.mode(), Mode::Single);
        assert_eq!(group.mode(), Mode::Group { pool: false });
    }

    /// The reason a pool exists: the second stream costs no dial, and the reuse limit is what makes a
    /// new session at all.
    #[test]
    fn a_pool_reuses_its_session_and_dials_again_at_the_limit() {
        // The dials are counted rather than timed: "no handshake" is the claim, and a connect that was
        // never made is the only thing that proves it. The listener is never accepted from - a backlog
        // is enough for a connect to complete - which also keeps this test from leaving a thread blocked
        // in `accept` when the binary exits.
        let listener = TcpListener::bind("127.0.0.1:0").expect("a port");
        let addr = listener.local_addr().expect("an address");
        let dials = std::sync::atomic::AtomicUsize::new(0);
        let outer = || {
            dials.fetch_add(1, Ordering::AcqRel);
            Ok(
                Box::new(TcpStreamBox(TcpStream::connect(addr).expect("connect")))
                    as Box<dyn Stream>,
            )
        };

        let pool = Pool::new("a node");
        let _first = pool.open("one.example:80", false, &outer).expect("first");
        let _second = pool.open("two.example:443", false, &outer).expect("second");
        assert_eq!(
            dials.load(Ordering::Acquire),
            1,
            "one session for two streams"
        );
        assert_eq!(pool.live_sessions(), 1);

        // And with a limit of one stream per session, the second stream needs a connection of its own.
        let limited = Pool::with_reuse("a node", 1);
        let _first = limited
            .open("one.example:80", false, &outer)
            .expect("first");
        let _second = limited
            .open("two.example:443", false, &outer)
            .expect("second");
        assert_eq!(
            dials.load(Ordering::Acquire),
            3,
            "the limit is what makes a second session"
        );
        assert_eq!(limited.live_sessions(), 2);
        pool.close();
        limited.close();
        drop(listener);
    }

    /// The `SYN` payload is an address in the frame layer's own format, and every shape a tunnel can
    /// ask for has to come back out of it unchanged.
    #[test]
    fn the_mux_header_round_trips_every_address_shape() {
        for (target, datagram) in [
            ("1.2.3.4:80", false),
            ("example.com:443", false),
            ("[2001:db8::1]:8443", false),
            ("1.2.3.4:53", true),
        ] {
            let data = mux_data(target, datagram).expect("a header");
            let (host, port, got) = mux_target(&data).expect("an address");
            let (want_host, want_port) = if let Some(rest) = target.strip_prefix('[') {
                let (host, port) = rest.split_once("]:").expect("an address");
                (host.to_string(), port.parse::<u16>().expect("a port"))
            } else {
                let (host, port) = target.rsplit_once(':').expect("an address");
                (host.to_string(), port.parse::<u16>().expect("a port"))
            };
            assert_eq!((host, port, got), (want_host, want_port, datagram));
        }

        // A target that is not a host and a port is refused rather than guessed at, and so is a tag
        // this mux does not open streams with.
        assert!(mux_data("no-port", false).is_err());
        assert!(mux_target(&[0x02, 2, 0, 0, 0]).is_err());
    }
}
