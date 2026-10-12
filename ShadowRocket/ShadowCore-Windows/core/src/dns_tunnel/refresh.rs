//! One lazy refresh worker per resolver, with per-host/query-kind coalescing.
//! Idle workers block on their queue. No polling and no per-lookup threads.

use super::{cancel::Cancel, DialResolveScope, ResolveOptions, Resolver};
use std::collections::HashSet;
use std::io;
use std::sync::atomic::{AtomicBool, AtomicU64, Ordering};
use std::sync::{mpsc, Arc, Condvar, Mutex};
use std::thread::{self, JoinHandle};
#[cfg(test)]
use std::time::Duration;
use std::time::Instant;

#[derive(Clone, Hash, PartialEq, Eq)]
struct Key {
    host: Arc<str>,
    options: ResolveOptions,
}

struct Job {
    key: Key,
    now: u64,
    queued_at: Instant,
}

struct State {
    pending: Mutex<HashSet<Key>>,
    changed: Condvar,
    stopping: AtomicBool,
    completed: AtomicU64,
    failed: AtomicU64,
    cancel: Cancel,
}

pub(super) struct Worker {
    sender: Option<mpsc::Sender<Job>>,
    state: Arc<State>,
    thread: Option<JoinHandle<()>>,
}

impl Worker {
    pub(super) fn start(resolver: Arc<Mutex<Resolver>>) -> io::Result<Self> {
        let (sender, receiver) = mpsc::channel::<Job>();
        let state = Arc::new(State {
            pending: Mutex::default(),
            changed: Condvar::new(),
            stopping: AtomicBool::new(false),
            completed: AtomicU64::new(0),
            failed: AtomicU64::new(0),
            cancel: Cancel::new()?,
        });
        let active = Arc::clone(&state);
        let thread = thread::Builder::new()
            .name("shadowcore-dns-refresh".into())
            .spawn(move || {
                while let Ok(job) = receiver.recv() {
                    if active.stopping.load(Ordering::Acquire) {
                        break;
                    }
                    let result = std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
                        let mut owner = resolver
                            .lock()
                            .map_err(|_| "DNS refresh owner poisoned".to_string())?;
                        let _scope = DialResolveScope::enter();
                        let now = job.now.saturating_add(job.queued_at.elapsed().as_secs());
                        owner.resolve_cancellable(
                            &job.key.host,
                            &job.key.options,
                            now,
                            &active.cancel,
                        )
                    }));
                    active.completed.fetch_add(1, Ordering::Relaxed);
                    if !matches!(result, Ok(Ok(_))) {
                        active.failed.fetch_add(1, Ordering::Relaxed);
                    }
                    active.pending.lock().unwrap().remove(&job.key);
                    active.changed.notify_all();
                    if result.is_err() {
                        // A poisoned transport owner must not leave a live
                        // queue that can silently accept work forever.
                        break;
                    }
                }
                active.stopping.store(true, Ordering::Release);
                active.pending.lock().unwrap().clear();
                active.changed.notify_all();
            })?;
        Ok(Self {
            sender: Some(sender),
            state,
            thread: Some(thread),
        })
    }

    pub(super) fn stopped(&self) -> bool {
        self.state.stopping.load(Ordering::Acquire)
    }

    pub(super) fn stop(&mut self) {
        self.state.stopping.store(true, Ordering::Release);
        self.state.cancel.stop();
        self.sender.take();
    }

    pub(super) fn enqueue(&self, host: &str, mut options: ResolveOptions, now: u64) -> bool {
        if self.stopped() {
            return false;
        }
        // Re-query the cache outcome, but preserve every routing/family
        // option in the coalescing key. Distinct intents are separate jobs.
        options.force_renew = true;
        let key = Key {
            host: Arc::from(host.trim_end_matches('.').to_ascii_lowercase()),
            options,
        };
        let mut pending = self.state.pending.lock().unwrap();
        if !pending.insert(key.clone()) {
            return true;
        }
        // The cached answer has already been selected. Re-entering the
        // ordinary cache gate here would turn a refresh into another hit.
        let job = Job {
            key: key.clone(),
            now,
            queued_at: Instant::now(),
        };
        if self.sender.as_ref().is_some_and(|tx| tx.send(job).is_ok()) {
            true
        } else {
            pending.remove(&key);
            false
        }
    }

    #[cfg(test)]
    pub(super) fn wait_idle(&self, timeout: Duration) -> bool {
        let pending = self.state.pending.lock().unwrap();
        let (pending, _) = self
            .state
            .changed
            .wait_timeout_while(pending, timeout, |p| !p.is_empty())
            .unwrap();
        pending.is_empty()
    }

    #[cfg(test)]
    pub(super) fn counters(&self) -> (u64, u64) {
        (
            self.state.completed.load(Ordering::Relaxed),
            self.state.failed.load(Ordering::Relaxed),
        )
    }

    #[cfg(test)]
    pub(super) fn pending_count(&self) -> usize {
        self.state.pending.lock().unwrap().len()
    }
}

impl Drop for Worker {
    fn drop(&mut self) {
        self.stop();
        if let Some(thread) = self.thread.take() {
            // A replaced global resolver's final reference may be released
            // by its own bootstrap call. Its worker is already stopping;
            // joining oneself would deadlock.
            if thread.thread().id() != thread::current().id() {
                let _ = thread.join();
            }
        }
    }
}
