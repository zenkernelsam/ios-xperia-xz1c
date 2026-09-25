//! KCP's block crypt: the layer the engine's kcptun road wears, and the one `kcp.rs` says is missing.
//!
//! Three pieces, each pinned to the engine rather than guessed:
//!
//! * **The key.** `-[DLWKcpBlockCrypt initWithPassword:keySize:]` calls `CCKeyDerivationPBKDF` with
//!   `kCCPBKDF2`, `kCCPRFHmacAlgSHA1`, the salt "kcp-go", 4096 rounds and 32 bytes out - which is
//!   kcptun's own `pbkdf2.Key([]byte(key), []byte("kcp-go"), 4096, 32, sha1.New)`. The cipher then
//!   takes `keySize` bytes of those 32 (16 for aes-128, 32 for blowfish).
//! * **The cipher.** kcp-go's `blockCrypt`: CFB whose keystream is re-seeded from a fixed
//!   `initialVector` on *every* call, so a packet's bytes depend on nothing sent before it. The tail
//!   of a length that is not a whole block is XORed with the head of the keystream and nothing else.
//! * **The frame.** The plaintext's CRC-32 (big endian) then the ciphertext - the shape
//!   `-[DLWKcpBlockCrypt decrypt:length:]` reads back, checking the checksum before trusting the rest.
//!
//! The vectors in the tests came from kcp-go's own library (`scripts/kcp-crypt-peer`), not from this
//! reading of it.

use aes::cipher::{BlockCipherEncrypt, KeyInit};
use aes::Aes128;
use aes_gcm::aead::{Aead as _, Nonce as AeadNonce};
use aes_gcm::Aes128Gcm;
use sha1::{Digest, Sha1};
use sha2::Sha256;

/// The salt, hash, rounds and length of the engine's derivation.
const SALT: &[u8] = b"kcp-go";
const ROUNDS: u32 = 4096;

/// kcp-go's `initialVector`: what every call's keystream starts from.
const INITIAL_VECTOR: [u8; 16] = [
    167, 115, 79, 156, 18, 172, 27, 1, 164, 21, 242, 193, 252, 120, 230, 107,
];

/// The 32 bytes a node's `key` derives to, before the cipher takes its own length out of them.
pub fn derive_key(password: &str) -> [u8; 32] {
    pbkdf2_sha1(password.as_bytes(), SALT, ROUNDS)
}

fn sha1(bytes: &[u8]) -> [u8; 20] {
    let mut hasher = Sha1::new();
    hasher.update(bytes);
    let out = hasher.finalize();
    let mut digest = [0u8; 20];
    digest.copy_from_slice(&out);
    digest
}

fn hmac_sha1(key: &[u8], message: &[u8]) -> [u8; 20] {
    // The key is hashed first when it is longer than the block, which a 32-byte derived key never is -
    // but a password handed straight in could be.
    let mut padded = [0u8; 64];
    if key.len() > 64 {
        padded[..20].copy_from_slice(&sha1(key));
    } else {
        padded[..key.len()].copy_from_slice(key);
    }
    let mut inner = [0x36u8; 64];
    let mut outer = [0x5cu8; 64];
    for at in 0..64 {
        inner[at] ^= padded[at];
        outer[at] ^= padded[at];
    }
    let mut hasher = Sha1::new();
    hasher.update(inner);
    hasher.update(message);
    let inner = hasher.finalize();
    let mut hasher = Sha1::new();
    hasher.update(outer);
    hasher.update(inner);
    let out = hasher.finalize();
    let mut digest = [0u8; 20];
    digest.copy_from_slice(&out);
    digest
}

/// PBKDF2-HMAC-SHA1, only as much of it as this derivation needs: 32 bytes is two 20-byte blocks.
fn pbkdf2_sha1(password: &[u8], salt: &[u8], rounds: u32) -> [u8; 32] {
    let mut out = [0u8; 32];
    for block in 1..=2u32 {
        let mut message = Vec::with_capacity(salt.len() + 4);
        message.extend_from_slice(salt);
        message.extend_from_slice(&block.to_be_bytes());
        let mut u = hmac_sha1(password, &message);
        let mut accumulator = u;
        for _ in 1..rounds {
            u = hmac_sha1(password, &u);
            for at in 0..20 {
                accumulator[at] ^= u[at];
            }
        }
        let at = (block as usize - 1) * 20;
        let take = (32 - at).min(20);
        out[at..at + take].copy_from_slice(&accumulator[..take]);
    }
    out
}

/// The checksum the frame carries: the same `crc32.ChecksumIEEE` the engine compares against.
fn crc32(bytes: &[u8]) -> u32 {
    let mut crc = 0xffff_ffffu32;
    for byte in bytes {
        crc ^= u32::from(*byte);
        for _ in 0..8 {
            let mask = (crc & 1).wrapping_neg();
            crc = (crc >> 1) ^ (0xedb8_8320 & mask);
        }
    }
    !crc
}

/// kcp-go's `blockCrypt` over AES: one key, one fixed vector, no state between packets.
pub struct Cfb {
    cipher: Aes128,
}

impl Cfb {
    pub fn new(key: &[u8; 16]) -> Cfb {
        Cfb {
            cipher: Aes128::new_from_slice(key).expect("a 128-bit key"),
        }
    }

    fn encrypt_block(&self, input: &[u8; 16]) -> [u8; 16] {
        let mut block = aes::cipher::Block::<Aes128>::try_from(&input[..]).expect("a whole block");
        self.cipher.encrypt_block(&mut block);
        let mut out = [0u8; 16];
        out.copy_from_slice(block.as_slice());
        out
    }

    /// kcp-go's `Encrypt`, block by block: `dst = src ^ E(feedback)`, then `feedback = dst`.
    pub fn seal(&self, plaintext: &[u8]) -> Vec<u8> {
        let mut out = Vec::with_capacity(plaintext.len());
        let mut feedback = self.encrypt_block(&INITIAL_VECTOR);
        let mut at = 0;
        while at + 16 <= plaintext.len() {
            let mut block = [0u8; 16];
            for i in 0..16 {
                block[i] = plaintext[at + i] ^ feedback[i];
            }
            out.extend_from_slice(&block);
            feedback = self.encrypt_block(&block);
            at += 16;
        }
        // The tail: the head of the keystream, and the keystream does not move on.
        for i in at..plaintext.len() {
            out.push(plaintext[i] ^ feedback[i - at]);
        }
        out
    }

    /// kcp-go's `Decrypt`: `dst = src ^ E(previous ciphertext block)` - the same keystream, walked
    /// over the ciphertext instead.
    pub fn open(&self, ciphertext: &[u8]) -> Vec<u8> {
        let mut out = Vec::with_capacity(ciphertext.len());
        let mut feedback = self.encrypt_block(&INITIAL_VECTOR);
        let mut at = 0;
        while at + 16 <= ciphertext.len() {
            let block: [u8; 16] = ciphertext[at..at + 16].try_into().expect("a whole block");
            for i in 0..16 {
                out.push(ciphertext[at + i] ^ feedback[i]);
            }
            feedback = self.encrypt_block(&block);
            at += 16;
        }
        for i in at..ciphertext.len() {
            out.push(ciphertext[i] ^ feedback[i - at]);
        }
        out
    }

    /// What a packet looks like on the wire: the plaintext's checksum, then the ciphertext.
    pub fn frame(&self, plaintext: &[u8]) -> Vec<u8> {
        let mut out = Vec::with_capacity(4 + plaintext.len());
        out.extend_from_slice(&crc32(plaintext).to_be_bytes());
        out.extend_from_slice(&self.seal(plaintext));
        out
    }

    /// The receiving half: decrypt, then insist the checksum agrees - a datagram whose ciphertext was
    /// mangled must not be handed on as if it were sound.
    pub fn unframe(&self, datagram: &[u8]) -> Result<Vec<u8>, String> {
        if datagram.len() < 4 {
            return Err(format!(
                "a frame is at least four bytes, got {}",
                datagram.len()
            ));
        }
        let want = u32::from_be_bytes(datagram[..4].try_into().expect("four"));
        let plaintext = self.open(&datagram[4..]);
        let got = crc32(&plaintext);
        if got != want {
            return Err(format!(
                "the checksum says {want:08x}, the plaintext hashes to {got:08x}"
            ));
        }
        Ok(plaintext)
    }
}

/// The nonce's size, and the tag's: `-[DLWMkcpCrypt overhead]` is 16, and its `seal:` puts a twelve byte
/// nonce in front of the packet.
pub const NONCE_SIZE: usize = 12;
pub const TAG_SIZE: usize = 16;

/// The nonce as the cipher's own type: a twelve byte slice in, the cipher's nonce out.
fn try_nonce(bytes: &[u8]) -> AeadNonce<Aes128Gcm> {
    let twelve: &[u8; NONCE_SIZE] = bytes.try_into().expect("a twelve byte nonce");
    (*twelve).into()
}

/// The AEAD the engine builds from a node's `seed`.
///
/// `-[DLWMkcpCrypt initWithSeed:]` derives 32 bytes and takes the first sixteen - its caller zeroes byte
/// sixteen of the digest, which is the same statement - and its `seal:` inserts twelve bytes at the
/// front of the packet, encrypts in place, and writes the sixteen byte tag after the ciphertext. So the
/// frame is `[nonce][ciphertext+tag]`, and `open:` refuses anything shorter than twenty nine bytes. The
/// nonce travels with the packet, which is why what generates it is this end's own business.
pub struct Aead {
    cipher: Aes128Gcm,
}

impl Aead {
    /// The key a `seed` derives: SHA-256 of it, first sixteen bytes.
    pub fn seed_key(seed: &str) -> [u8; 16] {
        let digest = Sha256::digest(seed.as_bytes());
        digest[..16].try_into().expect("16 of 32")
    }

    pub fn from_seed(seed: &str) -> Aead {
        Aead::new(&Aead::seed_key(seed))
    }

    pub fn new(key: &[u8; 16]) -> Aead {
        Aead {
            cipher: Aes128Gcm::new(key.into()),
        }
    }

    /// What a frame carries besides the plaintext.
    pub fn overhead(&self) -> usize {
        NONCE_SIZE + TAG_SIZE
    }

    /// `[nonce][ciphertext+tag]`.
    pub fn seal(&self, nonce: &[u8; NONCE_SIZE], plaintext: &[u8]) -> Vec<u8> {
        let mut frame = Vec::with_capacity(self.overhead() + plaintext.len());
        frame.extend_from_slice(nonce);
        let sealed = self
            .cipher
            .encrypt(&try_nonce(nonce), plaintext)
            .expect("a twelve byte nonce");
        frame.extend_from_slice(&sealed);
        frame
    }

    /// The receiving half: the nonce comes off the front of the frame, and a frame too short to hold one
    /// plus a tag is refused rather than decrypted into something that only looks like an answer.
    pub fn open(&self, frame: &[u8]) -> Result<Vec<u8>, String> {
        if frame.len() < self.overhead() {
            return Err(format!(
                "an AEAD frame is at least {} bytes, got {}",
                self.overhead(),
                frame.len()
            ));
        }
        let (nonce, sealed) = frame.split_at(NONCE_SIZE);
        self.cipher
            .decrypt(&try_nonce(nonce), sealed)
            .map_err(|_| "the tag does not agree".to_string())
    }
}

/// This end's nonce: a counter that never repeats, which is all the peer needs, because the nonce it uses
/// is the one it read out of the packet.
#[derive(Default)]
pub struct Nonce(u64);

impl Nonce {
    pub fn advance(&mut self) -> [u8; NONCE_SIZE] {
        self.0 = self.0.wrapping_add(1);
        let mut nonce = [0u8; NONCE_SIZE];
        nonce[4..].copy_from_slice(&self.0.to_be_bytes());
        nonce
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn hex(bytes: &[u8]) -> String {
        bytes.iter().map(|b| format!("{b:02x}")).collect()
    }

    fn unhex(text: &str) -> Vec<u8> {
        (0..text.len() / 2)
            .map(|at| u8::from_str_radix(&text[at * 2..at * 2 + 2], 16).expect("hex"))
            .collect()
    }

    /// From `scripts/kcp-crypt-peer`: `pbkdf2.Key([]byte("it's a secrect"), []byte("kcp-go"), 4096, 32,
    /// sha1.New)`, which is what the engine's `CCKeyDerivationPBKDF` call asks for.
    #[test]
    fn the_key_is_the_one_the_engine_and_kcptun_derive() {
        assert_eq!(
            hex(&derive_key("it's a secrect")),
            "25d7d7bd51050742d8d791f2b653c6c8b2366b7e25a124cf7a2e12eaf4ffa444"
        );
    }

    /// The same key through `kcp.NewAESBlockCrypt(key[:16])`, for plaintexts of exactly one block, less
    /// than one (the tail rule) and more than one.
    #[test]
    fn the_ciphertext_is_the_bytes_kcp_go_writes() {
        let key: [u8; 16] = derive_key("it's a secrect")[..16].try_into().expect("16");
        let crypt = Cfb::new(&key);
        for (plaintext, sealed, framed) in [
            (
                "the first packet",
                "a9be8784fa77d796dbdfaf7545400863",
                "6c1bffdfa9be8784fa77d796dbdfaf7545400863",
            ),
            ("second", "aeb381cbf27a", "b61f1169aeb381cbf27a"),
            (
                "a packet whose length is not a multiple of sixteen",
                "bcf692c5ff75c0918f88b77b554e4d7b584bcd00bca8136160e65f91ef717248e12d8894cb04613978257166aefbc9f452bd",
                "d1b4199dbcf692c5ff75c0918f88b77b554e4d7b584bcd00bca8136160e65f91ef717248e12d8894cb04613978257166aefbc9f452bd",
            ),
        ] {
            let plaintext = plaintext.as_bytes();
            assert_eq!(hex(&crypt.seal(plaintext)), sealed, "seal {plaintext:?}");
            assert_eq!(crypt.open(&crypt.seal(plaintext)), plaintext, "open {plaintext:?}");
            assert_eq!(hex(&crypt.frame(plaintext)), framed, "frame {plaintext:?}");
            assert_eq!(
                crypt.unframe(&crypt.frame(plaintext)).expect("a frame made here"),
                plaintext
            );
        }
    }

    /// A datagram whose checksum does not match its plaintext is refused rather than handed on.
    #[test]
    fn a_frame_that_moved_is_refused() {
        let key = [7u8; 16];
        let crypt = Cfb::new(&key);
        let mut framed = crypt.frame(b"the request");
        framed[0] ^= 1;
        assert!(crypt.unframe(&framed).is_err(), "a wrong checksum");

        let mut framed = crypt.frame(b"the request");
        let at = framed.len() - 1;
        framed[at] ^= 1;
        assert!(crypt.unframe(&framed).is_err(), "a mangled ciphertext");

        assert!(crypt.unframe(&[0u8; 3]).is_err(), "too short to be a frame");
    }

    /// Every length, because the tail of a packet is where an off-by-one hides: segments are whatever
    /// the KCP layer hands over, not whole blocks.
    #[test]
    fn every_length_round_trips() {
        let crypt = Cfb::new(&[3u8; 16]);
        for len in 0..80 {
            let plaintext: Vec<u8> = (0..len).map(|at| (at * 7 + 11) as u8).collect();
            assert_eq!(crypt.open(&crypt.seal(&plaintext)), plaintext, "seal {len}");
            assert_eq!(
                crypt
                    .unframe(&crypt.frame(&plaintext))
                    .expect("a frame made here"),
                plaintext,
                "frame {len}"
            );
        }
    }

    /// From `scripts/kcp-crypt-peer`: `NewAESGCMCrypt(sha256("a seed")[:16])`, which is what
    /// `-[DLWMkcpCrypt initWithSeed:]` builds, with the nonce stepping the way the oracle stepped it.
    #[test]
    fn the_seed_key_is_the_digest_and_the_frames_are_the_peers_library() {
        let aead = Aead::from_seed("a seed");
        assert_eq!(
            hex(&Aead::seed_key("a seed")),
            "8f44d509e0492acec4fc109a030a5c75",
            "the first sixteen bytes of the digest"
        );
        assert_eq!(aead.overhead(), 28, "a nonce and a tag");
        let cases: [(&str, &str, &str); 3] = [
            (
                "the first packet",
                "000000000000000000000000",
                "0000000000000000000000002613054e1dcf316b1070a39624bd667218868834ec0a5dc8fce33592b12d83f8",
            ),
            (
                "second",
                "000000000000000000000001",
                "000000000000000000000001dd5dc61322ac1dc5e1c861dea695abd46da80362e7ff",
            ),
            (
                "a packet whose length is not a multiple of sixteen",
                "000000000000000000000002",
                "000000000000000000000002e47fece491857582f3382ad1dd4ffd69a76284913ac845b72174aca23caf5c61e51470e66cbbad95781327886d4f885a3b02a3d0b8d45b1d0bc6089b15bd82386e81",
            ),
        ];
        for (plaintext, nonce, frame) in cases {
            let nonce: [u8; NONCE_SIZE] = unhex(nonce).try_into().expect("twelve bytes");
            assert_eq!(
                hex(&aead.seal(&nonce, plaintext.as_bytes())),
                frame,
                "seal {plaintext:?}"
            );
            assert_eq!(
                aead.open(&unhex(frame)).expect("its own frame"),
                plaintext.as_bytes(),
                "open {plaintext:?}"
            );
        }
    }

    /// A frame with a word moved is refused, and so is one too short to hold a nonce and a tag.
    #[test]
    fn an_aead_frame_that_moved_is_refused() {
        let aead = Aead::from_seed("a seed");
        let mut nonce = [0u8; NONCE_SIZE];
        nonce[NONCE_SIZE - 1] = 9;
        let mut frame = aead.seal(&nonce, b"the request");
        let last = frame.len() - 1;
        frame[last] ^= 1;
        assert!(aead.open(&frame).is_err(), "a mangled tag");
        assert!(aead.open(&frame[..27]).is_err(), "too short to be a frame");
    }

    /// Every length, and the counter that feeds the nonce never repeats.
    #[test]
    fn every_aead_length_round_trips_and_the_nonce_moves() {
        let aead = Aead::from_seed("another seed");
        let mut counter = Nonce::default();
        let mut seen = std::collections::HashSet::new();
        for len in 0..80 {
            let nonce = counter.advance();
            assert!(seen.insert(nonce), "a nonce repeated");
            let plaintext: Vec<u8> = (0..len).map(|at| (at * 13 + 5) as u8).collect();
            let frame = aead.seal(&nonce, &plaintext);
            assert_eq!(
                aead.open(&frame).expect("its own frame"),
                plaintext,
                "len {len}"
            );
        }
    }
}
