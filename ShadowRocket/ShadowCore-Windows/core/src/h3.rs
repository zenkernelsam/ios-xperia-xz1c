//! Minimal HTTP/3 client layer — the Windows counterpart of the vendored
//! `nghttp3` PacketTunnel drives from `DLWHysteriaSession setupHTTP3`
//! (control stream + QPACK encoder/decoder streams, then request streams).
//!
//! Only what a proxy client needs is implemented: uni-stream typing, the
//! frame codec, SETTINGS read/write, QPACK field-section encode (literal /
//! static-name references only — no encoder-side dynamic table) and a full
//! QPACK decoder (dynamic table fed by the peer's encoder-stream
//! instructions, since real servers do insert). HEADERS/DATA on request
//! streams are carried over `crate::quic::Quic`.
//!
//! Evidence: `-[DLWHysteriaSession setupHTTP3]` (bind control + qpack
//! streams), `sendHyteria2AuthRequest` (request submission), nghttp3
//! settings `qpack_max_dtable_capacity=4096`, `qpack_blocked_streams=100`.

pub(crate) mod client;
pub(crate) mod control;
pub(crate) mod message;
pub(crate) mod receive;
pub(crate) mod request;

use crate::h2::invalid_data;

/// QUIC transport varint (RFC 9000 §16) — also the field varint Hysteria2's
/// `sub_1001491DC`/`sub_100148158` encode and decode.
pub fn varint_len(v: u64) -> usize {
    if v < 0x40 {
        1
    } else if v < 0x4000 {
        2
    } else if v < 0x4000_0000 {
        4
    } else {
        8
    }
}

/// `sub_1001491DC` — big-endian varint with the two-bit length tag in the
/// first byte's top bits.
pub fn put_varint(out: &mut Vec<u8>, v: u64) {
    match varint_len(v) {
        1 => out.push(v as u8),
        2 => out.extend_from_slice(&((v as u16) | 0x4000).to_be_bytes()),
        4 => out.extend_from_slice(&((v as u32) | 0x8000_0000).to_be_bytes()),
        _ => out.extend_from_slice(&(v | 0xc000_0000_0000_0000).to_be_bytes()),
    }
}

/// `sub_100148158` — returns `(value, consumed)`; `None` when the input is a
/// truncated prefix (the binary's incremental parser then waits for more).
pub fn get_varint(buf: &[u8]) -> Option<(u64, usize)> {
    let first = *buf.first()?;
    let len = 1usize << (first >> 6);
    if buf.len() < len {
        return None;
    }
    let mut v = (first & 0x3f) as u64;
    for &b in &buf[1..len] {
        v = (v << 8) | b as u64;
    }
    Some((v, len))
}

// --- H3 stream types (RFC 9114 §6.2) ---
pub const STREAM_CONTROL: u64 = 0x00;
pub const STREAM_QPACK_ENC: u64 = 0x02;
pub const STREAM_QPACK_DEC: u64 = 0x03;

// --- H3 frame types (RFC 9114 §7.2) ---
pub const FRAME_DATA: u64 = 0x00;
pub const FRAME_HEADERS: u64 = 0x01;
pub const FRAME_SETTINGS: u64 = 0x04;

// --- SETTINGS identifiers ---
pub const SETTINGS_QPACK_MAX_TABLE_CAPACITY: u64 = 0x01;
pub const SETTINGS_QPACK_BLOCKED_STREAMS: u64 = 0x07;
/// RFC 9297 — advertised so peers know DATAGRAM frames are welcome.
pub const SETTINGS_H3_DATAGRAM: u64 = 0x33;

/// `[varint type][varint len][payload]` — the only H3 framing primitive.
pub fn frame(typ: u64, payload: &[u8]) -> Vec<u8> {
    let mut out = Vec::with_capacity(payload.len() + 16);
    put_varint(&mut out, typ);
    put_varint(&mut out, payload.len() as u64);
    out.extend_from_slice(payload);
    out
}

/// The client's own SETTINGS body. nghttp3 defaults plus the session's
/// overrides: `qpack_max_dtable_capacity=4096` and `qpack_blocked_streams=100`
/// (`v26`/`v27` in `setupHTTP3`). Hysteria/http3/xhttp3/doq omit H3_DATAGRAM
/// (0x33) and use these two overrides. MASQUE has separate native settings.
/// and a peer that gates RFC 9297 demuxing on it (sing-box) would race its
/// H3 datagram reader against ours and kill the conn (ErrCodeDatagramError
/// 0x33 — observed on sing-box 1.14.1). Masque still prefixes its datagrams
/// with the quarter stream id exactly like the binary's
/// `masque_quic_send_datagram`.
pub fn settings_payload() -> Vec<u8> {
    let mut out = Vec::new();
    put_varint(&mut out, SETTINGS_QPACK_MAX_TABLE_CAPACITY);
    put_varint(&mut out, 4096);
    put_varint(&mut out, SETTINGS_QPACK_BLOCKED_STREAMS);
    put_varint(&mut out, 100);
    out
}

/// An incremental H3 frame reader for one stream's buffered bytes — pops one
/// complete `(type, payload)` frame at a time, `None` while truncated.
pub fn pop_frame(buf: &mut Vec<u8>) -> Option<(u64, Vec<u8>)> {
    let (typ, n1) = get_varint(buf)?;
    let (len, n2) = get_varint(&buf[n1..])?;
    let start = n1 + n2;
    let end = start.checked_add(len as usize)?;
    if buf.len() < end {
        return None;
    }
    let payload = buf[start..end].to_vec();
    buf.drain(..end);
    Some((typ, payload))
}

/// SETTINGS frame body → (id, value) pairs.
pub fn parse_settings(body: &[u8]) -> Vec<(u64, u64)> {
    let mut out = Vec::new();
    let mut rest = body;
    while !rest.is_empty() {
        let Some((id, n1)) = get_varint(rest) else {
            break;
        };
        rest = &rest[n1..];
        let Some((v, n2)) = get_varint(rest) else {
            break;
        };
        rest = &rest[n2..];
        out.push((id, v));
    }
    out
}

/// QPACK (RFC 9204): static table, dynamic table with encoder-stream
/// instruction processing, and a field-section decoder. Sending is always
/// literal or static-name-referenced — never dynamic — so no encoder stream
/// traffic originates from us.
pub mod qpack {
    use super::invalid_data;
    use crate::h2::hpack;
    use bytes::Bytes;
    use std::borrow::Cow;
    use std::collections::VecDeque;

    use std::io;

    /// RFC 9204 Appendix A — index N is `STATIC[N]`.
    pub const STATIC: &[(&str, &str)] = &[
        (":authority", ""),
        (":path", "/"),
        ("age", "0"),
        ("content-disposition", ""),
        ("content-length", "0"),
        ("cookie", ""),
        ("date", ""),
        ("etag", ""),
        ("if-modified-since", ""),
        ("if-none-match", ""),
        ("last-modified", ""),
        ("link", ""),
        ("location", ""),
        ("referer", ""),
        ("set-cookie", ""),
        (":method", "CONNECT"),
        (":method", "DELETE"),
        (":method", "GET"),
        (":method", "HEAD"),
        (":method", "OPTIONS"),
        (":method", "POST"),
        (":method", "PUT"),
        (":scheme", "http"),
        (":scheme", "https"),
        (":status", "103"),
        (":status", "200"),
        (":status", "304"),
        (":status", "404"),
        (":status", "503"),
        ("accept", "*/*"),
        ("accept", "application/dns-message"),
        ("accept-encoding", "gzip, deflate, br"),
        ("accept-ranges", "bytes"),
        ("access-control-allow-headers", "cache-control"),
        ("access-control-allow-headers", "content-type"),
        ("access-control-allow-origin", "*"),
        ("cache-control", "max-age=0"),
        ("cache-control", "max-age=2592000"),
        ("cache-control", "max-age=604800"),
        ("cache-control", "no-cache"),
        ("cache-control", "no-store"),
        ("cache-control", "public, max-age=31536000"),
        ("content-encoding", "br"),
        ("content-encoding", "gzip"),
        ("content-type", "application/dns-message"),
        ("content-type", "application/javascript"),
        ("content-type", "application/json"),
        ("content-type", "application/x-www-form-urlencoded"),
        ("content-type", "image/gif"),
        ("content-type", "image/jpeg"),
        ("content-type", "image/png"),
        ("content-type", "text/css"),
        ("content-type", "text/html; charset=utf-8"),
        ("content-type", "text/plain"),
        ("content-type", "text/plain;charset=utf-8"),
        ("range", "bytes=0-"),
        ("strict-transport-security", "max-age=31536000"),
        (
            "strict-transport-security",
            "max-age=31536000; includesubdomains",
        ),
        (
            "strict-transport-security",
            "max-age=31536000; includesubdomains; preload",
        ),
        ("vary", "accept-encoding"),
        ("vary", "origin"),
        ("x-content-type-options", "nosniff"),
        ("x-xss-protection", "1; mode=block"),
        (":status", "100"),
        (":status", "204"),
        (":status", "206"),
        (":status", "302"),
        (":status", "400"),
        (":status", "403"),
        (":status", "421"),
        (":status", "425"),
        (":status", "500"),
        ("accept-language", ""),
        ("access-control-allow-credentials", "FALSE"),
        ("access-control-allow-credentials", "TRUE"),
        ("access-control-allow-headers", "*"),
        ("access-control-allow-methods", "get"),
        ("access-control-allow-methods", "get, post, options"),
        ("access-control-allow-methods", "options"),
        ("access-control-expose-headers", "content-length"),
        ("access-control-request-headers", "content-type"),
        ("access-control-request-method", "get"),
        ("access-control-request-method", "post"),
        ("access-control-request-method", "options"),
        ("alt-svc", "clear"),
        ("authorization", ""),
        (
            "content-security-policy",
            "script-src 'none'; object-src 'none'; base-uri 'none'",
        ),
        ("early-data", "1"),
        ("expect-ct", ""),
        ("forwarded", ""),
        ("if-range", ""),
        ("origin", ""),
        ("purpose", "prefetch"),
        ("server", ""),
        ("timing-allow-origin", "*"),
        ("upgrade-insecure-requests", "1"),
        ("user-agent", ""),
        ("x-forwarded-for", ""),
        ("x-frame-options", "deny"),
        ("x-frame-options", "sameorigin"),
    ];

    // -- prefixed integers (RFC 9204 §4.1.1) --

    /// `Ok(None)` on truncation — a partial instruction/block stays buffered.
    fn get_int(buf: &[u8], off: &mut usize, mask: u8) -> io::Result<Option<u64>> {
        let Some(&first) = buf.get(*off) else {
            return Ok(None);
        };
        *off += 1;
        let mut value = (first & mask) as u64;
        if value < mask as u64 {
            return Ok(Some(value));
        }
        let mut shift = 0u32;
        loop {
            let Some(&b) = buf.get(*off) else {
                return Ok(None);
            };
            *off += 1;
            value += ((b & 0x7f) as u64) << shift;
            shift += 7;
            if b & 0x80 == 0 {
                return Ok(Some(value));
            }
            if shift > 56 {
                return Err(invalid_data("qpack: integer overflow"));
            }
        }
    }

    fn put_int(out: &mut Vec<u8>, prefix: u8, mask: u8, mut value: u64) {
        let max = mask as u64;
        if value < max {
            out.push(prefix | value as u8);
            return;
        }
        out.push(prefix | mask);
        value -= max;
        while value >= 128 {
            out.push((value as u8 & 0x7f) | 0x80);
            value >>= 7;
        }
        out.push(value as u8);
    }

    /// Our encoder never inserts dynamic entries. The peer may cancel an
    /// unreferenced stream, but cannot acknowledge a section or an insertion.
    pub fn feed_static_decoder(buf: &[u8]) -> io::Result<usize> {
        let mut off = 0;
        while off < buf.len() {
            if buf[off] & 0xc0 != 0x40 {
                return Err(invalid_data(
                    "qpack: feedback for nonexistent dynamic references",
                ));
            }
            let start = off;
            let Some(sid) = get_int(buf, &mut off, 0x3f)? else {
                return Ok(start);
            };
            if sid >= 1 << 62 {
                return Err(invalid_data("qpack: cancellation stream ID overflow"));
            }
        }
        Ok(off)
    }

    #[derive(Debug)]
    struct LiteralTooLarge;

    impl std::fmt::Display for LiteralTooLarge {
        fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
            f.write_str("qpack: literal exceeds native field limit")
        }
    }

    impl std::error::Error for LiteralTooLarge {}

    pub fn is_size_error(error: &io::Error) -> bool {
        error
            .get_ref()
            .is_some_and(|inner| inner.is::<LiteralTooLarge>())
    }

    /// Parse and bound an encoded string before buffering its body. Native
    /// nghttp3 read_request/read_encoder use 256/65536 plain-byte limits and
    /// 160/40960 Huffman-byte limits for names/values respectively.
    fn string_bytes<'a>(
        buf: &'a [u8],
        off: &mut usize,
        mask: u8,
    ) -> io::Result<Option<(&'a [u8], bool)>> {
        let Some(&first) = buf.get(*off) else {
            return Ok(None);
        };
        let huff = first & (mask + 1) != 0;
        let Some(len) = get_int(buf, off, mask)? else {
            return Ok(None);
        };
        let limit = match (mask == 0x7f, huff) {
            (false, false) => 256,
            (false, true) => 160,
            (true, false) => 65536,
            (true, true) => 40960,
        };
        if len > limit {
            return Err(io::Error::new(io::ErrorKind::InvalidData, LiteralTooLarge));
        }
        let Some(raw) = buf.get(*off..*off + len as usize) else {
            return Ok(None);
        };
        *off += len as usize;
        Ok(Some((raw, huff)))
    }

    fn get_field_bytes<'a>(
        buf: &'a [u8],
        off: &mut usize,
        mask: u8,
    ) -> io::Result<Option<Cow<'a, [u8]>>> {
        let Some((raw, huff)) = string_bytes(buf, off, mask)? else {
            return Ok(None);
        };
        if huff {
            hpack::huffman_decode(raw).map(|value| Some(Cow::Owned(value)))
        } else {
            Ok(Some(Cow::Borrowed(raw)))
        }
    }

    fn get_table_bytes(buf: &[u8], off: &mut usize, mask: u8) -> io::Result<Option<Bytes>> {
        Ok(get_field_bytes(buf, off, mask)?.map(|value| match value {
            Cow::Borrowed(raw) => Bytes::copy_from_slice(raw),
            Cow::Owned(raw) => Bytes::from(raw),
        }))
    }

    /// A field view borrows static/dynamic/literal octets. Only Huffman
    /// literals need a decoding allocation, owned until the caller is done.
    pub struct Field<'a> {
        pub name: Cow<'a, [u8]>,
        pub value: Cow<'a, [u8]>,
    }

    fn compatibility_text(value: Cow<'_, [u8]>) -> String {
        match value {
            Cow::Borrowed(bytes) => String::from_utf8_lossy(bytes).into_owned(),
            Cow::Owned(bytes) => String::from_utf8(bytes)
                .unwrap_or_else(|error| String::from_utf8_lossy(error.as_bytes()).into_owned()),
        }
    }

    fn put_str(out: &mut Vec<u8>, s: &[u8]) {
        put_int(out, 0, 0x7f, s.len() as u64);
        out.extend_from_slice(s);
    }

    /// Literal-only field-section encode: `00 00` prefix (Required Insert
    /// Count 0, Base 0 — we never reference the dynamic table), then for each
    /// field an indexed-static representation when the pair matches exactly,
    /// a literal-with-static-name-reference when only the name matches, else
    /// a literal-with-literal-name. Every peer accepts this.
    pub fn encode_block(fields: &[(&str, &str)]) -> Vec<u8> {
        let mut out = vec![0x00, 0x00];
        for &(name, value) in fields {
            if let Some(idx) = STATIC.iter().position(|&(n, v)| n == name && v == value) {
                // Indexed field line, static table: `1 T=1 idx(6+)`.
                put_int(&mut out, 0xc0, 0x3f, idx as u64);
                continue;
            }
            if let Some(idx) = STATIC.iter().position(|&(n, _)| n == name) {
                // Literal with name reference, static: `01 N=0 T=1 idx(4+)`.
                put_int(&mut out, 0x50, 0x0f, idx as u64);
            } else {
                // Literal with literal name: `001 N=0 H=0 namelen(3+)`.
                put_int(&mut out, 0x20, 0x07, name.len() as u64);
                out.extend_from_slice(name.as_bytes());
            }
            put_str(&mut out, value.as_bytes());
        }
        out
    }

    /// Locate one representation, including native literal-size checks,
    /// without decoding strings or copying dynamic-table entries.
    fn field_span(block: &[u8]) -> io::Result<Option<usize>> {
        let Some(&b) = block.first() else {
            return Ok(None);
        };
        let mut off = 0;
        if b & 0x80 != 0 {
            if get_int(block, &mut off, 0x3f)?.is_none() {
                return Ok(None);
            }
        } else if b & 0xc0 == 0x40 {
            if get_int(block, &mut off, 0x0f)?.is_none() {
                return Ok(None);
            }
            if string_bytes(block, &mut off, 0x7f)?.is_none() {
                return Ok(None);
            }
        } else if b & 0xf0 == 0x10 {
            if get_int(block, &mut off, 0x0f)?.is_none() {
                return Ok(None);
            }
        } else if b & 0x20 != 0 {
            if string_bytes(block, &mut off, 0x07)?.is_none() {
                return Ok(None);
            }
            if string_bytes(block, &mut off, 0x7f)?.is_none() {
                return Ok(None);
            }
        } else {
            if get_int(block, &mut off, 0x07)?.is_none() {
                return Ok(None);
            }
            if string_bytes(block, &mut off, 0x7f)?.is_none() {
                return Ok(None);
            }
        }
        Ok(Some(off))
    }

    /// The decoder side: dynamic table + encoder-instruction processor.
    /// `insert_count` counts every entry ever inserted (absolute indexing);
    /// `dropped` counts evicted ones, so the absolute index of `dyn_table[i]`
    /// (newest-first) is `insert_count - 1 - i`.
    pub struct Decoder {
        dyn_table: VecDeque<(Bytes, Bytes)>,
        dyn_size: usize,
        dyn_cap: usize,
        insert_count: u64,
        dropped: u64,
        max_cap: usize,
    }

    /// Resolve the wrapping insert count when the field section arrives,
    /// once. Retrying against a later table must not reinterpret its base.
    #[derive(Clone, Copy)]
    pub struct FieldPrefix {
        pub required_insert_count: u64,
        base: u64,
        offset: usize,
    }

    #[derive(Default)]
    pub struct PrefixState {
        required: Option<(u64, usize)>,
    }

    impl FieldPrefix {
        pub fn encoded_len(self) -> usize {
            self.offset
        }
    }

    impl Default for Decoder {
        fn default() -> Self {
            Self::new()
        }
    }

    impl Decoder {
        /// `max_cap` is the capacity we advertised in SETTINGS — the peer's
        /// `Set Dynamic Table Capacity` may not exceed it.
        pub fn new() -> Decoder {
            Self::with_max_capacity(4096)
        }

        pub(crate) fn with_max_capacity(max_cap: usize) -> Decoder {
            Decoder {
                dyn_table: VecDeque::new(),
                dyn_size: 0,
                dyn_cap: 0,
                insert_count: 0,
                dropped: 0,
                max_cap,
            }
        }

        fn entry_size(n: &[u8], v: &[u8]) -> usize {
            n.len() + v.len() + 32
        }

        fn evict(&mut self) {
            while self.dyn_size > self.dyn_cap {
                if let Some((n, v)) = self.dyn_table.pop_back() {
                    self.dyn_size -= Self::entry_size(&n, &v);
                    self.dropped += 1;
                } else {
                    self.dyn_size = 0;
                    break;
                }
            }
        }

        fn insert(&mut self, name: Bytes, value: Bytes) -> io::Result<()> {
            let sz = Self::entry_size(&name, &value);
            if sz > self.dyn_cap {
                return Err(invalid_data("qpack: entry exceeds dynamic table capacity"));
            }
            self.dyn_table.push_front((name, value));
            self.dyn_size += sz;
            self.insert_count += 1;
            self.evict();
            Ok(())
        }

        pub fn insert_count(&self) -> u64 {
            self.insert_count
        }

        fn field_get(&self, abs: u64, required: u64) -> io::Result<&(Bytes, Bytes)> {
            if abs >= required {
                return Err(invalid_data(
                    "qpack: reference exceeds required insert count",
                ));
            }
            self.dyn_get(abs)
        }

        /// Dynamic-table lookup by absolute index.
        fn dyn_get(&self, abs: u64) -> io::Result<&(Bytes, Bytes)> {
            if abs < self.dropped || abs >= self.insert_count {
                return Err(invalid_data("qpack: bad dynamic index"));
            }
            let pos = (self.insert_count - 1 - abs) as usize;
            self.dyn_table
                .get(pos)
                .ok_or_else(|| invalid_data("qpack: dynamic index evicted"))
        }

        /// Feed bytes received on the peer's QPACK *encoder* stream. Consumes
        /// complete instructions and returns how many bytes were used; the
        /// caller keeps the remainder buffered for the next call.
        pub fn feed_encoder(&mut self, buf: &[u8]) -> io::Result<usize> {
            let mut off = 0usize;
            while off < buf.len() {
                let start = off;
                let b = buf[off];
                if b & 0x80 != 0 {
                    // Insert with Name Reference: `1 T idx(6+)` then value.
                    let t = b & 0x40 != 0;
                    let Some(idx) = get_int(buf, &mut off, 0x3f)? else {
                        return Ok(start);
                    };
                    let name = if t {
                        STATIC
                            .get(idx as usize)
                            .map(|&(n, _)| Bytes::from_static(n.as_bytes()))
                            .ok_or_else(|| invalid_data("qpack: bad static name index"))?
                    } else {
                        if idx >= self.insert_count {
                            return Err(invalid_data("qpack: bad encoder name index"));
                        }
                        self.dyn_get(self.insert_count - 1 - idx)?.0.clone()
                    };
                    let Some(value) = get_table_bytes(buf, &mut off, 0x7f)? else {
                        return Ok(start);
                    };
                    self.insert(name, value)?;
                } else if b & 0x40 != 0 {
                    // Insert with Literal Name: `01 H namelen(5+) name H vlen(7+) val`.
                    let Some(name) = get_table_bytes(buf, &mut off, 0x1f)? else {
                        return Ok(start);
                    };
                    let Some(value) = get_table_bytes(buf, &mut off, 0x7f)? else {
                        return Ok(start);
                    };
                    self.insert(name, value)?;
                } else if b & 0x20 != 0 {
                    // Set Dynamic Table Capacity: `001 cap(5+)`.
                    let Some(cap) = get_int(buf, &mut off, 0x1f)? else {
                        return Ok(start);
                    };
                    if cap > self.max_cap as u64 {
                        return Err(invalid_data("qpack: capacity above advertised"));
                    }
                    self.dyn_cap = cap as usize;
                    self.evict();
                } else {
                    // Duplicate: `000 idx(5+)` — relative index.
                    let Some(rel) = get_int(buf, &mut off, 0x1f)? else {
                        return Ok(start);
                    };
                    if rel >= self.insert_count {
                        return Err(invalid_data("qpack: bad duplicate index"));
                    }
                    let (n, v) = self.dyn_get(self.insert_count - 1 - rel)?.clone();
                    self.insert(n, v)?;
                }
            }
            Ok(off)
        }

        /// Decode the two prefix integers of a field section: returns
        /// a stable prefix for subsequent retries. RFC 9204 §4.5.1.1.
        pub fn field_prefix(&self, block: &[u8]) -> io::Result<FieldPrefix> {
            self.field_prefix_opt(block)?
                .ok_or_else(|| invalid_data("qpack: truncated field prefix"))
        }

        pub fn field_prefix_opt(&self, block: &[u8]) -> io::Result<Option<FieldPrefix>> {
            self.field_prefix_incremental(block, &mut PrefixState::default())
        }

        /// Freeze RIC as soon as its integer is complete, even if Delta Base
        /// arrives later on a different QUIC packet from encoder progress.
        pub fn field_prefix_incremental(
            &self,
            block: &[u8],
            state: &mut PrefixState,
        ) -> io::Result<Option<FieldPrefix>> {
            let (req_ic, mut off) = match state.required {
                Some(value) => value,
                None => {
                    let mut off = 0;
                    let Some(encoded) = get_int(block, &mut off, 0xff)? else {
                        return Ok(None);
                    };
                    let value = (self.reconstruct_required(encoded)?, off);
                    state.required = Some(value);
                    value
                }
            };
            let Some(&sign_byte) = block.get(off) else {
                return Ok(None);
            };
            let sign = sign_byte & 0x80 != 0;
            let Some(base_delta) = get_int(block, &mut off, 0x7f)? else {
                return Ok(None);
            };
            let base = if sign {
                if base_delta >= req_ic {
                    return Err(invalid_data("qpack: base underflow"));
                }
                req_ic - base_delta - 1
            } else {
                req_ic
                    .checked_add(base_delta)
                    .ok_or_else(|| invalid_data("qpack: base overflow"))?
            };
            Ok(Some(FieldPrefix {
                required_insert_count: req_ic,
                base,
                offset: off,
            }))
        }

        fn reconstruct_required(&self, enc_ic: u64) -> io::Result<u64> {
            let max_entries = self.max_cap as u64 / 32;
            let full_range = 2 * max_entries;
            let req_ic = if enc_ic == 0 {
                0
            } else {
                if enc_ic > full_range {
                    return Err(invalid_data("qpack: insert count out of range"));
                }
                let max_value = self.insert_count + max_entries;
                let max_wrapped = max_value / full_range * full_range;
                let mut ric = max_wrapped + enc_ic - 1;
                if ric > max_value {
                    if ric <= full_range {
                        return Err(invalid_data("qpack: insert count underflow"));
                    }
                    ric -= full_range;
                }
                if ric == 0 {
                    return Err(invalid_data("qpack: zero required insert count"));
                }
                ric
            };
            Ok(req_ic)
        }

        /// Decode a complete field section (HEADERS frame payload),
        /// reporting `Ok(None)` when the section is blocked on encoder
        /// inserts that haven't arrived yet (RFC 9204 §2.2.1 — stash the
        /// block and retry after `feed_encoder` consumes more instructions).
        pub fn decode_block_opt(
            &mut self,
            block: &[u8],
        ) -> io::Result<Option<Vec<(String, String)>>> {
            self.decode_prefixed(block, self.field_prefix(block)?)
        }

        /// Decode a complete field section (HEADERS frame payload).
        pub fn decode_block(&mut self, block: &[u8]) -> io::Result<Vec<(String, String)>> {
            self.decode_block_opt(block)?
                .ok_or_else(|| invalid_data("qpack: field section blocked on inserts"))
        }

        /// `prefix` belongs to these same bytes, parsed on first receipt.
        pub fn decode_prefixed(
            &self,
            block: &[u8],
            prefix: FieldPrefix,
        ) -> io::Result<Option<Vec<(String, String)>>> {
            if prefix.required_insert_count > self.insert_count {
                return Ok(None);
            }
            let mut off = prefix.offset;
            let mut out = Vec::new();
            while off < block.len() {
                let (used, field) = self
                    .decode_field(&block[off..], prefix)?
                    .ok_or_else(|| invalid_data("qpack: truncated field"))?;
                off += used;
                out.push((
                    compatibility_text(field.name),
                    compatibility_text(field.value),
                ));
            }
            Ok(Some(out))
        }

        /// Decode one field without copying uncompressed input or table
        /// entries. The borrowed view cannot outlive the decoder/read buffer.
        pub fn decode_field<'a>(
            &'a self,
            block: &'a [u8],
            prefix: FieldPrefix,
        ) -> io::Result<Option<(usize, Field<'a>)>> {
            let Some(used) = field_span(block)? else {
                return Ok(None);
            };
            if prefix.required_insert_count > self.insert_count {
                return Ok(None);
            }
            let req_ic = prefix.required_insert_count;
            let base = prefix.base;
            let b = block[0];
            let mut off = 0;
            let field = if b & 0x80 != 0 {
                let idx = get_int(block, &mut off, 0x3f)?.unwrap();
                if b & 0x40 != 0 {
                    let &(name, value) = STATIC
                        .get(idx as usize)
                        .ok_or_else(|| invalid_data("qpack: bad static index"))?;
                    Field {
                        name: Cow::Borrowed(name.as_bytes()),
                        value: Cow::Borrowed(value.as_bytes()),
                    }
                } else {
                    if idx >= base {
                        return Err(invalid_data("qpack: bad dynamic index"));
                    }
                    let (name, value) = self.field_get(base - 1 - idx, req_ic)?;
                    Field {
                        name: Cow::Borrowed(name),
                        value: Cow::Borrowed(value),
                    }
                }
            } else if b & 0xc0 == 0x40 {
                let idx = get_int(block, &mut off, 0x0f)?.unwrap();
                let name = if b & 0x10 != 0 {
                    STATIC
                        .get(idx as usize)
                        .map(|&(name, _)| name.as_bytes())
                        .ok_or_else(|| invalid_data("qpack: bad static name index"))?
                } else {
                    if idx >= base {
                        return Err(invalid_data("qpack: bad dynamic name index"));
                    }
                    self.field_get(base - 1 - idx, req_ic)?.0.as_ref()
                };
                let value = get_field_bytes(block, &mut off, 0x7f)?.unwrap();
                Field {
                    name: Cow::Borrowed(name),
                    value,
                }
            } else if b & 0xf0 == 0x10 {
                let idx = get_int(block, &mut off, 0x0f)?.unwrap();
                let absolute = base
                    .checked_add(idx)
                    .ok_or_else(|| invalid_data("qpack: post-base overflow"))?;
                let (name, value) = self.field_get(absolute, req_ic)?;
                Field {
                    name: Cow::Borrowed(name),
                    value: Cow::Borrowed(value),
                }
            } else if b & 0x20 != 0 {
                let name = get_field_bytes(block, &mut off, 0x07)?.unwrap();
                let value = get_field_bytes(block, &mut off, 0x7f)?.unwrap();
                Field { name, value }
            } else {
                let idx = get_int(block, &mut off, 0x07)?.unwrap();
                let absolute = base
                    .checked_add(idx)
                    .ok_or_else(|| invalid_data("qpack: post-base overflow"))?;
                let name = self.field_get(absolute, req_ic)?.0.as_ref();
                let value = get_field_bytes(block, &mut off, 0x7f)?.unwrap();
                Field {
                    name: Cow::Borrowed(name),
                    value,
                }
            };
            Ok(Some((used, field)))
        }
    }
}

#[cfg(test)]
mod tests {
    use super::qpack;
    use super::*;

    #[test]
    fn varint_round_trips_all_widths() {
        for v in [
            0u64,
            1,
            63,
            64,
            1025,
            0x3fff,
            0x4000,
            0x3fff_ffff,
            0x4000_0000,
            u64::MAX >> 2,
        ] {
            let mut buf = Vec::new();
            put_varint(&mut buf, v);
            assert_eq!(buf.len(), varint_len(v));
            assert_eq!(get_varint(&buf), Some((v, buf.len())));
        }
        // The Hysteria2 request id 0x401 encodes as the binary's `44 01`.
        let mut buf = Vec::new();
        put_varint(&mut buf, 0x401);
        assert_eq!(buf, [0x44, 0x01]);
        // Truncated prefix decodes as incomplete.
        assert_eq!(get_varint(&[0x44]), None);
    }

    #[test]
    fn frame_round_trip() {
        let f = frame(FRAME_HEADERS, b"abc");
        assert_eq!(f, [0x01, 0x03, b'a', b'b', b'c']);
        let mut buf = f.clone();
        buf.extend_from_slice(&f);
        let (t, p) = pop_frame(&mut buf).unwrap();
        assert_eq!((t, p.as_slice()), (FRAME_HEADERS, &b"abc"[..]));
        assert_eq!(pop_frame(&mut buf).unwrap().0, FRAME_HEADERS);
        assert!(pop_frame(&mut buf).is_none());
    }

    #[test]
    fn qpack_encode_uses_static_and_literal() {
        let block = qpack::encode_block(&[
            (":method", "POST"),
            (":scheme", "https"),
            (":authority", "hysteria"),
            (":path", "/auth"),
            ("hysteria-auth", "pw"),
        ]);
        assert_eq!(&block[..2], &[0, 0]);
        // `:method POST` = static idx 20 → 0xC0|20 = 0xD4; `:scheme https`
        // idx 23 → 0xD7; `:authority` name-ref idx 0 → 0x50 + value;
        // `:path` name-ref idx 1 → 0x51 + "/auth"; literal name follows.
        let mut dec = qpack::Decoder::new();
        let fields = dec.decode_block(&block).unwrap();
        assert_eq!(
            fields,
            vec![
                (":method".to_string(), "POST".to_string()),
                (":scheme".to_string(), "https".to_string()),
                (":authority".to_string(), "hysteria".to_string()),
                (":path".to_string(), "/auth".to_string()),
                ("hysteria-auth".to_string(), "pw".to_string()),
            ]
        );
    }

    #[test]
    fn qpack_decode_dynamic_via_encoder_stream() {
        let mut dec = qpack::Decoder::new();
        // Encoder sets capacity then inserts `hysteria-udp: true` literally.
        let mut instr = Vec::new();
        // Set Dynamic Table Capacity: `001xxxxx` 5-bit prefix → 100 = 31+69.
        instr.extend_from_slice(&[0x3f, 0x45]);
        // Insert with literal name: `01 H=0 namelen(5+)` namelen=12 <31.
        instr.push(0x40 | 12);
        instr.extend_from_slice(b"hysteria-udp");
        instr.push(0x04);
        instr.extend_from_slice(b"true");
        assert_eq!(dec.feed_encoder(&instr).unwrap(), instr.len());
        // Field block: EncodedInsertCount = RIC mod FullRange + 1 = 2,
        // S=1 delta=0 → base=0; post-base idx 0 = abs 0.
        let block = [0x02, 0x80, 0x10];
        let fields = dec.decode_block(&block).unwrap();
        assert_eq!(
            fields,
            vec![("hysteria-udp".to_string(), "true".to_string())]
        );
    }
}
