//! Accepted-write ownership. All methods run under the existing socket mutex.
//! One application submission may own several HTTP requests. Its charge is
//! released only after every part has completed a real carrier flush (or an
//! unsent part is canceled). Serialization and peer ACKs are not completion.

use std::collections::{HashMap, VecDeque};
use std::io;
use std::net::UdpSocket;
use std::sync::{Arc, Condvar, Weak};

pub(super) const MEMBER_LIMIT: usize = 256 * 1024;
pub(super) const SOCKET_LIMIT: usize = 2 * 1024 * 1024;
pub(super) const CHUNK: usize = 32 * 1024;
pub(super) const WIRE_LIMIT: u64 = 256 * 1024;
pub(super) const ITEM_OVERHEAD: usize = 512;

#[derive(Clone, Copy, PartialEq, Eq)]
pub(super) enum Condition {
    Capacity(usize),
    Flushed(u64),
}

#[derive(Clone, Copy, Default)]
pub(super) struct Interest {
    pub capacity: Option<usize>,
    pub flush: Option<u64>,
}

pub(super) struct Wake {
    pub rd: UdpSocket,
    pub wr: UdpSocket,
}

struct Watch {
    wake: Weak<Wake>,
    interest: Interest,
    signaled: bool,
}

impl Watch {
    fn update(&mut self, ready: bool) -> bool {
        let Some(wake) = self.wake.upgrade() else {
            return false;
        };
        if ready && !self.signaled {
            self.signaled = matches!(wake.wr.send(&[0]), Ok(1));
        } else if !ready && self.signaled {
            while wake.rd.recv(&mut [0; 32]).is_ok() {}
            self.signaled = false;
        }
        true
    }
}

struct Submission {
    sequence: u64,
    done: bool,
}

pub(super) struct Account {
    pub charged: usize,
    pub submitted: u64,
    pub completed: u64,
    pub ready: bool,
    pub sealed: bool,
    pub failed: bool,
    pub detached: bool,
    pub close_sequence: Option<u64>,
    pub writable: Arc<Condvar>,
    pub blocking: Vec<Condition>,
    submissions: VecDeque<Submission>,
    watches: Vec<Watch>,
}

struct Ticket {
    member: u32,
    sequence: u64,
    charge: usize,
    remaining: usize,
}
struct Part {
    ticket: u64,
    last_wire: u64,
    awaiting_flush: bool,
}
struct Receipt {
    part: u64,
    wire_end: u64,
}

#[derive(Clone, Copy, Debug)]
pub(super) struct Reservation {
    pub first_part: u64,
    pub parts: usize,
    pub sequence: u64,
}

#[derive(Default)]
pub(super) struct Budget {
    pub accounts: HashMap<u32, Account>,
    pub charged: usize,
    dead: bool,
    next_part: u64,
    tickets: HashMap<u64, Ticket>,
    parts: HashMap<u64, Part>,
    receipts: VecDeque<Receipt>,
}

pub(super) fn broken() -> io::Error {
    io::Error::new(
        io::ErrorKind::BrokenPipe,
        "XHTTP write ended before completion",
    )
}

impl Budget {
    pub fn attach(&mut self, member: u32, writable: Arc<Condvar>) {
        self.accounts.entry(member).or_insert_with(|| Account {
            charged: 0,
            submitted: 0,
            completed: 0,
            ready: false,
            sealed: false,
            failed: false,
            detached: false,
            close_sequence: None,
            writable,
            blocking: Vec::new(),
            submissions: VecDeque::new(),
            watches: Vec::new(),
        });
    }

    pub fn reserve(
        &mut self,
        member: u32,
        charge: usize,
        parts: usize,
        wire_room: bool,
        seal: bool,
    ) -> io::Result<Reservation> {
        let account = self.accounts.get_mut(&member).ok_or_else(broken)?;
        if self.dead || account.failed || account.detached || account.sealed {
            return Err(broken());
        }
        if parts == 0 || charge > MEMBER_LIMIT {
            return Err(io::Error::new(
                io::ErrorKind::InvalidInput,
                "XHTTP write exceeds the byte budget",
            ));
        }
        if !seal
            && (!wire_room
                || charge > MEMBER_LIMIT - account.charged
                || charge > SOCKET_LIMIT - self.charged)
        {
            return Err(io::ErrorKind::WouldBlock.into());
        }
        let first = self.next_part.checked_add(1).ok_or_else(broken)?;
        self.next_part = self
            .next_part
            .checked_add(parts as u64)
            .ok_or_else(broken)?;
        account.submitted = account.submitted.checked_add(1).ok_or_else(broken)?;
        let sequence = account.submitted;
        account.charged += charge;
        self.charged += charge;
        account.submissions.push_back(Submission {
            sequence,
            done: false,
        });
        if seal {
            account.sealed = true;
            account.close_sequence = Some(sequence);
        }
        self.tickets.insert(
            first,
            Ticket {
                member,
                sequence,
                charge,
                remaining: parts,
            },
        );
        for part in first..first + parts as u64 {
            self.parts.insert(
                part,
                Part {
                    ticket: first,
                    last_wire: 0,
                    awaiting_flush: false,
                },
            );
        }
        Ok(Reservation {
            first_part: first,
            parts,
            sequence,
        })
    }

    pub fn pending(&self, part: u64) -> bool {
        part == 0 || self.parts.get(&part).is_some_and(|p| !p.awaiting_flush)
    }

    pub fn mark_wire(&mut self, part: u64, wire_end: u64, finish: bool) {
        let Some(entry) = self.parts.get_mut(&part) else {
            return;
        };
        if entry.awaiting_flush {
            return;
        }
        entry.last_wire = entry.last_wire.max(wire_end);
        if finish {
            entry.awaiting_flush = true;
            self.receipts.push_back(Receipt { part, wire_end });
        }
    }

    pub fn cancel_part(&mut self, part: u64, emitted: u64, confirmed: u64) {
        let Some(entry) = self.parts.get_mut(&part) else {
            return;
        };
        if entry.awaiting_flush {
            return;
        }
        if let Some(ticket) = self.tickets.get(&entry.ticket) {
            if let Some(account) = self.accounts.get_mut(&ticket.member) {
                account.failed = true;
            }
        }
        if entry.last_wire > confirmed {
            // A canceled prefix may wait longer, never less than its flush.
            entry.awaiting_flush = true;
            self.receipts.push_back(Receipt {
                part,
                wire_end: emitted,
            });
        } else {
            self.complete_part(part);
        }
    }

    fn complete_part(&mut self, part: u64) {
        let Some(entry) = self.parts.remove(&part) else {
            return;
        };
        let ticket = self.tickets.get_mut(&entry.ticket).expect("XHTTP ticket");
        ticket.remaining -= 1;
        if ticket.remaining != 0 {
            return;
        }
        let ticket = self.tickets.remove(&entry.ticket).unwrap();
        self.charged -= ticket.charge;
        if let Some(account) = self.accounts.get_mut(&ticket.member) {
            account.charged -= ticket.charge;
            if let Some(submission) = account
                .submissions
                .iter_mut()
                .find(|s| s.sequence == ticket.sequence)
            {
                submission.done = true;
            }
            while account.submissions.front().is_some_and(|s| s.done) {
                account.completed = account.submissions.pop_front().unwrap().sequence;
            }
        }
    }

    pub fn confirm(&mut self, wire_end: u64) {
        while self
            .receipts
            .front()
            .is_some_and(|r| r.wire_end <= wire_end)
        {
            let receipt = self.receipts.pop_front().unwrap();
            self.complete_part(receipt.part);
        }
    }

    pub fn flush(&self, member: u32, sequence: u64) -> io::Result<()> {
        let account = self.accounts.get(&member).ok_or_else(broken)?;
        if self.dead || account.failed {
            return Err(broken());
        }
        if account.completed >= sequence {
            Ok(())
        } else {
            Err(io::ErrorKind::WouldBlock.into())
        }
    }

    pub fn fail(&mut self, member: u32, detach: bool, emitted: u64, confirmed: u64) {
        if let Some(account) = self.accounts.get_mut(&member) {
            account.failed = true;
            account.sealed = true;
            account.detached |= detach;
        }
        let parts: Vec<_> = self
            .parts
            .iter()
            .filter(|(_, part)| {
                self.tickets
                    .get(&part.ticket)
                    .is_some_and(|ticket| ticket.member == member)
            })
            .map(|(&id, _)| id)
            .collect();
        for part in parts {
            self.cancel_part(part, emitted, confirmed);
        }
    }

    pub fn kill(&mut self) {
        self.dead = true;
        self.charged = 0;
        self.parts.clear();
        self.tickets.clear();
        self.receipts.clear();
        for account in self.accounts.values_mut() {
            account.failed = true;
            account.charged = 0;
            account.submissions.clear();
        }
        self.notify(false);
    }

    pub fn watch(&mut self, member: u32, wake: &Arc<Wake>, interest: Interest, wire_room: bool) {
        let Some(account) = self.accounts.get_mut(&member) else {
            let _ = wake.wr.send(&[0]);
            return;
        };
        let weak = Arc::downgrade(wake);
        if let Some(watch) = account.watches.iter_mut().find(|w| w.wake.ptr_eq(&weak)) {
            watch.interest = interest;
        } else {
            account.watches.push(Watch {
                wake: weak,
                interest,
                signaled: false,
            });
        }
        self.notify(wire_room);
    }

    pub fn unwatch(&mut self, member: u32, wake: &Arc<Wake>) {
        if let Some(account) = self.accounts.get_mut(&member) {
            let weak = Arc::downgrade(wake);
            account.watches.retain_mut(|watch| {
                if watch.wake.ptr_eq(&weak) {
                    watch.update(false);
                    false
                } else {
                    true
                }
            });
        }
    }

    pub fn notify(&mut self, wire_room: bool) {
        let available = SOCKET_LIMIT.saturating_sub(self.charged);
        let dead = self.dead;
        self.accounts.retain(|_, account| {
            let terminal = dead || account.failed || account.detached;
            let capacity = if wire_room && !account.sealed {
                available.min(MEMBER_LIMIT - account.charged)
            } else {
                0
            };
            let ready = |condition: Condition| {
                terminal
                    || match condition {
                        Condition::Capacity(need) => account.sealed || capacity >= need,
                        Condition::Flushed(sequence) => account.completed >= sequence,
                    }
            };
            if account.blocking.iter().copied().any(ready) {
                account.writable.notify_all();
            }
            let completed = account.completed;
            let sealed = account.sealed;
            account.watches.retain_mut(|watch| {
                watch.update(
                    terminal
                        || watch
                            .interest
                            .capacity
                            .is_some_and(|need| sealed || capacity >= need)
                        || watch
                            .interest
                            .flush
                            .is_some_and(|sequence| completed >= sequence),
                )
            });
            if account.detached && account.submissions.is_empty() {
                account.writable.notify_all();
                for watch in &mut account.watches {
                    watch.update(true);
                }
                false
            } else {
                true
            }
        });
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn budget() -> Budget {
        let mut budget = Budget::default();
        budget.attach(1, Arc::new(Condvar::new()));
        budget
    }

    #[test]
    fn byte_admission_serialization_and_partial_flush_keep_the_charge() {
        let mut budget = budget();
        let write = budget.reserve(1, 32768, 1, true, false).unwrap();
        budget.mark_wire(write.first_part, 100, true);
        budget.confirm(99);
        assert_eq!(budget.charged, 32768);
        assert_eq!(
            budget.flush(1, write.sequence).unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        budget.confirm(100);
        assert_eq!(budget.charged, 0);
        budget.flush(1, write.sequence).unwrap();
    }

    #[test]
    fn byte_admission_canceled_prefix_outlives_its_detached_member() {
        let mut budget = budget();
        let write = budget.reserve(1, 4096, 2, true, false).unwrap();
        budget.mark_wire(write.first_part, 10, false);
        budget.fail(1, true, 30, 0);
        budget.notify(true);
        assert_eq!(budget.charged, 4096);
        budget.confirm(29);
        assert_eq!(budget.charged, 4096);
        budget.confirm(30);
        budget.notify(true);
        assert_eq!(budget.charged, 0);
        assert!(budget.accounts.is_empty());
    }

    #[test]
    fn byte_admission_all_parts_and_prior_submissions_define_the_flush_barrier() {
        let mut budget = budget();
        let first = budget.reserve(1, 2048, 2, true, false).unwrap();
        let second = budget.reserve(1, 1024, 1, true, false).unwrap();
        budget.mark_wire(second.first_part, 10, true);
        budget.mark_wire(first.first_part, 20, true);
        budget.confirm(20);
        assert_eq!(budget.accounts[&1].completed, 0);
        assert_eq!(budget.charged, 2048);
        budget.mark_wire(first.first_part + 1, 30, true);
        budget.confirm(30);
        let later = budget.reserve(1, 512, 1, true, false).unwrap();
        budget.flush(1, second.sequence).unwrap();
        assert_eq!(
            budget.flush(1, later.sequence).unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
    }

    #[test]
    fn byte_admission_socket_limit_is_shared_by_members() {
        let mut budget = budget();
        for member in 1..=9 {
            budget.attach(member, Arc::new(Condvar::new()));
        }
        for member in 1..=8 {
            budget
                .reserve(member, MEMBER_LIMIT, 1, true, false)
                .unwrap();
        }
        assert_eq!(budget.charged, SOCKET_LIMIT);
        assert_eq!(
            budget.reserve(9, 1, 1, true, false).unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        budget.kill();
        assert_eq!(budget.charged, 0);
        assert!(budget.parts.is_empty());
    }
}
