//! KCP's forward error correction: the Reed-Solomon layer kcp-go wraps around the segments.
//!
//! mKCP can carry FEC, and when it does, every datagram is one FEC *packet* rather than a bare KCP
//! segment:
//!
//! ```text
//! | FEC SEQID(4B) | FEC TYPE(2B) | SIZE(2B) | PAYLOAD(SIZE) |
//!   typeData 0xf1                             the segment
//!   typeParity 0xf2                           Reed-Solomon parity of the codewords
//! ```
//!
//! A *shard set* is `dataShards` data packets followed by `parityShards` parity packets, seqids
//! consecutive across the whole set, and the codeword each parity byte covers is the region from
//! offset 6 to the longest packet in the set, zero padded - so a set's packets are all the same length.
//! Losing any `parityShards` of them is recoverable, which is the point: a lossy path retransmits less.
//!
//! Evidence, in the order the准则 asks for it:
//!
//! - the engine: `-[DLWKcpSession update:length:]` (the receive path) reads the flag at offset 4 and
//!   treats `0xf1` and `0xf2` as the two packet types, hands the payload to `FEC::Decode` /
//!   `FEC::Input(fecPacket&)`, and feeds each recovered packet back into KCP; its FEC is `FEC::New` +
//!   `ReedSolomon::New/Encode/Reconstruct` (see `ENGINE_FIRST.md` §3);
//! - the peer: `kcp-go/fec.go` is that same code (`fecHeaderSize 6`, `typeData 0xf1`, `typeParity
//!   0xf2`, `paws = 0xffffffff / shardSize * shardSize`, `ReedSolomon.New(dataShards, parityShards)`
//!   from `klauspost/reedsolomon`), and `scripts/mkcp-fec-peer` prints byte vectors from that same
//!   library - the KAT in this file is those bytes.
//!
//! **Not ported, deliberately**: kcp-go's auto-tune (`autoTune`/`shouldTune`, which adapts the shard
//! counts when a peer changes them). The engine has no such thing - its `FEC::Input` uses the counts
//! its configuration gave it - so a packet whose type does not match its slot is dropped rather than
//! used as evidence of a new ratio.
//!
//! The one field this leaves open: the engine's reader takes the segment as `SIZE - 2` bytes, while
//! kcp-go skips the field and takes the packet's own length. This writes SIZE as kcp-go does (the
//! payload's length) and reads as kcp-go does, because kcp-go is the peer that can be checked against;
//! the engine's own writer was not in the dumped corpus, so what *it* puts there is unverified.

/// The FEC header: sequence number (4) and packet type (2).
pub const HEADER: usize = 6;
/// The two-byte size field that follows the header, and where a KCP segment therefore starts.
pub const SIZE_FIELD: usize = 2;
pub const SEGMENT_OFFSET: usize = HEADER + SIZE_FIELD;

/// A data packet: its payload is a KCP segment.
pub const TYPE_DATA: u16 = 0xf1;
/// A parity packet: its payload is Reed-Solomon parity over the set's codewords.
pub const TYPE_PARITY: u16 = 0xf2;

/// The largest total `dataShards + parityShards` the field supports: GF(2^8) has 255 non-zero points,
/// and a codeword uses them as the row index of the Vandermonde matrix.
const MAX_SHARDS: usize = 256;

/// `GF(2^8)` with the primitive polynomial `x^8 + x^4 + x^3 + x^2 + 1` (`0x1d`, the one klauspost's
/// tables start with: `1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0x1d, ...`).
struct Field {
    exp: [u8; 256],
    log: [u8; 256],
}

impl Field {
    fn new() -> Field {
        let mut field = Field {
            exp: [0u8; 256],
            log: [0u8; 256],
        };
        let mut value: u16 = 1;
        for power in 0..255 {
            field.exp[power] = value as u8;
            field.log[value as usize] = power as u8;
            value <<= 1;
            if value & 0x100 != 0 {
                value ^= 0x11d;
            }
        }
        // `exp` is used modulo 255, so its 256th entry is the first one again.
        field.exp[255] = field.exp[0];
        field
    }

    fn mul(&self, a: u8, b: u8) -> u8 {
        if a == 0 || b == 0 {
            return 0;
        }
        let sum = self.log[a as usize] as usize + self.log[b as usize] as usize;
        self.exp[sum % 255]
    }

    fn div(&self, a: u8, b: u8) -> u8 {
        debug_assert!(
            b != 0,
            "a division by the zero element is not a field operation"
        );
        if a == 0 {
            return 0;
        }
        let difference =
            (self.log[a as usize] as i32 - self.log[b as usize] as i32).rem_euclid(255);
        self.exp[difference as usize]
    }

    /// `a` raised to `n`, which is how the Vandermonde matrix is built (`m[r][c] = galExp(r, c)`).
    fn pow(&self, a: u8, n: usize) -> u8 {
        if n == 0 {
            return 1;
        }
        if a == 0 {
            return 0;
        }
        let product = self.log[a as usize] as usize * n;
        self.exp[product % 255]
    }
}

/// The encoding matrix: `total` rows of `data` coefficients, made systematic so that the top square is
/// the identity - which is what makes the data shards come out unchanged and the parity whatever the
/// peer computes. klauspost's `buildMatrix`: a Vandermonde, multiplied by the inverse of its own top
/// square.
fn encoding_matrix(field: &Field, data: usize, total: usize) -> Result<Vec<Vec<u8>>, String> {
    let matrix: Vec<Vec<u8>> = (0..total)
        .map(|row| {
            (0..data)
                .map(|column| field.pow(row as u8, column))
                .collect()
        })
        .collect();
    let top: Vec<Vec<u8>> = matrix[..data].to_vec();
    let inverse = invert(field, &top)?;
    Ok(multiply(field, &matrix, &inverse, data))
}

/// `a × b`, both of them matrices of bytes over the field.
fn multiply(field: &Field, a: &[Vec<u8>], b: &[Vec<u8>], data: usize) -> Vec<Vec<u8>> {
    a.iter()
        .map(|row| {
            (0..data)
                .map(|column| {
                    let mut sum = 0u8;
                    for (k, coefficient) in row.iter().enumerate() {
                        sum ^= field.mul(*coefficient, b[k][column]);
                    }
                    sum
                })
                .collect()
        })
        .collect()
}

/// Gauss-Jordan over the field. `None` when the matrix is singular, which for these matrices means the
/// shards do not determine the codeword.
fn invert(field: &Field, matrix: &[Vec<u8>]) -> Result<Vec<Vec<u8>>, String> {
    let n = matrix.len();
    let mut work: Vec<Vec<u8>> = matrix.to_vec();
    let mut inverse: Vec<Vec<u8>> = (0..n)
        .map(|row| {
            (0..n)
                .map(|column| if row == column { 1 } else { 0 })
                .collect()
        })
        .collect();
    for column in 0..n {
        let pivot = (column..n)
            .find(|row| work[*row][column] != 0)
            .ok_or_else(|| "snell: a singular shard matrix".to_string())?;
        work.swap(column, pivot);
        inverse.swap(column, pivot);
        let divisor = work[column][column];
        for at in 0..n {
            work[column][at] = field.div(work[column][at], divisor);
            inverse[column][at] = field.div(inverse[column][at], divisor);
        }
        for row in 0..n {
            if row == column {
                continue;
            }
            let factor = work[row][column];
            if factor == 0 {
                continue;
            }
            for at in 0..n {
                work[row][at] ^= field.mul(factor, work[column][at]);
                inverse[row][at] ^= field.mul(factor, inverse[column][at]);
            }
        }
    }
    Ok(inverse)
}

/// The sending half: it seals segments into data packets and, once a set is full, into parity packets.
pub struct Encoder {
    field: Field,
    data: usize,
    parity: usize,
    sequence: u32,
    /// The packets of the set being collected, and the longest of them.
    set: Vec<Vec<u8>>,
    longest: usize,
    /// When the last data packet was sealed, in milliseconds, which is what the peer gates parity on.
    latest: Option<u64>,
}

impl Encoder {
    pub fn new(data: usize, parity: usize) -> Result<Encoder, String> {
        if data == 0 || parity == 0 || data + parity > MAX_SHARDS {
            return Err(format!(
                "snell: FEC needs a positive data and parity count totalling {MAX_SHARDS} or less, not \
                 {data}+{parity}"
            ));
        }
        Ok(Encoder {
            field: Field::new(),
            data,
            parity,
            sequence: 0,
            set: Vec::with_capacity(data),
            longest: 0,
            latest: None,
        })
    }

    /// `paws`: the highest sequence number this side may use before it wraps, which is the last whole
    /// set boundary in the sequence space - kcp-go's own guard.
    fn paws(&self) -> u32 {
        (u32::MAX / (self.data + self.parity) as u32) * (self.data + self.parity) as u32
    }

    /// Seal one KCP segment: the data packet always, and the parity packets when this segment completes
    /// a set.
    ///
    /// `now` and `rto` are the peer's continuity gate: kcp-go generates no parity for a set whose
    /// packets arrived more than one retransmission timeout apart (a burst that has stopped is not
    /// worth protecting), and still advances the sequence numbers so the receiver sees the gap. That is
    /// exactly what happens here, `rto` in milliseconds.
    pub fn seal(&mut self, segment: &[u8], now: u64, rto: u64) -> Vec<Vec<u8>> {
        let mut packet = vec![0u8; SEGMENT_OFFSET + segment.len()];
        self.seal_header(&mut packet, TYPE_DATA);
        packet[HEADER..SEGMENT_OFFSET].copy_from_slice(&(segment.len() as u16).to_le_bytes());
        packet[SEGMENT_OFFSET..].copy_from_slice(segment);
        if packet.len() > self.longest {
            self.longest = packet.len();
        }
        let sealed = packet.clone();
        self.set.push(packet);

        let mut out = vec![sealed];
        if self.set.len() == self.data {
            let continuous = self
                .latest
                .is_some_and(|latest| now.saturating_sub(latest) < rto);
            if continuous {
                out.extend(self.parity_packets());
            } else {
                // The set is dropped without parity, and the sequence numbers move on regardless so
                // that the receiver can see what it missed.
                self.sequence = (self.sequence + self.parity as u32) % self.paws();
            }
            self.set.clear();
            self.longest = 0;
        }
        self.latest = Some(now);
        out
    }

    /// The parity packets for a full set: the codewords are the set's packets from the header's end to
    /// the longest packet, zero padded, and the parity is the encoding matrix's rows for the parity
    /// slots applied to them.
    fn parity_packets(&mut self) -> Vec<Vec<u8>> {
        let width = self.longest - HEADER;
        let mut shards: Vec<Vec<u8>> = self
            .set
            .iter()
            .map(|packet| {
                let mut shard = vec![0u8; width];
                let body = &packet[HEADER..];
                shard[..body.len()].copy_from_slice(body);
                shard
            })
            .collect();
        shards.resize(self.data + self.parity, vec![0u8; width]);
        let matrix = encoding_matrix(&self.field, self.data, self.data + self.parity)
            .expect("the shard counts were checked when this encoder was made");
        let mut out = Vec::with_capacity(self.parity);
        for coefficients in matrix[self.data..self.data + self.parity].iter() {
            let mut packet = vec![0u8; self.longest];
            self.seal_header(&mut packet, TYPE_PARITY);
            for (at, byte) in packet[HEADER..].iter_mut().enumerate() {
                let mut sum = 0u8;
                for (shard, coefficient) in shards[..self.data].iter().zip(coefficients) {
                    sum ^= self.field.mul(*coefficient, shard[at]);
                }
                *byte = sum;
            }
            out.push(packet);
        }
        out
    }

    fn seal_header(&mut self, packet: &mut [u8], kind: u16) {
        packet[..4].copy_from_slice(&self.sequence.to_le_bytes());
        packet[4..HEADER].copy_from_slice(&kind.to_le_bytes());
        self.sequence = (self.sequence + 1) % self.paws();
    }
}

/// The receiving half. It collects a set's packets by sequence number and rebuilds what is missing as
/// soon as it has `dataShards` of them.
pub struct Decoder {
    field: Field,
    data: usize,
    parity: usize,
    /// Sets that are still collecting, keyed by `seqid / shardSize` - the engine's `shardSet` map.
    sets: std::collections::BTreeMap<u32, Vec<Vec<u8>>>,
}

impl Decoder {
    pub fn new(data: usize, parity: usize) -> Result<Decoder, String> {
        if data == 0 || parity == 0 || data + parity > MAX_SHARDS {
            return Err(format!(
                "snell: FEC needs a positive data and parity count totalling {MAX_SHARDS} or less, not \
                 {data}+{parity}"
            ));
        }
        Ok(Decoder {
            field: Field::new(),
            data,
            parity,
            sets: std::collections::BTreeMap::new(),
        })
    }

    /// One datagram in. `Some` when it completed a set and something had to be rebuilt, holding the
    /// recovered *codewords* (the region from offset 6 on) in slot order.
    ///
    /// The caller still has the datagram itself: a data packet's segment goes to KCP whether or not
    /// anything was recovered here, which is the split the engine and kcp-go both use.
    pub fn input(&mut self, datagram: &[u8]) -> Option<Vec<Vec<u8>>> {
        if datagram.len() < HEADER {
            return None;
        }
        let sequence = u32::from_le_bytes(datagram[..4].try_into().expect("four bytes"));
        let kind = u16::from_le_bytes(datagram[4..HEADER].try_into().expect("two bytes"));
        if kind != TYPE_DATA && kind != TYPE_PARITY {
            return None;
        }
        let paws = (u32::MAX / (self.data + self.parity) as u32) * (self.data + self.parity) as u32;
        if sequence >= paws {
            return None;
        }
        let shard_size = (self.data + self.parity) as u32;
        let slot = sequence % shard_size;
        // A packet whose type does not match its slot is not from this set: the engine drops it too
        // (it has no auto-tune, which is why this does not either).
        let expected = if slot < self.data as u32 {
            TYPE_DATA
        } else {
            TYPE_PARITY
        };
        if kind != expected {
            return None;
        }
        let set = self.sets.entry(sequence / shard_size).or_default();
        if set.iter().any(|packet| {
            u32::from_le_bytes(packet[..4].try_into().expect("four bytes")) == sequence
        }) {
            return None;
        }
        set.push(datagram.to_vec());
        if set.len() < self.data {
            // Keep the newest few sets and drop the rest: an old set that never completed cannot be
            // completed later, and holding it only costs memory.
            while self.sets.len() > 3 {
                let oldest = *self.sets.keys().next().expect("more than three sets");
                self.sets.remove(&oldest);
            }
            return None;
        }
        let set = self
            .sets
            .remove(&(sequence / shard_size))
            .expect("just filled");
        self.rebuild(set, shard_size)
    }

    /// Put a completed set back together: slot each packet by `seqid % shardSize`, pad the codewords to
    /// the longest, and solve for the data shards that are missing. `None` when nothing was missing.
    fn rebuild(&self, set: Vec<Vec<u8>>, shard_size: u32) -> Option<Vec<Vec<u8>>> {
        let mut slots: Vec<Option<Vec<u8>>> = vec![None; shard_size as usize];
        let mut longest = 0;
        for packet in &set {
            let sequence = u32::from_le_bytes(packet[..4].try_into().expect("four bytes"));
            let body = &packet[HEADER..];
            if body.len() > longest {
                longest = body.len();
            }
            slots[(sequence % shard_size) as usize] = Some(body.to_vec());
        }
        if slots[..self.data].iter().all(|slot| slot.is_some()) {
            return None;
        }
        for body in slots.iter_mut().flatten() {
            body.resize(longest, 0);
        }
        // The peer's reconstruction, row for row: the first `dataShards` shards that *arrived* make a
        // square matrix out of their rows of the encoding matrix, that square is inverted, and a row of
        // the inverse is the combination of arrivals that regenerates one missing shard. (Solving a
        // sub-block instead is what goes singular: a row of the encoding matrix restricted to the wrong
        // single column can be zero.)
        let arrived: Vec<usize> = (0..shard_size as usize)
            .filter(|slot| slots[*slot].is_some())
            .collect();
        let matrix = encoding_matrix(&self.field, self.data, shard_size as usize)
            .expect("the shard counts were checked when this decoder was made");
        let square: Vec<Vec<u8>> = arrived
            .iter()
            .take(self.data)
            .map(|slot| matrix[*slot].clone())
            .collect();
        if square.len() < self.data {
            return None;
        }
        let decode = invert(&self.field, &square).ok()?;
        let shards: Vec<&Vec<u8>> = arrived
            .iter()
            .take(self.data)
            .map(|slot| slots[*slot].as_ref().expect("arrived"))
            .collect();
        let mut recovered: Vec<(usize, Vec<u8>)> = Vec::new();
        for slot in (0..self.data).filter(|slot| slots[*slot].is_none()) {
            let mut shard = vec![0u8; longest];
            for (at, byte) in shard.iter_mut().enumerate() {
                let mut sum = 0u8;
                for (k, arrived_shard) in shards.iter().enumerate() {
                    sum ^= self.field.mul(decode[slot][k], arrived_shard[at]);
                }
                *byte = sum;
            }
            recovered.push((slot, shard));
        }
        recovered.sort_by_key(|(slot, _)| *slot);
        Some(recovered.into_iter().map(|(_, shard)| shard).collect())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn unhex(text: &str) -> Vec<u8> {
        (0..text.len() / 2)
            .map(|i| u8::from_str_radix(&text[i * 2..i * 2 + 2], 16).expect("hex"))
            .collect()
    }

    fn hex(bytes: &[u8]) -> String {
        bytes.iter().map(|b| format!("{b:02x}")).collect()
    }

    /// The whole encoder, against bytes the peer's own library produced: four data packets (one of them
    /// empty, and one longer than the rest) and the two parity packets that complete the set.
    /// `scripts/mkcp-fec-peer` prints exactly these lines.
    #[test]
    fn the_packets_are_the_bytes_the_peers_library_produces() {
        let mut encoder = Encoder::new(4, 2).expect("4+2 shards");
        let payloads: [&[u8]; 4] = [
            b"first segment",
            b"second",
            b"",
            b"a fourth segment, longer than the others",
        ];
        let mut packets: Vec<Vec<u8>> = Vec::new();
        for payload in payloads {
            packets.extend(encoder.seal(payload, 0, 1000));
        }
        assert_eq!(packets.len(), 6, "four data packets and two parity");

        let expected = [
            "00000000f1000d006669727374207365676d656e74",
            "01000000f10006007365636f6e64",
            "02000000f1000000",
            "03000000f10028006120666f75727468207365676d656e742c206c6f6e676572207468616e20746865206f7468657273",
            "04000000f200fd00592829169e6597cd32d429f43f970bde4aba231f0bbf97a6bade73c70bbade7397ba1fde7397a6b2",
            "05000000f2003c0069cc173dfb95f686dafd4cac1dd472fba27a566072f0d4977afb1e9c727afb1ed47a60fb1ed49785",
        ];
        for (packet, want) in packets.iter().zip(expected) {
            assert_eq!(hex(packet), want, "packet {}", want);
        }
        // The data packets go out at their own length: the zero padding is only what the parity's
        // codeword covers, and the peer does not put it on the wire either.
        assert!(packets[..4]
            .iter()
            .all(|packet| packet.len() <= packets[3].len()));
        // Every parity packet is the longest data packet's length, which is what its codeword needs.
        assert!(
            packets[4..]
                .iter()
                .all(|packet| packet.len() == packets[3].len()),
            "parity packets are padded to the longest codeword"
        );
    }

    /// A set that has stopped is not protected: kcp-go generates no parity when the data packets are
    /// more than an RTO apart, and still moves the sequence numbers on.
    #[test]
    fn a_set_whose_packets_are_not_continuous_carries_no_parity() {
        let mut encoder = Encoder::new(2, 1).expect("2+1 shards");
        let mut packets = Vec::new();
        for at in 0..2u64 {
            // Ten seconds apart, against a one second retransmission timeout.
            packets.extend(encoder.seal(b"segment", at * 10_000, 1_000));
        }
        assert_eq!(packets.len(), 2, "no parity packet");
        let next = encoder.seal(b"segment", 20_000, 1_000);
        assert_eq!(
            u32::from_le_bytes(next[0][..4].try_into().expect("four bytes")),
            3,
            "the skipped parity still moves the sequence on"
        );
    }

    /// One lost packet, recovered - and the codeword it comes back as is the one the peer's library
    /// rebuilds (`recovered1` in `scripts/mkcp-fec-peer`).
    #[test]
    fn a_lost_packet_comes_back_out_of_the_parity() {
        let mut encoder = Encoder::new(4, 2).expect("4+2 shards");
        let payloads: [&[u8]; 4] = [
            b"first segment",
            b"second",
            b"",
            b"a fourth segment, longer than the others",
        ];
        let mut packets = Vec::new();
        for payload in payloads {
            packets.extend(encoder.seal(payload, 0, 1000));
        }
        let mut decoder = Decoder::new(4, 2).expect("4+2 shards");
        // Data packet 1 and parity packet 0 are the ones that never arrive.
        let mut recovered = None;
        for (at, packet) in packets.iter().enumerate() {
            if at == 1 || at == 4 {
                continue;
            }
            recovered = decoder.input(packet).or(recovered);
        }
        let recovered = recovered.expect("two erasures out of four shards is recoverable");
        assert_eq!(recovered.len(), 1, "exactly the one data shard was rebuilt");
        let want = unhex(
            "06007365636f6e6400000000000000000000000000000000000000000000000000000000000000000000",
        );
        assert_eq!(recovered[0], want, "and it is the peer's own bytes");
    }

    /// Not enough to work with: fewer than `dataShards` packets rebuild nothing, and a duplicate is not
    /// a second packet.
    #[test]
    fn fewer_shards_than_the_set_needs_rebuild_nothing() {
        let mut encoder = Encoder::new(3, 1).expect("3+1 shards");
        let mut packets = Vec::new();
        for at in 0..3u8 {
            packets.extend(encoder.seal(&[at], 0, 1000));
        }
        let mut decoder = Decoder::new(3, 1).expect("3+1 shards");
        assert!(
            decoder.input(&packets[1]).is_none(),
            "one packet is not enough"
        );
        assert!(
            decoder.input(&packets[1]).is_none(),
            "and a duplicate is not a second one"
        );
        let done = decoder.input(&packets[2]);
        assert!(
            done.is_none(),
            "three packets of a set whose data all arrived need no recovery"
        );
    }

    /// A packet whose type does not belong in its slot is refused rather than counted: the engine has
    /// no auto-tune, so a mismatched type is a bad packet and not a changed ratio.
    #[test]
    fn a_packet_in_the_wrong_slot_for_its_type_is_refused() {
        let mut decoder = Decoder::new(2, 1).expect("2+1 shards");
        // Slot 2 of a 2+1 set is a parity slot, so a data packet there is not this set's.
        let mut wrong = vec![0u8; SEGMENT_OFFSET];
        wrong[..4].copy_from_slice(&2u32.to_le_bytes());
        wrong[4..HEADER].copy_from_slice(&TYPE_DATA.to_le_bytes());
        assert!(decoder.input(&wrong).is_none());
        // And a parity packet in slot 0 is refused the same way.
        let mut also_wrong = vec![0u8; SEGMENT_OFFSET];
        also_wrong[4..HEADER].copy_from_slice(&TYPE_PARITY.to_le_bytes());
        assert!(decoder.input(&also_wrong).is_none());
    }
}
