//! U4's third source: `rule.trie`, the precompiled domain trie (§3.1).
//!
//! The format was recovered from the engine rather than guessed - the container, the five-byte unit,
//! the walk and the metadata keys are all in `analysis/FORMATS_RECOVERED.md` §1, with the addresses
//! they came from. Three things about it are worth naming before the code:
//!
//! - **The byte table is part of the file.** `TBLU` maps a key byte to the label the walk compares,
//!   and the engine's writer orders it by key-byte frequency, so a reader that hardcodes the identity
//!   table reads a different trie than the one on disk. The identity table is only what a builder with
//!   no statistics would write.
//! - **A leaf is a negative offset**, and its tail holds the rest of the key followed by a NUL and
//!   then the value. So the walk's last step is what decides whether a key is *there*: not being able
//!   to take the next step is a miss, and arriving at a negative offset is where the tail is compared.
//! - **The value width comes from the magic**: `XDAT` files carry a `u64` per key and anything else
//!   (`SDAT`) a `u32`. Both are little-endian, like the offset.
//!
//! What is *not* here is the engine's type-bit packing (the `@`/`$`/`%` key prefixes and the low four
//! bits of the value, §1.5). That belongs to the rule layer, which reads a value and asks "is this
//! exact, a suffix, or a keyword" - so `dastrie` hands back the value it found and `rules` decides,
//! which is the same split the two in-memory sources already have.

use std::collections::BTreeMap;

/// The magic a writer produces (`sub_1004C1E14`).
pub const MAGIC: [u8; 4] = *b"XDAT";
/// The other magic the loader accepts (`sub_1004C08AC`), whose values are 32-bit.
pub const ALT_MAGIC: [u8; 4] = *b"SDAT";
/// The header the loader insists on: `a2[2] != 16` is a refusal.
pub const HEADER_LEN: usize = 16;
/// `[i32 offset][u8 label]`, little-endian.
pub const UNIT_LEN: usize = 5;
/// The byte table has one entry per byte, which is why the chunk size is 0x108.
pub const TABLE_LEN: usize = 256;

const TBLU: u32 = 0x554C_4254; // 'T','B','L','U' read as a little-endian u32
const SDA5: u32 = 0x3541_4453; // 'S','D','A','5'
const TAIL: u32 = 0x4C49_4154; // 'T','A','I','L'

/// The label the walk takes to reach the value of a key that ends here.
///
/// A key that is both a value and a prefix of longer keys needs a step of its own, and the byte the
/// table maps is zero: the tail compare then asks for a NUL, which is what the leaf stores.
const TERMINATOR: u8 = 0;

/// How deep `entries` will descend before giving up on a key.
///
/// A bound on the search and not on the format: a unit graph that points in a circle would otherwise
/// be searched forever, and no name a rule can carry is this long.
const MAX_KEY: usize = 1024;

/// A parsed `rule.trie`: the table, the units and the tails, borrowed from the file.
#[derive(Debug)]
pub struct Trie {
    table: [u8; TABLE_LEN],
    /// Five bytes per unit, kept as bytes so the file's own layout is what is read.
    units: Vec<u8>,
    tail: Vec<u8>,
    /// Eight for `XDAT`, four for `SDAT`.
    value_len: usize,
}

impl Trie {
    /// Parse a `rule.trie`. Every check the loader makes is made here, with the reason.
    pub fn parse(bytes: &[u8]) -> Result<Trie, String> {
        if bytes.len() < HEADER_LEN {
            return Err(format!(
                "a rule.trie is at least {HEADER_LEN} bytes of header, and this is {}",
                bytes.len()
            ));
        }
        let magic: [u8; 4] = bytes[..4].try_into().expect("four bytes");
        let value_len = if magic == MAGIC {
            8
        } else if magic == ALT_MAGIC {
            4
        } else {
            return Err(format!(
                "the magic is {:?} and this loader knows {:?} and {:?}",
                String::from_utf8_lossy(&magic),
                String::from_utf8_lossy(&MAGIC),
                String::from_utf8_lossy(&ALT_MAGIC)
            ));
        };
        let header_len = u32::from_le_bytes(bytes[8..12].try_into().expect("four bytes"));
        if header_len as usize != HEADER_LEN {
            return Err(format!(
                "the header says {header_len} bytes and the loader accepts only {HEADER_LEN}"
            ));
        }

        let mut table: Option<[u8; TABLE_LEN]> = None;
        let mut units: Option<Vec<u8>> = None;
        let mut tail: Option<Vec<u8>> = None;
        let mut at = HEADER_LEN;
        while at + 8 <= bytes.len() {
            let id = u32::from_le_bytes(bytes[at..at + 4].try_into().expect("four bytes"));
            let size =
                u32::from_le_bytes(bytes[at + 4..at + 8].try_into().expect("four bytes")) as usize;
            if size < 8 || at + size > bytes.len() {
                return Err(format!(
                    "the chunk at {at} says {size} bytes, which the file cannot hold"
                ));
            }
            let body = &bytes[at + 8..at + size];
            match id {
                TBLU => {
                    if body.len() != TABLE_LEN {
                        return Err(format!(
                            "the byte table is {} bytes, not {TABLE_LEN}",
                            body.len()
                        ));
                    }
                    table = Some(body.try_into().expect("256 bytes"));
                }
                SDA5 => {
                    if !body.len().is_multiple_of(UNIT_LEN) {
                        return Err(format!(
                            "the units are {} bytes, which is not whole {UNIT_LEN}-byte units",
                            body.len()
                        ));
                    }
                    units = Some(body.to_vec());
                }
                TAIL => tail = Some(body.to_vec()),
                // A chunk this reader does not know is skipped, because a reader that refuses one
                // refuses every file a newer writer makes.
                _ => {}
            }
            at += size;
        }

        let table = table.ok_or("the file carries no byte table, which the walk needs")?;
        let units = units.ok_or("the file carries no units")?;
        if units.len() < 2 * UNIT_LEN {
            return Err("the units are shorter than a root".into());
        }
        Ok(Trie {
            table,
            units,
            tail: tail.unwrap_or_default(),
            value_len,
        })
    }

    /// How many units the file carries, which is the size of the walk's own space.
    pub fn unit_count(&self) -> usize {
        self.units.len() / UNIT_LEN
    }

    /// The walk of §1.2, on a name that has already been lowercased by the caller.
    ///
    /// There are two ways to arrive, and both are taken: after the last byte, the unit reached may be
    /// a leaf holding the rest of the name (how a compressed trie stores it), or it may be an internal
    /// node whose value is one terminator step further in. A reader that knows only one of them reads
    /// half the files that exist.
    ///
    /// `None` is "this trie does not know the name", which covers a step it cannot take, a value that
    /// is not there, and a leaf whose tail is not the rest of the name.
    pub fn lookup(&self, key: &str) -> Option<u64> {
        let key = key.as_bytes();
        let root = self.offset(1)?;
        if root < 0 {
            return None;
        }
        let mut base = root;
        let mut at = 0usize;
        while at < key.len() {
            let label = self.table[key[at] as usize];
            let next = self.step(base, label)?;
            at += 1;
            let offset = self.offset(next)?;
            if offset < 0 {
                return self.value_at((-(offset as i64)) as usize, &key[at..]);
            }
            base = offset;
        }
        // The name stops here, so its value - if it has one - is behind the terminator label.
        let label = self.table[TERMINATOR as usize];
        let next = self.step(base, label)?;
        let offset = self.offset(next)?;
        if offset >= 0 {
            return None;
        }
        self.value_at((-(offset as i64)) as usize, &[])
    }

    /// Every key in the trie, with its value - which is what makes a compiled file loadable rather
    /// than only queryable.
    ///
    /// The walk cannot go backwards, so this is a depth-first search over the units: a unit's children
    /// are the slots `label + base + 1` for every label, and a negative offset means the key ends here
    /// (with the rest of it in the tail). The search is what the engine's writer knows for free and a
    /// reader does not: the file is a set of keys, and without this a reader could only ask about names
    /// it already had.
    pub fn entries(&self) -> Vec<(String, u64)> {
        let mut out = Vec::new();
        let Some(root) = self.offset(1) else {
            return out;
        };
        if root < 0 {
            return out;
        }
        let mut path = Vec::new();
        self.walk(root, &mut path, &mut out);
        out
    }

    /// The children of the unit whose base is `base`, in unit order, following each one.
    fn walk(&self, base: i32, path: &mut Vec<u8>, out: &mut Vec<(String, u64)>) {
        if path.len() > MAX_KEY {
            // A file that walks in circles is a file that would not terminate; the bound is on the
            // search, not on the format.
            return;
        }
        for unit in 0..self.unit_count() {
            let Some(label) = self.label(unit) else {
                continue;
            };
            // A unit belongs to this base when its slot is `label + base + 1`.
            if (label as i64 + base as i64 + 1) as usize != unit {
                continue;
            }
            let Some(offset) = self.offset(unit) else {
                continue;
            };
            if label == 0 && offset == 0 {
                // A slot nothing was placed in: a writer reserves slots it ends up not using, and those
                // are written as a zero unit. So is the root - which is why this also stops the search
                // from walking into itself, since the arithmetic would make it its own child.
                continue;
            }
            if label == self.table[TERMINATOR as usize] {
                // The terminator is not part of a name: whatever it holds belongs to the path so far.
                if let Some((rest, value)) = self.leaf_at((-offset) as usize) {
                    if rest.is_empty() {
                        if let Ok(key) = String::from_utf8(path.clone()) {
                            out.push((key, value));
                        }
                    }
                }
                continue;
            }
            // A real byte: which one maps to this label. The table is a permutation in every file a
            // writer with statistics produces, so this is one byte or none.
            let Some(byte) = (0..=255u8).find(|b| self.table[*b as usize] == label) else {
                continue;
            };
            // The step into this byte is what makes it part of the key, whether the unit is a leaf or
            // leads further in: leaving it out of the leaf case is a key one byte short.
            path.push(byte);
            if offset < 0 {
                if let Some((rest, value)) = self.leaf_at((-(offset as i64)) as usize) {
                    let mut key = path.clone();
                    key.extend_from_slice(rest);
                    if let Ok(key) = String::from_utf8(key) {
                        out.push((key, value));
                    }
                }
            } else {
                self.walk(offset, path, out);
            }
            path.pop();
        }
    }

    /// The tail at `at`: the rest of the key up to a NUL, then the value.
    fn leaf_at(&self, at: usize) -> Option<(&[u8], u64)> {
        let end = self.tail[at..].iter().position(|b| *b == 0)? + at;
        let rest = &self.tail[at..end];
        let value_at = end + 1;
        let bytes = self.tail.get(value_at..value_at + self.value_len)?;
        let mut value = 0u64;
        for (i, byte) in bytes.iter().enumerate() {
            value |= (*byte as u64) << (8 * i);
        }
        Some((rest, value))
    }

    /// One step of the walk: the label's slot under `base`, if the unit there is really that label.
    fn step(&self, base: i32, label: u8) -> Option<usize> {
        let idx = label as i64 + base as i64 + 1;
        if idx < 0 || idx as usize >= self.unit_count() {
            return None;
        }
        let idx = idx as usize;
        if self.label(idx)? != label {
            return None;
        }
        Some(idx)
    }

    fn offset(&self, unit: usize) -> Option<i32> {
        let at = unit.checked_mul(UNIT_LEN)?;
        let bytes: [u8; 4] = self.units.get(at..at + 4)?.try_into().expect("four bytes");
        Some(i32::from_le_bytes(bytes))
    }

    fn label(&self, unit: usize) -> Option<u8> {
        self.units.get(unit * UNIT_LEN + 4).copied()
    }

    /// The tail compare and the value behind it: `memcmp(TAIL + tail, rest, len + 1)`.
    fn value_at(&self, tail: usize, rest: &[u8]) -> Option<u64> {
        let end = tail.checked_add(rest.len())?;
        if self.tail.get(tail..end)? != rest {
            return None;
        }
        if *self.tail.get(end)? != 0 {
            return None;
        }
        let value_at = end + 1;
        let bytes = self.tail.get(value_at..value_at + self.value_len)?;
        let mut value = 0u64;
        for (i, byte) in bytes.iter().enumerate() {
            value |= (*byte as u64) << (8 * i);
        }
        Some(value)
    }
}

/// One node while a trie is being built: what children it has and whether a value stops here.
#[derive(Default)]
struct Node {
    children: BTreeMap<u8, Node>,
    value: Option<u64>,
}

/// Builds a `rule.trie`, which is what makes the reader testable without the engine's own artifact.
///
/// The engine has a writer too (`sub_1004C1E14`, and `trie_save` writes `*SIZE`/`*MAX_LEN`/`*MIN_LEN`
/// before the rules), so a builder is not an invention here - it is the other half of the format.
///
/// Two simplifications, both deliberate: the table is the identity one (the engine's writer sorts by
/// key-byte frequency, and the reader honors whatever table it is given, which a test pins), and every
/// key gets a unit per byte rather than a compressed tail. Compression is a size decision the reader
/// accepts either way - a hand-built leaf with a non-empty tail is covered by a test.
pub struct Builder {
    table: [u8; TABLE_LEN],
    root: Node,
    /// The magic `save` writes, so a test can produce the 32-bit variant too.
    alt: bool,
}

impl Default for Builder {
    fn default() -> Self {
        Builder::new()
    }
}

impl Builder {
    /// A builder whose table is the identity: `table[b] == b`.
    pub fn new() -> Builder {
        let mut table = [0u8; TABLE_LEN];
        for (i, slot) in table.iter_mut().enumerate() {
            *slot = i as u8;
        }
        Builder {
            table,
            root: Node::default(),
            alt: false,
        }
    }

    /// A builder that writes the 32-bit variant, whose values are `u32`.
    pub fn alt_magic(mut self) -> Builder {
        self.alt = true;
        self
    }

    /// A builder with the engine's kind of table: a permutation, so a reader that ignores `TBLU`
    /// reads a different trie than this one wrote.
    pub fn with_table(mut self, table: [u8; TABLE_LEN]) -> Builder {
        self.table = table;
        self
    }

    pub fn insert(&mut self, key: &str, value: u64) {
        let mut node = &mut self.root;
        for byte in key.as_bytes() {
            node = node.children.entry(*byte).or_default();
        }
        node.value = Some(value);
    }

    /// The file: `XDAT`/`SDAT`, header, then `TBLU`, `SDA5`, `TAIL` - the writer's order.
    pub fn save(&self) -> Vec<u8> {
        let mut layout = Layout {
            table: self.table,
            units: vec![None, None], // unit 0 unused, unit 1 is the root
            // The tail starts with one byte nothing points at, because a leaf is addressed as a
            // *negative* offset: `-offset` can be 1 or more, never 0. A leaf written at index 0 would
            // encode as 0 and read back as an internal node.
            tail: vec![0],
            value_len: if self.alt { 4 } else { 8 },
            bases: std::collections::HashSet::new(),
        };
        layout.place(1, &self.root);

        let units: Vec<u8> = layout
            .units
            .iter()
            .map(|slot| slot.unwrap_or((0, 0)))
            .flat_map(|(offset, label)| {
                let mut bytes = offset.to_le_bytes().to_vec();
                bytes.push(label);
                bytes
            })
            .collect();

        let mut out = Vec::new();
        out.extend_from_slice(if self.alt { &ALT_MAGIC } else { &MAGIC });
        out.extend_from_slice(&(units.len() as u32).to_le_bytes()); // total size, patched below
        out.extend_from_slice(&(HEADER_LEN as u32).to_le_bytes());
        out.extend_from_slice(&0u32.to_le_bytes()); // header word, semantics unrecorded
        out.extend_from_slice(&chunk(TBLU, &self.table));
        out.extend_from_slice(&chunk(SDA5, &units));
        out.extend_from_slice(&chunk(TAIL, &layout.tail));
        let total = out.len() as u32;
        out[4..8].copy_from_slice(&total.to_le_bytes());
        out
    }
}

fn chunk(id: u32, body: &[u8]) -> Vec<u8> {
    let mut out = Vec::with_capacity(8 + body.len());
    out.extend_from_slice(&id.to_le_bytes());
    out.extend_from_slice(&((body.len() + 8) as u32).to_le_bytes());
    out.extend_from_slice(body);
    out
}

/// Where the units end up, which is the part of a double-array construction that has to be right:
/// a node owns the slot `label + base + 1` for each of its children, and no two nodes may own the same.
struct Layout {
    table: [u8; TABLE_LEN],
    units: Vec<Option<(i32, u8)>>,
    tail: Vec<u8>,
    value_len: usize,
    /// The bases already handed out.
    ///
    /// Two nodes may legally share a base as long as their children's slots do not collide, but then a
    /// walk from one of them can land on the other's child: the byte being looked up is not a child of
    /// the node it came from, yet a unit with that label is sitting at `base + label + 1` because the
    /// other node put it there. The engine's own walk has the same shape - a label check and nothing
    /// else - so the only thing that makes it unambiguous is that a base belongs to one node. That
    /// costs slots; it buys a reader that cannot be fooled.
    bases: std::collections::HashSet<i32>,
}

impl Layout {
    /// Place `node`'s children under `unit`, recursing. `unit` is already reserved.
    fn place(&mut self, unit: usize, node: &Node) {
        // A value is reached through the terminator label, and a key that is a prefix of longer keys
        // reaches its own value the same way, so both are children in the layout.
        let mut labels: Vec<u8> = node
            .children
            .keys()
            .map(|b| self.table[*b as usize])
            .collect();
        if node.value.is_some() {
            labels.push(self.table[TERMINATOR as usize]);
        }
        if labels.is_empty() {
            // A leaf with nothing under it cannot be walked to, which cannot happen for a key that was
            // inserted (its terminator is always there); it is left as a miss rather than a panic.
            self.units[unit] = Some((0, 0));
            return;
        }
        let base = self.find_base(&labels);
        self.units[unit] = Some((base, self.units[unit].map(|(_, l)| l).unwrap_or(0)));

        // Reserve every child slot before descending. A grandchild's `find_base` looks for a slot that
        // is free, and a sibling that has not been reserved yet looks exactly like one - so every slot
        // this node owns is claimed here, before any recursion can go looking.
        for label in &labels {
            let slot = self.reserve(*label, base);
            self.units[slot] = Some((0, *label));
        }

        for (byte, child) in &node.children {
            let label = self.table[*byte as usize];
            let slot = (label as i32 + base + 1) as usize;
            if child.children.is_empty() {
                if let Some(value) = child.value {
                    // A leaf: the tail holds whatever is left of the key - nothing, when a builder
                    // spells the key out byte by byte - then a NUL, then the value.
                    self.leaf(slot, label, &[], value);
                }
            } else {
                self.place(slot, child);
            }
        }

        // A key that is also a prefix of longer keys reaches its own value through the terminator.
        if let Some(value) = node.value {
            let label = self.table[TERMINATOR as usize];
            let slot = (label as i32 + base + 1) as usize;
            self.leaf(slot, label, &[], value);
        }
    }

    /// The slot one label owns under `base`, grown into existence if it is past the end.
    fn reserve(&mut self, label: u8, base: i32) -> usize {
        let slot = (label as i32 + base + 1) as usize;
        if slot >= self.units.len() {
            self.units.resize(slot + 1, None);
        }
        slot
    }

    /// Write a leaf: `rest || NUL || value`, little-endian, and point the unit at it negatively.
    fn leaf(&mut self, slot: usize, label: u8, rest: &[u8], value: u64) {
        let at = self.tail.len();
        self.tail.extend_from_slice(rest);
        self.tail.push(0);
        self.tail
            .extend_from_slice(&value.to_le_bytes()[..self.value_len]);
        self.units[slot] = Some((-(at as i32), label));
    }

    /// The first base under which every label has a free slot.
    fn find_base(&mut self, labels: &[u8]) -> i32 {
        let mut base = 0i32;
        loop {
            if !self.bases.contains(&base)
                && labels.iter().all(|label| {
                    let slot = *label as i32 + base + 1;
                    slot >= 1
                        && (slot as usize >= self.units.len()
                            || self.units[slot as usize].is_none())
                })
            {
                for label in labels {
                    let slot = (*label as i32 + base + 1) as usize;
                    if slot >= self.units.len() {
                        self.units.resize(slot + 1, None);
                    }
                }
                self.bases.insert(base);
                return base;
            }
            base += 1;
            if base > 1 << 16 {
                // Only reachable with a table that maps thousands of labels onto one slot, which the
                // engine's frequency table cannot do: it is a permutation of the 256 labels.
                self.units.resize(self.units.len() + TABLE_LEN, None);
                base = 0;
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// A trie built here, read back through the container.
    fn built() -> Vec<u8> {
        let mut b = Builder::new();
        b.insert("a.example", 11);
        b.insert("b.example", 22);
        // Also a prefix of the line above, which is the case a leaf has to give up its unit for.
        b.insert("a.example.com", 33);
        b.insert("*SIZE", 4);
        b.save()
    }

    #[test]
    fn a_trie_round_trips_through_the_container() {
        let bytes = built();
        assert_eq!(&bytes[..4], &MAGIC, "the writer's magic");
        assert_eq!(u32::from_le_bytes(bytes[8..12].try_into().unwrap()), 16);
        let trie = Trie::parse(&bytes).expect("parse");

        assert_eq!(trie.lookup("a.example"), Some(11));
        assert_eq!(trie.lookup("b.example"), Some(22));
        assert_eq!(
            trie.lookup("a.example.com"),
            Some(33),
            "a key that is also a prefix of another keeps both values"
        );
        // The metadata lives in the same trie as ordinary keys, which is how the writer stores it.
        assert_eq!(trie.lookup("*SIZE"), Some(4));

        assert_eq!(trie.lookup("c.example"), None);
        assert_eq!(trie.lookup("a.example.co"), None);
        assert_eq!(trie.lookup("example"), None);
        assert_eq!(trie.lookup(""), None);
    }

    /// The reader takes the table from the file. Pinned the other way round as well: the same units
    /// with a table that no longer matches the one they were laid out under stop answering.
    #[test]
    fn the_table_comes_from_the_file_not_from_this_code() {
        // A permutation, the way the engine's frequency-sorted table is one.
        let mut table = [0u8; TABLE_LEN];
        for (i, slot) in table.iter_mut().enumerate() {
            *slot = (i as u8).wrapping_mul(31).wrapping_add(7);
        }
        let mut b = Builder::new().with_table(table);
        b.insert("a.example", 7);
        let bytes = b.save();
        let trie = Trie::parse(&bytes).expect("parse");
        assert_eq!(
            trie.lookup("a.example"),
            Some(7),
            "the writer's table is the walk's"
        );

        // Rewrite the TBLU chunk with the identity table: the units are unchanged, the walk is not.
        let mut wrong = bytes.clone();
        let at = wrong
            .windows(4)
            .position(|w| w == TBLU.to_le_bytes())
            .expect("a table chunk")
            + 8;
        for (i, byte) in wrong[at..at + TABLE_LEN].iter_mut().enumerate() {
            *byte = i as u8;
        }
        let wrong = Trie::parse(&wrong).expect("parse");
        assert_eq!(
            wrong.lookup("a.example"),
            None,
            "a reader that hardcodes the identity table would answer here, and be wrong"
        );
    }

    /// A compressed leaf: the tail holds what is left of the key, which is the case a builder that
    /// spells every key out byte by byte never writes, and a real `rule.trie` does.
    #[test]
    fn a_leaf_that_holds_the_rest_of_the_key_is_read() {
        // root (base 0) -> 'a' is a leaf whose tail is "b\0" and the value 9, so the key is "ab".
        // The tail's first byte is unaddressable (a leaf is a negative offset), so the suffix starts
        // at index 1.
        let table = identity();
        let mut tail = vec![0u8];
        tail.extend_from_slice(b"b");
        tail.push(0);
        tail.extend_from_slice(&9u64.to_le_bytes());
        let leaf_tail = 1i32;
        let mut units = vec![(0i32, 0u8); 100]; // unit 0 unused, unit 1 is the root
        units[1] = (0, 0);
        let slot = (table[b'a' as usize] as i32 + 1) as usize;
        units[slot] = (-leaf_tail, table[b'a' as usize]);
        let units: Vec<u8> = units
            .iter()
            .flat_map(|(offset, label)| {
                let mut bytes = offset.to_le_bytes().to_vec();
                bytes.push(*label);
                bytes
            })
            .collect();

        let mut file = Vec::new();
        file.extend_from_slice(&MAGIC);
        file.extend_from_slice(&0u32.to_le_bytes());
        file.extend_from_slice(&(HEADER_LEN as u32).to_le_bytes());
        file.extend_from_slice(&0u32.to_le_bytes());
        file.extend_from_slice(&chunk(TBLU, &table));
        file.extend_from_slice(&chunk(SDA5, &units));
        file.extend_from_slice(&chunk(TAIL, &tail));

        let trie = Trie::parse(&file).expect("parse");
        assert_eq!(
            trie.lookup("ab"),
            Some(9),
            "the tail is the rest of the key"
        );
        assert_eq!(
            trie.lookup("ac"),
            None,
            "the tail has to match, not just the prefix"
        );
        assert_eq!(trie.lookup("a"), None);
        assert_eq!(trie.lookup("abc"), None);
    }

    #[test]
    fn the_other_magic_carries_thirty_two_bit_values() {
        let mut b = Builder::new().alt_magic();
        b.insert("x.test", 0xDEAD_BEEF);
        let bytes = b.save();
        assert_eq!(&bytes[..4], &ALT_MAGIC);
        let trie = Trie::parse(&bytes).expect("parse");
        assert_eq!(trie.lookup("x.test"), Some(0xDEAD_BEEF));
        assert!(trie.unit_count() > 2);
    }

    #[test]
    fn a_file_that_is_not_a_trie_is_refused_with_the_reason() {
        let e = Trie::parse(b"short").expect_err("too short");
        assert!(e.contains("header"), "got: {e}");

        let mut wrong_magic = built();
        wrong_magic[..4].copy_from_slice(b"NOPE");
        let e = Trie::parse(&wrong_magic).expect_err("a magic this loader does not know");
        assert!(e.contains("XDAT") && e.contains("SDAT"), "got: {e}");

        let mut wrong_header = built();
        wrong_header[8..12].copy_from_slice(&8u32.to_le_bytes());
        let e = Trie::parse(&wrong_header).expect_err("a header that is not 16");
        assert!(e.contains("16"), "got: {e}");

        // The table and the units are both required: a file missing either cannot be walked.
        let mut no_units = Vec::new();
        no_units.extend_from_slice(&MAGIC);
        no_units.extend_from_slice(&0u32.to_le_bytes());
        no_units.extend_from_slice(&(HEADER_LEN as u32).to_le_bytes());
        no_units.extend_from_slice(&0u32.to_le_bytes());
        no_units.extend_from_slice(&chunk(TBLU, &identity()));
        let e = Trie::parse(&no_units).expect_err("no units");
        assert!(e.contains("units"), "got: {e}");
    }

    #[test]
    fn every_key_can_be_read_back_without_knowing_it_first() {
        let mut b = Builder::new();
        b.insert("a.example", 11);
        b.insert("b.example", 22);
        b.insert("a.example.com", 33);
        b.insert(".suffix", 44);
        b.insert("*SIZE", 4);
        let bytes = b.save();
        let trie = Trie::parse(&bytes).expect("parse");

        let mut got = trie.entries();
        got.sort();
        let mut want = vec![
            ("a.example".to_string(), 11),
            ("b.example".to_string(), 22),
            ("a.example.com".to_string(), 33),
            (".suffix".to_string(), 44),
            ("*SIZE".to_string(), 4),
        ];
        want.sort();
        assert_eq!(got, want, "enumeration has to agree with what was inserted");

        // Every key the search returns is one the walk finds, which is the property that matters:
        // enumeration and lookup have to disagree about nothing.
        for (key, value) in &got {
            assert_eq!(trie.lookup(key), Some(*value), "{key} is in the file");
        }
    }

    fn identity() -> [u8; TABLE_LEN] {
        let mut table = [0u8; TABLE_LEN];
        for (i, slot) in table.iter_mut().enumerate() {
            *slot = i as u8;
        }
        table
    }
}
