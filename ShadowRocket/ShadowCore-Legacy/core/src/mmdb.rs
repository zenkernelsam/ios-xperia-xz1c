//! MaxMind DB: the format behind `GEOIP` and `IP-ASN`.
//!
//! The engine does not parse this format itself: `+[MMDB country]` and `+[MMDB asn]` load
//! `GeoLite2-Country.mmdb` / `GeoLite2-ASN.mmdb` through libmaxminddb (`MMDB_open` maps the file
//! read-only, `MMDB_lookup_sockaddr` walks the tree, `MMDB_get_value` reads one key path out of
//! the record). Exactly two key paths are ever read:
//!
//! - `-[MMDB lookupWithSocketAddress:]` asks for `country.iso_code`, a string;
//! - `-[MMDB lookupWithSocketAddress:asn:aso:]` asks for `autonomous_system_number`, a `u32`.
//!
//! So this module maps the file and walks those paths, which is what makes the two rules matchable
//! without a C library. Three of the engine's behaviours come with it, because they are observable
//! in what a rule means:
//!
//! - A lookup that **misses** gives the country `"--"` and the ASN `0`. An empty string is what a
//!   *missing database* gives, which is a different thing, and the caller says so separately.
//! - There is **no fallback** to `registered_country` or `represented_country`: neither name
//!   appears in the binary at all.
//! - The two databases are separate objects (`mmdb` and `asnMmdb`) with different record shapes,
//!   so a country database answers no ASN and an ASN database no country.
//!
//! The file is three parts:
//!
//! ```text
//! [ search tree ] [ 16 separator bytes ] [ data section ] [ metadata ]
//! ```
//!
//! The tree holds `node_count` nodes of two records each (`record_size` bits: 24, 28 or 32), so
//! `node_count * record_size / 4` bytes. An address is looked up one bit at a time, most
//! significant first, taking the left record for a 0 and the right for a 1. A record equal to
//! `node_count` means "no data here"; anything larger is an offset into the data section
//! (`value - node_count - 16`). In an IPv6 database an IPv4 address starts at the node reached by
//! 96 left steps, where the two families share their root. The metadata is a map after the last
//! occurrence of `\xab\xcd\xefMaxMind.com` - the *last*, because a value in the data section may
//! contain those bytes.
//!
//! Values pack a type and a size into one control byte: the top three bits are the type, the low
//! five the size, and a size of 29, 30 or 31 means the real size follows in one, two or three
//! bytes. A type of 1 is a **pointer**, whose five bits mean something else (a two-bit width
//! selector and a three-bit prefix), and a type of 0 means the type is the byte after it, less 7.
//! That the five bits mean something different per type is the whole reason this is a decoder
//! rather than a `read_u16`.

use std::net::IpAddr;
use std::path::Path;

/// The map that has to be found before anything else can be believed.
const MARKER: &[u8] = b"\xab\xcd\xefMaxMind.com";
/// The bytes between the search tree and the data section. A record's value adds these in, so they
/// are part of what it means.
const SEPARATOR: usize = 16;
/// How deep a value may nest before the file is taken to be a test of the stack rather than a
/// database. libmaxminddb's own ceiling is 512, and a `GEOIP` record is three levels deep.
const MAX_DEPTH: usize = 512;

// The types, as the control byte's high three bits number them (and as an extended byte numbers
// them, less seven).
const T_EXTENDED: u8 = 0;
const T_POINTER: u8 = 1;
const T_STRING: u8 = 2;
const T_DOUBLE: u8 = 3;
const T_BYTES: u8 = 4;
const T_UINT16: u8 = 5;
const T_UINT32: u8 = 6;
const T_MAP: u8 = 7;
const T_INT32: u8 = 8;
const T_UINT64: u8 = 9;
const T_UINT128: u8 = 10;
const T_ARRAY: u8 = 11;
const T_BOOL: u8 = 14;

/// A value out of a record, as much of it as a key path can ask for.
#[derive(Clone, Debug, PartialEq)]
enum Value<'a> {
    Str(&'a str),
    Uint(u128),
    Int(i64),
    Double(f64),
    Bool(bool),
    Bytes(&'a [u8]),
}

/// What the metadata says about a database.
#[derive(Clone, Debug, PartialEq, Eq)]
struct Meta {
    database_type: String,
    node_count: u32,
    record_size: u32,
    ip_version: u32,
    major_version: u32,
    minor_version: u32,
    build_epoch: u64,
}

/// An open database.
///
/// The file stays mapped for the life of the object, so a lookup borrows its answer out of the
/// mapping instead of copying it - which is what `MMDB_open` does with its own mapping.
pub struct Database {
    bytes: Mapping,
    meta: Meta,
    /// Where the search tree ends: `node_count * record_size / 4`.
    tree_end: usize,
    /// Where the data section ends, which is where the metadata marker starts.
    data_end: usize,
    /// The node an IPv4 lookup starts at. In an IPv4 database that is the root.
    ipv4_start: u32,
}

impl std::fmt::Debug for Database {
    /// Printing says what is loaded rather than dumping the mapping.
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        f.debug_struct("Database")
            .field("database_type", &self.meta.database_type)
            .field("bytes", &self.bytes.bytes().len())
            .field("node_count", &self.meta.node_count)
            .field("record_size", &self.meta.record_size)
            .field("ip_version", &self.meta.ip_version)
            .finish()
    }
}

impl Database {
    /// Map a database and read its metadata.
    ///
    /// Everything that can be wrong with the file is refused here rather than at lookup time: a
    /// database that does not parse is a configuration error, and meeting it at the first
    /// connection would make it look like a rule that does not match.
    pub fn open(path: &Path) -> Result<Database, String> {
        let bytes = Mapping::open(path)?;
        let raw = bytes.bytes();

        let at = last_marker(raw).ok_or_else(|| {
            format!(
                "{}: not a MaxMind database (its metadata marker is missing)",
                path.display()
            )
        })?;
        let meta = read_meta(&raw[at..], path)?;
        // The format this module reads is version 2.0; a major bump is a different file layout.
        if meta.major_version != 2 {
            return Err(format!(
                "{}: binary format {} is not the one this kernel reads (2)",
                path.display(),
                meta.major_version
            ));
        }
        if !matches!(meta.record_size, 24 | 28 | 32) {
            return Err(format!(
                "{}: a record is 24, 28 or 32 bits, and this says {}",
                path.display(),
                meta.record_size
            ));
        }
        if !matches!(meta.ip_version, 4 | 6) {
            return Err(format!(
                "{}: an address is 4 or 6 bytes, and this says {}",
                path.display(),
                meta.ip_version
            ));
        }
        let tree_end = (meta.node_count as usize)
            .checked_mul(meta.record_size as usize)
            .map(|bits| bits / 4)
            .ok_or_else(|| format!("{}: the node count is not a size", path.display()))?;
        let data_end = at - MARKER.len();
        if tree_end + SEPARATOR > data_end {
            return Err(format!(
                "{}: the search tree does not fit in the file",
                path.display()
            ));
        }

        let mut db = Database {
            bytes,
            meta,
            tree_end,
            data_end,
            ipv4_start: 0,
        };
        db.ipv4_start = db.ipv4_root();
        Ok(db)
    }

    /// The country code for an address, which is what `GEOIP` matches.
    ///
    /// `None` is the engine's `"--"`: either the address is not in the database or its record has
    /// no `country.iso_code`. The two are not told apart because the engine does not tell them
    /// apart - both come back as that same string.
    pub fn country(&self, ip: IpAddr) -> Option<&str> {
        let record = self.record(ip)?;
        let at = child(self.data(), record, "country", 0)?;
        let at = child(self.data(), at, "iso_code", 0)?;
        match self.value(at, 0)? {
            Value::Str(s) => Some(s),
            _ => None,
        }
    }

    /// The autonomous system number for an address, which is what `IP-ASN` matches.
    ///
    /// Zero is the engine's answer for both a miss and a missing database (`-[MMDB lookupAsn:]`
    /// returns the `unsigned int` it was handed, which starts at zero), so a rule written
    /// `IP-ASN,0` matches exactly the addresses the database does not know.
    pub fn asn(&self, ip: IpAddr) -> u32 {
        let record = self
            .record(ip)
            .and_then(|record| child(self.data(), record, "autonomous_system_number", 0));
        match record.and_then(|at| self.value(at, 0)) {
            Some(Value::Uint(v)) => u32::try_from(v).unwrap_or(u32::MAX),
            _ => 0,
        }
    }

    /// One line about what was loaded, for the startup output.
    pub fn describe(&self) -> String {
        format!(
            "{} ({} MiB, {} nodes of {} bits, IPv{}, built {}, format {}.{})",
            self.meta.database_type,
            self.bytes.bytes().len() / (1024 * 1024),
            self.meta.node_count,
            self.meta.record_size,
            self.meta.ip_version,
            date(self.meta.build_epoch),
            self.meta.major_version,
            self.meta.minor_version,
        )
    }

    /// The record an address points at, as an offset into the data section.
    ///
    /// `None` is "no data": a record whose value is `node_count` says the tree ends here without a
    /// value, and a value *below* `node_count` where an answer should be means the file is corrupt
    /// rather than that the address is in it.
    fn record(&self, ip: IpAddr) -> Option<usize> {
        let (bytes, mut node) = match ip {
            IpAddr::V4(v4) => {
                let start = if self.meta.ip_version == 6 {
                    self.ipv4_start
                } else {
                    0
                };
                (v4.octets().to_vec(), start)
            }
            IpAddr::V6(v6) => {
                if self.meta.ip_version == 4 {
                    return None;
                }
                (v6.octets().to_vec(), 0)
            }
        };
        let node_count = self.meta.node_count;
        for bit in 0..bytes.len() * 8 {
            if node >= node_count {
                // The tree ended early: the record it ended at is the answer, not a node to
                // descend into. A prefix that short covers every address below it.
                break;
            }
            let at = node as usize * self.node_width();
            let one = (bytes[bit / 8] >> (7 - bit % 8)) & 1 == 1;
            node = self.read_record(at, one);
        }
        if node == node_count {
            None
        } else if node > node_count {
            Some(node as usize - node_count as usize - SEPARATOR)
        } else {
            None
        }
    }

    /// Where an IPv4 lookup starts in an IPv6 database: 96 left steps, or wherever the tree ends
    /// first if a record covers a prefix shorter than `/96` (MaxMind's own files have no such
    /// record, but a hand-built database can).
    fn ipv4_root(&self) -> u32 {
        if self.meta.ip_version != 6 {
            return 0;
        }
        let mut node = 0;
        for _ in 0..96 {
            if node >= self.meta.node_count {
                break;
            }
            node = self.read_record(node as usize * self.node_width(), false);
        }
        node
    }

    /// How many bytes one node takes: two records of `record_size` bits.
    fn node_width(&self) -> usize {
        self.meta.record_size as usize / 4
    }

    /// One record out of a node, left or right.
    ///
    /// The 28-bit form is the one worth naming: it keeps the low nibble of the left record and the
    /// high nibble of the right one in the byte between them, so the two records share the four
    /// bytes they sit in instead of each being padded to 32.
    fn read_record(&self, at: usize, one: bool) -> u32 {
        let raw = self.bytes.bytes();
        let take = |i: usize| -> u32 { raw.get(at + i).copied().unwrap_or(0) as u32 };
        match self.meta.record_size {
            24 if one => take(3) << 16 | take(4) << 8 | take(5),
            24 => take(0) << 16 | take(1) << 8 | take(2),
            28 if one => (take(3) & 0x0F) << 24 | take(4) << 16 | take(5) << 8 | take(6),
            28 => (take(3) & 0xF0) << 20 | take(0) << 16 | take(1) << 8 | take(2),
            _ if one => take(4) << 24 | take(5) << 16 | take(6) << 8 | take(7),
            _ => take(0) << 24 | take(1) << 16 | take(2) << 8 | take(3),
        }
    }

    /// The data section: everything the tree's records point into.
    fn data(&self) -> &[u8] {
        self.bytes.bytes()[self.tree_end + SEPARATOR..self.data_end].as_ref()
    }

    /// The value at `at` in the data section, following any chain of pointers to it.
    fn value(&self, at: usize, depth: usize) -> Option<Value<'_>> {
        if depth > MAX_DEPTH {
            return None;
        }
        let buf = self.data();
        let (ty, size, next) = head(buf, at)?;
        match ty {
            T_POINTER => self.value(pointer(buf, size, next)?.0, depth + 1),
            T_STRING => std::str::from_utf8(slice(buf, next, size)?)
                .ok()
                .map(Value::Str),
            T_BYTES => slice(buf, next, size).map(Value::Bytes),
            T_BOOL => Some(Value::Bool(size != 0)),
            T_DOUBLE => {
                let eight: [u8; 8] = slice(buf, next, 8)?.try_into().ok()?;
                Some(Value::Double(f64::from_bits(u64::from_be_bytes(eight))))
            }
            T_INT32 => Some(Value::Int(signed(slice(buf, next, size)?))),
            T_UINT16 | T_UINT32 | T_UINT64 | T_UINT128 => {
                Some(Value::Uint(unsigned(slice(buf, next, size)?)))
            }
            _ => None,
        }
    }
}

/// The map at `at` as its entry count and where its first key starts, following a pointer if that
/// is what is there. A key path's first step is a map, and a map may itself be shared behind a
/// pointer - which is what makes a normalized database small.
fn map_at(buf: &[u8], at: usize, depth: usize) -> Option<(usize, usize)> {
    if depth > MAX_DEPTH {
        return None;
    }
    let (ty, size, next) = head(buf, at)?;
    match ty {
        T_MAP => Some((size, next)),
        T_POINTER => map_at(buf, pointer(buf, size, next)?.0, depth + 1),
        _ => None,
    }
}

/// One step of a key path, over a borrowed slice so the metadata can use it too.
///
/// This is `MMDB_get_value`'s step: a record holds hundreds of values and a rule wants one, so the
/// map is walked rather than decoded.
fn child(buf: &[u8], at: usize, key: &str, depth: usize) -> Option<usize> {
    let (size, mut at) = map_at(buf, at, depth)?;
    for _ in 0..size {
        let (name, after) = string_at(buf, at, depth)?;
        if name == key.as_bytes() {
            return Some(after);
        }
        at = skip(buf, after, depth + 1)?;
    }
    None
}

/// A string at `at`, and where the next value starts.
fn string_at(buf: &[u8], at: usize, depth: usize) -> Option<(&[u8], usize)> {
    if depth > MAX_DEPTH {
        return None;
    }
    let (ty, size, next) = head(buf, at)?;
    if ty == T_POINTER {
        // A key is often a pointer to a shared string, and then what follows the key is the end of
        // the *pointer*, not the end of the string it points at.
        let (target, end) = pointer(buf, size, next)?;
        let (name, _) = string_at(buf, target, depth + 1)?;
        return Some((name, end));
    }
    if ty != T_STRING {
        return None;
    }
    Some((slice(buf, next, size)?, next.checked_add(size)?))
}

/// Step over one value without decoding it, and say where the next one starts.
///
/// The size bits mean something different for a map, an array, a boolean and a pointer, so this is
/// the only correct way past a value that is not wanted - which is every value in a record except
/// the one a rule asked for.
fn skip(buf: &[u8], at: usize, depth: usize) -> Option<usize> {
    if depth > MAX_DEPTH {
        return None;
    }
    let (ty, size, next) = head(buf, at)?;
    match ty {
        // A boolean's value is its size. A pointer is two parts: its bytes, then whatever follows
        // the value it points at - and it is the bytes that have to be stepped over.
        T_BOOL => Some(next),
        T_POINTER => pointer(buf, size, next).map(|(_, end)| end),
        T_MAP => {
            let mut at = next;
            for _ in 0..size {
                let (_, after) = string_at(buf, at, depth + 1)?;
                at = skip(buf, after, depth + 1)?;
            }
            Some(at)
        }
        T_ARRAY => {
            let mut at = next;
            for _ in 0..size {
                at = skip(buf, at, depth + 1)?;
            }
            Some(at)
        }
        _ => next.checked_add(size),
    }
}

/// A control byte: its type, its size, and where its payload starts.
///
/// A pointer never has an extended size: its five bits are a width selector and a prefix, so the
/// extension the other types use would read the pointer's own bytes as a length.
fn head(buf: &[u8], at: usize) -> Option<(u8, usize, usize)> {
    let byte = *buf.get(at)?;
    let mut ty = byte >> 5;
    let mut at = at + 1;
    if ty == T_EXTENDED {
        ty = buf.get(at)?.checked_add(7)?;
        at += 1;
    }
    let low = (byte & 0x1f) as usize;
    if ty == T_POINTER {
        return Some((ty, low, at));
    }
    let (size, next) = match low {
        29 => (29 + *buf.get(at)? as usize, at + 1),
        30 => (285 + be(buf, at, 2)? as usize, at + 2),
        31 => (65821 + be(buf, at, 3)? as usize, at + 3),
        small => (small, at),
    };
    Some((ty, size, next))
}

/// A pointer's target and the position just past the pointer itself.
///
/// The target is `width` bytes with the control byte's three low bits in front of them. The two
/// offsets are the format's own arithmetic rather than a rounding choice: a one-byte pointer reaches
/// 2048 values, so the two-byte form's values start after those, and a two-byte pointer reaches
/// 526336, so the three-byte form's start after those. A four-byte pointer needs no such offset,
/// because it has the whole range to itself.
fn pointer(buf: &[u8], size: usize, at: usize) -> Option<(usize, usize)> {
    let width = ((size >> 3) & 0x3) + 1;
    let mut value = if width == 4 { 0 } else { size & 0x7 };
    for i in 0..width {
        value = value << 8 | *buf.get(at + i)? as usize;
    }
    Some((value + [0, 0, 2048, 526336, 0][width], at + width))
}

/// `count` bytes at `at`, or nothing.
fn slice(buf: &[u8], at: usize, count: usize) -> Option<&[u8]> {
    buf.get(at..at.checked_add(count)?)
}

/// A big-endian unsigned integer of `count` bytes at `at`.
fn be(buf: &[u8], at: usize, count: usize) -> Option<u64> {
    let mut value = 0u64;
    for byte in slice(buf, at, count)? {
        value = value << 8 | *byte as u64;
    }
    Some(value)
}

/// An unsigned value of any width, which is what every `uint` type decodes to.
fn unsigned(bytes: &[u8]) -> u128 {
    bytes.iter().fold(0, |v, b| v << 8 | *b as u128)
}

/// A signed value, two's complement, in however many bytes it was written.
fn signed(bytes: &[u8]) -> i64 {
    let value = unsigned(bytes) as i64;
    match bytes.first() {
        Some(first) if first & 0x80 != 0 => value - (1i64 << (8 * bytes.len() as u32).min(63)),
        _ => value,
    }
}

/// Where the metadata map starts: after the last occurrence of the marker.
fn last_marker(raw: &[u8]) -> Option<usize> {
    raw.windows(MARKER.len())
        .rposition(|window| window == MARKER)
        .map(|at| at + MARKER.len())
}

/// The metadata map, read for the keys a lookup needs.
fn read_meta(metadata: &[u8], path: &Path) -> Result<Meta, String> {
    let uint = |key: &str| -> Option<u32> {
        let at = child(metadata, 0, key, 0)?;
        let (ty, size, next) = head(metadata, at)?;
        match ty {
            T_UINT16 | T_UINT32 | T_UINT64 | T_UINT128 => {
                u32::try_from(unsigned(slice(metadata, next, size)?)).ok()
            }
            _ => None,
        }
    };
    let text = |key: &str| -> Option<String> {
        let at = child(metadata, 0, key, 0)?;
        let (ty, size, next) = head(metadata, at)?;
        if ty != T_STRING {
            return None;
        }
        String::from_utf8(slice(metadata, next, size)?.to_vec()).ok()
    };

    let missing = |key: &str| format!("{}: the metadata has no {key}", path.display());
    Ok(Meta {
        database_type: text("database_type").ok_or_else(|| missing("database_type"))?,
        node_count: uint("node_count").ok_or_else(|| missing("node_count"))?,
        record_size: uint("record_size").ok_or_else(|| missing("record_size"))?,
        ip_version: uint("ip_version").ok_or_else(|| missing("ip_version"))?,
        major_version: uint("binary_format_major_version").unwrap_or(2),
        minor_version: uint("binary_format_minor_version").unwrap_or(0),
        build_epoch: uint("build_epoch").unwrap_or(0) as u64,
    })
}

/// An epoch second as a `YYYY-MM-DD` date, in UTC.
///
/// The startup line is meant to be read, and "built 1787961600" is not a date. This is the civil
/// calendar's own arithmetic (days since the epoch, shifted so a leap day falls at the end of the
/// year), which is a dozen lines rather than a dependency.
fn date(epoch: u64) -> String {
    let days = (epoch / 86_400) as i64;
    let z = days + 719_468;
    let era = z.div_euclid(146_097);
    let doe = z.rem_euclid(146_097);
    let yoe = (doe - doe / 1460 + doe / 36_524 - doe / 146_096) / 365;
    let y = yoe + era * 400;
    let doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    let mp = (5 * doy + 2) / 153;
    let d = doy - (153 * mp + 2) / 5 + 1;
    let m = if mp < 10 { mp + 3 } else { mp - 9 };
    let y = if m <= 2 { y + 1 } else { y };
    format!("{y:04}-{m:02}-{d:02}")
}

/// The file's bytes, mapped read-only where the platform has `mmap`.
///
/// `MMDB_open` does `open` / `fstat` / `mmap(PROT_READ, MAP_SHARED)` and closes the descriptor
/// straight after, so the records are read out of the page cache and the file's size does not become
/// resident memory until it is touched. Unix does the same thing here.
///
/// A platform without `mmap` reads the file instead. That is a **degradation, not a missing
/// capability**: the same bytes, the same answers, and only the residency differs (which is why this
/// is a branch in the file that owns the format rather than a stub that refuses to load a database).
enum Mapping {
    /// Mapped, so the bytes are read out of the page cache on demand.
    #[cfg(unix)]
    Mapped { ptr: *mut libc::c_void, len: usize },
    /// Read, so the bytes are resident from the moment the database is loaded.
    #[cfg(not(unix))]
    Read(Vec<u8>),
}

// The bytes are read-only and nothing hands out a mutable view of them, so sharing one between
// threads is what it is for: a database is loaded once and asked from every connection.
unsafe impl Send for Mapping {}
unsafe impl Sync for Mapping {}

impl Mapping {
    #[cfg(unix)]
    fn open(path: &Path) -> Result<Mapping, String> {
        use std::os::unix::ffi::OsStrExt;

        let name = std::ffi::CString::new(path.as_os_str().as_bytes())
            .map_err(|_| format!("{}: the path has a zero byte", path.display()))?;
        // SAFETY: every call is on that path's own descriptor, and the pointer is only handed to
        // `from_raw_parts` after `mmap` reported success for `len` bytes.
        unsafe {
            let fd = libc::open(name.as_ptr(), libc::O_RDONLY);
            if fd < 0 {
                return Err(format!(
                    "{}: {}",
                    path.display(),
                    std::io::Error::last_os_error()
                ));
            }
            let mut stat: libc::stat = std::mem::zeroed();
            if libc::fstat(fd, &mut stat) != 0 {
                let e = std::io::Error::last_os_error();
                libc::close(fd);
                return Err(format!("{}: {e}", path.display()));
            }
            // A negative size is not a file, and zero bytes cannot be mapped.
            if stat.st_size <= 0 {
                libc::close(fd);
                return Err(format!("{}: the file is empty", path.display()));
            }
            let len = stat.st_size as usize;
            let ptr = libc::mmap(
                std::ptr::null_mut(),
                len,
                libc::PROT_READ,
                libc::MAP_SHARED,
                fd,
                0,
            );
            // The mapping holds its own reference on the file, so the descriptor goes away here
            // rather than at drop - which is what the engine does too.
            libc::close(fd);
            if ptr == libc::MAP_FAILED {
                return Err(format!("{}: cannot be mapped", path.display()));
            }
            Ok(Mapping::Mapped { ptr, len })
        }
    }

    #[cfg(not(unix))]
    fn open(path: &Path) -> Result<Mapping, String> {
        let bytes = std::fs::read(path).map_err(|e| format!("{}: {e}", path.display()))?;
        if bytes.is_empty() {
            return Err(format!("{}: the file is empty", path.display()));
        }
        Ok(Mapping::Read(bytes))
    }

    fn bytes(&self) -> &[u8] {
        match self {
            // SAFETY: the mapping is `len` readable bytes and lives until `drop`.
            #[cfg(unix)]
            Mapping::Mapped { ptr, len } => unsafe {
                std::slice::from_raw_parts(*ptr as *const u8, *len)
            },
            #[cfg(not(unix))]
            Mapping::Read(bytes) => bytes,
        }
    }
}

impl Drop for Mapping {
    #[allow(
        irrefutable_let_patterns,
        reason = "on Unix there is one variant, and the pattern is written for the platform where \
                  there are two: it says which variant owns the mapping rather than guessing"
    )]
    fn drop(&mut self) {
        #[cfg(unix)]
        if let Mapping::Mapped { ptr, len } = self {
            // SAFETY: the pointer and length are the ones `mmap` returned.
            unsafe {
                libc::munmap(*ptr, *len);
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::Write;

    fn node24(left: u32, right: u32) -> Vec<u8> {
        let mut v = [(left >> 16) as u8, (left >> 8) as u8, left as u8].to_vec();
        v.extend([(right >> 16) as u8, (right >> 8) as u8, right as u8]);
        v
    }

    /// Seven bytes: the low nibble of each record shares the byte between them, the left one on
    /// top. Writing this by hand is the point - an encoder and a decoder would otherwise agree
    /// about which nibble is whose.
    ///
    /// The three bytes before the shared one hold each record's low twenty-four bits, and the
    /// nibble holds bit 28..25, so a record is `nibble << 24 | b0 << 16 | b1 << 8 | b2`.
    fn node28(left: u32, right: u32) -> Vec<u8> {
        vec![
            (left >> 16) as u8,
            (left >> 8) as u8,
            left as u8,
            (((left >> 24) & 0xF) << 4 | ((right >> 24) & 0xF)) as u8,
            (right >> 16) as u8,
            (right >> 8) as u8,
            right as u8,
        ]
    }

    fn node32(left: u32, right: u32) -> Vec<u8> {
        let mut v = left.to_be_bytes().to_vec();
        v.extend(right.to_be_bytes());
        v
    }

    fn string(text: &str) -> Vec<u8> {
        let mut v = vec![(T_STRING << 5) | text.len() as u8];
        v.extend(text.as_bytes());
        v
    }

    fn uint16(value: u16) -> Vec<u8> {
        let b = value.to_be_bytes();
        vec![(T_UINT16 << 5) | 2, b[0], b[1]]
    }

    fn uint32(value: u32) -> Vec<u8> {
        let b = value.to_be_bytes();
        vec![(T_UINT32 << 5) | 4, b[0], b[1], b[2], b[3]]
    }

    fn map(pairs: &[(&str, Vec<u8>)]) -> Vec<u8> {
        let mut v = vec![(T_MAP << 5) | pairs.len() as u8];
        for (key, value) in pairs {
            v.extend(string(key));
            v.extend(value);
        }
        v
    }

    /// The one key path `-[MMDB lookup:]` walks.
    fn country_record(code: &str) -> Vec<u8> {
        map(&[("country", map(&[("iso_code", string(code))]))])
    }

    /// A database built here rather than read from disk, so that each tree shape this module has to
    /// walk can be asked for on its own. `claimed_nodes` is what the metadata *says* the tree holds,
    /// which the tests for a file that lies need to be able to disagree with the tree itself.
    fn build_full(
        record_size: u32,
        ip_version: u32,
        nodes: &[(u32, u32)],
        data: &[u8],
        claimed_nodes: u32,
        major: u32,
    ) -> Vec<u8> {
        let mut raw = Vec::new();
        for (left, right) in nodes {
            match record_size {
                24 => raw.extend(node24(*left, *right)),
                28 => raw.extend(node28(*left, *right)),
                _ => raw.extend(node32(*left, *right)),
            }
        }
        if matches!(record_size, 24 | 28 | 32) {
            // A builder typo would otherwise show up as a decoding bug somewhere far away.
            assert_eq!(raw.len(), record_size as usize / 4 * nodes.len());
        }
        raw.extend(vec![0u8; SEPARATOR]);
        raw.extend(data);
        raw.extend_from_slice(MARKER);
        raw.extend(map(&[
            ("database_type", string("Test-Country")),
            ("node_count", uint32(claimed_nodes)),
            ("record_size", uint16(record_size as u16)),
            ("ip_version", uint16(ip_version as u16)),
            ("binary_format_major_version", uint16(major as u16)),
        ]));
        raw
    }

    fn build(record_size: u32, ip_version: u32, nodes: &[(u32, u32)], data: &[u8]) -> Vec<u8> {
        build_full(record_size, ip_version, nodes, data, nodes.len() as u32, 2)
    }

    /// What a tree record has to hold to point at an offset in the data section.
    fn ptr(nodes: usize, offset: u32) -> u32 {
        nodes as u32 + SEPARATOR as u32 + offset
    }

    /// A file written out and opened the way a config opens one.
    fn open(raw: &[u8], name: &str) -> Database {
        let at = std::env::temp_dir().join(format!(
            "shadowcore-mmdb-{name}-{}.mmdb",
            std::process::id()
        ));
        std::fs::write(&at, raw).expect("write the file");
        let db = Database::open(&at).expect("it opens");
        std::fs::remove_file(&at).expect("remove the file");
        db
    }

    fn open_err(raw: &[u8], name: &str) -> String {
        let at = std::env::temp_dir().join(format!(
            "shadowcore-mmdb-{name}-{}.mmdb",
            std::process::id()
        ));
        std::fs::write(&at, raw).expect("write the file");
        let why = Database::open(&at).expect_err("it is refused");
        std::fs::remove_file(&at).expect("remove the file");
        why
    }

    /// The three record widths are three ways of writing one tree, and a mistake in any of them
    /// shows up as the wrong *country* rather than as a decoding error. So the same two-node tree - a
    /// 0 bit down to the second node, a 1 bit to the first answer, and the empty record after - is
    /// built in all three and asked the same four questions.
    #[test]
    fn a_tree_reads_the_same_at_every_record_width() {
        for width in [24, 28, 32] {
            let mut data = country_record("US");
            let second = data.len() as u32;
            data.extend(country_record("CN"));
            let nodes = [(1, ptr(2, 0)), (ptr(2, second), 2)];
            let raw = build(width, 4, &nodes, &data);
            let db = open(&raw, &format!("width{width}"));

            assert_eq!(db.meta.record_size, width);
            assert_eq!(db.meta.node_count, 2);
            assert_eq!(db.meta.database_type, "Test-Country");

            // 0x80..: the first bit is 1, which is the node's right record.
            assert_eq!(db.country("128.0.0.0".parse().expect("v4")), Some("US"));
            // 0x01..: the first two bits are 0, so the walk goes to node 1 and takes its left.
            assert_eq!(db.country("1.2.3.4".parse().expect("v4")), Some("CN"));
            // 0x40..: a 0 bit then a 1, which is node 1's right record - the empty one.
            assert_eq!(db.country("64.0.0.0".parse().expect("v4")), None);
            // An IPv4 database has nothing to say about an IPv6 address.
            assert_eq!(db.country("::1".parse().expect("v6")), None);
        }
    }

    /// The 28-bit record keeps four bits of each record in the byte between them, so the two
    /// records share those four bytes. A decoder that reads either nibble for the other still
    /// produces a plausible record, which is why the records here have different top nibbles, and
    /// why the same values are read back at the widths that can hold them.
    #[test]
    fn the_records_share_a_byte_at_twenty_eight_bits() {
        let left = 0x0A00_0035;
        let right = 0x0F00_00CA;
        let raw = build(28, 4, &[(left, right)], &[]);
        let db = open(&raw, "nibbles");
        assert_eq!(
            db.read_record(0, false),
            left,
            "the left record's own nibble"
        );
        assert_eq!(
            db.read_record(0, true),
            right,
            "the right record's own nibble"
        );

        // The second node starts one node further on, so an offset off by a byte reads the first
        // node's right record as the second node's left.
        let raw = build(28, 4, &[(left, right), (left, right)], &[]);
        let db = open(&raw, "nibbles-two");
        assert_eq!(db.node_width(), 7);
        assert_eq!(db.read_record(7, false), left);
        assert_eq!(db.read_record(7, true), right);

        // And the values the other two widths can hold, which is what says the three forms decode
        // the same tree rather than each being self-consistent.
        let raw = build(32, 4, &[(left, right)], &[]);
        let db = open(&raw, "nibbles-32");
        assert_eq!(db.read_record(0, false), left);
        assert_eq!(db.read_record(0, true), right);
        let raw = build(24, 4, &[(0x00_0035, 0x00_00CA)], &[]);
        let db = open(&raw, "nibbles-24");
        assert_eq!(db.read_record(0, false), 0x35);
        assert_eq!(db.read_record(0, true), 0xCA);
    }

    /// An IPv4 address in an IPv6 database starts ninety-six left steps down, where the two families
    /// meet. Getting this wrong reads the wrong record for every IPv4 address in the file.
    #[test]
    fn an_ipv4_address_enters_a_v6_tree_at_its_own_root() {
        let mut data = country_record("US");
        let second = data.len() as u32;
        data.extend(country_record("CN"));

        // Ninety-six nodes of a left-only chain, then the node an IPv4 lookup starts at - which is
        // the last one, holding the two answers rather than another step down.
        let mut nodes: Vec<(u32, u32)> = (0..96).map(|i| (i + 1, i + 1)).collect();
        let root = nodes.len();
        nodes.push((0, 0));
        nodes[root] = (ptr(nodes.len(), 0), ptr(nodes.len(), second));
        let raw = build(24, 6, &nodes, &data);
        let db = open(&raw, "v6");

        assert_eq!(db.meta.ip_version, 6);
        assert_eq!(
            db.country("1.2.3.4".parse().expect("v4")),
            Some("US"),
            "a 0 bit"
        );
        assert_eq!(
            db.country("193.0.0.0".parse().expect("v4")),
            Some("CN"),
            "a 1 bit"
        );
        // A v6 address walks the chain from the top and then that same node.
        assert_eq!(db.country("::1".parse().expect("v6")), Some("US"));
    }

    /// The data section is a pool, not a tree: most of a record is reached through pointers, and a
    /// pointer's five bits are a width selector and a prefix rather than a size.
    #[test]
    fn a_value_reached_through_a_pointer_reads_as_what_it_points_at() {
        // Offset 0 is the record the tree points at: two bytes, a pointer to offset 8. The six
        // bytes after it are filler that nothing reads (empty strings, so they are at least legal).
        let mut data = vec![T_POINTER << 5, 8];
        data.extend(vec![T_STRING << 5; 6]);
        assert_eq!(data.len(), 8);
        data.extend(country_record("GB"));
        let second = data.len() as u32;
        data.extend(country_record("FR"));
        let raw = build(24, 4, &[(ptr(1, 0), ptr(1, second))], &data);
        let db = open(&raw, "pointer");

        assert_eq!(db.country("1.2.3.4".parse().expect("v4")), Some("GB"));
        assert_eq!(db.country("128.0.0.0".parse().expect("v4")), Some("FR"));
    }

    /// The ASN database's record has no `country` and the country database's has no
    /// `autonomous_system_number`: each has to answer for the file that has its key and stay
    /// silent - not guess - for the file that does not.
    #[test]
    fn the_two_databases_answer_for_their_own_keys() {
        let asn_record = map(&[
            ("autonomous_system_number", uint32(15169)),
            ("autonomous_system_organization", string("GOOGLE")),
        ]);
        let raw = build(24, 4, &[(ptr(1, 0), 1)], &asn_record);
        let db = open(&raw, "asn");
        let ip: IpAddr = "1.2.3.4".parse().expect("v4");
        assert_eq!(db.asn(ip), 15169);
        assert_eq!(db.country(ip), None, "the ASN record has no country");

        let raw = build(24, 4, &[(ptr(1, 0), 1)], &country_record("US"));
        let db = open(&raw, "country");
        assert_eq!(db.country(ip), Some("US"));
        assert_eq!(
            db.asn(ip),
            0,
            "the country record has no ASN, which is a miss"
        );
    }

    /// A file that is not a database, or says something impossible about itself, is refused when it
    /// is opened - because meeting it at the first connection would look like a rule that does not
    /// match.
    #[test]
    fn a_file_that_is_not_a_usable_database_is_refused() {
        assert!(open_err(b"not a database at all", "nonsense").contains("metadata marker"));
        assert!(open_err(&[], "empty").contains("empty"));

        // Metadata that does not say how many nodes the tree has, then one that does not say how
        // wide a record is: each key a lookup depends on is refused by name.
        let mut raw = Vec::new();
        raw.extend_from_slice(MARKER);
        raw.extend(map(&[("database_type", string("Test"))]));
        assert!(open_err(&raw, "nometa").contains("node_count"));
        let mut raw = Vec::new();
        raw.extend_from_slice(MARKER);
        raw.extend(map(&[
            ("database_type", string("Test")),
            ("node_count", uint32(1)),
        ]));
        assert!(open_err(&raw, "norecord").contains("record_size"));

        // A record width the format does not have.
        let raw = build_full(20, 4, &[(0, 0)], &[], 1, 2);
        assert!(open_err(&raw, "width20").contains("24, 28 or 32"));
        // A tree that claims more nodes than the file holds.
        let raw = build_full(24, 4, &[(0, 0)], &[], 1000, 2);
        assert!(open_err(&raw, "short").contains("does not fit"));
        // A binary format from the future.
        let raw = build_full(24, 4, &[(0, 0)], &[], 1, 3);
        assert!(open_err(&raw, "format3").contains("binary format 3"));

        // And a path that is not there at all, which is the common misconfiguration.
        let why = Database::open(Path::new("/nonexistent/GeoLite2-Country.mmdb"))
            .expect_err("no such file");
        assert!(why.contains("No such file"), "{why}");
    }

    /// The startup line says when a database was built, and an epoch second is not a date.
    #[test]
    fn an_epoch_second_is_rendered_as_a_date() {
        assert_eq!(date(0), "1970-01-01");
        assert_eq!(date(951_782_400), "2000-02-29", "a leap day");
        assert_eq!(date(1_000_000_000), "2001-09-09");
        assert_eq!(date(1_700_000_000), "2023-11-14");
    }

    /// A key is usually a pointer to a shared string, and what follows the key is then the end of
    /// the *pointer* rather than the end of the string it points at. Getting that wrong lands the
    /// walk inside the value that follows, and the next key is never found.
    ///
    /// This is the one test here that a real database found first: every key in GeoLite2 is a
    /// pointer, so nothing hand-built was stepping over one.
    #[test]
    fn a_key_behind_a_pointer_is_stepped_over_as_wide_as_the_pointer() {
        // 0: the map the tree points at, two entries.
        // 1: a one-byte pointer to offset 26, where "continent" lives.
        // 3: that entry's value, a one-character string.
        // 5: the key the lookup is after, written out in full.
        // 13: its value, `{iso_code: "US"}`.
        // 26: the shared key string the first key points at, deliberately *after* the map, so the
        //     pointer is what makes it reachable rather than a value that happened to be there.
        let mut data = vec![0xE2, T_POINTER << 5, 26, (T_STRING << 5) | 1, b'X'];
        data.extend(string("country"));
        assert_eq!(data.len(), 13);
        data.extend(map(&[("iso_code", string("US"))]));
        assert_eq!(data.len(), 26);
        data.extend(string("continent"));

        let raw = build(24, 4, &[(ptr(1, 0), 1)], &data);
        let db = open(&raw, "pointer-key");
        assert_eq!(db.country("1.2.3.4".parse().expect("v4")), Some("US"));
    }

    /// The engine's own two databases, read the way `GEOIP` reads them, and then the same addresses
    /// through MaxMind's own reader - which is the only thing here that can say this tree walk is
    /// *right* rather than self-consistent. `scripts/interop.sh` runs it.
    #[test]
    #[ignore = "needs the engine's databases and the peer: run scripts/interop.sh"]
    fn the_engines_own_databases_read_the_same_as_maxminds_reader() {
        let dir = std::path::PathBuf::from(
            std::env::var("SHADOWCORE_MMDB_DIR").expect("set it to PacketTunnel.appex"),
        );
        let peer = std::env::var("SHADOWCORE_MMDB_PEER").expect("set it to the built peer");
        let country = Database::open(&dir.join("GeoLite2-Country.mmdb")).expect("the country one");
        let asn = Database::open(&dir.join("GeoLite2-ASN.mmdb")).expect("the ASN one");

        // Facts that hold for every release of these files rather than for one of them: both are
        // IPv6 databases, and Google's public resolver is in the United States and in AS15169.
        assert_eq!(country.meta.ip_version, 6);
        assert_eq!(country.meta.database_type, "GeoLite2-Country");
        assert_eq!(asn.meta.database_type, "GeoLite2-ASN");
        assert_eq!(country.country("8.8.8.8".parse().expect("v4")), Some("US"));
        assert_eq!(asn.asn("8.8.8.8".parse().expect("v4")), 15169);
        // Addresses no version of these files has a record for.
        for private in ["192.168.1.1", "10.0.0.1", "172.16.9.9", "100.64.0.1", "::1"] {
            let ip: IpAddr = private.parse().expect("an address");
            assert_eq!(country.country(ip), None, "{private}");
            assert_eq!(asn.asn(ip), 0, "{private}");
        }

        // The differential, over the fixed set and then a deterministic sweep: the parts of the
        // tree that branch deep are what a handful of addresses cannot reach.
        let mut addresses: Vec<IpAddr> = [
            "1.1.1.1",
            "8.8.8.8",
            "9.9.9.9",
            "114.114.114.114",
            "223.5.5.5",
            "202.96.128.86",
            "17.0.0.1",
            "45.33.32.156",
            "185.199.108.153",
            "0.0.0.0",
            "255.255.255.255",
            "2001:4860:4860::8888",
            "2606:4700:4700::1111",
            "2400:3200::1",
            "2a00:1450:4001:80e::200e",
            "fe80::1",
            "2001:db8::1",
        ]
        .iter()
        .map(|text| text.parse().expect("an address"))
        .collect();
        let mut state = 0x2545_f491_4f6c_dd1du64;
        let mut next = move || {
            state = state
                .wrapping_mul(6_364_136_223_846_793_005)
                .wrapping_add(1_442_695_040_888_963_407);
            state
        };
        for _ in 0..400 {
            addresses.push(IpAddr::V4(std::net::Ipv4Addr::from((next() >> 32) as u32)));
        }
        for _ in 0..100 {
            addresses.push(IpAddr::V6(std::net::Ipv6Addr::from(next() as u128)));
        }

        let theirs = peer_says(&peer, &dir, &addresses);
        assert_eq!(theirs.len(), addresses.len());
        let mut known = 0;
        for (ip, (their_country, their_asn)) in addresses.iter().zip(&theirs) {
            let ours_country = country.country(*ip).unwrap_or("--");
            assert_eq!(ours_country, their_country, "the country of {ip}");
            assert_eq!(asn.asn(*ip).to_string(), *their_asn, "the ASN of {ip}");
            if their_country != "--" {
                known += 1;
            }
        }
        assert!(
            known > 50,
            "the sweep has to reach addresses the files know: {known}"
        );
    }

    /// The addresses to the peer, and its one line of answer per address.
    fn peer_says(peer: &str, dir: &Path, addresses: &[IpAddr]) -> Vec<(String, String)> {
        let mut child = std::process::Command::new(peer)
            .arg(dir)
            .stdin(std::process::Stdio::piped())
            .stdout(std::process::Stdio::piped())
            .spawn()
            .expect("the peer program");
        let stdin = child.stdin.as_mut().expect("its stdin");
        for ip in addresses {
            writeln!(stdin, "{ip}").expect("a line to the peer");
        }
        let out = child.wait_with_output().expect("its answer");
        assert!(
            out.status.success(),
            "the peer failed: {}",
            String::from_utf8_lossy(&out.stderr)
        );
        String::from_utf8_lossy(&out.stdout)
            .lines()
            .map(|line| {
                let mut fields = line.split_whitespace();
                (
                    fields.next().unwrap_or("").to_string(),
                    fields.next().unwrap_or("").to_string(),
                )
            })
            .collect()
    }
}
