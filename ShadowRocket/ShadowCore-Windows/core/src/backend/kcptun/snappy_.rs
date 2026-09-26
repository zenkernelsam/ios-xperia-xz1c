//! `DLWSnappyStreamReader`/`DLWSnappyStreamWriter` — golang/snappy's
//! *framed* stream format, used when `nocomp = 0`:
//!
//!   chunk: `[id u8][len u24 LE][masked crc32c u32 (absent on 0xff)][data]`
//!   `0xff` stream identifier — always first, payload `"sNaPpY"`.
//!   `0x00` compressed chunk, `0x01` literal chunk — payload ≤ 65536.
//!   masked crc32c: `rotate_right(crc, 15) + 0xa282ead8` over the
//!   *uncompressed* payload.
//!
//! Writer and reader both keep state across `ikcp_recv` boundaries.

const STREAM_ID: &[u8] = b"sNaPpY";
const MAX_PAYLOAD: usize = 65536;

fn masked_crc32c(data: &[u8]) -> u32 {
    let crc = crc32c::crc32c(data);
    crc.rotate_right(15).wrapping_add(0xa282ead8)
}

/// `DLWSnappyStreamWriter` — `write` → framed chunks into `out`.
pub(crate) struct SnappyWriter {
    wrote_id: bool,
}

impl SnappyWriter {
    pub fn new() -> SnappyWriter {
        SnappyWriter { wrote_id: false }
    }

    /// Frame `src` into `out` (grows it). First call emits the identifier.
    pub fn write(&mut self, src: &[u8], out: &mut Vec<u8>) {
        if !self.wrote_id {
            out.push(0xff);
            out.extend_from_slice(&(STREAM_ID.len() as u32).to_le_bytes()[..3]);
            out.extend_from_slice(STREAM_ID);
            self.wrote_id = true;
        }
        for mut chunk in src.chunks(MAX_PAYLOAD) {
            // snap expects the uncompressed payload.
            let compressed = snap::raw::Encoder::new()
                .compress_vec(chunk)
                .unwrap_or_default();
            let (id, payload): (u8, &[u8]) = if compressed.len() < chunk.len() {
                (0x00, &compressed)
            } else {
                (0x01, chunk)
            };
            let _ = &mut chunk;
            out.push(id);
            // length = payload + 4 (crc field included).
            let l = (payload.len() + 4) as u32;
            out.extend_from_slice(&l.to_le_bytes()[..3]);
            out.extend_from_slice(&masked_crc32c(chunk).to_le_bytes());
            out.extend_from_slice(payload);
        }
    }
}

/// `DLWSnappyStreamReader` — `input` accepts arbitrary slices; decoded
/// bytes accumulate in `drain`.
pub(crate) struct SnappyReader {
    buf: Vec<u8>,
    saw_id: bool,
}

impl SnappyReader {
    pub fn new() -> SnappyReader {
        SnappyReader {
            buf: Vec::new(),
            saw_id: false,
        }
    }

    /// Feed a slice; returns the newly decoded payload bytes (or the input
    /// verbatim when it is not a framed stream — `kcpNoop`'s nocomp path
    /// never reaches here).
    pub fn input(&mut self, data: &[u8], out: &mut Vec<u8>) -> Result<(), ()> {
        self.buf.extend_from_slice(data);
        loop {
            if self.buf.len() < 4 {
                return Ok(());
            }
            let id = self.buf[0];
            let len = (self.buf[1] as usize)
                | ((self.buf[2] as usize) << 8)
                | ((self.buf[3] as usize) << 16);
            if id == 0xff {
                if self.buf.len() < 4 + len {
                    return Ok(());
                }
                if len != 6 || &self.buf[4..10] != STREAM_ID {
                    return Err(());
                }
                self.buf.drain(..4 + len);
                self.saw_id = true;
                continue;
            }
            // all other chunks carry the 4-byte masked crc32c.
            if self.buf.len() < 4 + len || len < 4 {
                return if self.buf.len() > 8 * 1024 * 1024 {
                    Err(())
                } else {
                    Ok(())
                };
            }
            let crc = u32::from_le_bytes(self.buf[4..8].try_into().unwrap());
            let payload = &self.buf[8..4 + len];
            match id {
                0x00 => {
                    let raw = snap::raw::Decoder::new()
                        .decompress_vec(payload)
                        .map_err(|_| ())?;
                    if masked_crc32c(&raw) != crc {
                        return Err(());
                    }
                    out.extend_from_slice(&raw);
                }
                0x01 => {
                    if masked_crc32c(payload) != crc {
                        return Err(());
                    }
                    out.extend_from_slice(payload);
                }
                0x02..=0x7f => {
                    // reserved: skip (they're still length-framed).
                }
                _ => return Err(()), // 0x80.. skippable-with-checksum: kcp-go drops them
            }
            let used = 4 + len;
            self.buf.drain(..used);
        }
    }
}
