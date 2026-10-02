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
//! `FEC::New`: `rxlimit` is a parameter (the session passes
//! `3 * (dataShards + parityShards)`); `paws = (0xFFFFFFFF / total - 1) * total`.
//! The binary is asymmetric vs upstream kcp-go: `MarkData` increments `next`
//! unconditionally (no paws wrap) while `MarkFEC` wraps `next` to 0 at
//! `next+1 >= paws`, and `FEC::Input` performs no `seqid >= paws` drop at
//! all — any seqid dedups/inserts.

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
        // MarkData: seqid + typeData into the header; `next` increments
        // unconditionally — the binary wraps data seqids only at u32.
        pkt[0..4].copy_from_slice(&self.next.to_le_bytes());
        pkt[4..6].copy_from_slice(&FEC_TYPE_DATA.to_le_bytes());
        self.next = self.next.wrapping_add(1);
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
                    // MarkFEC: `next` wraps to 0 at `next+1 >= paws`.
                    self.next = if self.next + 1 < self.paws {
                        self.next + 1
                    } else {
                        0
                    };
                    p[FEC_HEADER_SIZE..].copy_from_slice(&self.shard_cache[k][..body_cap]);
                    out.push(p);
                }
            }
            // The binary's ReedSolomon::Encode throw unwinds the call before
            // any MarkFEC — `next` is left where the data shards ended.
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
    rx: VecDeque<FecPacket>,
    /// `lastCheck` — the expiry sweep runs at most once per 30s.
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
        // No `seqid >= paws` drop — the binary's `FEC::Input` accepts every
        // seqid (MarkData's unbounded increment relies on this).
        let flag = u16::from_le_bytes(pkt[4..6].try_into().unwrap());
        if flag != FEC_TYPE_DATA && flag != FEC_TYPE_PARITY {
            return recovered;
        }
        // expiry sweep — the binary's `(now-lastCheck)>>4 > 0x752` gate runs
        // the sweep only when ≥30s elapsed since the last one, and drops
        // entries older than ~30s (`age >= 0x7531`).
        if now_ms.wrapping_sub(self.last_check) >= 30000 {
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
        if present < self.data_shards {
            return Vec::new();
        }
        let mut out = Vec::new();
        if data_missing > 0 {
            for s in shards.iter_mut() {
                if let Some(v) = s {
                    v.resize(max_body, 0);
                }
            }
            if self.codec.reconstruct(&mut shards).is_err() {
                return Vec::new();
            }
            for i in 0..self.data_shards {
                if let Some(body) = &shards[i] {
                    // `i` was a hole iff its seqid never arrived.
                    if self.rx.iter().all(|p| {
                        !(p.seqid >= base && p.seqid < end && (p.seqid % total) as usize == i)
                    }) {
                        out.push(body.clone());
                    }
                }
            }
        }
        // The binary erases the group's rx entries after every decode
        // attempt (complete group or reconstruction), so a late shard for a
        // consumed group re-inserts rather than re-triggering a decode —
        // reconstructed packets can never be emitted twice.
        self.rx.retain(|p| p.seqid < base || p.seqid >= end);
        out
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    const DATA: usize = 4;
    const PARITY: usize = 2;
    const SHARDS: usize = DATA + PARITY;

    fn wire(seqid: u32, flag: u16, payload: &[u8]) -> Vec<u8> {
        let mut p = Vec::with_capacity(FEC_HEADER_SIZE + 2 + payload.len());
        p.extend_from_slice(&seqid.to_le_bytes());
        p.extend_from_slice(&flag.to_le_bytes());
        p.extend_from_slice(&(payload.len() as u16 + 2).to_le_bytes());
        p.extend_from_slice(payload);
        p
    }

    /// Encode `payloads` through `FecEncoder`; returns (data wires, parity wires).
    fn encode_group(payloads: &[&[u8]]) -> (Vec<Vec<u8>>, Vec<Vec<u8>>) {
        let mut enc = FecEncoder::new(DATA, PARITY).unwrap();
        let mut data = Vec::new();
        let mut parity = Vec::new();
        for (i, pl) in payloads.iter().enumerate() {
            let mut p = wire(0, 0, pl);
            parity.extend(enc.encode(&mut p));
            data.push(p);
            let _ = i;
        }
        (data, parity)
    }

    #[test]
    fn reconstructs_missing_data_shard() {
        let payloads: Vec<Vec<u8>> = (0..DATA).map(|i| vec![i as u8 + 1; 20 + i * 7]).collect();
        let refs: Vec<&[u8]> = payloads.iter().map(|p| p.as_slice()).collect();
        let (data, parity) = encode_group(&refs);
        let mut dec = FecDecoder::new(DATA, PARITY).unwrap();
        let mut out = Vec::new();
        // drop data shard 1; feed 0,2,3 then parity.
        for (i, p) in data.iter().enumerate() {
            if i != 1 {
                out.extend(dec.input(p, 1000));
            }
        }
        assert!(out.is_empty());
        for p in &parity {
            out.extend(dec.input(p, 1000));
        }
        assert_eq!(out.len(), 1);
        // body = [len u16][payload]
        let len = u16::from_le_bytes([out[0][0], out[0][1]]) as usize;
        assert_eq!(len - 2, payloads[1].len());
        assert_eq!(&out[0][2..2 + payloads[1].len()], payloads[1].as_slice());
    }

    #[test]
    fn complete_group_is_consumed_no_decode() {
        let payloads: Vec<Vec<u8>> = (0..DATA).map(|i| vec![i as u8; 10]).collect();
        let refs: Vec<&[u8]> = payloads.iter().map(|p| p.as_slice()).collect();
        let (data, parity) = encode_group(&refs);
        let mut dec = FecDecoder::new(DATA, PARITY).unwrap();
        for p in &data {
            assert!(dec.input(p, 1000).is_empty());
        }
        // complete group was erased — a trailing parity must not resurrect it
        // into another decode attempt.
        assert!(dec.input(&parity[0], 1000).is_empty());
        assert!(dec.input(&parity[1], 1000).is_empty());
    }

    #[test]
    fn late_real_shard_never_double_emits() {
        let payloads: Vec<Vec<u8>> = (0..DATA).map(|i| vec![0xA0 + i as u8; 30]).collect();
        let refs: Vec<&[u8]> = payloads.iter().map(|p| p.as_slice()).collect();
        let (data, parity) = encode_group(&refs);
        let mut dec = FecDecoder::new(DATA, PARITY).unwrap();
        // drop shards 1 and 2; feed 0,3 + both parity → 2 recovered.
        let mut out = Vec::new();
        for i in [0usize, 3] {
            out.extend(dec.input(&data[i], 1000));
        }
        for p in &parity {
            out.extend(dec.input(p, 1000));
        }
        assert_eq!(out.len(), 2);
        // the real shard 1 arrives late — the group was erased, so it must
        // not be re-delivered nor re-trigger a decode.
        assert!(dec.input(&data[1], 2000).is_empty());
        assert!(dec.input(&data[2], 2000).is_empty());
    }

    #[test]
    fn expiry_sweep_gates_at_thirty_seconds() {
        let mut dec = FecDecoder::new(DATA, PARITY).unwrap();
        dec.input(&wire(0, FEC_TYPE_DATA, b"x"), 0);
        // 29s later: below the sweep gate, the shard still dedups.
        assert!(dec.input(&wire(1, FEC_TYPE_DATA, b"y"), 29_000).is_empty());
        let dup = wire(0, FEC_TYPE_DATA, b"x");
        assert!(dec.input(&dup, 29_500).is_empty());
        assert!(dec.rx.iter().any(|p| p.seqid == 0));
        // at ≥30s the sweep runs and drops entries older than 30s.
        dec.input(&wire(2, FEC_TYPE_DATA, b"z"), 31_000);
        assert!(!dec.rx.iter().any(|p| p.seqid == 0));
    }

    #[test]
    fn invalid_packets_are_dropped() {
        let mut dec = FecDecoder::new(DATA, PARITY).unwrap();
        // short header
        assert!(dec.input(&[0u8; 5], 0).is_empty());
        // bad flag
        assert!(dec.input(&wire(0, 0x00F3, b"x"), 0).is_empty());
        // seqid at/above paws is still accepted — MarkData never wraps, and
        // the binary's `FEC::Input` has no paws gate.
        let paws = (u32::MAX / SHARDS as u32 - 1) * SHARDS as u32;
        dec.input(&wire(paws, FEC_TYPE_DATA, b"x"), 0);
        assert!(dec.rx.iter().any(|p| p.seqid == paws));
    }
}
