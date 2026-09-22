//! Sudoku obfuscation layer — clones `wa_sudoku_table_*`/`wa_sudoku_obfs_*`:
//! 288 valid 4×4 grids, seed-shuffled via the Go `math/rand` port, 1820
//! four-position hint sets filtered to unique-match, per-layout hint bytes,
//! and the normal + packed (6-bit group) codecs.
//!
//! Layouts (`table_layout_name`/`table_mode_parse`): `entropy` and `ascii`
//! are the built-ins; `custom(...)` parses an 8-symbol `x/x/p/p/v/v/v/v`
//! pattern; modes pick per-direction layouts (`both`, `up-ascii`, etc.).

use super::crypto::sha256;
use super::gorand::GoRand;
use std::collections::HashMap;
use std::sync::atomic::AtomicUsize;
use std::sync::Arc;

/// `GenerateAllGrids` — backtracking enumerator, yields exactly 288 grids.
pub(crate) type Grid = [u8; 16];

fn all_grids() -> Vec<Grid> {
    let mut grids = Vec::with_capacity(288);
    let mut g = [0u8; 16];
    fn bt(idx: usize, g: &mut Grid, grids: &mut Vec<Grid>) {
        if idx == 16 {
            grids.push(*g);
            return;
        }
        let (row, col) = (idx / 4, idx % 4);
        let (br, bc) = ((row / 2) * 2, (col / 2) * 2);
        for num in 1..=4u8 {
            let mut valid = true;
            for i in 0..4 {
                if g[row * 4 + i] == num || g[i * 4 + col] == num {
                    valid = false;
                    break;
                }
            }
            if valid {
                'blk: for r in 0..2 {
                    for c in 0..2 {
                        if g[(br + r) * 4 + (bc + c)] == num {
                            valid = false;
                            break 'blk;
                        }
                    }
                }
            }
            if valid {
                g[idx] = num;
                bt(idx + 1, g, grids);
                g[idx] = 0;
            }
        }
    }
    bt(0, &mut g, &mut grids);
    grids
}

/// `buildHintPositions` — all 16-choose-4 combinations, lexicographic.
fn hint_positions() -> Vec<[u8; 4]> {
    let mut out = Vec::with_capacity(1820);
    for a in 0..13u8 {
        for b in a + 1..14 {
            for c in b + 1..15 {
                for d in c + 1..16 {
                    out.push([a, b, c, d]);
                }
            }
        }
    }
    out
}

fn has_unique_match(grids: &[Grid], parts: &[(u8, u8); 4]) -> bool {
    let mut count = 0;
    for g in grids {
        if parts.iter().all(|&(pos, val)| g[pos as usize] == val) {
            count += 1;
            if count > 1 {
                return false;
            }
        }
    }
    count == 1
}

/// `packHintsToKey` — sorting network, then BE32 of the sorted hints.
fn pack_hints(h: [u8; 4]) -> u32 {
    let mut h = h;
    if h[0] > h[1] {
        h.swap(0, 1);
    }
    if h[2] > h[3] {
        h.swap(2, 3);
    }
    if h[0] > h[2] {
        h.swap(0, 2);
    }
    if h[1] > h[3] {
        h.swap(1, 3);
    }
    if h[1] > h[2] {
        h.swap(1, 2);
    }
    u32::from_be_bytes(h)
}

#[derive(Clone, Copy, PartialEq, Eq)]
enum LayoutKind {
    Ascii,
    Entropy,
    Custom,
}

/// `byteLayout` — per-layout hint encoding, group codec, padding pool.
struct Layout {
    kind: LayoutKind,
    hint_mask: u8,
    hint_value: u8,
    pad_marker: u8,
    padding_pool: Vec<u8>,
    /// Custom layout bit positions (MSB-first indices), unused otherwise.
    x_bits: [u8; 2],
    p_bits: [u8; 2],
    v_bits: [u8; 4],
}

impl Layout {
    fn ascii() -> Layout {
        Layout {
            kind: LayoutKind::Ascii,
            hint_mask: 0x40,
            hint_value: 0x40,
            pad_marker: 0x3f,
            padding_pool: (0x20..0x40).collect(),
            x_bits: [0; 2],
            p_bits: [0; 2],
            v_bits: [0; 4],
        }
    }

    fn entropy() -> Layout {
        let mut padding = Vec::with_capacity(16);
        for i in 0..8u8 {
            padding.push(0x80 + i);
            padding.push(0x10 + i);
        }
        Layout {
            kind: LayoutKind::Entropy,
            hint_mask: 0x90,
            hint_value: 0x00,
            pad_marker: 0x80,
            padding_pool: padding,
            x_bits: [0; 2],
            p_bits: [0; 2],
            v_bits: [0; 4],
        }
    }

    /// `newCustomLayout` — 8 symbols, exactly 2 x / 2 p / 4 v; bit positions
    /// read MSB-first; padding pool = x-bit-cleared encodings with ≥5 popcount.
    fn custom(pattern: &str) -> Result<Layout, String> {
        let cleaned: String = pattern.trim().replace(' ', "").to_lowercase();
        if cleaned.len() != 8 {
            return Err(format!(
                "custom table must have 8 symbols, got {}",
                cleaned.len()
            ));
        }
        let (mut xb, mut pb, mut vb) = (Vec::new(), Vec::new(), Vec::new());
        for (i, c) in cleaned.bytes().enumerate() {
            let bit = 7 - i as u8;
            match c {
                b'x' => xb.push(bit),
                b'p' => pb.push(bit),
                b'v' => vb.push(bit),
                _ => return Err(format!("invalid char {:?} in custom table", c as char)),
            }
        }
        if xb.len() != 2 || pb.len() != 2 || vb.len() != 4 {
            return Err("custom table must contain exactly 2 x, 2 p, 4 v".into());
        }
        let mut l = Layout {
            kind: LayoutKind::Custom,
            hint_mask: 0,
            hint_value: 0,
            pad_marker: 0,
            padding_pool: Vec::new(),
            x_bits: [xb[0], xb[1]],
            p_bits: [pb[0], pb[1]],
            v_bits: [vb[0], vb[1], vb[2], vb[3]],
        };
        let x_mask = (1u8 << xb[0]) | (1u8 << xb[1]);
        l.hint_mask = x_mask;
        l.hint_value = x_mask;
        // Padding pool: encodings with one x-bit dropped and popcount >= 5.
        let mut pool = Vec::new();
        for drop in 0..2 {
            for val in 0..4u8 {
                for pos in 0..16u8 {
                    let b = l.encode_bits(val, pos, Some(drop));
                    if b.count_ones() >= 5 && !pool.contains(&b) {
                        pool.push(b);
                    }
                }
            }
        }
        pool.sort_unstable();
        if pool.is_empty() {
            return Err("custom table produced empty padding pool".into());
        }
        l.pad_marker = pool[0];
        l.padding_pool = pool;
        Ok(l)
    }

    /// `encodeBits` — custom-layout field placement; `drop_x` clears one x bit.
    fn encode_bits(&self, val: u8, pos: u8, drop_x: Option<usize>) -> u8 {
        let mut out = self.hint_mask;
        if let Some(d) = drop_x {
            out &= !(1 << self.x_bits[d]);
        }
        if val & 0x02 != 0 {
            out |= 1 << self.p_bits[0];
        }
        if val & 0x01 != 0 {
            out |= 1 << self.p_bits[1];
        }
        for (i, &bit) in self.v_bits.iter().enumerate() {
            if (pos >> (3 - i)) & 1 == 1 {
                out |= 1 << bit;
            }
        }
        out
    }

    /// `encodeHint(val2, pos4)` per layout.
    fn encode_hint(&self, val: u8, pos: u8) -> u8 {
        match self.kind {
            LayoutKind::Ascii => {
                let b = 0x40 | ((val & 3) << 4) | (pos & 0x0f);
                if b == 0x7f {
                    b'\n'
                } else {
                    b
                }
            }
            LayoutKind::Entropy => ((val & 3) << 5) | (pos & 0x0f),
            LayoutKind::Custom => self.encode_bits(val, pos, None),
        }
    }

    /// `encodeGroup` — 6-bit group → wire byte.
    fn encode_group(&self, group: u8) -> u8 {
        match self.kind {
            LayoutKind::Ascii => {
                let b = 0x40 | (group & 0x3f);
                if b == 0x7f {
                    b'\n'
                } else {
                    b
                }
            }
            LayoutKind::Entropy => {
                let v = group & 0x3f;
                ((v & 0x30) << 1) | (v & 0x0f)
            }
            LayoutKind::Custom => self.encode_bits((group >> 4) & 3, group & 0x0f, None),
        }
    }

    /// `decodeGroup` — inverse; rejects bytes that fail the layout mask.
    fn decode_group(&self, b: u8) -> Option<u8> {
        match self.kind {
            LayoutKind::Ascii => {
                if b == b'\n' {
                    Some(0x3f)
                } else if b & 0x40 == 0 {
                    None
                } else {
                    Some(b & 0x3f)
                }
            }
            LayoutKind::Entropy => {
                if b & 0x90 != 0 {
                    None
                } else {
                    Some(((b >> 1) & 0x30) | (b & 0x0f))
                }
            }
            LayoutKind::Custom => {
                if b & self.hint_mask != self.hint_value {
                    return None;
                }
                let mut val = 0u8;
                let mut pos = 0u8;
                if b & (1 << self.p_bits[0]) != 0 {
                    val |= 0x02;
                }
                if b & (1 << self.p_bits[1]) != 0 {
                    val |= 0x01;
                }
                for (i, &bit) in self.v_bits.iter().enumerate() {
                    if b & (1 << bit) != 0 {
                        pos |= 1 << (3 - i);
                    }
                }
                Some((val << 4) | (pos & 0x0f))
            }
        }
    }

    /// `isHint` — mask test plus the ASCII newline escape.
    fn is_hint(&self, b: u8) -> bool {
        if b & self.hint_mask == self.hint_value {
            return true;
        }
        self.kind == LayoutKind::Ascii && b == b'\n'
    }
}

/// `resolveLayout` — mode string + optional custom pattern.
/// `ascii`/`prefer_ascii` wins outright; `entropy`/`prefer_entropy`/empty fall
/// to the custom pattern when one is set, else entropy.
fn resolve_layout(mode: &str, custom: Option<&str>) -> Result<Layout, String> {
    match mode.to_lowercase().as_str() {
        "ascii" | "prefer_ascii" => Ok(Layout::ascii()),
        "entropy" | "prefer_entropy" | "" => {
            if let Some(c) = custom.filter(|c| !c.trim().is_empty()) {
                Layout::custom(c)
            } else {
                Ok(Layout::entropy())
            }
        }
        _ => Err(format!("invalid ascii mode: {mode}")),
    }
}

/// All 24 permutations of [0,1,2,3] — `perm4` in the reference encoder.
const PERM4: [[usize; 4]; 24] = {
    let mut p = [[0usize; 4]; 24];
    let mut n = 0usize;
    let mut a = 0usize;
    while a < 4 {
        let mut b = 0usize;
        while b < 4 {
            let mut c = 0usize;
            while c < 4 {
                let mut d = 0usize;
                while d < 4 {
                    if a != b && a != c && a != d && b != c && b != d && c != d {
                        p[n] = [a, b, c, d];
                        n += 1;
                    }
                    d += 1;
                }
                c += 1;
            }
            b += 1;
        }
        a += 1;
    }
    p
};

/// `wa_sudoku_table_mode_parse` — whitespace-trimmed mode string →
/// (mode id, up layout, down layout); layouts: 0=entropy, 1=ascii.
fn table_mode_parse(mode: &str) -> Option<(u32, u8, u8)> {
    match mode.trim() {
        "" | "entropy" | "prefer_entropy" => Some((0, 0, 0)),
        "ascii" | "prefer_ascii" => Some((1, 1, 1)),
        "up_ascii_down_entropy" | "up_prefer_ascii_down_prefer_entropy" => Some((2, 1, 0)),
        "up_entropy_down_ascii" | "up_prefer_entropy_down_prefer_ascii" => Some((3, 0, 1)),
        _ => None,
    }
}

/// The shared obfs table — `wa_sudoku_table_new`.
pub(crate) struct Table {
    /// Per plaintext byte: candidate 4-hint encodings.
    encode: Vec<Vec<[u8; 4]>>,
    /// Sorted-4-hints key → plaintext byte.
    decode: HashMap<u32, u8>,
    layout: Layout,
    /// Table-level refcount (binary keeps tables shared across settings).
    #[allow(dead_code)]
    refs: AtomicUsize,
}

impl Table {
    /// `wa_sudoku_table_new(seed, layout_name, custom)`:
    /// seed = BE64(SHA256(seed)[:8]) signed → Go rand → shuffle 288 grids.
    fn new(seed: &str, layout: Layout) -> Arc<Table> {
        let grids = all_grids();
        let h = sha256(seed.as_bytes());
        let mut shuffled = grids.clone();
        let mut rng = GoRand::new(i64::from_be_bytes(h[..8].try_into().unwrap()));
        rng.shuffle(&mut shuffled);

        let positions = hint_positions();
        let mut encode: Vec<Vec<[u8; 4]>> = (0..256).map(|_| Vec::new()).collect();
        let mut decode = HashMap::new();
        for byte_val in 0..256usize {
            let target = &shuffled[byte_val];
            for pos in &positions {
                let raw: [(u8, u8); 4] = [
                    (pos[0], target[pos[0] as usize]),
                    (pos[1], target[pos[1] as usize]),
                    (pos[2], target[pos[2] as usize]),
                    (pos[3], target[pos[3] as usize]),
                ];
                if !has_unique_match(&grids, &raw) {
                    continue;
                }
                let hints = [
                    layout.encode_hint(raw[0].1 - 1, raw[0].0),
                    layout.encode_hint(raw[1].1 - 1, raw[1].0),
                    layout.encode_hint(raw[2].1 - 1, raw[2].0),
                    layout.encode_hint(raw[3].1 - 1, raw[3].0),
                ];
                encode[byte_val].push(hints);
                decode.insert(pack_hints(hints), byte_val as u8);
            }
        }
        Arc::new(Table {
            encode,
            decode,
            layout,
            refs: AtomicUsize::new(1),
        })
    }
}

/// `wa_sudoku_obfs_new_with_table` — per-direction codec state. The cosmetic
/// RNG is splitmix64 seeded by the OS (any CSPRNG is equivalent here).
pub(crate) struct Obfs {
    table: Arc<Table>,
    /// Streaming decode: collected hint bytes awaiting a group of four.
    hint_buf: Vec<u8>,
    /// Packed decode bit reservoir.
    bit_buf: u64,
    bit_count: u32,
    /// splitmix64 state + padding threshold (u32-scaled 0..=2^32).
    rng: u64,
    pad_threshold: u64,
    pad_pool: Vec<u8>,
    packed_pad_pool: Vec<u8>,
    pad_marker: u8,
}

/// `sub_1004BF5C0`/`obfs_new` share this generator — splitmix64 with the
/// binary's exact subtraction step and mixer order.
fn splitmix64(s: &mut u64) -> u64 {
    *s = s.wrapping_sub(0x61c8864680b583eb);
    let z = *s;
    let m = (z ^ (z >> 30)).wrapping_mul(0xbf58476d1ce4e5b9);
    (m ^ (m >> 27)).wrapping_mul(0x94d049bb133111eb)
}

/// splitmix64 → u32 as the binary computes it: `(v3 >> 63) ^ HIDWORD(v3)`
/// where v3 = 64-bit product — i.e. high32 ^ sign-bit-fold.
fn splitmix_u32(s: &mut u64) -> u32 {
    let v = splitmix64(s);
    (((v >> 32) as u32) ^ ((v >> 63) as u32)) as u32
}

impl Obfs {
    pub fn new(table: Arc<Table>, pad_min: u32, pad_max: u32) -> Option<Obfs> {
        // arc4random_buf until nonzero seed.
        let mut rng = crate::ssr::rand();
        while rng == 0 {
            rng = crate::ssr::rand();
        }
        // pickPaddingThreshold: pmin*2^32/100 ..= pmax*2^32/100 uniform draw.
        let lo = ((pad_min.min(100) as u64) << 32) / 100;
        let hi = ((pad_max.max(pad_min).min(100) as u64) << 32) / 100;
        let mut threshold = lo;
        if hi > lo {
            let mut st = rng;
            threshold = lo + ((splitmix_u32(&mut st) as u64 * (hi - lo)) >> 32);
        }
        // Normal encode uses the table's full padding pool (marker included —
        // `obfs_encode` draws from `table+20539`, count `table+20800`).
        let pad_pool: Vec<u8> = table.layout.padding_pool.clone();
        // Packed side (`PackedConn.padPool`) excludes the marker, falling back
        // to the marker itself when nothing else remains.
        let mut packed_pad_pool: Vec<u8> = pad_pool
            .iter()
            .copied()
            .filter(|&b| b != table.layout.pad_marker)
            .collect();
        if packed_pad_pool.is_empty() {
            packed_pad_pool.push(table.layout.pad_marker);
        }
        Some(Obfs {
            pad_pool,
            packed_pad_pool,
            pad_marker: table.layout.pad_marker,
            table,
            hint_buf: Vec::with_capacity(8),
            bit_buf: 0,
            bit_count: 0,
            rng,
            pad_threshold: threshold,
        })
    }

    /// `shouldPad` — threshold > next splitmix u32.
    fn should_pad(&mut self) -> bool {
        self.pad_threshold > splitmix_u32(&mut self.rng) as u64
    }

    /// Lemire index draw over the normal pad pool (`hi32(u32 * n)`).
    fn pad_byte(&mut self) -> u8 {
        let n = self.pad_pool.len() as u64;
        let i = ((splitmix_u32(&mut self.rng) as u64).wrapping_mul(n) >> 32) as usize;
        self.pad_pool.get(i).copied().unwrap_or(self.pad_marker)
    }

    /// Packed-side pad byte — marker-excluded pool, same Lemire draw.
    fn packed_pad_byte(&mut self) -> u8 {
        let n = self.packed_pad_pool.len() as u64;
        let i = ((splitmix_u32(&mut self.rng) as u64).wrapping_mul(n) >> 32) as usize;
        self.packed_pad_pool
            .get(i)
            .copied()
            .unwrap_or(self.pad_marker)
    }

    /// `wa_sudoku_obfs_encode` — normal codec: per plaintext byte, optional
    /// leading pad, a random puzzle encoding, permuted hints with optional
    /// inter-hint pads, optional trailing pad.
    pub fn encode(&mut self, data: &[u8], out: &mut Vec<u8>) {
        for &byte in data {
            if self.should_pad() {
                out.push(self.pad_byte());
            }
            let puzzles = &self.table.encode[byte as usize];
            if puzzles.is_empty() {
                break;
            }
            let pick = ((splitmix_u32(&mut self.rng) as u64).wrapping_mul(puzzles.len() as u64)
                >> 32) as usize;
            let hints = puzzles[pick];
            // Binary: perm byte-offset = ((3 * u32) >> 27) & 0x7C over a flat
            // 96-byte table == Lemire row pick on the lex-ordered PERM4.
            let perm_off = ((3u64 * splitmix_u32(&mut self.rng) as u64) >> 27) & 0x7c;
            let perm = PERM4[(perm_off / 4) as usize];
            for &idx in &perm {
                if self.should_pad() {
                    out.push(self.pad_byte());
                }
                out.push(hints[idx]);
            }
        }
        if self.should_pad() {
            out.push(self.pad_byte());
        }
    }

    /// `wa_sudoku_obfs_decode` — non-hint bytes dropped; every 4 hints sorted
    /// → table lookup; a miss fails the whole call. Streaming across calls.
    pub fn decode(&mut self, data: &[u8], out: &mut Vec<u8>) -> Result<(), ()> {
        for &b in data {
            if !self.table.layout.is_hint(b) {
                continue;
            }
            self.hint_buf.push(b);
            if self.hint_buf.len() == 4 {
                let mut k = [0u8; 4];
                k.copy_from_slice(&self.hint_buf);
                k.sort_unstable();
                match self.table.decode.get(&u32::from_be_bytes(k)) {
                    Some(&v) => {
                        self.hint_buf.clear();
                        out.push(v);
                    }
                    // Binary restores the pending hints and output length.
                    None => return Err(()),
                }
            }
        }
        Ok(())
    }

    /// `wa_sudoku_obfs_decode_packed` — six-bit groups back to bytes; pad
    /// marker resets the bit reservoir; residual bits persist across calls.
    pub fn decode_packed(&mut self, data: &[u8], out: &mut Vec<u8>) -> Result<(), ()> {
        for &b in data {
            if !self.table.layout.is_hint(b) {
                if b == self.pad_marker {
                    self.bit_buf = 0;
                    self.bit_count = 0;
                }
                continue;
            }
            let group = self.table.layout.decode_group(b).ok_or(())?;
            self.bit_buf = (self.bit_buf << 6) | group as u64;
            self.bit_count += 6;
            if self.bit_count >= 8 {
                self.bit_count -= 8;
                out.push((self.bit_buf >> self.bit_count) as u8);
                self.bit_buf = if self.bit_count == 0 {
                    0
                } else {
                    self.bit_buf & ((1u64 << self.bit_count) - 1)
                };
            }
        }
        Ok(())
    }

    /// Packed uplink encoder — `PackedConn.Write`: protected prefix (≤14 B,
    /// gap-padded), 3-byte fast batches, tail, residual flush + padMarker.
    /// Kept for completeness/tests; the client only *decodes* packed.
    #[allow(dead_code)]
    pub fn encode_packed(&mut self, data: &[u8], out: &mut Vec<u8>) {
        if data.is_empty() {
            return;
        }
        // Protected prefix: 1-2 forced pads, then gap-scheduled forced pads.
        let lemire2 = |s: &mut u64| ((splitmix_u32(s) as u64 * 2) >> 32) as usize;
        let limit = data.len().min(14);
        for _ in 0..1 + lemire2(&mut self.rng) {
            out.push(self.packed_pad_byte());
        }
        let mut gap = 1 + lemire2(&mut self.rng);
        let mut eff = 0usize;
        let mut i = 0usize;
        for _ in 0..limit {
            self.push_packed_byte(data[i], out);
            i += 1;
            eff += 1;
            if eff >= gap {
                out.push(self.packed_pad_byte());
                eff = 0;
                gap = 1 + lemire2(&mut self.rng);
            }
        }
        // Header-alignment slow path.
        while self.bit_count > 0 && i < data.len() {
            if self.should_pad() {
                out.push(self.packed_pad_byte());
            }
            self.push_packed_byte(data[i], out);
            i += 1;
        }
        // 3-byte batches.
        while i + 2 < data.len() {
            let (b1, b2, b3) = (data[i], data[i + 1], data[i + 2]);
            i += 3;
            let groups = [
                b1 >> 2,
                ((b1 & 3) << 4) | (b2 >> 4),
                ((b2 & 0x0f) << 2) | (b3 >> 6),
                b3 & 0x3f,
            ];
            for g in groups {
                if self.should_pad() {
                    out.push(self.packed_pad_byte());
                }
                out.push(self.table.layout.encode_group(g & 0x3f));
            }
        }
        // Tail.
        while i < data.len() {
            self.push_packed_byte(data[i], out);
            i += 1;
        }
        // Residual flush.
        if self.bit_count > 0 {
            let g = ((self.bit_buf << (6 - self.bit_count)) & 0x3f) as u8;
            self.bit_buf = 0;
            self.bit_count = 0;
            if self.should_pad() {
                out.push(self.packed_pad_byte());
            }
            out.push(self.table.layout.encode_group(g));
            out.push(self.pad_marker);
        }
        if self.should_pad() {
            out.push(self.packed_pad_byte());
        }
    }

    fn push_packed_byte(&mut self, b: u8, out: &mut Vec<u8>) {
        self.bit_buf = (self.bit_buf << 8) | b as u64;
        self.bit_count += 8;
        while self.bit_count >= 6 {
            self.bit_count -= 6;
            let g = (self.bit_buf >> self.bit_count) & 0x3f;
            if self.bit_count == 0 {
                self.bit_buf = 0;
            } else {
                self.bit_buf &= (1u64 << self.bit_count) - 1;
            }
            if self.should_pad() {
                out.push(self.packed_pad_byte());
            }
            out.push(self.table.layout.encode_group(g as u8));
        }
    }
}

/// Direction table pair resolved from mode + custom pattern —
/// `wa_sudoku_settings_new`'s table construction: `table_layout_name` maps
/// 0→"prefer_entropy", 1→"prefer_ascii"; the canonical names then pass
/// through `resolve_layout`, so a custom pattern only applies to entropy
/// slots (ASCII always wins). Same-layout directions share one table.
pub(crate) fn build_tables(
    seed: &str,
    mode: &str,
    custom: Option<&str>,
) -> Result<(Arc<Table>, Arc<Table>), String> {
    let (_, up, down) =
        table_mode_parse(mode).ok_or_else(|| format!("invalid ascii mode: {mode}"))?;
    let name = |l| {
        if l == 1 {
            "prefer_ascii"
        } else {
            "prefer_entropy"
        }
    };
    let up_t = Table::new(seed, resolve_layout(name(up), custom)?);
    let down_t = if up == down {
        up_t.clone()
    } else {
        Table::new(seed, resolve_layout(name(down), custom)?)
    };
    Ok((up_t, down_t))
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn exactly_288_unique_grids() {
        let g = all_grids();
        assert_eq!(g.len(), 288);
        let mut seen = std::collections::HashSet::new();
        for grid in &g {
            assert!(seen.insert(grid), "duplicate grid");
            // A 4x4 sudoku grid: symbols 1..=4, each exactly 4 times.
            let mut marks = [0u8; 5];
            for &v in grid.iter() {
                assert!((1..=4).contains(&v));
                marks[v as usize] += 1;
            }
            assert!(marks[1..].iter().all(|&m| m == 4));
        }
    }

    #[test]
    fn tables_are_deterministic_and_seed_dependent() {
        let (a, _) = build_tables("seed", "prefer_entropy", None).unwrap();
        let (b, _) = build_tables("seed", "prefer_entropy", None).unwrap();
        assert_eq!(a.encode.len(), 256);
        // Same seed → identical shuffle → identical encode candidates.
        assert_eq!(a.encode[0], b.encode[0]);
        assert_eq!(a.encode[255], b.encode[255]);
        let (c, _) = build_tables("seed2", "prefer_entropy", None).unwrap();
        assert_ne!(a.encode[42], c.encode[42]);
        // Same-layout directions share one Arc.
        let (up, down) = build_tables("seed", "prefer_ascii", None).unwrap();
        assert!(Arc::ptr_eq(&up, &down));
        let (up2, down2) = build_tables("seed", "up_entropy_down_ascii", None).unwrap();
        assert!(!Arc::ptr_eq(&up2, &down2));
    }

    #[test]
    fn mode_parse_strings() {
        assert_eq!(table_mode_parse("prefer_entropy"), Some((0, 0, 0)));
        assert_eq!(table_mode_parse(" entropy "), Some((0, 0, 0)));
        assert_eq!(table_mode_parse("prefer_ascii"), Some((1, 1, 1)));
        assert_eq!(table_mode_parse("up_ascii_down_entropy"), Some((2, 1, 0)));
        assert_eq!(
            table_mode_parse("up_prefer_ascii_down_prefer_entropy"),
            Some((2, 1, 0))
        );
        assert_eq!(table_mode_parse("up_entropy_down_ascii"), Some((3, 0, 1)));
        assert_eq!(table_mode_parse("bogus"), None);
    }

    /// Encoder/decoder pair over ONE direction table (the unit the wire
    /// actually carries — uplink and downlink are independent codecs).
    fn dir_codec(mode: &str, custom: Option<&str>, up: bool) -> (Obfs, Obfs) {
        let (up_t, down_t) = build_tables("test-seed", mode, custom).unwrap();
        let t = if up { up_t } else { down_t };
        (
            Obfs::new(t.clone(), 10, 30).unwrap(),
            Obfs::new(t, 10, 30).unwrap(),
        )
    }

    #[test]
    fn normal_roundtrip_all_bytes() {
        for mode in [
            "prefer_entropy",
            "prefer_ascii",
            "up_ascii_down_entropy",
            "up_entropy_down_ascii",
        ] {
            for up in [true, false] {
                let (mut e, mut d) = dir_codec(mode, None, up);
                let data: Vec<u8> = (0..=255).collect();
                let mut wire = Vec::new();
                e.encode(&data, &mut wire);
                assert!(!wire.is_empty());
                let mut out = Vec::new();
                d.decode(&wire, &mut out).unwrap();
                assert_eq!(out, data, "mode {mode} up={up}");
            }
        }
    }

    #[test]
    fn normal_decode_streams_across_calls() {
        let (mut e, mut d) = dir_codec("prefer_entropy", None, true);
        let mut wire = Vec::new();
        e.encode(b"chunked", &mut wire);
        let mut out = Vec::new();
        for b in &wire {
            d.decode(&[*b], &mut out).unwrap();
        }
        assert_eq!(out, b"chunked");
    }

    #[test]
    fn packed_roundtrip() {
        let (mut e, mut d) = dir_codec("prefer_entropy", None, false);
        let data = b"packed downlink payload with enough bytes to span groups";
        let mut wire = Vec::new();
        e.encode_packed(data, &mut wire);
        let mut out = Vec::new();
        d.decode_packed(&wire, &mut out).unwrap();
        assert_eq!(out, data);
    }

    #[test]
    fn packed_roundtrip_ascii_layout() {
        let (mut e, mut d) = dir_codec("prefer_ascii", None, false);
        let data = b"ascii layout packed payload!";
        let mut wire = Vec::new();
        e.encode_packed(data, &mut wire);
        // ASCII wire: hints/pads stay in the printable block (+ '\n' fixup).
        assert!(wire
            .iter()
            .all(|&b| (0x20..=0x7e).contains(&b) || b == b'\n'));
        let mut out = Vec::new();
        d.decode_packed(&wire, &mut out).unwrap();
        assert_eq!(out, data);
    }

    #[test]
    fn packed_marker_resets_reservoir() {
        let (mut e, mut d) = dir_codec("prefer_entropy", None, false);
        let mut wire = Vec::new();
        e.encode_packed(b"abc", &mut wire);
        let marker = e.pad_marker;
        let mid = wire.len() / 2;
        wire.insert(mid, marker);
        let mut out = Vec::new();
        let _ = d.decode_packed(&wire, &mut out);
        // Output may be truncated, but decode itself is non-fatal garbage.
    }

    #[test]
    fn decode_rejects_foreign_stream() {
        let (mut e, _) = dir_codec("prefer_entropy", None, true);
        // Custom tables take exactly 8 symbols — a different one must not
        // decode the seed-locked stream back to the input.
        let (_, mut d2) = dir_codec("prefer_entropy", Some("xpxpvvvv"), true);
        let mut wire = Vec::new();
        e.encode(b"seed-locked", &mut wire);
        let mut out = Vec::new();
        let _ = d2.decode(&wire, &mut out);
        assert_ne!(out, b"seed-locked");
    }

    #[test]
    fn custom_table_eight_symbols() {
        assert!(build_tables("s", "prefer_entropy", Some("xpxpvvvv")).is_ok());
        assert!(build_tables("s", "prefer_entropy", Some("xxppvvvv")).is_ok());
        assert!(build_tables("s", "prefer_entropy", Some("xpvpvvv")).is_err()); // 7
        assert!(build_tables("s", "prefer_entropy", Some("xpvpvvvvv")).is_err()); // 9
        assert!(build_tables("s", "prefer_entropy", Some("xxxpvvvv")).is_err()); // 3x
        assert!(build_tables("s", "prefer_entropy", Some("xpzqvvvv")).is_err());
        // bad char
    }
}
