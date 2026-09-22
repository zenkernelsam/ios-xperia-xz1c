//! Snell v6's record layer, in the two modes that do not shape: `unshaped` and `unsafe-raw`.
//!
//! v6 is the generation that adds two things to v5: the *shaped* records of its `default` mode (a
//! profile-derived mix of padding, chunk sizes and salt shuffling) and the `ConnectV2` reuse session.
//! What is here is the part of v6 that is neither: the records themselves. They are v5's primitives
//! under a wider cap - the same seven-byte header, the same `seal`/`IncreaseNonce` discipline, the
//! same salt and key derivation - with two differences that are the whole of these two modes:
//!
//! - the payload length may use its whole sixteen bits (`0xffff`, against v5's `0x3fff`);
//! - nothing is shaped: no padding, and therefore no byte swap with it.
//!
//! `unsafe-raw` goes further and drops the key entirely: the header travels in clear beside a clear
//! payload. That is what its name says, and it is why it exists - a node that will not answer can be
//! asked, and the answer read, without a key in the way.
//!
//! Evidence: `sing-snell/snellv6/record.go` (`putHeader`, `parseHeader`, the `unshaped` writer and
//! reader, the `raw` ones) and the engine's `-[DLWSnellBackend v6Mode]`, which reads the same three
//! mode names. The peer is sing-box's `snell` inbound with `version: 6` and the matching `mode` (see
//! `scripts/interop.sh`).
//!
//! Not here: the `default` mode's profile, which is not a variation on these records but a second
//! layer over them. `Mode::Shaped` is its name and `crate::snell_v6_shaped` is where it lives; the
//! writer and reader in this module refuse it by name rather than pretending v6 is one thing.

use std::ops::Range;

use crate::cipher::Dispatch;
use crate::snell;

/// The most one v6 record carries: the whole of what the seven-byte length field can say.
pub const MAX_PAYLOAD: usize = 0xffff;

/// The header, the tag and the counter are the v5 ones: v6 did not change them.
const HEADER_PLAIN: usize = snell::HEADER_PLAIN;
const HEADER_CIPHER: usize = snell::HEADER_CIPHER;
const TAG: usize = snell::TAG;
const NONCE: usize = snell::NONCE;
/// The salt's length; the salt itself is the same derivation as v5's.
pub const SALT: usize = snell::SALT;
const HEADER_VERSION: u8 = snell::HEADER_VERSION;

/// The three modes of v6, which is what `v6_mode=` names.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Mode {
    /// The default: these records with the profile's shaping over them - a salt *block*, a per-record
    /// prefix and padding, and the byte mix between the padding and the payload's ciphertext. It is
    /// `crate::snell_v6_shaped`, and the layer below refuses to be built in this mode.
    Shaped,
    /// Sealed records with a salt of their own, and no shaping at all.
    Unshaped,
    /// A clear header with a clear payload beside it, and no key: Surge's own name for it.
    UnsafeRaw,
}

impl Mode {
    /// The mode `v6_mode=` names, read the way the engine's `v6Mode` and the peer's `ParseMode` read
    /// it: nothing said or `default` is the shaped one, and the other two are `unshaped` and
    /// `unsafe-raw` (or `unsafe_raw`, or `raw`).
    pub fn parse(name: &str) -> Result<Mode, String> {
        match name.trim().to_ascii_lowercase().as_str() {
            "" | "default" | "shaped" => Ok(Mode::Shaped),
            "unshaped" => Ok(Mode::Unshaped),
            "unsafe-raw" | "unsafe_raw" | "raw" => Ok(Mode::UnsafeRaw),
            other => Err(format!(
                "Snell v6 has no mode called {other:?}: its modes are default (shaped), unshaped and \
                 unsafe-raw"
            )),
        }
    }

    pub fn name(&self) -> &'static str {
        match self {
            Mode::Shaped => "default",
            Mode::Unshaped => "unshaped",
            Mode::UnsafeRaw => "unsafe-raw",
        }
    }

    /// Whether the records are sealed - which is also whether the connection carries a salt, and
    /// whether its payloads have a tag.
    pub fn sealed(&self) -> bool {
        !matches!(self, Mode::UnsafeRaw)
    }
}

/// One record's shape, read out of its header.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Record {
    pub payload: usize,
}

impl Record {
    /// How many bytes the record takes on the wire.
    ///
    /// An empty record is the *header alone*: that is what the end of a stream is, and it is why this
    /// is not `header + payload + tag` for every payload including zero.
    pub fn total(&self, sealed: bool) -> usize {
        if sealed {
            if self.payload == 0 {
                HEADER_CIPHER
            } else {
                HEADER_CIPHER + self.payload + TAG
            }
        } else {
            HEADER_PLAIN + self.payload
        }
    }

    fn header_len(sealed: bool) -> usize {
        if sealed {
            HEADER_CIPHER
        } else {
            HEADER_PLAIN
        }
    }
}

/// The sending half: one key and one counter for `unshaped`, and nothing at all for `unsafe-raw`.
pub struct Writer {
    mode: Mode,
    /// `None` in `unsafe-raw`, which is the mode's whole definition.
    cipher: Option<Dispatch>,
    nonce: [u8; NONCE],
}

impl Writer {
    pub fn new(mode: Mode, key: &[u8; 16]) -> Result<Writer, String> {
        let cipher =
            match mode {
                Mode::Shaped => return Err(
                    "Snell v6's shaped mode is not this writer: it takes a psk and the salt block \
                     rather than a key, and it is `snell_v6_shaped::ShapedWriter`"
                        .to_string(),
                ),
                Mode::Unshaped => Some(Dispatch::by_name(snell::CIPHER, key)?),
                Mode::UnsafeRaw => None,
            };
        Ok(Writer {
            mode,
            cipher,
            nonce: [0u8; NONCE],
        })
    }

    /// The salt precedes the first record, and only when the records are sealed.
    pub fn needs_salt(&self) -> bool {
        self.mode.sealed()
    }

    /// Append the salt (when there is one) and then the first record's worth of the stream.
    pub fn seal_first(&mut self, out: &mut Vec<u8>, salt: &[u8; SALT], payload: &[u8], now: u64) {
        if self.needs_salt() {
            out.extend_from_slice(salt);
        }
        self.seal(out, payload, now);
    }

    /// Append records for the rest of the stream.
    pub fn seal(&mut self, out: &mut Vec<u8>, payload: &[u8], _now: u64) {
        let mut rest = payload;
        while !rest.is_empty() {
            let n = rest.len().min(MAX_PAYLOAD);
            self.record(out, &rest[..n]);
            rest = &rest[n..];
        }
    }

    /// The end of the stream: a record that carries nothing.
    pub fn seal_end(&mut self, out: &mut Vec<u8>, _now: u64) {
        self.record(out, &[]);
    }

    fn record(&mut self, out: &mut Vec<u8>, payload: &[u8]) {
        let mut header = [0u8; HEADER_PLAIN];
        header[0] = HEADER_VERSION;
        header[5..7].copy_from_slice(&(payload.len() as u16).to_be_bytes());
        match &mut self.cipher {
            Some(cipher) => {
                cipher.set_iv(&self.nonce).expect("twelve bytes is a nonce");
                let sealed = cipher
                    .seal(&header)
                    .expect("a record header seals under a twelve-byte nonce");
                out.extend_from_slice(&sealed);
                snell::increase_nonce(&mut self.nonce);
                if payload.is_empty() {
                    // The end record is the header and nothing else, which is the reference writer's
                    // own zero chunk.
                    return;
                }
                cipher.set_iv(&self.nonce).expect("twelve bytes is a nonce");
                let sealed = cipher
                    .seal(payload)
                    .expect("a record payload seals under a twelve-byte nonce");
                out.extend_from_slice(&sealed);
                snell::increase_nonce(&mut self.nonce);
            }
            None => {
                out.extend_from_slice(&header);
                out.extend_from_slice(payload);
            }
        }
    }
}

/// The receiving half: the same two shapes, read.
pub struct Reader {
    mode: Mode,
    cipher: Option<Dispatch>,
    nonce: [u8; NONCE],
}

impl Reader {
    /// A reader for an unsealed mode, which needs no key at all.
    pub fn raw() -> Reader {
        Reader {
            mode: Mode::UnsafeRaw,
            cipher: None,
            nonce: [0u8; NONCE],
        }
    }

    /// A reader for the sealed mode. Its key comes from the salt the peer sends first, so it is built
    /// once that salt has been taken off the wire - the same order the v5 direction uses.
    pub fn unshaped(key: &[u8; 16]) -> Result<Reader, String> {
        Ok(Reader {
            mode: Mode::Unshaped,
            cipher: Some(Dispatch::by_name(snell::CIPHER, key)?),
            nonce: [0u8; NONCE],
        })
    }

    pub fn mode(&self) -> Mode {
        self.mode
    }

    /// Read a record's header **without consuming it**, so a record that has only partly arrived can
    /// be waited for rather than mis-parsed: the counter is not spent by a record that is not here.
    pub fn peek(&mut self, buf: &[u8]) -> Result<Option<Record>, String> {
        if buf.len() < Record::header_len(self.mode.sealed()) {
            return Ok(None);
        }
        let plain = match &mut self.cipher {
            Some(cipher) => {
                // The header is probed with a *copy* of the counter's bytes: the cipher's own counter
                // is set from this layer's before every operation, so a probe costs nothing.
                let mut body = buf[..HEADER_PLAIN].to_vec();
                let tag = &buf[HEADER_PLAIN..HEADER_CIPHER];
                cipher
                    .set_iv(&self.nonce)
                    .map_err(|e| format!("snell v6: {e}"))?;
                match cipher.open_detached(&mut body, tag) {
                    Ok(true) => body,
                    Ok(false) => {
                        return Err("snell v6: the record header did not authenticate".to_string())
                    }
                    Err(e) => return Err(format!("snell v6: {e}")),
                }
            }
            None => buf[..HEADER_PLAIN].to_vec(),
        };
        if plain[0] != HEADER_VERSION {
            return Err(format!(
                "snell v6: unknown record version {:#04x}",
                plain[0]
            ));
        }
        if plain[1] != 0 || plain[2] != 0 {
            return Err("snell v6: the record's reserved bytes are not zero".to_string());
        }
        if plain[3] != 0 || plain[4] != 0 {
            return Err("snell v6: this mode's records never carry padding".to_string());
        }
        Ok(Some(Record {
            payload: u16::from_be_bytes([plain[5], plain[6]]) as usize,
        }))
    }

    /// Open the record [`Reader::peek`] described, in place, and say where its plaintext is. An empty
    /// payload is the end of the stream, which the caller reads as it sees fit.
    pub fn open(&mut self, buf: &mut [u8], record: Record) -> Result<Range<usize>, String> {
        let total = record.total(self.mode.sealed());
        if buf.len() < total {
            return Err("snell v6: the record is not all here".to_string());
        }
        let payload_at = Record::header_len(self.mode.sealed());
        match &mut self.cipher {
            Some(cipher) => {
                // The header's own counter, and the end record stops here: it has no payload and no
                // tag, so it spends one step rather than two.
                cipher
                    .set_iv(&self.nonce)
                    .map_err(|e| format!("snell v6: {e}"))?;
                snell::increase_nonce(&mut self.nonce);
                if record.payload == 0 {
                    return Ok(payload_at..payload_at);
                }
                // The payload has its own counter, and it is the next one: setting the IV is how this
                // layer says which step of the sequence an operation belongs to.
                cipher
                    .set_iv(&self.nonce)
                    .map_err(|e| format!("snell v6: {e}"))?;
                let plain = match cipher.open(&buf[payload_at..total]) {
                    Ok(Some(plain)) => plain,
                    Ok(None) => return Err("snell v6: the record did not authenticate".to_string()),
                    Err(e) => return Err(format!("snell v6: {e}")),
                };
                let n = plain.len();
                buf[payload_at..payload_at + n].copy_from_slice(&plain);
                snell::increase_nonce(&mut self.nonce);
                Ok(payload_at..payload_at + n)
            }
            None => Ok(payload_at..payload_at + record.payload),
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn salt() -> [u8; SALT] {
        let mut salt = [0u8; SALT];
        for (index, byte) in salt.iter_mut().enumerate() {
            *byte = index as u8;
        }
        salt
    }

    fn unhex(text: &str) -> Vec<u8> {
        (0..text.len() / 2)
            .map(|i| u8::from_str_radix(&text[i * 2..i * 2 + 2], 16).expect("hex"))
            .collect()
    }

    /// v6 did not change the header or the AEAD, so a sealed four-byte record is the *same bytes* the
    /// Go peer prints for the same key and counter - which is what makes this a cross-check of the
    /// discipline (header under one counter, payload under the next) rather than of one GCM.
    #[test]
    fn an_unshaped_record_is_the_bytes_the_peer_prints() {
        let key = snell::derive_key(b"shadowcore-interop", &salt()).expect("the kdf");
        let mut wire = Vec::new();
        Writer::new(Mode::Unshaped, &key)
            .expect("writer")
            .seal_first(&mut wire, &salt(), &[0x01, 0x01, 0x00, 0x01], 0);
        assert_eq!(wire.len(), SALT + HEADER_CIPHER + 4 + TAG);
        assert_eq!(&wire[..SALT], &salt()[..], "the salt goes in front");
        assert_eq!(
            wire[SALT..SALT + HEADER_CIPHER].to_vec(),
            unhex("7eb8fde4f30be158da169d368d94f3e06266dc3a3385b2"),
            "the sealed header"
        );
        assert_eq!(
            wire[SALT + HEADER_CIPHER..].to_vec(),
            unhex("27e17ea4fab8cd340dd6f877b1b0fe11ec27ec7a"),
            "the sealed payload"
        );
    }

    /// A v6 record may use the whole length field, which is the one thing these modes widen.
    #[test]
    fn a_record_carries_the_whole_sixteen_bit_length() {
        let key = [7u8; 16];
        let payload = vec![0x5au8; MAX_PAYLOAD + 10];
        let mut wire = Vec::new();
        let mut writer = Writer::new(Mode::Unshaped, &key).expect("writer");
        writer.seal_first(&mut wire, &[0u8; SALT], &payload, 0);

        // Walking it back with the reader is also what says the split is the one written.
        let mut reader = Reader::unshaped(&key).expect("reader");
        let mut buf = wire[SALT..].to_vec();
        let first = reader.peek(&buf).expect("header").expect("all here");
        assert_eq!(first.payload, MAX_PAYLOAD);
        assert_eq!(first.total(true), HEADER_CIPHER + MAX_PAYLOAD + TAG);
        let range = reader.open(&mut buf, first).expect("opens");
        assert_eq!(buf[range].len(), MAX_PAYLOAD);
        let second = reader
            .peek(&buf[first.total(true)..])
            .expect("header")
            .expect("all here");
        assert_eq!(second.payload, 10, "and the rest is a record of its own");
    }

    /// The end of a stream is the header alone: no payload, and therefore no tag.
    #[test]
    fn the_end_record_is_the_header_alone() {
        let key = [3u8; 16];
        let mut writer = Writer::new(Mode::Unshaped, &key).expect("writer");
        let mut wire = Vec::new();
        writer.seal_first(&mut wire, &[0u8; SALT], b"body", 0);
        let body = wire.len();
        writer.seal_end(&mut wire, 0);
        assert_eq!(wire.len() - body, HEADER_CIPHER, "no payload and no tag");

        let mut reader = Reader::unshaped(&key).expect("reader");
        let mut buf = wire[SALT..].to_vec();
        let first = reader.peek(&buf).expect("header").expect("all here");
        let _ = reader.open(&mut buf, first).expect("opens");
        let at = first.total(true);
        let end = reader.peek(&buf[at..]).expect("header").expect("all here");
        assert_eq!(end.payload, 0, "the end of the stream");
        assert_eq!(end.total(true), HEADER_CIPHER);
        let range = reader.open(&mut buf[at..], end).expect("opens");
        assert!(range.is_empty());
    }

    /// `unsafe-raw` is what its name says: a clear header beside a clear payload, and no key - which
    /// is why it carries no salt either.
    #[test]
    fn unsafe_raw_is_a_clear_header_and_a_clear_payload() {
        let mut writer = Writer::new(Mode::UnsafeRaw, &[0u8; 16]).expect("writer");
        assert!(
            !writer.needs_salt(),
            "no key, so no salt to derive one from"
        );
        let mut wire = Vec::new();
        writer.seal_first(&mut wire, &[0u8; SALT], b"in the clear", 0);
        assert_eq!(
            wire.len(),
            HEADER_PLAIN + 12,
            "a header and the bytes themselves"
        );
        assert_eq!(wire[0], HEADER_VERSION);
        assert_eq!(u16::from_be_bytes([wire[5], wire[6]]) as usize, 12);
        assert_eq!(&wire[HEADER_PLAIN..], b"in the clear");

        let mut reader = Reader::raw();
        let mut buf = wire.clone();
        let record = reader.peek(&buf).expect("header").expect("all here");
        assert_eq!(record.payload, 12);
        assert_eq!(record.total(false), HEADER_PLAIN + 12);
        let range = reader.open(&mut buf, record).expect("opens");
        assert_eq!(&buf[range], b"in the clear");
        writer.seal_end(&mut wire, 0);
        assert_eq!(
            wire.len() - (HEADER_PLAIN + 12),
            HEADER_PLAIN,
            "and its end record is the header alone too"
        );
    }

    /// A record that has only partly arrived is waited for, and waiting costs nothing: the counter is
    /// not spent on a header that was only probed.
    #[test]
    fn a_partial_record_is_waited_for_and_the_counter_is_not_spent() {
        let key = [9u8; 16];
        let mut wire = Vec::new();
        Writer::new(Mode::Unshaped, &key)
            .expect("writer")
            .seal_first(&mut wire, &[0u8; SALT], b"a whole record", 0);
        let mut reader = Reader::unshaped(&key).expect("reader");
        assert!(
            reader
                .peek(&wire[SALT..SALT + 10])
                .expect("no error")
                .is_none(),
            "ten bytes is not a header"
        );
        let mut buf = wire[SALT..].to_vec();
        let record = reader.peek(&buf).expect("header").expect("all here");
        let range = reader.open(&mut buf, record).expect("opens");
        assert_eq!(
            &buf[range], b"a whole record",
            "the counter was still unspent"
        );
    }

    /// The three modes are all named here, and the shaped one is named *pointedly*: it is a layer over
    /// these records rather than a variation on them, and it is the one a node gets by saying nothing.
    #[test]
    fn the_modes_are_all_three_and_the_shaped_one_is_the_default() {
        assert_eq!(Mode::parse("unshaped").expect("unshaped"), Mode::Unshaped);
        assert_eq!(Mode::parse("unsafe-raw").expect("raw"), Mode::UnsafeRaw);
        assert_eq!(Mode::parse("unsafe_raw").expect("raw"), Mode::UnsafeRaw);
        assert_eq!(Mode::parse("RAW").expect("raw"), Mode::UnsafeRaw);
        for nothing in ["", "default", "shaped", "DEFAULT"] {
            assert_eq!(
                Mode::parse(nothing).expect("the shaped default"),
                Mode::Shaped,
                "{nothing:?} is the shaped one"
            );
        }
        let e = Mode::parse("quic").expect_err("not a mode");
        assert!(e.contains("unshaped"), "got: {e}");
        assert!(Mode::Shaped.sealed());
        assert!(Mode::Unshaped.sealed());
        assert!(!Mode::UnsafeRaw.sealed());
        // And the layer below refuses to be built in the mode whose shaping is not its own.
        let e = Writer::new(Mode::Shaped, &[0u8; 16])
            .err()
            .expect("not this writer");
        assert!(e.contains("snell_v6_shaped"), "got: {e}");
    }

    /// A header this layer would never have written is refused rather than believed - the reserved
    /// bytes and the padding field included, since these modes never use the latter.
    #[test]
    fn a_header_this_layer_would_not_have_written_is_refused() {
        let mut reader = Reader::raw();
        for index in [1usize, 2, 3, 4] {
            let mut header = [0u8; HEADER_PLAIN];
            header[0] = HEADER_VERSION;
            header[5..7].copy_from_slice(&4u16.to_be_bytes());
            header[index] = 1;
            let e = reader.peek(&header).expect_err("refused");
            assert!(e.contains("reserved") || e.contains("padding"), "got: {e}");
        }
        let mut header = [0u8; HEADER_PLAIN];
        header[0] = 0x09;
        assert!(
            reader.peek(&header).is_err(),
            "a version this layer does not know"
        );
    }
}
