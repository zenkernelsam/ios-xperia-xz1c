//! Snell v6's `default` mode: `snell_v6`'s records with `snell_v6_profile`'s shaping on top.
//!
//! Neither layer alone is this mode. `snell_v6` has the seven-byte header, the two-counter AEAD
//! discipline and the salt-then-key order; `snell_v6_profile` has the numbers both ends derive from the
//! key. What this module adds is where those numbers land on the wire, which is the engine's
//! `sub_1001591C4` (write) and `sub_1001597C0` (read) exactly:
//!
//! ```text
//! [ salt block (first record only) ][ random prefix ][ sealed header ][ padding ][ sealed payload ]
//!      16 real bytes hidden            8..128 B        prefix is          pad      padding is its
//!      in 32..144 random bytes                        its AAD          bytes    AAD (sub_100159D54)
//! ```
//!
//! and, once both halves are written, the padding and the payload ciphertext exchange some of their
//! bytes (`sub_10015A02C`, `Profile::mix`) - the receiver runs the same pass before opening.
//!
//! Three things here follow the engine against the peer's fuller reading, and they are the three
//! `ENGINE_FIRST.md` §4 records: the padding's *bytes* are random rather than generated, a write is
//! framed at `0x3fff` rather than at a chunk size that grows, and there is no first-record padding
//! step. The cap is not a choice of ours - the engine's reader refuses `payloadLen >> 14 != 0`, so a
//! record above `0x3fff` cannot be read back.
//!
//! One place the engine disagrees with itself, and the resolution: for a record with no payload the
//! engine's writer emits the header alone but leaves the header's padding field at the computed
//! length, while the engine's own reader returns an error when a payload-less record claims padding.
//! Two engines can only agree here if that field is zero, so the end record is written with a zero
//! padding field and no padding bytes - which is also what the peer's reader wants (it discards the
//! length the field names, so zero discards nothing).

use std::ops::Range;

use crate::cipher::Dispatch;
use crate::snell;
use crate::snell_v6::SALT;
use crate::snell_v6_profile::Profile;

/// The widest payload one shaped record may carry, because the engine's reader refuses anything wider
/// (`(unsigned int)payloadLen >> 14` must be zero in `sub_1001597C0`).
pub const MAX_FRAGMENT: usize = 0x3fff;

const HEADER_PLAIN: usize = snell::HEADER_PLAIN;
const HEADER_CIPHER: usize = snell::HEADER_CIPHER;
/// The payload's tag, which is v5's and does not change here.
const TAG: usize = snell::TAG;

/// One shaped record, as its header describes it and as the profile reads back.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Record {
    /// The random prefix in front of the header, which is also the header's associated data.
    pub prefix: usize,
    /// The padding beside the payload, which is the payload's associated data.
    pub padding: usize,
    pub payload: usize,
}

impl Record {
    /// How many bytes the record takes on the wire.
    ///
    /// A payload-less record is the header and nothing else: no payload, no tag, and no padding (see
    /// this module's note on the one place the engine disagrees with itself).
    pub fn total(&self) -> usize {
        if self.payload == 0 {
            self.prefix + HEADER_CIPHER
        } else {
            self.prefix + HEADER_CIPHER + self.padding + self.payload + TAG
        }
    }

    /// Where the payload's plaintext will be, once the record is opened.
    pub fn payload_at(&self) -> usize {
        self.prefix + HEADER_CIPHER + self.padding
    }
}

/// The sending half: the salt becomes a block, every record takes a prefix and padding from the
/// profile, and the padding is mixed into the payload's ciphertext.
pub struct ShapedWriter {
    profile: Profile,
    cipher: Dispatch,
    nonce: [u8; snell::NONCE],
    salt: [u8; SALT],
    salt_sent: bool,
    seq: u32,
}

impl ShapedWriter {
    /// The profile comes from the key, and the key from the salt - the same order v5 uses, with the
    /// salt's carriage widened into a block.
    pub fn new(psk: &[u8], salt: &[u8; SALT]) -> Result<ShapedWriter, String> {
        let key = snell::derive_key(psk, salt)?;
        Ok(ShapedWriter {
            profile: Profile::new(psk),
            cipher: Dispatch::by_name(snell::CIPHER, &key)?,
            nonce: [0u8; snell::NONCE],
            salt: *salt,
            salt_sent: false,
            seq: 0,
        })
    }

    /// Whether the first record still has to carry the salt block.
    pub fn needs_salt(&self) -> bool {
        !self.salt_sent
    }

    /// Seal the whole of `payload`, in records of at most [`MAX_FRAGMENT`] bytes.
    pub fn seal(&mut self, out: &mut Vec<u8>, payload: &[u8]) -> Result<(), String> {
        let mut rest = payload;
        while !rest.is_empty() {
            let n = rest.len().min(MAX_FRAGMENT);
            self.record(out, &rest[..n])?;
            rest = &rest[n..];
        }
        Ok(())
    }

    /// The end of the stream: a record that carries nothing, and therefore has no padding either.
    pub fn seal_end(&mut self, out: &mut Vec<u8>) -> Result<(), String> {
        self.record(out, &[])
    }

    fn record(&mut self, out: &mut Vec<u8>, payload: &[u8]) -> Result<(), String> {
        let prefix_len = self.profile.record_prefix_len(self.seq);
        let salt_block_len = if self.salt_sent {
            0
        } else {
            self.profile.salt_block_len()
        };
        // The engine measures the frame from the salt block's *whole* length, and gives a payload-less
        // record no padding at all (see the module note).
        let pad_len = if payload.is_empty() {
            0
        } else {
            self.profile
                .padding_len(self.seq, payload.len(), prefix_len, salt_block_len)
        };

        if !self.salt_sent {
            let mut block = vec![0u8; salt_block_len];
            entropy(&mut block)?;
            self.profile.write_salt(&self.salt, &mut block);
            out.extend_from_slice(&block);
            self.salt_sent = true;
        }

        let mut prefix = vec![0u8; prefix_len];
        entropy(&mut prefix)?;
        out.extend_from_slice(&prefix);

        let mut plain = [0u8; HEADER_PLAIN];
        plain[0] = snell::HEADER_VERSION;
        plain[3..5].copy_from_slice(&(pad_len as u16).to_be_bytes());
        plain[5..7].copy_from_slice(&(payload.len() as u16).to_be_bytes());
        self.cipher.set_iv(&self.nonce)?;
        let header = self.cipher.seal_aad(&prefix, &plain)?;
        out.extend_from_slice(&header);
        snell::increase_nonce(&mut self.nonce);

        if payload.is_empty() {
            self.seq += 1;
            return Ok(());
        }

        let mut padding = vec![0u8; pad_len];
        entropy(&mut padding)?;
        self.cipher.set_iv(&self.nonce)?;
        let mut sealed = self.cipher.seal_aad(&padding, payload)?;
        snell::increase_nonce(&mut self.nonce);
        self.profile.mix(self.seq, &mut padding, &mut sealed);
        out.extend_from_slice(&padding);
        out.extend_from_slice(&sealed);
        self.seq += 1;
        Ok(())
    }
}

/// The receiving half. Its key comes from the salt block the peer sends first, so it is built before
/// that block arrives and told about it once it has - the same order the v5 direction uses.
pub struct ShapedReader {
    profile: Profile,
    cipher: Option<Dispatch>,
    nonce: [u8; snell::NONCE],
    seq: u32,
}

impl ShapedReader {
    pub fn new(psk: &[u8]) -> ShapedReader {
        ShapedReader {
            profile: Profile::new(psk),
            cipher: None,
            nonce: [0u8; snell::NONCE],
            seq: 0,
        }
    }

    /// How long the peer's salt block is, which is what has to be read before anything else.
    pub fn salt_block_len(&self) -> usize {
        self.profile.salt_block_len()
    }

    /// Take the salt out of the block the peer sent and derive the record key from it.
    pub fn begin(&mut self, psk: &[u8], block: &[u8]) -> Result<(), String> {
        let salt = self.profile.read_salt(block)?;
        let key = snell::derive_key(psk, &salt)?;
        self.cipher = Some(Dispatch::by_name(snell::CIPHER, &key)?);
        Ok(())
    }

    /// Read a record's header **without consuming it**, so a record that has only partly arrived can
    /// be waited for rather than mis-parsed. The prefix's length comes from the profile and the
    /// sequence number, so nothing on the wire has to arrive before it can be worked out.
    pub fn peek(&mut self, buf: &[u8]) -> Result<Option<Record>, String> {
        let prefix = self.profile.record_prefix_len(self.seq);
        if buf.len() < prefix + HEADER_CIPHER {
            return Ok(None);
        }
        let cipher = self
            .cipher
            .as_mut()
            .ok_or("snell v6: the shaped reader has not been given the peer's salt block")?;
        let mut opened = buf[prefix..prefix + HEADER_CIPHER].to_vec();
        let aad = &buf[..prefix];
        cipher.set_iv(&self.nonce)?;
        let body = match cipher.open_in_place_aad(aad, &mut opened)? {
            Some(plain) => &opened[..plain],
            None => return Err("snell v6: the shaped header did not authenticate".to_string()),
        };
        if body[0] != snell::HEADER_VERSION {
            return Err(format!(
                "snell v6: unknown shaped record version {:#04x}",
                body[0]
            ));
        }
        if body[1] != 0 || body[2] != 0 {
            return Err("snell v6: the shaped record's reserved bytes are not zero".to_string());
        }
        let padding = u16::from_be_bytes([body[3], body[4]]) as usize;
        let payload = u16::from_be_bytes([body[5], body[6]]) as usize;
        if payload > MAX_FRAGMENT {
            return Err(format!(
                "snell v6: a shaped record carries {payload} bytes, over the {MAX_FRAGMENT} the \
                 engine's reader accepts"
            ));
        }
        Ok(Some(Record {
            prefix,
            padding,
            payload,
        }))
    }

    /// Open the record [`ShapedReader::peek`] described, in place, and say where its plaintext is. An
    /// empty payload is the end of the stream, which the caller reads as it sees fit.
    pub fn open(&mut self, buf: &mut [u8], record: Record) -> Result<Range<usize>, String> {
        let total = record.total();
        if buf.len() < total {
            return Err("snell v6: the shaped record is not all here".to_string());
        }
        let cipher = self
            .cipher
            .as_mut()
            .ok_or("snell v6: the shaped reader has not been given the peer's salt block")?;
        // The header spent its counter in `peek`; the payload takes the next one either way.
        snell::increase_nonce(&mut self.nonce);
        if record.payload == 0 {
            self.seq += 1;
            return Ok(total..total);
        }

        let at = record.payload_at();
        let mut padding = buf[at - record.padding..at].to_vec();
        self.profile
            .mix(self.seq, &mut padding, &mut buf[at..total]);
        let mut sealed = buf[at..total].to_vec();
        cipher.set_iv(&self.nonce)?;
        match cipher.open_in_place_aad(&padding, &mut sealed)? {
            Some(plain_len) => {
                buf[at..at + plain_len].copy_from_slice(&sealed[..plain_len]);
                snell::increase_nonce(&mut self.nonce);
                self.seq += 1;
                Ok(at..at + plain_len)
            }
            None => Err("snell v6: the shaped payload did not authenticate".to_string()),
        }
    }
}

/// The padding, the prefix and the salt block's spare bytes are random on the wire (`arc4random_buf`
/// in the engine's writer): they are outside the AEAD, so a derived stream would put a pattern where
/// the engine puts noise.
fn entropy(buf: &mut [u8]) -> Result<(), String> {
    getrandom::fill(buf).map_err(|e| format!("snell v6: no entropy for a shaped record: {e}"))
}

#[cfg(test)]
mod tests {
    use super::*;

    fn salt() -> [u8; SALT] {
        let mut salt = [0u8; SALT];
        for (index, byte) in salt.iter_mut().enumerate() {
            *byte = (index * 7 + 3) as u8;
        }
        salt
    }

    const PSK: &[u8] = b"shadowcore-interop";

    fn pair() -> (ShapedWriter, ShapedReader) {
        (
            ShapedWriter::new(PSK, &salt()).expect("writer"),
            ShapedReader::new(PSK),
        )
    }

    /// The whole mode in one direction: the salt block, the prefixes, the headers, the padding and the
    /// mixing all have to be undone to get the bytes back, which is what this walks.
    #[test]
    fn a_shaped_stream_comes_back_out_of_its_salt_block_and_records() {
        let (mut writer, mut reader) = pair();
        let mut wire = Vec::new();
        writer
            .seal(&mut wire, b"a walked back stream")
            .expect("seals");
        writer.seal_end(&mut wire).expect("ends");

        let block_len = reader.salt_block_len();
        assert!(block_len > SALT, "the salt hides in a block wider than it");
        reader
            .begin(PSK, &wire[..block_len])
            .expect("the salt block");
        // The salt is hidden in the block rather than sitting in it.
        assert_ne!(&wire[..SALT], &salt()[..], "the salt is not in the clear");

        let mut buf = wire[block_len..].to_vec();
        let record = reader.peek(&buf).expect("header").expect("all here");
        assert_eq!(record.payload, 20);
        let range = reader.open(&mut buf, record).expect("opens");
        assert_eq!(&buf[range], b"a walked back stream");
        assert!(reader
            .peek(&buf[record.total()..])
            .expect("header")
            .is_some_and(|end| end.payload == 0));
    }

    /// A record above the engine's cap is not one record: the reader refuses anything wider, so the
    /// writer has to split.
    #[test]
    fn a_write_is_framed_at_the_cap_the_reader_accepts() {
        let (mut writer, _) = pair();
        let payload = vec![0x5au8; MAX_FRAGMENT + 5];
        let mut wire = Vec::new();
        writer.seal(&mut wire, &payload).expect("seals");

        let block_len = ShapedReader::new(PSK).salt_block_len();
        let mut reader = ShapedReader::new(PSK);
        reader
            .begin(PSK, &wire[..block_len])
            .expect("the salt block");
        let mut buf = wire[block_len..].to_vec();
        let first = reader.peek(&buf).expect("header").expect("all here");
        assert_eq!(first.payload, MAX_FRAGMENT, "the cap, not more");
        let range = reader.open(&mut buf, first).expect("opens");
        assert_eq!(buf[range].len(), MAX_FRAGMENT);
        let second = reader
            .peek(&buf[first.total()..])
            .expect("header")
            .expect("all here");
        assert_eq!(second.payload, 5, "and the rest is a record of its own");
    }

    /// A record carries exactly what the profile says it should, and the header's field is that same
    /// number - the receiver reads the length rather than deriving it.
    #[test]
    fn the_padding_is_the_profiles_and_the_header_says_so() {
        let psk: &[u8] = b"another shaped key";
        let profile = Profile::new(psk);
        let mut writer = ShapedWriter::new(psk, &salt()).expect("writer");
        let mut wire = Vec::new();
        writer.seal(&mut wire, &vec![0x11u8; 300]).expect("seals");

        let block_len = profile.salt_block_len();
        let mut reader = ShapedReader::new(psk);
        reader
            .begin(psk, &wire[..block_len])
            .expect("the salt block");
        let mut buf = wire[block_len..].to_vec();
        let record = reader.peek(&buf).expect("header").expect("all here");
        assert_eq!(record.prefix, profile.record_prefix_len(0));
        assert_eq!(
            record.padding,
            profile.padding_len(0, 300, record.prefix, block_len)
        );
        assert_eq!(
            record.total(),
            record.prefix + HEADER_CIPHER + record.padding + 300 + TAG
        );
        let range = reader.open(&mut buf, record).expect("opens");
        assert_eq!(buf[range], vec![0x11u8; 300][..]);
    }

    /// The end of a stream is a header that claims no padding and is followed by no bytes: the one
    /// shape both the engine's reader and the peer's reader accept.
    #[test]
    fn the_end_record_claims_no_padding() {
        let (mut writer, mut reader) = pair();
        let mut wire = Vec::new();
        writer.seal(&mut wire, b"tidy").expect("seals");
        let body = wire.len();
        writer.seal_end(&mut wire).expect("ends");

        let block_len = reader.salt_block_len();
        reader
            .begin(PSK, &wire[..block_len])
            .expect("the salt block");
        let mut buf = wire[block_len..].to_vec();
        let first = reader.peek(&buf).expect("header").expect("all here");
        let _ = reader.open(&mut buf, first).expect("opens");
        let mut rest = buf[first.total()..].to_vec();
        let end = reader.peek(&rest).expect("header").expect("all here");
        assert_eq!(end.payload, 0, "the end of the stream");
        assert_eq!(end.padding, 0, "a payload-less record claims no padding");
        assert_eq!(end.total(), end.prefix + HEADER_CIPHER, "and carries none");
        assert_eq!(
            wire.len() - body,
            end.prefix + HEADER_CIPHER,
            "which is all the end record costs"
        );
        let range = reader.open(&mut rest, end).expect("opens");
        assert!(range.is_empty());
    }

    /// Every record's padding and prefix are its own, and their bytes are not the caller's: a shaped
    /// record that carried the plaintext padding through would be a fingerprint.
    #[test]
    fn the_shaping_of_one_record_is_not_another_records() {
        let (mut writer, _) = pair();
        let mut wire = Vec::new();
        writer.seal(&mut wire, b"first record here").expect("seals");
        let first = wire.len();
        writer
            .seal(&mut wire, b"second record here")
            .expect("seals");

        let block_len = Profile::new(PSK).salt_block_len();
        assert_ne!(
            &wire[block_len..first],
            &wire[first..],
            "two records are not the same bytes"
        );
    }
}
