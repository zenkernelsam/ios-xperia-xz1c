//! `FEC` + `ReedSolomon` — the corpus's `FEC::New`/`Input`/`Decode`/`Encode`
//! are the kcp-go `fec.go` algorithm:
//!
//!   wire shard:  `[seqid u32 LE][type u16 LE (0xf1 data / 0xf2 parity)]
//!                 [len u16 LE = payload + 2][payload][pad]`
//!   encoder:     shards = `[len][payload]` regions (the 6-byte seqid/type
//!                head is NOT in the RS shard); every `dataShards` packets
//!                the parity shards are generated unconditionally (the
//!                binary's `FEC::Encode` has no v5 rto-continuity skip);
//!   decoder:     a flat `rx` ring deduped by seqid; a group is the aligned
//!                range `[seqid/shardSize*shardSize, +shardSize)`; when a
//!                group holds ≥ dataShards surviving shards, the missing
//!                data shards are reconstructed (parity shards' len field is
//!                ignored on receive — their body fills to maxSize).
//!
//! `FEC::New` (0x1003f45f0): `rxlimit = 3 * totalShards`,
//! `paws = (0xFFFFFFFF / totalShards - 1) * totalShards` — wait, the corpus
//! read `(0xFFFFFFFF / totalShards - 1) * totalShards` while kcp-go uses
//! `0xFFFFFFFF / shardSize * shardSize`. The disassembly's `udiv` arm
//! subtracts one extra shardSize — keep the corpus's value.

use reed_solomon_erasure::galois_8::ReedSolomon;
use std::collections::VecDeque;

pub(crate) const FEC_TYPE_DATA: u16 = 0x00F1;
pub(crate) const FEC_TYPE_PARITY: u16 = 0x00F2;
pub(crate) const FEC_HEADER_SIZE: usize = 6; // seqid + type
pub(crate) const FEC_HEADER_SIZE_PLUS2: usize = 8; // + the u16 length field

/// One received FEC packet — seqid, flag, and the shard body `[len‖payload]`
/// kept whole (the body feeds ReedSolomon; emit strips the 2-byte length).
struct FecPacket {
    seqid: u32,
    flag: u16,
    body: Vec<u8>,
    /// arrival time for the 30s expiry the binary's rx ring applies.
    at_ms: u64,
}

/// `FEC::Encode` state — increments `next` per seal, emits `parityShards`
/// extra packets after every `dataShards`-th data packet.
pub(crate) struct FecEncoder {
    data_shards: usize,
    parity_shards: usize,
    shard_size: usize,
    paws: u32,
    next: u32,
    shard_count: usize,
    max_size: usize,
    /// The shard bodies `[len‖payload]` for the current group; slot
    /// `shard_count` gets overwritten each packet.
    shard_cache: Vec<Vec<u8>>,
    codec: ReedSolomon,
}

impl FecEncoder {
    pub fn new(data_shards: usize, parity_shards: usize) -> Option<FecEncoder> {
        if data_shards == 0 || parity_shards == 0 {
            return None;
        }
        let total = data_shards + parity_shards;
        let codec = ReedSolomon::new(data_shards, parity_shards).ok()?;
        Some(FecEncoder {
            data_shards,
            parity_shards,
            shard_size: total,
            paws: (u32::MAX / total as u32).wrapping_sub(1) * total as u32,
            next: 0,
            shard_count: 0,
            max_size: 0,
            shard_cache: vec![Vec::with_capacity(1500); total],
            codec,
        })
    }

    /// `FEC::Encode` — `pkt` is the packet slice *starting at the FEC
    /// header* (the header's 6 bytes get sealed in place); the shard body is
    /// `pkt[FEC_HEADER_SIZE..]` = `[len‖payload]`. Returns the parity
    /// packets (each a `seqid‖type‖len‖payload` block of `max_size` bytes)
    /// when this data shard completes a group.
    pub fn encode(&mut self, pkt: &mut [u8]) -> Vec<Vec<u8>> {
        // sealData: seqid + typeData into the header.
        pkt[0..4].copy_from_slice(&self.next.to_le_bytes());
        pkt[4..6].copy_from_slice(&FEC_TYPE_DATA.to_le_bytes());
        self.next = (self.next + 1) % self.paws;
        // body = len+payload (the u16 len was already written by the caller).
        let body_len = pkt.len() - FEC_HEADER_SIZE;
        let slot = &mut self.shard_cache[self.shard_count];
        slot.clear();
        slot.resize(body_len + 64, 0);
        slot[..body_len].copy_from_slice(&pkt[FEC_HEADER_SIZE..]);
        self.shard_count += 1;
        if pkt.len() > self.max_size {
            self.max_size = pkt.len();
        }
        let mut out = Vec::new();
        if self.shard_count == self.data_shards {
            // pad every shard to the group's max body size.
            let body_cap = self.max_size - FEC_HEADER_SIZE;
            for shard in self.shard_cache.iter_mut() {
                shard.resize(body_cap, 0);
            }
            // encodeCache = all shardSize slots; parity slots filled by codec.
            let mut refs: Vec<&mut [u8]> = self
                .shard_cache
                .iter_mut()
                .map(|s| s.as_mut_slice())
                .collect();
            if self.codec.encode(&mut refs).is_ok() {
                for k in self.data_shards..self.shard_size {
                    let mut p = vec![0u8; FEC_HEADER_SIZE + body_cap];
                    p[0..4].copy_from_slice(&self.next.to_le_bytes());
                    p[4..6].copy_from_slice(&FEC_TYPE_PARITY.to_le_bytes());
                    self.next = (self.next + 1) % self.paws;
                    p[FEC_HEADER_SIZE..].copy_from_slice(&self.shard_cache[k][..body_cap]);
                    out.push(p);
                }
            } else {
                // encode failure → skip the parity block's seqids.
                self.next = (self.next + self.parity_shards as u32) % self.paws;
            }
            self.shard_count = 0;
            self.max_size = 0;
        }
        out
    }
}

/// `FEC::Input` — returns any recovered data packets (`[len‖payload]` bodies
/// like kcp-go's `decode` output: `pkt.data` beginning at the length field).
pub(crate) struct FecDecoder {
    data_shards: usize,
    shard_size: usize,
    paws: u32,
    rx: VecDeque<FecPacket>,
    /// `lastCheck` — the 30s expiry sweep is at most once per 5s.
    last_check: u64,
    rxlimit: usize,
    codec: ReedSolomon,
}

impl FecDecoder {
    pub fn new(data_shards: usize, parity_shards: usize) -> Option<FecDecoder> {
        if data_shards == 0 || parity_shards == 0 {
            return None;
        }
        let total = data_shards + parity_shards;
        let codec = ReedSolomon::new(data_shards, parity_shards).ok()?;
        Some(FecDecoder {
            data_shards,
            shard_size: total,
            paws: (u32::MAX / total as u32).wrapping_sub(1) * total as u32,
            rx: VecDeque::new(),
            last_check: 0,
            rxlimit: 3 * total,
            codec,
        })
    }

    /// Feed one wire packet (the slice beginning at the FEC header —
    /// `[seqid][type][len][payload]`). `now_ms` is a millisecond clock.
    /// Returns reconstructed `[len‖payload]` bodies, oldest group first.
    pub fn input(&mut self, pkt: &[u8], now_ms: u64) -> Vec<Vec<u8>> {
        let mut recovered = Vec::new();
        if pkt.len() < FEC_HEADER_SIZE_PLUS2 {
            return recovered;
        }
        let seqid = u32::from_le_bytes(pkt[0..4].try_into().unwrap());
        if seqid >= self.paws {
            return recovered;
        }
        let flag = u16::from_le_bytes(pkt[4..6].try_into().unwrap());
        if flag != FEC_TYPE_DATA && flag != FEC_TYPE_PARITY {
            return recovered;
        }
        // expiry sweep — shards older than ~30s drop (at most every 5s).
        if now_ms.wrapping_sub(self.last_check) > 5000 {
            self.last_check = now_ms;
            while let Some(f) = self.rx.front() {
                if now_ms.wrapping_sub(f.at_ms) > 30000 {
                    self.rx.pop_front();
                } else {
                    break;
                }
            }
        }
        // dedup: seqid already in the ring → ignore.
        if self.rx.iter().any(|p| p.seqid == seqid) {
            return recovered;
        }
        let in_pkt = FecPacket {
            seqid,
            flag,
            body: pkt[FEC_HEADER_SIZE..].to_vec(),
            at_ms: now_ms,
        };
        // ordered insert by seqid (the ring is sorted).
        let pos = self
            .rx
            .iter()
            .position(|p| (p.seqid as i64 - seqid as i64) > 0)
            .unwrap_or(self.rx.len());
        self.rx.insert(pos, in_pkt);
        // group range: [base, base + shardSize)
        let base = seqid / self.shard_size as u32 * self.shard_size as u32;
        recovered = self.decode_group(base, now_ms);
        // cap the ring at rxlimit packets.
        while self.rx.len() > self.rxlimit {
            self.rx.pop_front();
        }
        recovered
    }

    /// Walk the aligned group; if ≥ dataShards surviving shards exist, run
    /// Reed-Solomon and emit the data-shard bodies that were missing.
    fn decode_group(&mut self, base: u32, _now_ms: u64) -> Vec<Vec<u8>> {
        let total = self.shard_size as u32;
        let end = base + total;
        let mut shards: Vec<Option<Vec<u8>>> = vec![None; self.shard_size];
        let mut present = 0usize;
        let mut max_body = 0usize;
        let mut data_missing = 0usize;
        for p in self.rx.iter() {
            if p.seqid >= base && p.seqid < end {
                let idx = (p.seqid % total) as usize;
                if shards[idx].is_none() {
                    present += 1;
                    if p.flag == FEC_TYPE_DATA && p.body.len() > max_body {
                        max_body = p.body.len();
                    }
                    if p.flag == FEC_TYPE_PARITY && p.body.len() > max_body {
                        // parity bodies span the sender's maxSize too.
                        max_body = p.body.len();
                    }
                    shards[idx] = Some(p.body.clone());
                }
            }
        }
        for i in 0..self.data_shards {
            if shards[i].is_none() {
                data_missing += 1;
            }
        }
        if present < self.data_shards || data_missing == 0 {
            return Vec::new();
        }
        for s in shards.iter_mut() {
            if let Some(v) = s {
                v.resize(max_body, 0);
            }
        }
        if self.codec.reconstruct(&mut shards).is_err() {
            return Vec::new();
        }
        let mut out = Vec::new();
        for i in 0..self.data_shards {
            if let Some(body) = &shards[i] {
                // `i` was a hole iff its seqid never arrived.
                if self
                    .rx
                    .iter()
                    .all(|p| !(p.seqid >= base && p.seqid < end && (p.seqid % total) as usize == i))
                {
                    out.push(body.clone());
                }
            }
        }
        out
    }
}
