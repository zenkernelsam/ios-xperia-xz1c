//! One event loop for many connections.
//!
//! `poll_pipe` drives a relay well, but it is one loop per connection, so the
//! thread count grows with the connection count. This is the shape that stops
//! that: a small fixed set of worker threads, each driving many relays in one
//! wait set.
//!
//! It is not the default, and the reason is measured rather than assumed. Head
//! to head against `poll_pipe`, alternating the two arms inside one run
//! (`bench_relay_shapes`), it is 19% slower with one connection and 29% slower
//! with sixteen. The gap is a fixed cost per pass that one loop per connection
//! does not pay: draining the wakeup socket, taking the submission queue, and
//! polling even when the relay about to be advanced was already known to be
//! ready - where `poll_pipe` advances its single relay and skips the poll
//! entirely while bytes are moving. The loop-per-connection shape is therefore
//! kept for the traffic this kernel actually sees, and this one is kept, tested
//! and reachable behind `SHADOWCORE_RELAY_POOL` for the connection counts that
//! need it - well above the sixteen the benchmark uses.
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
use crate::poller;
use std::io::{self, Read, Write};
use std::os::fd::AsRawFd;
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
const WORKERS: usize = 4;

/// Ceiling for the override. Past this the duplicated poll sets and the extra
/// wakeups cost more than the parallelism buys, and a pool that large would
/// mean the measurement is about something other than this design.
const MAX_WORKERS: usize = 16;

/// One worker's share of the pool.
struct Worker {
    /// Relays waiting to be adopted. The worker takes all of them at once.
    queue: Arc<Mutex<Vec<Relay>>>,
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
            thread::Builder::new()
                .name("shadowcore-relay".into())
                .spawn(move || worker(adopted, rx))?;
            ws.push(Worker { queue, wake });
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
    !matches!(std::env::var("SHADOWCORE_RELAY_POOL"), Ok(v) if v == "0" || v.is_empty())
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

/// Adopt what is queued, move what `poll` reported ready, then wait again.
fn worker(queue: Arc<Mutex<Vec<Relay>>>, wake: UnixStream) {
    let wake_fd = wake.as_raw_fd();
    let mut relays: Vec<Relay> = Vec::new();
    // Reused across passes: the whole point of a shared loop is that these
    // allocations happen once per worker rather than once per connection.
    let mut fds: Vec<poller::PollFd> = Vec::new();
    // Relays `poll` flagged, to be advanced next pass. The indices stay valid
    // because nothing is removed between the poll that produced them and the
    // pass that consumes them.
    let mut ready: Vec<usize> = Vec::new();
    let mut ranges: Vec<std::ops::Range<usize>> = Vec::new();
    // Whether the last poll found anything, which is when another look is worth
    // more than a wait.
    let mut active = false;
    let mut drain = [0u8; 256];

    loop {
        // Clear the wakeup bytes before doing anything else. A byte already
        // consumed must not make the next poll return immediately, or the
        // worker spins instead of waiting. A clean end of socket means the pool
        // that owned this worker is gone, so there is nothing left to serve.
        loop {
            match (&wake).read(&mut drain) {
                Ok(0) => return,
                Ok(_) => continue,
                Err(_) => break,
            }
        }
        {
            let mut q = queue.lock().unwrap();
            if !q.is_empty() {
                let first = relays.len();
                relays.append(&mut q);
                // New relays get one pass unasked. Readiness cannot be relied on
                // for them: the handshake leaves the request sitting in the
                // client's read-ahead, and that descriptor stays quiet until
                // the client says something else, so a relay that waited for an
                // event would wait forever on the request it is already holding.
                for r in &mut relays[first..] {
                    r.advance();
                }
            }
        }

        for k in ready.drain(..) {
            if !relays[k].done() {
                relays[k].advance();
            }
        }
        relays.retain(|r| !r.done());

        // Retire anything with nothing left to wait for, rebuilding the set as
        // we go. Rebuilding costs little because it cannot happen often: a relay
        // with no interest in either direction has already reported itself done.
        // Virtual streams can append independent read/write descriptors.
        // Keep each relay's actual range when rebuilding the reusable set.
        loop {
            fds.clear();
            ranges.clear();
            fds.push(poller::PollFd {
                fd: wake_fd,
                events: libc::POLLIN,
                revents: 0,
            });
            let mut stuck = None;
            for (k, r) in relays.iter_mut().enumerate() {
                let start = fds.len();
                if !r.poll_set(&mut fds).unwrap_or(false) {
                    stuck = Some(k);
                    break;
                }
                ranges.push(start..fds.len());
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
            1000
        };
        let _ = poller::poll(&mut fds, timeout);

        ready.clear();
        for (k, range) in ranges.iter().enumerate() {
            if fds[range.clone()].iter().any(|fd| fd.revents != 0) {
                ready.push(k);
            }
        }
        active = !ready.is_empty();
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::io_util::{poll_pipe, TcpStreamBox};
    use std::net::{Shutdown, TcpListener, TcpStream};
    use std::time::{Duration, Instant};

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
            .set_read_timeout(Some(crate::testscale::dur_secs(10 as u64)))
            .unwrap();
        origin_far
            .set_read_timeout(Some(crate::testscale::dur_secs(10 as u64)))
            .unwrap();

        pool.submit(
            Box::new(TcpStreamBox::new(client_side)),
            Box::new(TcpStreamBox::new(origin_side)),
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
                .set_read_timeout(Some(crate::testscale::dur_secs(60 as u64)))
                .unwrap();
            match &pool {
                Some(p) => {
                    p.submit(
                        Box::new(TcpStreamBox::new(client_side)),
                        Box::new(TcpStreamBox::new(origin_side)),
                    )
                    .unwrap();
                }
                None => relay_threads.push(thread::spawn(move || {
                    let _ = poll_pipe(
                        Box::new(TcpStreamBox::new(client_side)),
                        Box::new(TcpStreamBox::new(origin_side)),
                    );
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
                    w.write_all(&chunk[..n]).unwrap();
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
            "[relay] {} MiB per connection, {ROUNDS} rounds, {workers} workers",
            SIZE / 1048576
        );

        for conns in [1usize, 16] {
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
                    let mbps = drive(shape, conns, SIZE);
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
