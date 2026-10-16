//! Bounded completed IP/UDP packets for synchronous backend consumers.
//!
//! These are Windows resource-policy limits, not inferred native constants.
//! Drop the oldest unreliable packet under pressure, retaining FIFO order for
//! the survivors. Account for Vec capacity, including sparse allocations, and
//! bound entry count separately so zero-length packets cannot grow the queue.

use std::collections::VecDeque;

const MAX_PACKETS: usize = 64;
const MAX_CAPACITY: usize = 1024 * 1024;

#[derive(Default)]
pub(super) struct DatagramQueue {
    packets: VecDeque<Vec<u8>>,
    capacity: usize,
}

impl DatagramQueue {
    pub(super) fn new() -> Self {
        Self::default()
    }

    pub(super) fn push_back(&mut self, packet: Vec<u8>) {
        let charge = packet.capacity();
        // Reject an individually oversized allocation without evicting the
        // healthy queue. No shrink/copy is needed to make it fit.
        if charge > MAX_CAPACITY {
            return;
        }
        while self.packets.len() >= MAX_PACKETS || self.capacity > MAX_CAPACITY - charge {
            let _ = self.pop_front();
        }
        self.capacity += charge;
        self.packets.push_back(packet);
    }

    pub(super) fn pop_front(&mut self) -> Option<Vec<u8>> {
        let packet = self.packets.pop_front()?;
        self.capacity -= packet.capacity();
        Some(packet)
    }

    pub(super) fn is_empty(&self) -> bool {
        self.packets.is_empty()
    }

    #[cfg(test)]
    pub(super) fn reserve(&mut self, additional: usize) {
        self.packets
            .reserve(additional.min(MAX_PACKETS.saturating_sub(self.packets.len())));
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn completed_datagrams_bound_entries_and_keep_latest_fifo() {
        let mut queue = DatagramQueue::new();
        for sequence in 0..256u16 {
            queue.push_back(sequence.to_be_bytes().to_vec());
        }
        assert_eq!(queue.packets.len(), MAX_PACKETS);
        for sequence in 192..256u16 {
            assert_eq!(queue.pop_front().unwrap(), sequence.to_be_bytes());
        }
        assert_eq!(queue.capacity, 0);
        assert!(queue.is_empty());
        for _ in 0..1024 {
            queue.push_back(Vec::new());
        }
        assert_eq!(queue.packets.len(), MAX_PACKETS);
        assert_eq!(queue.capacity, 0);
    }

    #[test]
    fn completed_datagrams_charge_allocated_capacity_and_release_on_pop() {
        let mut queue = DatagramQueue::new();
        for sequence in 0..32u8 {
            let mut packet = Vec::with_capacity(128 * 1024);
            packet.push(sequence);
            queue.push_back(packet);
            assert!(queue.capacity <= MAX_CAPACITY);
        }
        assert_eq!(queue.packets.len(), 8);
        for sequence in 24..32u8 {
            assert_eq!(queue.pop_front().unwrap(), [sequence]);
        }
        assert_eq!(queue.capacity, 0);
        queue.push_back(b"healthy".to_vec());
        queue.push_back(Vec::with_capacity(MAX_CAPACITY + 1));
        assert_eq!(queue.pop_front().unwrap(), b"healthy");
        assert!(queue.is_empty());
        assert_eq!(queue.capacity, 0);
    }

    #[test]
    fn completed_datagrams_move_payload_and_reuse_empty_queue() {
        let mut queue = DatagramQueue::new();
        for _ in 0..128 {
            let packet = vec![7; 1200];
            let pointer = packet.as_ptr();
            queue.push_back(packet);
            let received = queue.pop_front().unwrap();
            assert_eq!(received.as_ptr(), pointer);
            assert_eq!(received, vec![7; 1200]);
            assert_eq!(queue.capacity, 0);
        }
    }
}
