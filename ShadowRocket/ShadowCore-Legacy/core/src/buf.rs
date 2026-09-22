//! F4: pooled, reference-counted packet buffers.
//!
//! This is the Rust shape of the author's pbuf bridge (§2.2). There, the TUN's
//! byte buffer is wrapped in a refcounted custom pbuf whose payload points
//! straight at the existing bytes, so lwIP never copies a packet; the same
//! holds on the way out, where a single-block pbuf is handed to the socket
//! with a deallocator that just drops the reference.
//!
//! Here the bytes live in a block owned by a `Pool`, and every handoff moves a
//! reference:
//!   - `share()`  == `pbuf_ref`
//!   - last drop  == `pbuf_free` (the block returns to the pool)
//!   - a shared buffer refuses in-place writes == pbuf write protection
//!
//! Blocks are all one size because every path here carries exactly one L3
//! datagram.

use std::sync::atomic::{AtomicUsize, Ordering};
use std::sync::{Arc, Mutex, Weak};

/// Default block size: the largest MTU we serve plus the 4-byte utun prefix,
/// so an ingress read lands in a pool block without a bounce buffer.
pub const DEFAULT_BLOCK: usize = 12_000 + 4;

struct Slot {
    pool: Weak<Pool>,
    /// `Option` so `drop` can hand the block back to the pool.
    data: Option<Box<[u8]>>,
    len: usize,
}

impl Drop for Slot {
    fn drop(&mut self) {
        if let (Some(pool), Some(block)) = (self.pool.upgrade(), self.data.take()) {
            pool.recycle(block);
        }
    }
}

/// Fixed-size block pool with recycling statistics.
pub struct Pool {
    block: usize,
    cap: usize,
    free: Mutex<Vec<Box<[u8]>>>,
    /// Blocks handed out (`pbuf_alloc` calls served).
    gets: AtomicUsize,
    /// Blocks taken from the system allocator because the pool was empty.
    grows: AtomicUsize,
}

impl Pool {
    /// `blocks` preallocated blocks of `block` bytes.
    pub fn new(blocks: usize, block: usize) -> Arc<Pool> {
        let free = (0..blocks)
            .map(|_| vec![0u8; block].into_boxed_slice())
            .collect();
        Arc::new(Pool {
            block,
            cap: blocks,
            free: Mutex::new(free),
            gets: AtomicUsize::new(0),
            grows: AtomicUsize::new(0),
        })
    }

    pub fn block_size(&self) -> usize {
        self.block
    }

    /// Total blocks handed out.
    pub fn gets(&self) -> usize {
        self.gets.load(Ordering::Relaxed)
    }

    /// Blocks that had to come from the system allocator. In steady state this
    /// must stop moving - that is the "no extra allocation" acceptance.
    pub fn grows(&self) -> usize {
        self.grows.load(Ordering::Relaxed)
    }

    pub fn free_blocks(&self) -> usize {
        self.free.lock().unwrap().len()
    }

    /// Take a block. With `grow` false, returns `None` when the pool is empty,
    /// which gives callers real backpressure instead of unbounded memory.
    pub fn get(self: &Arc<Self>, grow: bool) -> Option<Buf> {
        let block = match self.free.lock().unwrap().pop() {
            Some(b) => b,
            None if grow => {
                self.grows.fetch_add(1, Ordering::Relaxed);
                vec![0u8; self.block].into_boxed_slice()
            }
            None => return None,
        };
        self.gets.fetch_add(1, Ordering::Relaxed);
        Some(Buf(Arc::new(Slot {
            pool: Arc::downgrade(self),
            data: Some(block),
            len: 0,
        })))
    }

    fn recycle(&self, block: Box<[u8]>) {
        let mut free = self.free.lock().unwrap();
        if free.len() < self.cap {
            free.push(block);
        }
        // Past the cap the block is simply freed: a burst must not pin memory.
    }
}

/// A pooled packet buffer. Cloning is a refcount bump, never a copy.
pub struct Buf(Arc<Slot>);

impl Buf {
    /// The `pbuf_ref` equivalent: both handles point at the same bytes.
    pub fn share(&self) -> Buf {
        Buf(Arc::clone(&self.0))
    }

    pub fn len(&self) -> usize {
        self.0.len
    }

    pub fn is_empty(&self) -> bool {
        self.0.len == 0
    }

    /// The packet bytes.
    pub fn as_slice(&self) -> &[u8] {
        &self.0.data.as_ref().expect("block present")[..self.0.len]
    }

    /// Number of live references (`pbuf` refcount).
    pub fn refs(&self) -> usize {
        Arc::strong_count(&self.0)
    }

    /// True when this is the only reference, so writing in place is safe.
    pub fn exclusive(&self) -> bool {
        Arc::strong_count(&self.0) == 1
    }

    /// Whole-block window for filling. Panics if the buffer is shared, which
    /// mirrors the pbuf rule that a referenced buffer must not be rewritten.
    pub fn window(&mut self) -> &mut [u8] {
        let slot = Arc::get_mut(&mut self.0).expect("buffer is shared; copy it first");
        slot.data.as_mut().expect("block present")
    }

    /// Publish the length written through [`Buf::window`].
    pub fn set_len(&mut self, n: usize) {
        debug_assert!(n <= self.window().len(), "length beyond block");
        Arc::get_mut(&mut self.0).expect("buffer is shared").len = n;
    }

    /// Copy `src` into a fresh pooled block. The one place a copy is
    /// unavoidable - for data that arrives in borrowed memory.
    pub fn copy_from(pool: &Arc<Pool>, src: &[u8], grow: bool) -> Option<Buf> {
        let mut b = pool.get(grow)?;
        if src.len() > b.window().len() {
            return None;
        }
        b.window()[..src.len()].copy_from_slice(src);
        b.set_len(src.len());
        Some(b)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn handoff_is_a_reference_not_a_copy() {
        let pool = Pool::new(2, 64);
        let mut b = pool.get(true).unwrap();
        b.window()[..4].copy_from_slice(b"ping");
        b.set_len(4);

        let shared = b.share();
        assert_eq!(shared.refs(), 2);
        assert_eq!(shared.as_slice(), b"ping");
        // Same storage: a copy would have produced a different address.
        assert_eq!(shared.as_slice().as_ptr(), b.as_slice().as_ptr());
        // Sharing must not move the block out of the pool's accounting.
        assert_eq!(pool.free_blocks(), 1);
    }

    #[test]
    fn blocks_recycle_so_the_hot_path_stops_allocating() {
        let pool = Pool::new(4, 128);
        for _ in 0..1000 {
            let mut b = pool.get(true).unwrap();
            b.window()[0] = 0x45;
            b.set_len(1);
            let shared = b.share();
            assert_eq!(shared.as_slice(), &[0x45]);
        }
        assert_eq!(pool.gets(), 1000);
        assert_eq!(pool.grows(), 0, "recycled blocks must not reallocate");
        assert_eq!(pool.free_blocks(), 4);
    }

    #[test]
    fn pool_runs_dry_without_growth_when_asked() {
        let pool = Pool::new(1, 32);
        let held = pool.get(false).unwrap();
        assert!(pool.get(false).is_none());
        assert_eq!(pool.grows(), 0);
        drop(held);
        assert!(pool.get(false).is_some());
    }

    #[test]
    #[should_panic(expected = "shared")]
    fn shared_buffer_refuses_in_place_write() {
        let pool = Pool::new(1, 32);
        let mut b = pool.get(true).unwrap();
        let _keep = b.share();
        b.window();
    }
}
