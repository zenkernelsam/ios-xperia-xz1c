//! Application receive ownership. One QUIC pump admits data; readers only
//! return credit. Credits outlive partial reads and belong to a transport
//! generation, so reconnecting cannot debit a new connection for old buffers.

use std::sync::atomic::{AtomicBool, AtomicUsize, Ordering};
use std::sync::{Arc, OnceLock, Weak};

// Windows queue policy, not recovered native application-buffer constants.
pub(crate) const MEMBER_LIMIT: usize = 128 * 1024;
pub(crate) const SOCKET_LIMIT: usize = 2 * 1024 * 1024;
pub(crate) const OVERHEAD: usize = 256;

/// The actual receive transport owns its resume signal. Credits hold only
/// a weak link, so completed queues cannot keep a socket/session alive.
pub(crate) trait Wake: Send + Sync {
    fn wake_readers(&self);
}

#[derive(Default)]
pub(crate) struct Quota {
    pub charged: AtomicUsize,
    pub waiting: AtomicBool,
    socket: OnceLock<Weak<dyn Wake>>,
}

impl Quota {
    pub fn bind<T: Wake + 'static>(&self, socket: &Arc<T>) {
        if self.socket.get().is_none() {
            let owner: Arc<dyn Wake> = socket.clone();
            let _ = self.socket.set(Arc::downgrade(&owner));
        }
    }

    pub fn available(&self, member: &AtomicUsize) -> usize {
        MEMBER_LIMIT
            .saturating_sub(member.load(Ordering::Acquire))
            .min(SOCKET_LIMIT.saturating_sub(self.charged.load(Ordering::Acquire)))
            .saturating_sub(OVERHEAD)
    }

    /// Arm before rechecking to cover a reader that released its last buffer
    /// between the first capacity check and publication of the paused state.
    pub fn available_or_arm(&self, member: &AtomicUsize) -> usize {
        let room = self.available(member);
        if room != 0 {
            return room;
        }
        self.waiting.store(true, Ordering::Release);
        self.available(member)
    }

    pub fn reserve(self: &Arc<Self>, member: &Arc<AtomicUsize>, bytes: usize) -> Option<Credit> {
        if bytes == 0 || bytes > self.available(member) {
            return None;
        }
        let charged = bytes.checked_add(OVERHEAD)?;
        // Only this transport's pump increments either counter. Concurrent
        // application reads can only make additional room.
        member.fetch_add(charged, Ordering::AcqRel);
        self.charged.fetch_add(charged, Ordering::AcqRel);
        Some(Credit {
            quota: self.clone(),
            member: member.clone(),
            charged,
        })
    }
}

pub(crate) struct Credit {
    quota: Arc<Quota>,
    member: Arc<AtomicUsize>,
    charged: usize,
}

impl Drop for Credit {
    fn drop(&mut self) {
        let member = self.member.fetch_sub(self.charged, Ordering::AcqRel);
        let total = self.quota.charged.fetch_sub(self.charged, Ordering::AcqRel);
        debug_assert!(member >= self.charged && total >= self.charged);
        if self.quota.waiting.swap(false, Ordering::AcqRel) {
            if let Some(socket) = self.quota.socket.get().and_then(Weak::upgrade) {
                socket.wake_readers();
            }
        }
    }
}

pub(crate) struct Chunk {
    // Field order releases the allocation before returning its credit.
    pub data: Vec<u8>,
    pub offset: usize,
    _credit: Credit,
}

impl Chunk {
    pub fn new(data: Vec<u8>, credit: Credit) -> Self {
        debug_assert!(data.capacity() + OVERHEAD <= credit.charged);
        Self {
            data,
            offset: 0,
            _credit: credit,
        }
    }

    pub fn remaining(&self) -> &[u8] {
        &self.data[self.offset..]
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn h3_receive_credit_shares_a_transport_limit_and_keeps_member_limits() {
        let quota = Arc::new(Quota::default());
        let members: Vec<_> = (0..17).map(|_| Arc::new(AtomicUsize::new(0))).collect();
        let mut credits = Vec::new();
        for member in &members[..16] {
            credits.push(quota.reserve(member, MEMBER_LIMIT - OVERHEAD).unwrap());
            assert!(quota.reserve(member, 1).is_none());
        }
        assert_eq!(quota.charged.load(Ordering::Acquire), SOCKET_LIMIT);
        assert!(quota.reserve(&members[16], 1).is_none());
        credits.pop();
        assert!(quota
            .reserve(&members[16], MEMBER_LIMIT - OVERHEAD)
            .is_some());
        drop(credits);
        assert_eq!(quota.charged.load(Ordering::Acquire), 0);
    }

    #[test]
    fn h3_receive_credit_partial_read_retains_the_full_allocation() {
        let quota = Arc::new(Quota::default());
        let member = Arc::new(AtomicUsize::new(0));
        let credit = quota.reserve(&member, 32768).unwrap();
        let mut chunk = Chunk::new(vec![0x5a; 32768], credit);
        chunk.offset = 32767;
        assert_eq!(chunk.remaining().len(), 1);
        assert_eq!(member.load(Ordering::Acquire), 32768 + OVERHEAD);
        drop(chunk);
        assert_eq!(quota.charged.load(Ordering::Acquire), 0);
        assert_eq!(member.load(Ordering::Acquire), 0);
    }

    #[test]
    fn h3_receive_credit_old_generation_cannot_debit_the_new_transport() {
        let old = Arc::new(Quota::default());
        let new = Arc::new(Quota::default());
        let old_member = Arc::new(AtomicUsize::new(0));
        let new_member = Arc::new(AtomicUsize::new(0));
        let old_credit = old.reserve(&old_member, 32768).unwrap();
        let new_credit = new.reserve(&new_member, 4096).unwrap();
        drop(old_credit);
        assert_eq!(old.charged.load(Ordering::Acquire), 0);
        assert_eq!(new.charged.load(Ordering::Acquire), 4096 + OVERHEAD);
        drop(new_credit);
        assert_eq!(new.charged.load(Ordering::Acquire), 0);
    }
}
