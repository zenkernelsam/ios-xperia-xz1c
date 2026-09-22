//! One event loop for many connections.
//!
//! `poll_pipe` drives a relay well, but it is one loop per connection, so the
//! thread count grows with the connection count. This is the shape that stops
//! that: a small fixed set of worker threads, each driving many relays in one
//! wait set.
//!
//! It is not the default, and the reason is measured rather than assumed. Head
//! to head against `poll_pipe`, alternating the two arms inside one run
//! (`bench_relay_shapes`), it *used to be* 19% slower with one connection and
//! 29% slower with sixteen. The gap was a fixed cost per pass that one loop per
//! connection does not pay: draining the wakeup socket, taking the submission
//! queue, and polling even when the relay about to be advanced was already known
//! to be ready. Two of those three are now gone - the queue is gated by an atomic
//! count instead of a lock per pass, and the wakeup socket is drained only when
//! `poll` reports that descriptor - and the same head-to-head now reads **1.01 / 1.00**,
//! **1.07 / 0.85** and **1.16 / 1.03 / 1.03** across runs, i.e. par rather than behind, with a
//! visibly smaller round-to-round spread. The sixty-four connection point - where this shape's
//! claim actually lives - is now measured too: **1.03** (pool 550-702 MB/s against pipe 485-620),
//! so the claim is *not* confirmed. The pool does not win above sixteen; it stops losing, and it is
//! steadier. Par is therefore not a reason to move the default, and flipping it on a criterion that
//! is merely met would repeat the mistake the polarity bug was (see `enabled_from`).
//! Unset, the per-connection loop stays; `SHADOWCORE_RELAY_POOL=1` reaches this
//! one.
//!
//! A connection is handed over as a `Relay`, the state machine `poll_pipe`
//! already used. Submission is round-robin into the chosen worker's queue,
//! followed by one byte on that worker's wakeup socket, because a worker
//! blocked in `poll` has no other way to learn that a connection arrived. One
//! byte per submission is enough: the worker drains the whole queue on every
//! pass, so several submissions coalesce into however many bytes the socket
//! delivers.
//!
//! Two things are worth naming rather than discovering later.
//!
//! A worker advances only the relays `poll` reported, plus each relay once as
//! it is adopted. That second part is not an optimisation: a relay can be
//! holding bytes that no descriptor will ever announce, because the handshake
//! leaves the request queued in the client's read-ahead and that socket stays
//! unreadable until the client speaks again - so a relay that waited for a
//! readiness event would wait forever on its own request. Advancing everything
//! every pass would instead cost a syscall per idle relay per pass, growing
//! with the connection count, which is the cost this shape exists to remove.
//!
//! And the handshake that precedes a relay is still a thread of its own per
//! connection, because reading a request is a blocking read. That is the next
//! place to collect, and it is not on the data path: the thread is gone before
//! the transfer starts.

use crate::io_util::{Relay, Stream};
use crate::poller::{self, PollFd};
use std::io::{self, Read, Write};
use std::os::unix::net::UnixStream;
use std::sync::atomic::{AtomicUsize, Ordering};
use std::sync::{Arc, Mutex, OnceLock};
use std::thread;

/// Workers used when nothing else decides, and the ceiling on the automatic
/// choice.
///
/// Four is a starting point rather than a measured optimum: the case being
/// fixed has sixteen connections, so four workers hold four relays each and
/// poll nine descriptors, small enough that the per-pass cost stays in the
/// noise while the thread count stops tracking the connection count. A machine
/// with fewer cores gets fewer workers rather than oversubscription, and
/// `SHADOWCORE_RELAY_WORKERS` overrides both - which is how the benchmark
/// decides whether more would help.
///
/// That last sentence has now been answered, and the answer is no: at sixteen connections, eight
/// workers against these four measured a throughput ratio of **1.005** and a CPU-s/GB ratio of
/// **1.000** - a wash, inside this machine's own noise. So the count is not what the sixteen-
/// connection deficit is made of, and the ceiling stays where the per-pass cost was argued for it.
const WORKERS: usize = 4;

/// Ceiling for the override. Past this the duplicated poll sets and the extra
/// wakeups cost more than the parallelism buys, and a pool that large would
/// mean the measurement is about something other than this design.
const MAX_WORKERS: usize = 16;

/// One worker's share of the pool.
struct Worker {
    /// Relays waiting to be adopted. The worker takes all of them at once.
    queue: Arc<Mutex<Vec<Relay>>>,
    /// How many relays are in `queue`, so a worker with nothing to do does not take the lock every
    /// pass. It is a hint, not a count anyone depends on for correctness: an acquire load of zero
    /// only says "probably nothing", and the pass that adopts relays re-checks the queue under the
    /// lock anyway.
    pending: Arc<AtomicUsize>,
    /// The write end of the worker's wakeup socket. The read end lives in the
    /// thread and is the only descriptor that thread polls when it holds no
    /// relays, so this is also the handle that tells the thread to stop: when
    /// the last pool is dropped, the read end sees a clean end of socket.
    wake: UnixStream,
}

/// A fixed set of threads, each driving many relays.
pub struct RelayPool {
    workers: Vec<Worker>,
    /// Round-robin cursor, so successive connections spread over the workers
    /// instead of piling onto whichever one happens to be idle. There is no
    /// attempt to balance: the cost of a relay is its traffic, which is not
    /// known when it is submitted.
    next: AtomicUsize,
}

impl RelayPool {
    /// Build `workers` threads, clamped to what the design can use.
    pub fn new(workers: usize) -> io::Result<RelayPool> {
        let workers = workers.clamp(1, MAX_WORKERS);
        let mut ws = Vec::with_capacity(workers);
        for _ in 0..workers {
            let (rx, wake) = UnixStream::pair()?;
            rx.set_nonblocking(true)?;
            wake.set_nonblocking(true)?;
            let queue = Arc::new(Mutex::new(Vec::new()));
            let adopted = Arc::clone(&queue);
            let pending = Arc::new(AtomicUsize::new(0));
            let counted = Arc::clone(&pending);
            thread::Builder::new()
                .name("shadowcore-relay".into())
                .spawn(move || worker(adopted, counted, rx))?;
            ws.push(Worker {
                queue,
                pending,
                wake,
            });
        }
        Ok(RelayPool {
            workers: ws,
            next: AtomicUsize::new(0),
        })
    }

    /// The pool the process uses, or `None` if its threads could not be built.
    ///
    /// `None` is not a fallback the caller may ignore: the caller still has
    /// `poll_pipe`, and pretending a connection was handed over when no thread
    /// exists to drive it would hang it silently.
    pub fn global() -> Option<&'static RelayPool> {
        static POOL: OnceLock<Option<RelayPool>> = OnceLock::new();
        POOL.get_or_init(|| RelayPool::new(default_workers()).ok())
            .as_ref()
    }

    /// Hand a connection over and return as soon as it is queued.
    ///
    /// Building the relay happens here rather than on the worker, so a pair
    /// that cannot be driven - no descriptor, or one that refuses non-blocking
    /// mode - is reported to the caller instead of disappearing into a thread.
    pub fn submit(&self, a: Box<dyn Stream>, b: Box<dyn Stream>) -> io::Result<()> {
        let relay = Relay::new(a, b)?;
        let k = self.next.fetch_add(1, Ordering::Relaxed) % self.workers.len();
        let w = &self.workers[k];
        w.queue.lock().unwrap().push(relay);
        // Count it before the wakeup byte, so a worker that reads the counter first cannot see "there
        // is nothing" and then wait for a byte that is already lying in the socket.
        w.pending.fetch_add(1, Ordering::Release);
        // Either the byte lands, or the socket is full - and a full socket means
        // the worker has bytes it has not drained yet, so it is already on its
        // way back into this queue and the byte is not needed.
        let _ = (&w.wake).write(&[0u8]);
        Ok(())
    }
}

/// Whether the caller should hand connections to this pool at all.
///
/// Off unless asked for, because the shape is slower for the traffic this
/// kernel sees - the numbers are in the module comment - and not because it is
/// wrong in principle. The switch exists so the comparison can be repeated
/// against the shipping binary with `SHADOWCORE_RELAY_POOL=1` rather than by
/// editing the inbound relay. Unset, empty, or `0` means the loop-per-connection
/// shape.
pub fn enabled() -> bool {
    enabled_from(std::env::var(SWITCH).ok().as_deref())
}

/// The name of the switch, in one place so it cannot drift between the reader
/// and the tests that pin the polarity.
pub const SWITCH: &str = "SHADOWCORE_RELAY_POOL";

/// The policy, as a function of the variable's value rather than of the
/// environment.
///
/// It is split out because the polarity was wrong for seven commits without any
/// test noticing: the expression read as "enabled unless explicitly zero", so
/// leaving the variable unset - the shipping case - turned the pool on, while
/// three comments (this one, the module's, and the inbound relay's) all said
/// the opposite. An environment read is awkward to test; the decision it feeds
/// is not, and the decision is the part that was wrong.
fn enabled_from(value: Option<&str>) -> bool {
    matches!(value, Some(v) if v != "0" && !v.is_empty())
}

/// How many workers to build.
fn default_workers() -> usize {
    if let Ok(n) = std::env::var("SHADOWCORE_RELAY_WORKERS") {
        if let Ok(n) = n.trim().parse::<usize>() {
            if n > 0 {
                return n.clamp(1, MAX_WORKERS);
            }
        }
    }
    thread::available_parallelism()
        .map(|n| n.get().min(WORKERS))
        .unwrap_or(WORKERS)
        .max(1)
}

/// Advance one relay until it stops making progress, and say whether it moved.
///
/// One pass is not enough. A stream may buffer internally and hand out one unit
/// per read - the SS reader keeps a whole segment of ciphertext and returns one
/// record per call - so a single pass can leave data that no descriptor will ever
/// announce again. `poll_pipe` never had to think about this: it loops while
/// `advance` reports movement. A shared loop that advances once per readiness
/// event strands everything after the first record, and that is exactly how the
/// intermittent stall looked - the response's first record reached the client,
/// its second never did, with the worker parked in `poll` and nothing pending in
/// the relay's own halves.
///
/// Draining cannot spin: what it moves is bytes already buffered inside the
/// streams, and it stops as soon as neither direction can read or write.
fn drain(relay: &mut Relay) -> bool {
    let mut moved = false;
    while relay.advance() {
        moved = true;
    }
    moved
}

/// Adopt what is queued, move what `poll` reported ready, then wait again.
fn worker(queue: Arc<Mutex<Vec<Relay>>>, pending: Arc<AtomicUsize>, wake: UnixStream) {
    let wake_fd = poller::socket(&wake);
    let mut relays: Vec<Relay> = Vec::new();
    // Reused across passes: the whole point of a shared loop is that these
    // allocations happen once per worker rather than once per connection.
    let mut fds: Vec<PollFd> = Vec::new();
    // Relays `poll` flagged, to be advanced next pass. The indices stay valid
    // because nothing is removed between the poll that produced them and the
    // pass that consumes them.
    let mut ready: Vec<usize> = Vec::new();
    // Whether the last poll found anything, which is when another look is worth
    // more than a wait.
    let mut active = false;
    let mut wake_bytes = [0u8; 256];
    // Opt-in diagnostics. With `SHADOWCORE_RELAY_TRACE` set, a worker that has
    // held relays for a second without moving anything prints its wait set and
    // each relay's state, once a second. A shared loop that has stalled is
    // otherwise indistinguishable from an idle one - the thread sits in `poll`
    // either way - so the only way to see which descriptor it is waiting on is
    // to print it.
    let trace = std::env::var_os("SHADOWCORE_RELAY_TRACE").is_some();
    let mut idle_since = std::time::Instant::now();

    loop {
        let mut moved = false;
        // Take the queue only when the counter says there may be something in it. Locking every pass
        // was one of the two fixed costs that made this loop lose to `poll_pipe`; an acquire load is
        // free next to a lock, and the pass that adopts still re-checks the queue under the lock, so
        // a load that misses a submission only costs a pass.
        if pending.load(Ordering::Acquire) > 0 {
            let mut q = queue.lock().unwrap();
            if !q.is_empty() {
                let first = relays.len();
                let taken = q.len();
                relays.append(&mut q);
                pending.fetch_sub(taken, Ordering::AcqRel);
                // New relays get one pass unasked. Readiness cannot be relied on
                // for them: the handshake leaves the request sitting in the
                // client's read-ahead, and that descriptor stays quiet until
                // the client says something else, so a relay that waited for an
                // event would wait forever on the request it is already holding.
                for r in &mut relays[first..] {
                    moved |= drain(r);
                }
            }
        }

        for k in ready.drain(..) {
            if !relays[k].done() {
                moved |= drain(&mut relays[k]);
            }
        }
        relays.retain(|r| !r.done());

        // Retire anything with nothing left to wait for, rebuilding the set as
        // we go. Rebuilding costs little because it cannot happen often: a relay
        // with no interest in either direction has already reported itself done.
        // On the way out, every relay owns two slots - `1 + 2k` and `2 + 2k` -
        // which is what lets the poll results be read back per relay.
        loop {
            fds.clear();
            fds.push(PollFd::new(wake_fd, poller::POLLIN));
            let mut stuck = None;
            for (k, r) in relays.iter_mut().enumerate() {
                if !r.poll_set(&mut fds) {
                    stuck = Some(k);
                    break;
                }
            }
            match stuck {
                None => break,
                Some(k) => {
                    relays.swap_remove(k);
                }
            }
        }

        // With no relays, the only thing that can happen is a submission, so
        // wait for one without a deadline. Otherwise a timeout is right for two
        // reasons: a peer that dies without closing must not pin the worker to
        // a dead descriptor, and a relay that was ready a moment ago usually
        // has more, so it is worth looking again without waiting at all.
        let timeout = if relays.is_empty() {
            -1
        } else if active {
            0
        } else {
            // Never longer than the soonest timer any relay is waiting for: that is how a stream
            // with a retransmission deadline (mKCP) is driven on time rather than on the second.
            relays
                .iter()
                .filter_map(Relay::next_timer)
                .min()
                .map_or(1000, |ms| ms.min(1000)) as i32
        };
        let waited = poller::poll(&mut fds, timeout);
        // The errno is read immediately rather than through the Result: any later call would
        // overwrite it.
        let (ret, err) = match waited {
            Ok(n) => (n as i64, None),
            Err(e) => (-1i64, Some(e)),
        };

        ready.clear();
        // The wakeup byte is cleared only when the poll said the wake slot has something (a byte, or
        // the pool's end). Draining the pipe every pass was the other fixed cost: one syscall per pass
        // for a byte that is usually not there. A submission still cannot be missed, because it takes
        // the counter *and* writes the byte, and the next pass reads the counter.
        if fds[0].revents != 0 {
            loop {
                match (&wake).read(&mut wake_bytes) {
                    // A clean end of socket means the pool that owned this worker is gone, so there is
                    // nothing left to serve.
                    Ok(0) => return,
                    Ok(_) => continue,
                    Err(_) => break,
                }
            }
        }
        for (k, slot) in fds[1..].chunks(2).enumerate() {
            if slot[0].revents != 0 || slot[1].revents != 0 {
                // Hand the readiness to the relay, the same way `poll_pipe` does: without it a
                // direction that was quiet would still be read once per pass, and the counters show
                // that as about half of all the syscalls a download makes.
                relays[k].note_poll(slot);
                ready.push(k);
            }
        }
        active = !ready.is_empty();
        // Only bytes moving resets the clock. A relay that poll keeps reporting
        // ready without any of it turning into movement is exactly the case
        // worth printing, so readiness must not count as progress.
        if moved {
            idle_since = std::time::Instant::now();
        } else if trace && !relays.is_empty() && idle_since.elapsed().as_secs() >= 1 {
            let set: Vec<String> = fds
                .iter()
                .map(|p| format!("{}/r{}/e{}", p.fd, p.revents, p.events))
                .collect();
            crate::log::warn(format!(
                "[relay-trace] worker={wake_fd} relays={} timeout={timeout} poll={ret} err={err:?} fd/rev/ev=[{}]",
                relays.len(),
                set.join(" ")
            ));
            for (k, r) in relays.iter().enumerate() {
                crate::log::warn(format!("[relay-trace]   relay {k}: {}", r.state()));
            }
            idle_since = std::time::Instant::now();
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::io_util::{poll_pipe, TcpStreamBox};
    use std::net::{Shutdown, TcpListener, TcpStream};
    // The stand-in stream below reports its descriptor, which only the test needs.
    use std::os::fd::AsRawFd;
    use std::time::{Duration, Instant};

    /// The switch's polarity, pinned.
    ///
    /// Unset is the shipping case, and for seven commits it turned the pool on
    /// while every comment said otherwise - which is both a performance
    /// regression (the pool is the slower shape) and the shape whose event loop
    /// is under suspicion for the intermittent hang. A default is a decision,
    /// so it gets a test rather than a reading.
    #[test]
    fn the_pool_is_off_unless_asked_for() {
        assert!(
            !enabled_from(None),
            "unset must mean the loop-per-connection shape"
        );
        assert!(!enabled_from(Some("")), "an empty value is not an ask");
        assert!(!enabled_from(Some("0")), "0 is the explicit off");
        assert!(enabled_from(Some("1")), "1 asks for the pool");
        assert!(enabled_from(Some("yes")), "and so does anything else");
    }

    /// A stream that takes everything the socket has and hands it out one byte at
    /// a time, holding the rest.
    ///
    /// That is the shape of a record-framed end: the SS reader pulls a whole
    /// segment off the socket and returns one record per `read`. A plain
    /// `TcpStream` cannot behave this way, which is why the other tests here could
    /// not see the stall - they always left the bytes in the socket, where `poll`
    /// would announce them again.
    struct Dribble {
        inner: TcpStream,
        held: Vec<u8>,
    }

    impl Dribble {
        fn new(inner: TcpStream) -> Dribble {
            inner.set_nodelay(true).unwrap();
            Dribble {
                inner,
                held: Vec::new(),
            }
        }
    }

    impl Read for Dribble {
        fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
            if out.is_empty() {
                return Ok(0);
            }
            if self.held.is_empty() {
                let mut buf = [0u8; 4096];
                match self.inner.read(&mut buf)? {
                    0 => return Ok(0),
                    n => self.held.extend_from_slice(&buf[..n]),
                }
            }
            // One byte per call: the extreme of "hands out a unit and keeps the
            // rest", so no single pass can move more than that.
            out[0] = self.held.remove(0);
            Ok(1)
        }
    }

    impl Write for Dribble {
        fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
            self.inner.write(buf)
        }
        fn flush(&mut self) -> io::Result<()> {
            self.inner.flush()
        }
    }

    impl Stream for Dribble {
        fn dup(&self) -> io::Result<Box<dyn Stream>> {
            Ok(Box::new(Dribble::new(self.inner.try_clone()?)))
        }
        fn socket(&self) -> Option<crate::poller::Socket> {
            Some(self.inner.as_raw_fd())
        }
        fn set_nonblocking(&self, on: bool) -> io::Result<()> {
            self.inner.set_nonblocking(on)
        }
        fn shutdown_write(&self) -> io::Result<()> {
            self.inner.shutdown(Shutdown::Write)
        }
    }

    /// Both units of one segment must come out, even when the stream that read it
    /// hands them out one per call.
    ///
    /// Without `drain` this is the stall that made `interop.sh` intermittently
    /// red: the first byte moved the relay, the second stayed inside the stream,
    /// and no descriptor had anything left to announce - so the worker waited for
    /// a readiness event that could not come, while the client had received the
    /// response's headers and never its body.
    #[test]
    fn a_buffering_end_is_drained_not_left_holding() {
        let (client_side, origin_side, mut client_far, mut origin_far) = tcp_pair();
        origin_far
            .set_read_timeout(Some(Duration::from_secs(5)))
            .unwrap();
        let pool = RelayPool::new(1).unwrap();
        pool.submit(
            Box::new(Dribble::new(client_side)),
            Box::new(Dribble::new(origin_side)),
        )
        .unwrap();
        // Let the worker adopt the pair before anything is written, so this
        // exercises the mid-stream path rather than the adoption pass.
        thread::sleep(Duration::from_millis(100));

        client_far.write_all(b"AB").unwrap();
        let mut got = [0u8; 2];
        origin_far
            .read_exact(&mut got)
            .expect("the whole segment arrives, not only its first unit");
        assert_eq!(&got, b"AB");
    }

    /// A client socket wired to an origin socket, or rather the four ends: the
    /// two that go into a relay and the two a test drives from outside.
    fn tcp_pair() -> (TcpStream, TcpStream, TcpStream, TcpStream) {
        let cl = TcpListener::bind("127.0.0.1:0").unwrap();
        let cl_addr = cl.local_addr().unwrap();
        let ol = TcpListener::bind("127.0.0.1:0").unwrap();
        let ol_addr = ol.local_addr().unwrap();

        let client_far = TcpStream::connect(cl_addr).unwrap();
        let (client_side, _) = cl.accept().unwrap();
        let origin_side = TcpStream::connect(ol_addr).unwrap();
        let (origin_far, _) = ol.accept().unwrap();
        (client_side, origin_side, client_far, origin_far)
    }

    /// Wire a client socket to an origin socket through the pool and hand back
    /// both far ends, so a test can drive the relay from outside.
    fn pair(pool: &RelayPool) -> (TcpStream, TcpStream) {
        let (client_side, origin_side, client_far, origin_far) = tcp_pair();

        client_far
            .set_read_timeout(Some(Duration::from_secs(10)))
            .unwrap();
        origin_far
            .set_read_timeout(Some(Duration::from_secs(10)))
            .unwrap();

        pool.submit(
            Box::new(TcpStreamBox(client_side)),
            Box::new(TcpStreamBox(origin_side)),
        )
        .unwrap();
        (client_far, origin_far)
    }

    /// Drive one connection the way a proxy would - request, half-close, reply,
    /// half-close - and check every byte landed on the right side.
    fn exchange(client: &mut TcpStream, origin: &mut TcpStream, tag: &str) {
        let req = format!("req-{tag}");
        client.write_all(req.as_bytes()).unwrap();
        client.shutdown(Shutdown::Write).unwrap();

        let mut buf = [0u8; 64];
        let mut got = Vec::new();
        loop {
            match origin.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => got.extend_from_slice(&buf[..n]),
                Err(e) => panic!("{tag}: origin read: {e}"),
            }
        }
        assert_eq!(got, req.as_bytes(), "{tag}: request");

        let rep = format!("rep-{tag}");
        origin.write_all(rep.as_bytes()).unwrap();
        origin.shutdown(Shutdown::Write).unwrap();

        let mut back = Vec::new();
        loop {
            match client.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => back.extend_from_slice(&buf[..n]),
                Err(e) => panic!("{tag}: client read: {e}"),
            }
        }
        assert_eq!(back, rep.as_bytes(), "{tag}: reply");
    }

    /// The pool's whole reason for existing: one thread drives more than one
    /// connection. A wait set whose slots were mapped back to the wrong relay
    /// would push one connection's bytes at another, and the tags here are what
    /// would make that visible rather than merely wrong.
    #[test]
    fn one_worker_carries_many_relays() {
        let pool = RelayPool::new(1).unwrap();
        let mut far = Vec::new();
        for _ in 0..4 {
            far.push(pair(&pool));
        }
        for (i, (client, origin)) in far.iter_mut().enumerate() {
            exchange(client, origin, &i.to_string());
        }
    }

    /// Every worker has to serve connections, not just the first one the
    /// round-robin happens to reach.
    #[test]
    fn every_worker_gets_a_connection() {
        let pool = RelayPool::new(3).unwrap();
        let mut far = Vec::new();
        for _ in 0..6 {
            far.push(pair(&pool));
        }
        for (i, (client, origin)) in far.iter_mut().enumerate() {
            exchange(client, origin, &i.to_string());
        }
    }

    /// The property the pooled shape inherits from `poll_pipe` and must not
    /// lose: a half-close is forwarded, in both directions, or a peer that
    /// finishes first waits on a socket the relay still holds open.
    #[test]
    fn a_pooled_relay_forwards_half_closes_both_ways() {
        let pool = RelayPool::new(1).unwrap();
        let (mut client, mut origin) = pair(&pool);
        exchange(&mut client, &mut origin, "solo");
    }

    /// Which shape drives the relays.
    #[derive(Clone, Copy, Debug)]
    enum Shape {
        /// One thread per connection, each running `poll_pipe` - the shape the
        /// pool replaced.
        Pipe,
        /// One worker driving every connection in a single wait set.
        Pool,
    }

    /// Push `size` bytes one way through `conns` relays of `shape`, and return
    /// the aggregate MB/s. One writer and one reader per connection in both
    /// arms, so the harness is not what differs between them.
    fn drive(shape: Shape, conns: usize, size: usize) -> f64 {
        let pool = match shape {
            Shape::Pool => Some(RelayPool::new(default_workers()).unwrap()),
            Shape::Pipe => None,
        };
        let mut far = Vec::new();
        let mut relay_threads = Vec::new();
        for _ in 0..conns {
            let (client_side, origin_side, client_far, origin_far) = tcp_pair();
            // A relay that wedges must fail the bench rather than hang it.
            client_far
                .set_read_timeout(Some(Duration::from_secs(60)))
                .unwrap();
            match &pool {
                Some(p) => {
                    p.submit(
                        Box::new(TcpStreamBox(client_side)),
                        Box::new(TcpStreamBox(origin_side)),
                    )
                    .unwrap();
                }
                None => relay_threads.push(thread::spawn(move || {
                    // Reported rather than swallowed: a pair the relay refuses closes both sockets at
                    // once, which the far ends see as `BrokenPipe` - a failure that looks like the
                    // fixture until the reason is printed.
                    if let Err(e) = poll_pipe(
                        Box::new(TcpStreamBox(client_side)),
                        Box::new(TcpStreamBox(origin_side)),
                    ) {
                        eprintln!("[relay] poll_pipe stopped early: {e}");
                    }
                })),
            }
            far.push((client_far, origin_far));
        }

        let started = Instant::now();
        let mut writers = Vec::new();
        let mut readers = Vec::new();
        for (client_far, origin_far) in far {
            writers.push(thread::spawn(move || {
                let mut w = origin_far;
                let chunk = [0x5au8; 128 * 1024];
                let mut left = size;
                while left > 0 {
                    let n = left.min(chunk.len());
                    // Say which connection and how much was left: a `BrokenPipe` here means the
                    // relay end is gone, and with the count it is possible to tell one wedged pair
                    // from a limit that hits every pair at once.
                    if let Err(e) = w.write_all(&chunk[..n]) {
                        panic!("writer: {e} after {} of {size} bytes", size - left);
                    }
                    left -= n;
                }
                w.shutdown(Shutdown::Write).unwrap();
            }));
            readers.push(thread::spawn(move || {
                let mut r = client_far;
                let mut buf = [0u8; 256 * 1024];
                let mut got = 0usize;
                loop {
                    match r.read(&mut buf) {
                        Ok(0) => break,
                        Ok(n) => got += n,
                        Err(e) => panic!("reader: {e}"),
                    }
                }
                got
            }));
        }

        let mut total = 0usize;
        for r in readers {
            total += r.join().unwrap();
        }
        for w in writers {
            w.join().unwrap();
        }
        let elapsed = started.elapsed().as_secs_f64();
        for h in relay_threads {
            h.join().unwrap();
        }
        assert_eq!(total, conns * size, "a relay must move every byte once");
        (conns * size) as f64 / 1048576.0 / elapsed
    }

    /// Raise this process's descriptor limit before a large arm.
    ///
    /// The fixture needs four sockets per connection - the relay's two ends plus the two far ends
    /// the bench writes to and reads from - so sixty-four connections ask for more descriptors than
    /// the 256 a process gets by default. Without this the run breaks at that count instead of
    /// measuring it (a socket that cannot be made, or a writer whose relay end is already gone), and
    /// the pool would be judged at the one count where its claim does not live.
    #[cfg(unix)]
    fn raise_fd_limit() {
        let mut lim = libc::rlimit {
            rlim_cur: 0,
            rlim_max: 0,
        };
        // SAFETY: both calls read/write one `rlimit` of two integers, and the soft limit is only
        // ever raised towards the hard limit the process already has.
        unsafe {
            if libc::getrlimit(libc::RLIMIT_NOFILE, &mut lim) != 0 {
                return;
            }
            let want = 4096u64.min(lim.rlim_max);
            if lim.rlim_cur < want {
                lim.rlim_cur = want;
                let _ = libc::setrlimit(libc::RLIMIT_NOFILE, &lim);
            }
        }
    }

    fn median(xs: &[f64]) -> f64 {
        let mut v = xs.to_vec();
        v.sort_by(|a, b| a.partial_cmp(b).unwrap());
        v[v.len() / 2]
    }

    /// The spread matters as much as the middle here: a median of five rounds
    /// on a machine whose load moves says little on its own.
    fn spread(xs: &[f64]) -> (f64, f64) {
        (
            xs.iter().copied().fold(f64::INFINITY, f64::min),
            xs.iter().copied().fold(f64::NEG_INFINITY, f64::max),
        )
    }

    /// A/B for the relay shape alone, alternating the two arms inside one run.
    ///
    /// The three-way bench puts each contestant in its own row, minutes apart,
    /// so on a machine whose load moves between rows it measures the machine -
    /// which is what happened: two runs of it disagreed by far more than the
    /// change under test, because a post-reboot reindex drove the load average
    /// from 7 to 65 inside one round, and the first row of every table was the
    /// one it landed on. Alternating the arms in one process and reporting the
    /// ratio is how this comparison survives that. The ratio is the result; the
    /// absolute numbers still belong to the machine that produced them.
    #[test]
    #[ignore]
    fn bench_relay_shapes() {
        const SIZE: usize = 8 * 1024 * 1024;
        const ROUNDS: usize = 5;
        let workers = default_workers();
        println!(
            "[relay] {} MiB per connection, {ROUNDS} rounds, {workers} workers (the highest count uses {} MiB each, so the VM's buffer pool can hold it)",
            SIZE / 1048576,
            SIZE / 8 / 1048576
        );

        // One, sixteen and sixty-four. The first two are what the three-way benchmark measures and
        // what the per-pass fixed costs used to decide; sixty-four is where a thread per connection
        // should start to cost more than a shared loop, which is the claim the pool rests on, so it
        // is measured rather than asserted. It needs the descriptor limit raised first (see
        // `raise_fd_limit`), and the earlier "the fixture breaks there" turned out to be exactly
        // that limit rather than anything about either shape.
        #[cfg(unix)]
        raise_fd_limit();
        for conns in [1usize, 16, 64] {
            let (mut pipe, mut pool) = (Vec::new(), Vec::new());
            for round in 0..ROUNDS {
                // Whichever arm runs first is the one that eats a load spike,
                // so the order alternates instead of favouring an arm.
                let order = if round % 2 == 0 {
                    [Shape::Pipe, Shape::Pool]
                } else {
                    [Shape::Pool, Shape::Pipe]
                };
                for shape in order {
                    // A smaller payload at the highest count. Eight MiB per connection asks for 512 MiB
                    // of socket buffering in flight, and on this machine `write_all` fails with
                    // `ENOBUFS (55)` before that arm finishes - the VM's buffer pool, not the relay.
                    // One MiB each keeps the shape being compared (many connections, one stream each)
                    // with an eighth of the buffering, and the ratio is taken within a size anyway.
                    let size = if conns > 16 { SIZE / 8 } else { SIZE };
                    let mbps = drive(shape, conns, size);
                    println!("  {conns:>2} conns, {shape:?}: {mbps:8.1} MB/s");
                    match shape {
                        Shape::Pipe => pipe.push(mbps),
                        Shape::Pool => pool.push(mbps),
                    }
                }
            }
            let (p, q) = (median(&pipe), median(&pool));
            let (pl, ph) = spread(&pipe);
            let (ql, qh) = spread(&pool);
            println!(
                "[relay] {conns:>2} conns: pipe {p:7.1} MB/s ({pl:.0}-{ph:.0})   \
                 pool {q:7.1} MB/s ({ql:.0}-{qh:.0})   pool/pipe {:.2}",
                q / p
            );
        }
    }
}
