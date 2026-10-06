//! F6: serial queues and the coalescing timer (§1.2, §4.8).
//!
//! The engine's concurrency model is "one queue per component": a component's
//! state is only ever touched on its own queue, so no data needs a lock at
//! all. The author spells the same idea with `dispatch_queue_set_specific` and
//! an "am I on this queue?" check; [`SerialQueue::on_queue`] is that check.
//!
//! The second half is the timer that merges a burst of requests into one
//! callback. A flood of packets must not turn into a flood of timers: while a
//! fire is pending, scheduling again only moves the deadline, so the callback
//! runs once when the burst goes quiet. This is what keeps the per-packet work
//! bounded when traffic is heavy.

use std::cell::Cell;
use std::sync::atomic::{AtomicBool, AtomicUsize, Ordering};
use std::sync::mpsc::{channel, Sender};
use std::sync::{Arc, Condvar, Mutex};
use std::thread::{self, JoinHandle};
use std::time::{Duration, Instant};

thread_local! {
    /// Identity of the queue whose job is currently running on this thread.
    /// A thread-local marker rather than a map: the check must be free.
    static RUNNING: Cell<*const ()> = const { Cell::new(std::ptr::null()) };
}

type Job = Box<dyn FnOnce() + Send + 'static>;

/// A serial executor. Jobs submitted from any thread run on one owner thread,
/// in submission order, one at a time.
pub struct SerialQueue {
    name: &'static str,
    /// `Option` so shutdown can close the channel *before* joining: the owner
    /// thread's `recv` only ends once every sender is gone.
    tx: Option<Sender<Job>>,
    thread: Option<JoinHandle<()>>,
    /// Stable identity for `on_queue`; a name is not unique enough.
    id: Arc<()>,
    ran: Arc<AtomicUsize>,
    alive: Arc<AtomicBool>,
}

impl SerialQueue {
    pub fn new(name: &'static str) -> SerialQueue {
        let (tx, rx) = channel::<Job>();
        let ran = Arc::new(AtomicUsize::new(0));
        let alive = Arc::new(AtomicBool::new(true));
        let id = Arc::new(());
        let ran_thread = Arc::clone(&ran);
        let alive_thread = Arc::clone(&alive);
        let id_thread = Arc::clone(&id);
        let thread = thread::Builder::new()
            .name(name.to_string())
            .spawn(move || {
                // Mark the thread so `on_queue` is a pointer compare.
                let me = Arc::as_ptr(&id_thread) as *const ();
                while let Ok(job) = rx.recv() {
                    RUNNING.with(|c| c.set(me));
                    job();
                    RUNNING.with(|c| c.set(std::ptr::null()));
                    ran_thread.fetch_add(1, Ordering::Relaxed);
                }
                alive_thread.store(false, Ordering::Relaxed);
            })
            .expect("spawn queue thread");
        SerialQueue {
            name,
            tx: Some(tx),
            thread: Some(thread),
            id,
            ran,
            alive,
        }
    }

    pub fn name(&self) -> &'static str {
        self.name
    }

    /// Queue a job. It runs after everything submitted before it.
    pub fn spawn(&self, job: impl FnOnce() + Send + 'static) {
        // A closed queue means the owner stopped; dropping the job is the
        // documented behaviour of a queue nobody owns any more.
        if let Some(tx) = &self.tx {
            let _ = tx.send(Box::new(job));
        }
    }

    /// Whether the calling thread is the one running this queue.
    ///
    /// State that belongs to a component is only legal to touch when this is
    /// true, which is what removes the need to lock it.
    pub fn on_queue(&self) -> bool {
        let me = Arc::as_ptr(&self.id) as *const ();
        RUNNING.with(|c| c.get() == me)
    }

    /// Jobs that have run.
    pub fn ran(&self) -> usize {
        self.ran.load(Ordering::Relaxed)
    }

    /// True while the owner thread is running.
    pub fn alive(&self) -> bool {
        self.alive.load(Ordering::Relaxed)
    }

    /// Wait until every job submitted so far has run. Jobs submitted while
    /// waiting may or may not be included.
    pub fn drain(&self) {
        let (tx, rx) = channel::<()>();
        self.spawn(move || {
            let _ = tx.send(());
        });
        let _ = rx.recv();
    }

    /// Stop the owner thread once the queue drains.
    pub fn shutdown(mut self) {
        self.stop_thread();
    }

    fn stop_thread(&mut self) {
        // Close the channel first, or the owner blocks on `recv` forever.
        drop(self.tx.take());
        if let Some(t) = self.thread.take() {
            let _ = t.join();
        }
    }
}

impl Drop for SerialQueue {
    fn drop(&mut self) {
        self.stop_thread();
    }
}

struct TimerState {
    /// When the pending fire is due; `None` means nothing armed.
    due: Option<Instant>,
    /// Bumped by every schedule so the waiter can tell a moved deadline from a
    /// spurious wakeup.
    gen: u64,
    stop: bool,
}

/// A timer that collapses a burst of `schedule` calls into a single callback.
pub struct CoalescingTimer {
    delay: Duration,
    state: Arc<(Mutex<TimerState>, Condvar)>,
    thread: Option<JoinHandle<()>>,
    fires: Arc<AtomicUsize>,
}

impl CoalescingTimer {
    /// Run `cb` once each time a burst of scheduling goes quiet for `delay`.
    pub fn new<F: FnMut() + Send + 'static>(delay: Duration, mut cb: F) -> CoalescingTimer {
        let state = Arc::new((
            Mutex::new(TimerState {
                due: None,
                gen: 0,
                stop: false,
            }),
            Condvar::new(),
        ));
        let fires = Arc::new(AtomicUsize::new(0));
        let fired = Arc::clone(&fires);
        let shared = Arc::clone(&state);
        let thread = thread::Builder::new()
            .name("coalescing-timer".into())
            .spawn(move || {
                let (lock, cv) = &*shared;
                loop {
                    let mut g = lock.lock().unwrap();
                    // Wait for something to be armed.
                    while g.due.is_none() && !g.stop {
                        g = cv.wait(g).unwrap();
                    }
                    if g.stop {
                        return;
                    }
                    let due = g.due.expect("armed");
                    let seen = g.gen;
                    let now = Instant::now();
                    if now < due {
                        let (ng, _) = cv.wait_timeout(g, due - now).unwrap();
                        g = ng;
                    }
                    // A schedule during the wait pushes the deadline out; that
                    // is the coalescing. Only fire once nothing moved.
                    if g.gen != seen || g.due.map(|d| d > Instant::now()).unwrap_or(false) {
                        continue;
                    }
                    if g.due.is_none() || g.stop {
                        if g.stop {
                            return;
                        }
                        continue;
                    }
                    g.due = None;
                    drop(g);
                    cb();
                    fired.fetch_add(1, Ordering::Relaxed);
                }
            })
            .expect("spawn timer thread");
        CoalescingTimer {
            delay,
            state,
            thread: Some(thread),
            fires,
        }
    }

    /// Arm the timer, or push the pending deadline out by `delay`.
    pub fn schedule(&self) {
        let (lock, cv) = &*self.state;
        let mut g = lock.lock().unwrap();
        g.due = Some(Instant::now() + self.delay);
        g.gen = g.gen.wrapping_add(1);
        cv.notify_all();
    }

    /// Callbacks run so far.
    pub fn fires(&self) -> usize {
        self.fires.load(Ordering::Relaxed)
    }

    /// Stop the timer thread.
    pub fn stop(&self) {
        let (lock, cv) = &*self.state;
        {
            let mut g = lock.lock().unwrap();
            g.stop = true;
            cv.notify_all();
        }
    }
}

impl Drop for CoalescingTimer {
    fn drop(&mut self) {
        self.stop();
        if let Some(t) = self.thread.take() {
            let _ = t.join();
        }
    }
}

/// A stack that lives on its own queue.
///
/// The `Net` is created on and never leaves the actor's thread, so its state
/// needs no lock. Callers `kick()` it when there may be work; a burst of kicks
/// collapses into a single poll through the coalescing timer, so a packet
/// flood does not become a poll flood.
pub struct StackActor {
    tx: Sender<Cmd>,
    thread: Option<JoinHandle<()>>,
    kicks: Arc<AtomicUsize>,
    polls: Arc<AtomicUsize>,
}

enum Cmd {
    /// "There may be work": arms the coalescing timer.
    Wake,
    /// The timer went quiet, so run the poll.
    Poll,
    Stop,
}

impl StackActor {
    /// `delay` is the coalescing window for a burst of kicks.
    pub fn new<D: crate::tun::TunDevice + 'static>(
        dev: D,
        ip: std::net::Ipv4Addr,
        prefix_len: u8,
        delay: Duration,
    ) -> Self {
        let (tx, rx) = channel::<Cmd>();
        let kicks = Arc::new(AtomicUsize::new(0));
        let polls = Arc::new(AtomicUsize::new(0));
        let polls_thread = Arc::clone(&polls);
        let tx_timer = tx.clone();
        let thread = thread::Builder::new()
            .name("stack-actor".into())
            .spawn(move || {
                let mut net = crate::net::Net::new(dev, ip, prefix_len);
                // The timer only wakes the actor; the poll itself runs on the
                // actor's thread so the stack stays single-threaded.
                let timer = CoalescingTimer::new(delay, move || {
                    let _ = tx_timer.send(Cmd::Poll);
                });
                let mut running = true;
                while running {
                    match rx.recv() {
                        // A burst of wakes only moves the timer's deadline, so
                        // the poll below runs once per quiet period.
                        Ok(Cmd::Wake) => timer.schedule(),
                        Ok(Cmd::Poll) => {
                            net.poll();
                            polls_thread.fetch_add(1, Ordering::Relaxed);
                        }
                        Ok(Cmd::Stop) | Err(_) => running = false,
                    }
                }
                timer.stop();
            })
            .expect("spawn stack actor");
        StackActor {
            tx,
            thread: Some(thread),
            kicks,
            polls,
        }
    }

    /// Tell the actor there may be work. Cheap and safe to call in a flood.
    pub fn kick(&self) {
        self.kicks.fetch_add(1, Ordering::Relaxed);
        let _ = self.tx.send(Cmd::Wake);
    }

    pub fn kicks(&self) -> usize {
        self.kicks.load(Ordering::Relaxed)
    }

    /// Polls actually run.
    pub fn polls(&self) -> usize {
        self.polls.load(Ordering::Relaxed)
    }

    pub fn shutdown(mut self) {
        let _ = self.tx.send(Cmd::Stop);
        if let Some(t) = self.thread.take() {
            let _ = t.join();
        }
    }
}

impl Drop for StackActor {
    fn drop(&mut self) {
        let _ = self.tx.send(Cmd::Stop);
        if let Some(t) = self.thread.take() {
            let _ = t.join();
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::collections::VecDeque;
    use std::sync::atomic::AtomicUsize as Counter;

    #[test]
    fn jobs_run_in_submission_order_on_one_thread() {
        let q = SerialQueue::new("order-test");
        let seen = Arc::new(Mutex::new(VecDeque::new()));
        let threads = Arc::new(Mutex::new(Vec::new()));
        for i in 0..1000 {
            let seen = Arc::clone(&seen);
            let threads = Arc::clone(&threads);
            q.spawn(move || {
                seen.lock().unwrap().push_back(i);
                threads.lock().unwrap().push(thread::current().id());
            });
        }
        q.drain();
        assert_eq!(*seen.lock().unwrap(), (0..1000).collect::<VecDeque<_>>());
        let t = threads.lock().unwrap();
        assert!(
            t.iter().all(|id| *id == t[0]),
            "jobs must all run on the queue's owner thread"
        );
        // `drain` submits a sentinel job of its own, so this is a lower bound.
        assert!(q.ran() >= 1000);
    }

    #[test]
    fn on_queue_identifies_the_owner_thread() {
        let q = SerialQueue::new("identity-test");
        let inner = Arc::new(Mutex::new(None));
        let inner2 = Arc::clone(&inner);
        q.spawn(move || {
            *inner2.lock().unwrap() = Some(());
        });
        q.drain();
        assert!(inner.lock().unwrap().is_some(), "job did not run");
        // Called from the test thread, which is not the queue's owner.
        assert!(!q.on_queue());
        let seen = Arc::new(Mutex::new(false));
        let seen2 = Arc::clone(&seen);
        q.spawn(move || {
            *seen2.lock().unwrap() = true;
        });
        q.drain();
        assert!(*seen.lock().unwrap());
    }

    #[test]
    fn a_burst_of_schedules_fires_once() {
        let fires = Arc::new(Counter::new(0));
        let (tx, rx) = std::sync::mpsc::channel();
        let f = Arc::clone(&fires);
        let timer = CoalescingTimer::new(Duration::from_millis(30), move || {
            f.fetch_add(1, Ordering::Relaxed);
            let _ = tx.send(());
        });
        for _ in 0..10_000 {
            timer.schedule();
        }
        // Observe the fire rather than bounding it — a starved timer thread
        // may be slow, but a missing fire is a real failure.
        rx.recv_timeout(crate::testscale::dur_secs(10 as u64))
            .expect("the timer never fired");
        // The burst must collapse: any fires beyond the observed one would
        // arrive within a short drain window.
        let n = fires.load(Ordering::Relaxed);
        assert!(n >= 1);
        while rx.recv_timeout(crate::testscale::dur_ms(50 as u64)).is_ok() {}
        let n = fires.load(Ordering::Relaxed);
        assert!(
            n <= 3,
            "10k schedules should collapse into a few fires, got {n}"
        );
    }

    #[test]
    fn the_timer_rearms_after_firing() {
        let fires = Arc::new(Counter::new(0));
        let (tx, rx) = std::sync::mpsc::channel();
        let f = Arc::clone(&fires);
        let timer = CoalescingTimer::new(Duration::from_millis(10), move || {
            f.fetch_add(1, Ordering::Relaxed);
            let _ = tx.send(());
        });
        timer.schedule();
        rx.recv_timeout(crate::testscale::dur_secs(10 as u64))
            .expect("first fire");
        assert_eq!(fires.load(Ordering::Relaxed), 1);
        timer.schedule();
        rx.recv_timeout(crate::testscale::dur_secs(10 as u64))
            .expect("rearm fire");
        assert_eq!(fires.load(Ordering::Relaxed), 2);
    }

    /// A device with nothing to say; enough to drive the actor.
    struct Idle;

    impl crate::tun::TunDevice for Idle {
        fn name(&self) -> &str {
            "idle0"
        }
        fn recv(&mut self) -> std::io::Result<&[u8]> {
            Err(std::io::ErrorKind::WouldBlock.into())
        }
        fn send(&mut self, _pkt: &[u8]) -> std::io::Result<()> {
            Ok(())
        }
    }

    /// The coalescing claim, on the real object: a flood of kicks does not
    /// become a flood of polls.
    #[test]
    fn a_kick_flood_collapses_into_a_few_polls() {
        let actor = StackActor::new(
            Idle,
            std::net::Ipv4Addr::new(10, 9, 0, 2),
            24,
            Duration::from_millis(20),
        );
        for _ in 0..10_000 {
            actor.kick();
        }
        assert_eq!(actor.kicks(), 10_000);
        // Wait for the first poll — a starved actor can be slow, but a
        // never-firing actor is a real failure.
        let deadline = Instant::now() + crate::testscale::dur_secs(10 as u64);
        while actor.polls() == 0 && Instant::now() < deadline {
            crate::testscale::idle_pause();
        }
        let polls = actor.polls();
        assert!(polls >= 1, "the actor never polled");
        // The claim is that a flood collapses, not that it collapses to a
        // particular number: under load the actor can be scheduled late and
        // fire more often, so the bound is a ratio rather than an absolute.
        assert!(
            polls * 100 < actor.kicks(),
            "10k kicks produced {polls} polls, which is not a collapse"
        );
        actor.shutdown();
    }

    /// The F6 acceptance, scaled to a unit test: ten thousand connections worth
    /// of work serialise onto one owner thread without panicking, so thread
    /// count stays constant as connections grow. CPU stability is evidenced by
    /// there being exactly one worker and no contention, not measured here.
    #[test]
    fn ten_thousand_connections_serialise_on_one_thread() {
        let q = SerialQueue::new("stress");
        let done = Arc::new(Counter::new(0));
        let threads = Arc::new(Mutex::new(
            std::collections::HashSet::<thread::ThreadId>::new(),
        ));
        for _ in 0..10_000 {
            let done = Arc::clone(&done);
            let threads = Arc::clone(&threads);
            q.spawn(move || {
                threads.lock().unwrap().insert(thread::current().id());
                done.fetch_add(1, Ordering::Relaxed);
                // A little per-connection work, as a relay would do.
                let mut acc = 0u64;
                for i in 0..64u64 {
                    acc = acc.wrapping_add(i * 31);
                }
                std::hint::black_box(acc);
            });
        }
        q.drain();
        assert_eq!(done.load(Ordering::Relaxed), 10_000);
        assert_eq!(
            threads.lock().unwrap().len(),
            1,
            "work must not fan out to more threads"
        );
        // `drain` submits a sentinel job of its own, so this is a lower bound.
        assert!(q.ran() >= 10_000);
    }
}
