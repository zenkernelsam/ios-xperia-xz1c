//! Fixed workers own multiple nonblocking relays and their completion callbacks.
//! Socket I/O and callbacks run outside the submission lock. Each worker owns
//! one reusable scratch buffer and poll set; idle flows allocate no scratch
//! and create no relay threads. A connected TCP wake pair works on Windows
//! and Unix and also gives shutdown a reliable EOF notification.
use crate::io_util::{Relay, Stream, RELAY_BUF};
use crate::poller;
use std::io::{self, Read, Write};
use std::net::{Shutdown, TcpListener, TcpStream};
use std::sync::atomic::{AtomicBool, AtomicUsize, Ordering};
use std::sync::{Arc, Mutex, OnceLock};
use std::thread::{self, JoinHandle};
use std::time::{Duration, Instant};

const WORKERS: usize = 4;
const MAX_WORKERS: usize = 16;
const MAX_RELAYS: usize = 512;
pub(crate) type Completion = Box<dyn FnOnce(io::Result<()>) + Send + 'static>;

fn notify(done: Completion, result: io::Result<()>) {
    if std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| done(result))).is_err() {
        eprintln!("[shadowcore] relay completion callback panicked");
    }
}

struct Permit(Arc<AtomicUsize>);
impl Drop for Permit {
    fn drop(&mut self) {
        self.0.fetch_sub(1, Ordering::AcqRel);
    }
}

struct Job {
    relay: Option<Relay>,
    runnable: bool,
    done: Option<Completion>,
    _permit: Permit,
}
impl Job {
    fn finish(mut self) {
        let result = self.relay.take().unwrap().into_result();
        if let Some(done) = self.done.take() {
            notify(done, result);
        }
    }
    fn cancel(mut self, error: io::Error) {
        self.relay.as_mut().unwrap().abort(error);
        self.finish();
    }
}
impl Drop for Job {
    fn drop(&mut self) {
        if let Some(mut relay) = self.relay.take() {
            relay.abort(io::Error::new(
                io::ErrorKind::Interrupted,
                "relay worker stopped",
            ));
            let result = relay.into_result();
            if let Some(done) = self.done.take() {
                notify(done, result);
            }
        }
    }
}

struct Shared {
    queue: Mutex<Vec<Job>>,
    dirty: AtomicBool,
    closed: AtomicBool,
}

fn signal_work(shared: &Shared, mut wake: impl Write) -> io::Result<()> {
    // Publish the predicate before the wake can be consumed. Publishing
    // afterward lets an idle receiver drain the byte, see dirty=false and
    // sleep forever while the queued job has no remaining wakeup.
    if shared.dirty.swap(true, Ordering::AcqRel) {
        return Ok(());
    }
    loop {
        match wake.write(&[0]) {
            Ok(1) => return Ok(()),
            Err(e) if e.kind() == io::ErrorKind::Interrupted => continue,
            Err(e) if e.kind() == io::ErrorKind::WouldBlock => return Ok(()),
            Err(e) => return Err(e),
            _ => return Err(io::ErrorKind::WriteZero.into()),
        }
    }
}
struct Worker {
    shared: Arc<Shared>,
    wake: TcpStream,
    join: Option<JoinHandle<()>>,
}
impl Worker {
    fn stop(&self) {
        // Synchronize with the last possible enqueue before marking closed.
        let _queue = self.shared.queue.lock().unwrap_or_else(|e| e.into_inner());
        self.shared.closed.store(true, Ordering::Release);
        let _ = self.wake.shutdown(Shutdown::Both);
    }
}
impl Drop for Worker {
    fn drop(&mut self) {
        self.stop();
        if let Some(join) = self.join.take() {
            // A completion may own the last Arc<RelayPool>. That worker
            // returns after this callback; a thread cannot join itself.
            if join.thread().id() != thread::current().id() {
                let _ = join.join();
            }
        }
    }
}

pub struct RelayPool {
    workers: Vec<Worker>,
    next: AtomicUsize,
    live: Arc<AtomicUsize>,
}
impl Drop for RelayPool {
    fn drop(&mut self) {
        // Wake all workers before joining any, including partially built pools.
        for worker in &self.workers {
            worker.stop();
        }
    }
}

fn wake_pair() -> io::Result<(TcpStream, TcpStream)> {
    let listener = TcpListener::bind("127.0.0.1:0")?;
    let wake = TcpStream::connect(listener.local_addr()?)?;
    let (rx, _) = listener.accept()?;
    wake.set_nodelay(true)?;
    rx.set_nodelay(true)?;
    wake.set_nonblocking(true)?;
    rx.set_nonblocking(true)?;
    Ok((rx, wake))
}

impl RelayPool {
    pub fn new(workers: usize) -> io::Result<Self> {
        let mut result = Self {
            workers: Vec::new(),
            next: AtomicUsize::new(0),
            live: Arc::new(AtomicUsize::new(0)),
        };
        for _ in 0..workers.clamp(1, MAX_WORKERS) {
            let (rx, wake) = wake_pair()?;
            let shared = Arc::new(Shared {
                queue: Mutex::new(Vec::new()),
                dirty: AtomicBool::new(false),
                closed: AtomicBool::new(false),
            });
            let state = Arc::clone(&shared);
            let join = thread::Builder::new()
                .name("shadowcore-relay".into())
                .spawn(move || worker(state, rx))?;
            result.workers.push(Worker {
                shared,
                wake,
                join: Some(join),
            });
        }
        Ok(result)
    }
    pub fn global() -> Option<&'static Self> {
        static POOL: OnceLock<Option<RelayPool>> = OnceLock::new();
        POOL.get_or_init(|| Self::new(default_workers()).ok())
            .as_ref()
    }
    fn permit(&self) -> io::Result<Permit> {
        self.live
            .fetch_update(Ordering::AcqRel, Ordering::Acquire, |n| {
                (n < MAX_RELAYS).then_some(n + 1)
            })
            .map(|_| Permit(Arc::clone(&self.live)))
            .map_err(|_| io::Error::new(io::ErrorKind::WouldBlock, "relay pool at stream limit"))
    }
    // On failure ownership is returned so completion runs exactly once and
    // outside the submission lock. A wake failure cannot leave a queued job.
    fn enqueue(&self, job: Job) -> Result<(), (Job, io::Error)> {
        let start = self.next.fetch_add(1, Ordering::Relaxed);
        for offset in 0..self.workers.len() {
            let worker = &self.workers[(start.wrapping_add(offset)) % self.workers.len()];
            let mut queue = worker
                .shared
                .queue
                .lock()
                .unwrap_or_else(|e| e.into_inner());
            if worker.shared.closed.load(Ordering::Acquire) {
                continue;
            }
            queue.push(job);
            if let Err(error) = signal_work(&worker.shared, &worker.wake) {
                let job = queue.pop().unwrap();
                worker.shared.closed.store(true, Ordering::Release);
                let _ = worker.wake.shutdown(Shutdown::Both);
                return Err((job, error));
            }
            return Ok(());
        }
        Err((
            job,
            io::Error::new(io::ErrorKind::BrokenPipe, "relay pool has no live worker"),
        ))
    }
    pub fn submit(&self, a: Box<dyn Stream>, b: Box<dyn Stream>) -> io::Result<()> {
        let permit = self.permit()?;
        let relay = Relay::new(a, b)?;
        match self.enqueue(Job {
            relay: Some(relay),
            runnable: true,
            done: None,
            _permit: permit,
        }) {
            Ok(()) => Ok(()),
            Err((job, error)) => {
                job.cancel(io::Error::new(error.kind(), error.to_string()));
                Err(error)
            }
        }
    }
    /// Completion includes setup/enqueue failures and actual relay termination.
    pub(crate) fn submit_with_completion(
        &self,
        a: Box<dyn Stream>,
        b: Box<dyn Stream>,
        done: Completion,
    ) {
        let permit = match self.permit() {
            Ok(permit) => permit,
            Err(error) => {
                drop((a, b));
                notify(done, Err(error));
                return;
            }
        };
        let relay = match Relay::new(a, b) {
            Ok(relay) => relay,
            Err(error) => {
                drop(permit);
                notify(done, Err(error));
                return;
            }
        };
        if let Err((job, error)) = self.enqueue(Job {
            relay: Some(relay),
            runnable: true,
            done: Some(done),
            _permit: permit,
        }) {
            job.cancel(error);
        }
    }

    pub(crate) fn submit_prepared(&self, mut relay: Relay, done: Completion) {
        let permit = match self.permit() {
            Ok(permit) => permit,
            Err(error) => {
                relay.abort(error);
                notify(done, relay.into_result());
                return;
            }
        };
        if let Err((job, error)) = self.enqueue(Job {
            relay: Some(relay),
            runnable: true,
            done: Some(done),
            _permit: permit,
        }) {
            job.cancel(error);
        }
    }
}

/// Preserve the existing pool switch: unset enables it, empty/0 disables it.
/// Windows now has the same portable worker implementation.
pub fn enabled() -> bool {
    !matches!(std::env::var("SHADOWCORE_RELAY_POOL"), Ok(v) if v == "0" || v.is_empty())
}
fn default_workers() -> usize {
    std::env::var("SHADOWCORE_RELAY_WORKERS")
        .ok()
        .and_then(|v| v.trim().parse::<usize>().ok())
        .filter(|&n| n > 0)
        .map(|n| n.clamp(1, MAX_WORKERS))
        .unwrap_or_else(|| {
            thread::available_parallelism()
                .map(|n| n.get().min(WORKERS))
                .unwrap_or(WORKERS)
                .max(1)
        })
}

struct WorkerExit(Arc<Shared>);
impl Drop for WorkerExit {
    fn drop(&mut self) {
        let queued = {
            let mut queue = self.0.queue.lock().unwrap_or_else(|e| e.into_inner());
            self.0.closed.store(true, Ordering::Release);
            std::mem::take(&mut *queue)
        };
        drop(queued); // callbacks must never run under the queue lock
    }
}
fn worker(shared: Arc<Shared>, mut wake: TcpStream) {
    let _exit = WorkerExit(Arc::clone(&shared));
    let mut jobs: Vec<Job> = Vec::new();
    let mut fds = Vec::new();
    let mut ranges = Vec::new();
    let mut scratch = [0; RELAY_BUF];
    let mut drain = [0; 256];
    let mut wake_ready = false;
    // Preserve poll_pipe's maintenance ceiling for legacy Stream owners
    // whose timers are advanced by read/flush rather than a wake descriptor.
    // This is one worker deadline, not one OS timer/thread per connection.
    let mut service_by = Instant::now() + Duration::from_secs(1);
    loop {
        if shared.closed.load(Ordering::Acquire) {
            return;
        }
        if wake_ready || shared.dirty.load(Ordering::Acquire) {
            loop {
                match wake.read(&mut drain) {
                    Ok(0) => return,
                    Ok(_) => continue,
                    Err(e) if e.kind() == io::ErrorKind::Interrupted => continue,
                    Err(e) if e.kind() == io::ErrorKind::WouldBlock => break,
                    Err(_) => return,
                }
            }
        }
        if shared.dirty.load(Ordering::Acquire) {
            let mut queue = shared.queue.lock().unwrap_or_else(|e| e.into_inner());
            jobs.append(&mut queue);
            shared.dirty.store(false, Ordering::Release);
        }
        if Instant::now() >= service_by {
            for job in &mut jobs {
                job.runnable = true;
            }
            service_by = Instant::now() + Duration::from_secs(1);
        }
        for job in &mut jobs {
            if job.runnable {
                job.runnable = job.relay.as_mut().unwrap().advance_with(&mut scratch);
            }
        }
        for i in (0..jobs.len()).rev() {
            if jobs[i].relay.as_ref().unwrap().done() {
                jobs.swap_remove(i).finish();
            }
        }
        loop {
            fds.clear();
            ranges.clear();
            fds.push(poller::PollFd::new(poller::socket(&wake), poller::POLLIN));
            let mut failed = None;
            for (i, job) in jobs.iter_mut().enumerate() {
                let first = fds.len();
                match job.relay.as_mut().unwrap().poll_set(&mut fds) {
                    Ok(true) => ranges.push(first..fds.len()),
                    Ok(false) => {
                        failed = Some((
                            i,
                            io::Error::new(
                                io::ErrorKind::UnexpectedEof,
                                "relay has no readiness source",
                            ),
                        ));
                        break;
                    }
                    Err(error) => {
                        failed = Some((i, error));
                        break;
                    }
                }
            }
            if let Some((i, error)) = failed {
                jobs.swap_remove(i).cancel(error);
            } else {
                break;
            }
        }
        let timeout = if jobs.iter().any(|job| job.runnable) {
            0
        } else if jobs.is_empty() {
            -1
        } else {
            let left = service_by.saturating_duration_since(Instant::now());
            ((left.as_nanos() + 999_999) / 1_000_000).min(1000) as i32
        };
        if let Err(error) = poller::poll(&mut fds, timeout) {
            for job in jobs.drain(..) {
                job.cancel(io::Error::new(error.kind(), error.to_string()));
            }
            return;
        }
        wake_ready = fds[0].revents != 0;
        for (i, range) in ranges.iter().enumerate() {
            if fds[range.clone()]
                .iter()
                .any(|fd| fd.revents & poller::POLLNVAL != 0)
            {
                jobs[i]
                    .relay
                    .as_mut()
                    .unwrap()
                    .abort(io::ErrorKind::InvalidInput.into());
                jobs[i].runnable = true;
            } else if fds[range.clone()].iter().any(|fd| fd.revents != 0) {
                jobs[i].runnable = true;
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::io_util::{poll_pipe, TcpStreamBox};
    use std::net::{Shutdown, TcpListener, TcpStream};
    use std::time::Instant;

    #[test]
    fn relay_pool_publishes_queue_state_before_a_wake_can_be_consumed() {
        struct Receiver<'a> {
            shared: &'a Shared,
            writes: usize,
        }
        impl Write for Receiver<'_> {
            fn write(&mut self, bytes: &[u8]) -> io::Result<usize> {
                assert!(
                    self.shared.dirty.load(Ordering::Acquire),
                    "receiver can wake before work is published"
                );
                assert_eq!(bytes, &[0]);
                self.writes += 1;
                Ok(1)
            }
            fn flush(&mut self) -> io::Result<()> {
                Ok(())
            }
        }
        let shared = Shared {
            queue: Mutex::new(Vec::new()),
            dirty: AtomicBool::new(false),
            closed: AtomicBool::new(false),
        };
        let mut receiver = Receiver {
            shared: &shared,
            writes: 0,
        };
        signal_work(&shared, &mut receiver).unwrap();
        signal_work(&shared, &mut receiver).unwrap();
        assert_eq!(receiver.writes, 1, "coalesce an already published batch");
        shared.dirty.store(false, Ordering::Release);
        signal_work(&shared, &mut receiver).unwrap();
        assert_eq!(receiver.writes, 2);
    }

    #[test]
    fn relay_pool_completion_waits_for_both_half_closes() {
        let pool = RelayPool::new(1).unwrap();
        let (a, b, mut client, mut origin) = tcp_pair();
        client
            .set_read_timeout(Some(crate::testscale::dur_secs(5)))
            .unwrap();
        origin
            .set_read_timeout(Some(crate::testscale::dur_secs(5)))
            .unwrap();
        let (tx, rx) = std::sync::mpsc::channel();
        pool.submit_with_completion(
            Box::new(TcpStreamBox::new(a)),
            Box::new(TcpStreamBox::new(b)),
            Box::new(move |result| {
                let _ = tx.send(result);
            }),
        );
        assert!(rx.try_recv().is_err(), "submission completed a live flow");
        client.write_all(b"request").unwrap();
        client.shutdown(Shutdown::Write).unwrap();
        let mut request = Vec::new();
        origin.read_to_end(&mut request).unwrap();
        assert_eq!(request, b"request");
        assert!(
            rx.try_recv().is_err(),
            "one FIN completed the other direction"
        );
        origin.write_all(b"response").unwrap();
        origin.shutdown(Shutdown::Write).unwrap();
        let mut response = Vec::new();
        client.read_to_end(&mut response).unwrap();
        assert_eq!(response, b"response");
        rx.recv_timeout(crate::testscale::dur_secs(5))
            .unwrap()
            .unwrap();
        let live = pool.live.clone();
        drop(pool);
        assert_eq!(live.load(Ordering::Acquire), 0);
    }

    #[test]
    fn relay_pool_shutdown_completes_each_live_flow_once_and_joins_workers() {
        let pool = RelayPool::new(2).unwrap();
        let live = pool.live.clone();
        let (tx, rx) = std::sync::mpsc::channel();
        let mut peers = Vec::new();
        for _ in 0..64 {
            let (a, b, client, origin) = tcp_pair();
            let tx = tx.clone();
            pool.submit_with_completion(
                Box::new(TcpStreamBox::new(a)),
                Box::new(TcpStreamBox::new(b)),
                Box::new(move |result| {
                    let _ = tx.send(result.map_err(|e| e.kind()));
                }),
            );
            peers.push((client, origin));
        }
        assert_eq!(pool.workers.len(), 2);
        assert_eq!(live.load(Ordering::Acquire), 64);
        drop(tx);
        drop(pool);
        let results: Vec<_> = rx.try_iter().collect();
        assert_eq!(results.len(), 64);
        assert!(results
            .iter()
            .all(|r| *r == Err(io::ErrorKind::Interrupted)));
        assert_eq!(live.load(Ordering::Acquire), 0);
        drop(peers);
    }

    #[test]
    fn relay_pool_completion_can_submit_without_holding_the_queue_lock() {
        let pool = Arc::new(RelayPool::new(1).unwrap());
        let (a, b, mut client, mut origin) = tcp_pair();
        let (next_a, next_b, mut next_client, mut next_origin) = tcp_pair();
        for peer in [&client, &origin, &next_client, &next_origin] {
            peer.set_read_timeout(Some(crate::testscale::dur_secs(5)))
                .unwrap();
        }
        let callback_pool = pool.clone();
        let (tx, rx) = std::sync::mpsc::channel();
        pool.submit_with_completion(
            Box::new(TcpStreamBox::new(a)),
            Box::new(TcpStreamBox::new(b)),
            Box::new(move |result| {
                result.unwrap();
                let submitted = callback_pool.submit(
                    Box::new(TcpStreamBox::new(next_a)),
                    Box::new(TcpStreamBox::new(next_b)),
                );
                let _ = tx.send(submitted);
            }),
        );
        exchange(&mut client, &mut origin, "first");
        rx.recv_timeout(crate::testscale::dur_secs(5))
            .unwrap()
            .unwrap();
        exchange(&mut next_client, &mut next_origin, "second");
    }

    #[test]
    fn relay_pool_drains_read_ahead_without_another_socket_event() {
        struct Cached {
            socket: TcpStreamBox,
            bytes: std::io::Cursor<Vec<u8>>,
        }
        impl Read for Cached {
            fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
                if self.bytes.position() < self.bytes.get_ref().len() as u64 {
                    self.bytes.read(out)
                } else {
                    self.socket.read(out)
                }
            }
        }
        impl Write for Cached {
            fn write(&mut self, input: &[u8]) -> io::Result<usize> {
                self.socket.write(input)
            }
            fn flush(&mut self) -> io::Result<()> {
                self.socket.flush()
            }
        }
        impl Stream for Cached {
            fn dup(&self) -> io::Result<Box<dyn Stream>> {
                Err(io::ErrorKind::Unsupported.into())
            }
            fn poll_socket(&self) -> Option<poller::Socket> {
                self.socket.poll_socket()
            }
            fn set_nonblocking(&self, on: bool) -> io::Result<()> {
                self.socket.set_nonblocking(on)
            }
            fn shutdown_write(&self) -> io::Result<()> {
                self.socket.shutdown_write()
            }
            fn kill(&self) -> io::Result<()> {
                self.socket.kill()
            }
        }
        let pool = RelayPool::new(1).unwrap();
        let (a, b, client, mut origin) = tcp_pair();
        origin
            .set_read_timeout(Some(crate::testscale::dur_secs(5)))
            .unwrap();
        let expected: Vec<_> = (0..3 * RELAY_BUF + 17).map(|n| n as u8).collect();
        pool.submit(
            Box::new(Cached {
                socket: TcpStreamBox::new(a),
                bytes: std::io::Cursor::new(expected.clone()),
            }),
            Box::new(TcpStreamBox::new(b)),
        )
        .unwrap();
        let mut actual = vec![0; expected.len()];
        origin.read_exact(&mut actual).unwrap();
        assert_eq!(actual, expected);
        drop((client, origin));
    }

    #[test]
    fn relay_pool_reservation_includes_queued_and_active_flows() {
        let pool = RelayPool::new(1).unwrap();
        let permits: Vec<_> = (0..MAX_RELAYS).map(|_| pool.permit().unwrap()).collect();
        assert!(matches!(pool.permit(), Err(e) if e.kind() == io::ErrorKind::WouldBlock));
        drop(permits);
        assert_eq!(pool.live.load(Ordering::Acquire), 0);
        assert!(pool.permit().is_ok());
    }

    #[test]
    fn relay_pool_services_legacy_maintenance_without_socket_input() {
        struct Maintenance {
            socket: TcpStreamBox,
            ready: Arc<AtomicBool>,
            entered: Option<std::sync::mpsc::Sender<()>>,
            sent: bool,
        }
        impl Read for Maintenance {
            fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
                if let Some(entered) = self.entered.take() {
                    let _ = entered.send(());
                    return Err(io::ErrorKind::WouldBlock.into());
                }
                if !self.sent && self.ready.load(Ordering::Acquire) {
                    out[0] = 42;
                    self.sent = true;
                    return Ok(1);
                }
                self.socket.read(out)
            }
        }
        impl Write for Maintenance {
            fn write(&mut self, data: &[u8]) -> io::Result<usize> {
                self.socket.write(data)
            }
            fn flush(&mut self) -> io::Result<()> {
                self.socket.flush()
            }
        }
        impl Stream for Maintenance {
            fn dup(&self) -> io::Result<Box<dyn Stream>> {
                Err(io::ErrorKind::Unsupported.into())
            }
            fn poll_socket(&self) -> Option<poller::Socket> {
                self.socket.poll_socket()
            }
            fn set_nonblocking(&self, on: bool) -> io::Result<()> {
                self.socket.set_nonblocking(on)
            }
            fn shutdown_write(&self) -> io::Result<()> {
                self.socket.shutdown_write()
            }
            fn kill(&self) -> io::Result<()> {
                self.socket.kill()
            }
        }
        let pool = RelayPool::new(1).unwrap();
        let (a, b, client, mut origin) = tcp_pair();
        origin
            .set_read_timeout(Some(crate::testscale::dur_secs(3)))
            .unwrap();
        let ready = Arc::new(AtomicBool::new(false));
        let (tx, rx) = std::sync::mpsc::channel();
        pool.submit(
            Box::new(Maintenance {
                socket: TcpStreamBox::new(a),
                ready: ready.clone(),
                entered: Some(tx),
                sent: false,
            }),
            Box::new(TcpStreamBox::new(b)),
        )
        .unwrap();
        rx.recv_timeout(crate::testscale::dur_secs(3)).unwrap();
        ready.store(true, Ordering::Release); // deliberately no socket wake
        let mut byte = [0];
        let result = origin.read_exact(&mut byte);
        drop(pool);
        drop(client);
        result.unwrap();
        assert_eq!(byte, [42]);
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
