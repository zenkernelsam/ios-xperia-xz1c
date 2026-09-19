//! F7: one dispatch table for every AEAD (§2.8).
//!
//! The author does not pick a cipher by name at the call site. A method carries
//! a small integer id and a single switch turns it into a concrete
//! implementation, with the nonce advanced after every operation. That shape
//! is what keeps the hot path branch-predictable and what makes adding a
//! cipher a one-row change instead of a core edit - the acceptance for F7.
//!
//! The concrete algorithms land with U1 (they need real crypto: AES-GCM,
//! ChaCha20-Poly1305, LEA-GCM...). What is here is the dispatch, the nonce
//! machinery and the extension point, plus the identity transform used by the
//! `none` method, so the whole path can be exercised today.

/// Method ids, as observed in the binary's dispatch table.
/// Ids 0x23/0x25/0x26 are the author's internal variants and keep their
/// single-character names.
pub mod method {
    /// Internal variant "#".
    pub const INTERNAL_HASH: u8 = 0x23;
    /// Internal variant "%".
    pub const INTERNAL_PERCENT: u8 = 0x25;
    /// Internal variant "&".
    pub const INTERNAL_AMP: u8 = 0x26;
    /// `aes-256-gcm`.
    pub const AES_256_GCM: u8 = 0x27;
    /// `chacha20-ietf-poly1305` (two ids: the variant without an extra step).
    pub const CHACHA20_POLY1305: u8 = 0x28;
    /// Second id for the same cipher family.
    pub const CHACHA20_POLY1305_ALT: u8 = 0x29;
    /// `aez-384`.
    pub const AEZ_384: u8 = 0x2A;
    /// `lea-128-gcm`.
    pub const LEA_128_GCM: u8 = 0x2B;
    /// `lea-192-gcm`.
    pub const LEA_192_GCM: u8 = 0x2C;
    /// `lea-256-gcm`.
    pub const LEA_256_GCM: u8 = 0x2D;
    /// `rabbit128-poly1305`.
    pub const RABBIT128_POLY1305: u8 = 0x2E;
    /// `deoxys-ii-256`.
    pub const DEOXYS_II_256: u8 = 0x2F;
    /// Shadowsocks `none`: the identity transform.
    pub const NONE: u8 = 0x00;
}

/// An authenticated cipher, one direction.
pub trait Aead: Send + Sync {
    /// Key length this algorithm requires.
    fn key_len(&self) -> usize;
    /// Bytes of nonce (IV) consumed per message.
    fn nonce_len(&self) -> usize;
    /// Authentication tag length appended to the ciphertext.
    fn tag_len(&self) -> usize;

    /// Encrypt `plaintext` under `nonce`; the tag is appended.
    fn seal(&self, nonce: &[u8], plaintext: &[u8]) -> Result<Vec<u8>, String>;
    /// Verify and decrypt. `None` means the tag did not match.
    fn open(&self, nonce: &[u8], ciphertext: &[u8]) -> Result<Option<Vec<u8>>, String>;
}

/// Builds a cipher for a key. A row of the dispatch table.
pub type Ctor = fn(key: &[u8]) -> Result<Box<dyn Aead>, String>;

/// The identity transform, used by the Shadowsocks `none` method.
///
/// It is a real method name rather than a placeholder, but it authenticates
/// nothing, so it must never be selected for traffic that needs confidentiality.
pub struct Plain;

impl Aead for Plain {
    fn key_len(&self) -> usize {
        0
    }
    fn nonce_len(&self) -> usize {
        0
    }
    fn tag_len(&self) -> usize {
        0
    }
    fn seal(&self, _nonce: &[u8], plaintext: &[u8]) -> Result<Vec<u8>, String> {
        Ok(plaintext.to_vec())
    }
    fn open(&self, _nonce: &[u8], ciphertext: &[u8]) -> Result<Option<Vec<u8>>, String> {
        Ok(Some(ciphertext.to_vec()))
    }
}

fn plain_new(_key: &[u8]) -> Result<Box<dyn Aead>, String> {
    Ok(Box::new(Plain))
}

/// Not wired to an implementation yet; U1 supplies the algorithm.
fn pending(name: &'static str) -> Result<Box<dyn Aead>, String> {
    Err(format!("cipher {name} is not implemented yet (arrives with U1)"))
}

fn aes256gcm_new(_key: &[u8]) -> Result<Box<dyn Aead>, String> {
    pending("aes-256-gcm")
}
fn chacha20_new(_key: &[u8]) -> Result<Box<dyn Aead>, String> {
    pending("chacha20-ietf-poly1305")
}
fn aez384_new(_key: &[u8]) -> Result<Box<dyn Aead>, String> {
    pending("aez-384")
}
fn lea_gcm_new(_key: &[u8]) -> Result<Box<dyn Aead>, String> {
    pending("lea-gcm")
}
fn rabbit_new(_key: &[u8]) -> Result<Box<dyn Aead>, String> {
    pending("rabbit128-poly1305")
}
fn deoxys_new(_key: &[u8]) -> Result<Box<dyn Aead>, String> {
    pending("deoxys-ii-256")
}
fn internal_new(_key: &[u8]) -> Result<Box<dyn Aead>, String> {
    pending("internal variant")
}

/// A dispatch row: method id, canonical name, constructor.
pub type Row = (u8, &'static str, Ctor);

/// Every method the binary's switch knows about.
///
/// Adding a cipher is one row here; nothing else in the core changes.
pub static TABLE: &[Row] = &[
    (method::NONE, "none", plain_new),
    (method::INTERNAL_HASH, "#", internal_new),
    (method::INTERNAL_PERCENT, "%", internal_new),
    (method::INTERNAL_AMP, "&", internal_new),
    (method::AES_256_GCM, "aes-256-gcm", aes256gcm_new),
    (
        method::CHACHA20_POLY1305,
        "chacha20-ietf-poly1305",
        chacha20_new,
    ),
    (
        method::CHACHA20_POLY1305_ALT,
        "chacha20-ietf-poly1305",
        chacha20_new,
    ),
    (method::AEZ_384, "aez-384", aez384_new),
    (method::LEA_128_GCM, "lea-128-gcm", lea_gcm_new),
    (method::LEA_192_GCM, "lea-192-gcm", lea_gcm_new),
    (method::LEA_256_GCM, "lea-256-gcm", lea_gcm_new),
    (method::RABBIT128_POLY1305, "rabbit128-poly1305", rabbit_new),
    (method::DEOXYS_II_256, "deoxys-ii-256", deoxys_new),
];

/// Find a row by method id.
pub fn row(id: u8) -> Option<&'static Row> {
    TABLE.iter().find(|(m, _, _)| *m == id)
}

/// Find a row by the name a config would use.
pub fn row_by_name(name: &str) -> Option<&'static Row> {
    TABLE.iter().find(|(_, n, _)| n.eq_ignore_ascii_case(name))
}

/// Find a row by method id in a caller-supplied table.
pub fn row_in<'a>(table: &'a [Row], id: u8) -> Option<&'a Row> {
    table.iter().find(|(m, _, _)| *m == id)
}

/// One direction of a connection: a cipher plus the running nonce.
///
/// The author advances the nonce with a call of its own after every
/// encryption/decryption, so the counter lives here rather than in the cipher.
pub struct Dispatch {
    aead: Box<dyn Aead>,
    /// IV base taken from the handshake; the counter is appended per message.
    base: Vec<u8>,
    counter: u64,
    tag_len: usize,
}

impl Dispatch {
    /// Build from a method id and key material.
    pub fn new(id: u8, key: &[u8]) -> Result<Dispatch, String> {
        Dispatch::with_table(TABLE, id, key)
    }

    /// Same, against a caller-supplied table (the extension point).
    pub fn with_table(table: &[Row], id: u8, key: &[u8]) -> Result<Dispatch, String> {
        let (_, name, ctor) = row_in(table, id)
            .ok_or_else(|| format!("unknown cipher method id 0x{id:02x}"))?;
        let aead = ctor(key).map_err(|e| format!("{name}: {e}"))?;
        if key.len() != aead.key_len() {
            return Err(format!(
                "{name}: key is {} bytes, expected {}",
                key.len(),
                aead.key_len()
            ));
        }
        let tag_len = aead.tag_len();
        Ok(Dispatch {
            base: vec![0u8; aead.nonce_len()],
            counter: 0,
            tag_len,
            aead,
        })
    }

    /// Set the IV base taken from the handshake.
    pub fn set_iv(&mut self, iv: &[u8]) -> Result<(), String> {
        if iv.len() != self.base.len() {
            return Err(format!(
                "iv is {} bytes, expected {}",
                iv.len(),
                self.base.len()
            ));
        }
        self.base.copy_from_slice(iv);
        Ok(())
    }

    pub fn tag_len(&self) -> usize {
        self.tag_len
    }

    /// Messages processed so far.
    pub fn counter(&self) -> u64 {
        self.counter
    }

    /// The nonce for the next message: IV base || little-endian counter.
    fn nonce(&self) -> Vec<u8> {
        let mut n = self.base.clone();
        n.extend_from_slice(&self.counter.to_le_bytes());
        n
    }

    /// Encrypt one message and advance the nonce.
    pub fn seal(&mut self, plaintext: &[u8]) -> Result<Vec<u8>, String> {
        let nonce = self.nonce();
        let out = self.aead.seal(&nonce, plaintext)?;
        self.counter = self.counter.wrapping_add(1);
        Ok(out)
    }

    /// Decrypt one message and advance the nonce. `None` means a bad tag.
    pub fn open(&mut self, ciphertext: &[u8]) -> Result<Option<Vec<u8>>, String> {
        let nonce = self.nonce();
        let out = self.aead.open(&nonce, ciphertext)?;
        self.counter = self.counter.wrapping_add(1);
        Ok(out)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn the_table_covers_every_id_the_binary_dispatches_on() {
        // From the spec's id list: 0x23, 0x25..0x2F.
        let ids = [
            0x23u8, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
        ];
        for id in ids {
            let (_, name, _) = row(id).unwrap_or_else(|| panic!("id 0x{id:02x} missing"));
            assert!(!name.is_empty());
        }
        assert_eq!(row(0x24), None, "0x24 is not in the table");
        assert_eq!(row(0x30), None);
    }

    #[test]
    fn names_resolve_to_the_same_rows() {
        assert_eq!(row_by_name("aes-256-gcm").unwrap().0, method::AES_256_GCM);
        assert_eq!(row_by_name("AES-256-GCM").unwrap().0, method::AES_256_GCM);
        assert_eq!(
            row_by_name("chacha20-ietf-poly1305").unwrap().2 as usize,
            chacha20_new as usize
        );
        assert!(row_by_name("rc4-md5").is_none());
    }

    #[test]
    fn the_nonce_advances_after_every_message() {
        let mut d = Dispatch::new(method::NONE, &[]).unwrap();
        assert_eq!(d.counter(), 0);
        assert_eq!(d.seal(b"a").unwrap(), b"a");
        assert_eq!(d.counter(), 1);
        assert_eq!(d.open(b"a").unwrap().unwrap(), b"a");
        assert_eq!(d.counter(), 2);
    }

    #[test]
    fn unknown_ids_and_wrong_keys_are_refused() {
        assert!(Dispatch::new(0x7f, &[]).is_err());
        // `none` takes no key, so any key material is a configuration error.
        assert!(Dispatch::new(method::NONE, &[1, 2, 3]).is_err());
        // A known cipher without an implementation says so plainly.
        let e = Dispatch::new(method::AES_256_GCM, &[0u8; 32])
            .err()
            .expect("pending cipher");
        assert!(e.contains("not implemented"), "got: {e}");
    }

    /// The F7 acceptance for ciphers: a new one is a table row, and nothing in
    /// this module has to change to make it usable.
    #[test]
    fn a_new_cipher_is_one_table_row() {
        /// A toy "xor with the first key byte" cipher, defined entirely in the
        /// test: no core edit was needed to add it.
        struct Xor(u8);
        impl Aead for Xor {
            fn key_len(&self) -> usize {
                1
            }
            fn nonce_len(&self) -> usize {
                1
            }
            fn tag_len(&self) -> usize {
                0
            }
            fn seal(&self, nonce: &[u8], p: &[u8]) -> Result<Vec<u8>, String> {
                Ok(p.iter().map(|b| b ^ self.0 ^ nonce[0]).collect())
            }
            fn open(&self, nonce: &[u8], c: &[u8]) -> Result<Option<Vec<u8>>, String> {
                self.seal(nonce, c).map(Some)
            }
        }
        fn xor_new(key: &[u8]) -> Result<Box<dyn Aead>, String> {
            Ok(Box::new(Xor(key[0])))
        }

        static EXTRA: &[Row] = &[(0x7e, "xor-test", xor_new as Ctor)];
        let mut d = Dispatch::with_table(EXTRA, 0x7e, &[0x5a]).unwrap();
        d.set_iv(&[0x03]).unwrap();
        let mask = 0x5a ^ 0x03;
        assert_eq!(
            d.seal(b"abc").unwrap(),
            vec![mask ^ b'a', mask ^ b'b', mask ^ b'c']
        );
        let ct = d.seal(b"round trip").unwrap();
        assert_eq!(d.open(&ct).unwrap().unwrap(), b"round trip");
    }
}
