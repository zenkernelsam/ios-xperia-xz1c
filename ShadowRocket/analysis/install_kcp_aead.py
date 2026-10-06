"""One-off: install the AEAD sibling into core/src/kcp_crypt.rs, then let cargo fmt settle it.

The code was written and verified (cargo test kcp_crypt: seven green, including the KAT against
kcp-go's own NewAESGCMCrypt), but `make test` stopped at lint, so it was rolled back to keep the tree
green. Run this from `core/`, then:

    python3 ../../analysis/install_kcp_aead.py && cargo fmt && make test && git add ... && git commit

Everything here is transcribed from the verified run; the only change is the helper's signature, which
takes a `&[u8]` because `open` hands it a slice from `split_at`.
"""
path = "src/kcp_crypt.rs"
source = open(path).read()

source = source.replace(
    """use aes::cipher::{BlockCipherEncrypt, KeyInit};
use aes::Aes128;
use sha1::{Digest, Sha1};""",
    """use aes::cipher::{BlockCipherEncrypt, KeyInit};
use aes::Aes128;
use aes_gcm::aead::{Aead as _, Nonce as AeadNonce};
use aes_gcm::Aes128Gcm;
use sha1::{Digest, Sha1};
use sha2::Sha256;""",
    1,
)

module = '''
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
mod tests {'''
source = source.replace("#[cfg(test)]\nmod tests {", module, 1)

source = source.replace(
    '''    fn hex(bytes: &[u8]) -> String {
        bytes.iter().map(|b| format!("{b:02x}")).collect()
    }
''',
    '''    fn hex(bytes: &[u8]) -> String {
        bytes.iter().map(|b| format!("{b:02x}")).collect()
    }

    fn unhex(text: &str) -> Vec<u8> {
        (0..text.len() / 2)
            .map(|at| u8::from_str_radix(&text[at * 2..at * 2 + 2], 16).expect("hex"))
            .collect()
    }
''',
    1,
)

tests = '''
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
'''
at = source.rstrip().rfind("}")
open(path, "w").write(source[:at] + tests + source[at:])
print("installed - now run cargo fmt")
