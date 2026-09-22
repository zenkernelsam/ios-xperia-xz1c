//! VLESS Encryption (`mlkem768x25519plus`) - the layer §6.2 called "x25519 + HKDF", which it is not.
//!
//! `analysis/FORMATS_RECOVERED.md` §7 corrects the spec from the binary: the config string is
//! `mlkem768x25519plus.<native|xorpub|random>.<1rtt|0rtt>[.<padding>].<key>...`, the key schedule is
//! **BLAKE3's derive-key mode** (not HKDF), the AEAD is AES-256-GCM or ChaCha20-Poly1305, the record
//! is a **TLS 1.3 application-data record whose own five-byte header is the associated data**, and the
//! uuid has nothing to do with any of it - it stays inside the plaintext VLESS head.
//!
//! §7 also says what to build against: this *is* Xray-core 2025's VLESS Encryption, and the recovered
//! symbols are the same construction, so what is below follows Xray's client
//! (`proxy/vless/encryption`) rather than the older prose. Five things about it are worth stating
//! because they are not guessable:
//!
//! - **The nonce is incremented before it is used.** The reference counts from the last byte upwards,
//!   so a fresh AEAD's first answer is sealed under nonce 1 and not 0. The ticket, the padding length
//!   and the first data record are therefore nonces 1, 2 and 3 on the read side, and a client that
//!   started at 0 would fail on its first byte.
//! - **The forward-secrecy answer is sealed under a fixed nonce** (`0xff` twelve times). That is safe
//!   only because the key it is used under is used for nothing else.
//! - **The hello goes out in fragments with sleeps between them**, which is the reference's own shape
//!   (a first fragment of 111..1111 padding bytes, then a coin flip for more). The padding is not a
//!   record of its own: it is one record cut into pieces on the wire.
//! - **`random` mode scrambles the five-byte record headers only.** The body is already AEAD output,
//!   so it is the TLS *shape* that gives this layer away - and the skip counters are what keep the
//!   handshake itself out of the scrambling.
//! - **`1rtt` and `0rtt` are not different here.** The reference sets the same flag for both and takes
//!   the ticket's lifetime from what the node grants, so both configurations try to resume and both
//!   fall back the same way. That is the reference's own behaviour, kept rather than "fixed".
//!
//! What is deliberately not here: the reference's automatic retry when a resumed session is refused.
//! Its client *is* the socket and can redial underneath the caller; this layer sits under a dial too,
//! so the honest version is to drop the cached ticket and report the failure - the next flow pays one
//! extra handshake instead of a read retrying silently.

use crate::io_util::Stream;
use std::io::{self, Read, Write};
use std::sync::{Arc, Mutex};
use std::time::{Duration, Instant};

/// The config string's first field.
pub const PREFIX: &str = "mlkem768x25519plus";
/// An X25519 public key, which is what a base64 key of this size is.
pub const X25519_PUBLIC: usize = 32;
/// ML-KEM-768's encapsulation key - the other size a base64 key may be.
pub const MLKEM_PUBLIC: usize = 1184;
/// The ML-KEM-768 ciphertext that stands in a relay section.
const MLKEM_RELAY: usize = 1088;
/// The five-byte record header, and the tag every record carries.
const HEADER: usize = 5;
const TAG: usize = 16;
/// `17 03 03`: a TLS 1.3 application-data record, which is what this layer imitates.
const RECORD_KIND: [u8; 3] = [23, 3, 3];
/// RFC 8446 §5.2's ceiling, and a floor that keeps a length field from meaning nothing.
const MAX_RECORD: usize = 16_640;
const MIN_RECORD: usize = 17;
/// A data record's plaintext is cut here before it is sealed - the reference's own 8192, so a record
/// stays inside what a TLS record could legally hold.
const MAX_PLAINTEXT: usize = 8192;
/// The nonce the forward-secrecy answer is sealed under.
const MAX_NONCE: [u8; 12] = [0xff; 12];
/// `[u16 length][ML-KEM-768 public key][X25519 public key]`, each sealed piece carrying a tag.
const PFS_EXCHANGE: usize = 18 + MLKEM_PUBLIC + X25519_PUBLIC + TAG;
/// What the node answers the exchange with: `[ML-KEM-768 ciphertext][X25519 public key]`, sealed.
const PFS_REPLY: usize = MLKEM_RELAY + X25519_PUBLIC + TAG;
/// The context the scrambling counter derives from - a fixed string, not a key.
const CTR_CONTEXT: &[u8] = b"VLESS";

/// How much of the handshake the configuration asks to be scrambled.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Xor {
    /// `native`: the relay section reads as the public key or ciphertext it is.
    Native,
    /// `xorpub`: the relay section is scrambled with a counter the configuration's key seeds, so it
    /// does not read as a key to anyone holding only the ciphertext.
    Pub,
    /// `random`: as `xorpub`, and every record header on the wire is scrambled too.
    Random,
}

/// A parsed `encryption=` value: the reference's `XorMode`, its resumption flag and its `Padding`.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Spec {
    pub xor: Xor,
    /// Whether the config wrote `1rtt` or `0rtt`. Kept, because a refusal that drops the field it was
    /// given is a refusal that cannot be checked.
    pub resumption: bool,
    /// The padding specification, verbatim; empty means the reference's defaults.
    pub padding: String,
    /// The node's keys: each 32 (X25519) or 1184 (ML-KEM-768) bytes.
    pub keys: Vec<Vec<u8>>,
}

impl Spec {
    /// Parse the client form. A node's `decryption` has a duration where this has `1rtt`/`0rtt`, so a
    /// server value is refused here rather than read as something a client could use.
    pub fn parse(value: &str) -> Result<Spec, String> {
        let parts: Vec<&str> = value.trim().split('.').collect();
        if parts.len() < 4 || parts[0] != PREFIX {
            return Err(format!(
                "{value:?} is not a {PREFIX} setting: it needs \
                 {PREFIX}.<native|xorpub|random>.<1rtt|0rtt>.<padding?>.<key>..."
            ));
        }
        let xor = match parts[1] {
            "native" => Xor::Native,
            "xorpub" => Xor::Pub,
            "random" => Xor::Random,
            other => {
                return Err(format!(
                    "{other:?} is not one of the three scrambling modes: native, xorpub or random"
                ))
            }
        };
        let resumption = match parts[2] {
            "1rtt" => false,
            "0rtt" => true,
            other => {
                return Err(format!(
                    "{other:?} is neither 1rtt nor 0rtt; a server writes a duration here instead, \
                     which is not something a client can use"
                ))
            }
        };
        // The padding is written before the keys: it is the run of fields too short to be one.
        let mut at = 3;
        while at < parts.len() && parts[at].len() < 20 {
            at += 1;
        }
        let padding = parts[3..at].join(".");
        let mut keys = Vec::new();
        for part in &parts[at..] {
            let key = base64url(part)
                .map_err(|e| format!("the key {part:?} is not base64url without padding: {e}"))?;
            if key.len() != X25519_PUBLIC && key.len() != MLKEM_PUBLIC {
                return Err(format!(
                    "a key of {} bytes is neither an X25519 public key ({X25519_PUBLIC}) nor an \
                     ML-KEM-768 encapsulation key ({MLKEM_PUBLIC})",
                    key.len()
                ));
            }
            keys.push(key);
        }
        if keys.is_empty() {
            return Err(format!(
                "{value:?} carries no key for the node to be reached with"
            ));
        }
        Ok(Spec {
            xor,
            resumption,
            padding,
            keys,
        })
    }
}

/// BLAKE3, and only as much of it as the key schedule needs.
///
/// The reference's `DeriveKey` takes the context as a Go *string*, which is raw bytes, and the Rust
/// `blake3` crate's derive-key entry point takes a `&str` - so a context that is an iv, a public key
/// or a record cannot be handed to it. The crate does not expose a byte-oriented form (its own notes
/// call `hash_derive_key_context` the only valid source of a context key), so the two modes are
/// written out here. They are checked both ways: against the crate's `derive_key` for the contexts
/// that are text, and against vectors from the Go implementation for the ones that are not.
const BLAKE3_IV: [u32; 8] = [
    0x6A09_E667,
    0xBB67_AE85,
    0x3C6E_F372,
    0xA54F_F53A,
    0x510E_527F,
    0x9B05_688C,
    0x1F83_D9AB,
    0x5BE0_CD19,
];
const CHUNK_START: u8 = 1;
const CHUNK_END: u8 = 2;
const PARENT: u8 = 4;
const ROOT: u8 = 8;
const DERIVE_KEY_CONTEXT: u8 = 1 << 5;
const DERIVE_KEY_MATERIAL: u8 = 1 << 6;
const BLOCK_LEN: usize = 64;
const CHUNK_LEN: usize = 1024;
const MSG_PERMUTATION: [usize; 16] = [2, 6, 3, 10, 7, 0, 4, 13, 1, 11, 12, 5, 9, 14, 15, 8];

#[allow(clippy::too_many_arguments)]
fn g(state: &mut [u32; 16], a: usize, b: usize, c: usize, d: usize, mx: u32, my: u32) {
    state[a] = state[a].wrapping_add(state[b]).wrapping_add(mx);
    state[d] = (state[d] ^ state[a]).rotate_right(16);
    state[c] = state[c].wrapping_add(state[d]);
    state[b] = (state[b] ^ state[c]).rotate_right(12);
    state[a] = state[a].wrapping_add(state[b]).wrapping_add(my);
    state[d] = (state[d] ^ state[a]).rotate_right(8);
    state[c] = state[c].wrapping_add(state[d]);
    state[b] = (state[b] ^ state[c]).rotate_right(7);
}

fn compress(cv: &[u32; 8], block: &[u32; 16], counter: u64, block_len: u32, flags: u8) -> [u32; 8] {
    let mut state = [
        cv[0],
        cv[1],
        cv[2],
        cv[3],
        cv[4],
        cv[5],
        cv[6],
        cv[7],
        BLAKE3_IV[0],
        BLAKE3_IV[1],
        BLAKE3_IV[2],
        BLAKE3_IV[3],
        counter as u32,
        (counter >> 32) as u32,
        block_len,
        flags as u32,
    ];
    let mut message = *block;
    for round in 0..7 {
        g(&mut state, 0, 4, 8, 12, message[0], message[1]);
        g(&mut state, 1, 5, 9, 13, message[2], message[3]);
        g(&mut state, 2, 6, 10, 14, message[4], message[5]);
        g(&mut state, 3, 7, 11, 15, message[6], message[7]);
        g(&mut state, 0, 5, 10, 15, message[8], message[9]);
        g(&mut state, 1, 6, 11, 12, message[10], message[11]);
        g(&mut state, 2, 7, 8, 13, message[12], message[13]);
        g(&mut state, 3, 4, 9, 14, message[14], message[15]);
        if round < 6 {
            let mut permuted = [0u32; 16];
            for (i, from) in MSG_PERMUTATION.iter().enumerate() {
                permuted[i] = message[*from];
            }
            message = permuted;
        }
    }
    let mut out = [0u32; 8];
    for i in 0..8 {
        // The reference folds the second half in and *then* XORs the chaining value back, which
        // only shows up in the half that is not the output: the chaining value is `v[i] ^ v[i+8]`.
        out[i] = state[i] ^ state[i + 8];
    }
    out
}

fn block_words(block: &[u8; BLOCK_LEN]) -> [u32; 16] {
    let mut words = [0u32; 16];
    for (i, word) in words.iter_mut().enumerate() {
        *word = u32::from_le_bytes(block[i * 4..i * 4 + 4].try_into().expect("four bytes"));
    }
    words
}

/// The last block of a chunk or subtree, which is what the root and the parents are built from.
struct Node {
    cv: [u32; 8],
    block: [u32; 16],
    counter: u64,
    block_len: u32,
    flags: u8,
}

impl Node {
    /// The parent's chaining value: one more compression without the root flag.
    fn into_cv(self) -> [u32; 8] {
        compress(
            &self.cv,
            &self.block,
            self.counter,
            self.block_len,
            self.flags,
        )
    }

    /// The 32 bytes a whole hash comes out as, which is the one compression that carries `ROOT`.
    fn root(self) -> [u8; 32] {
        let words = compress(&self.cv, &self.block, 0, self.block_len, self.flags | ROOT);
        let mut out = [0u8; 32];
        for (i, word) in words.iter().enumerate() {
            out[i * 4..i * 4 + 4].copy_from_slice(&word.to_le_bytes());
        }
        out
    }
}

/// How much of a subtree belongs to its left child: the largest power-of-two number of whole chunks
/// that leaves the right child something. BLAKE3's own rule, and the reason a tree of any size can be
/// rebuilt from the byte stream alone.
fn left_len(len: usize) -> usize {
    let full_chunks = (len - 1) / CHUNK_LEN;
    let mut power = 1usize;
    while power * 2 <= full_chunks {
        power *= 2;
    }
    power * CHUNK_LEN
}

fn chunk_node(input: &[u8], counter: u64, iv: &[u32; 8], flags: u8) -> Node {
    let blocks = if input.is_empty() {
        1
    } else {
        input.len().div_ceil(BLOCK_LEN)
    };
    let mut cv = *iv;
    for index in 0..blocks {
        let start = index * BLOCK_LEN;
        let end = (start + BLOCK_LEN).min(input.len());
        let mut block = [0u8; BLOCK_LEN];
        block[..end - start].copy_from_slice(&input[start..end]);
        let words = block_words(&block);
        let mut chunk_flags = flags;
        if index == 0 {
            chunk_flags |= CHUNK_START;
        }
        let body = (end - start) as u32;
        if index + 1 == blocks {
            return Node {
                cv,
                block: words,
                counter,
                block_len: body,
                flags: chunk_flags | CHUNK_END,
            };
        }
        cv = compress(&cv, &words, counter, body, chunk_flags);
    }
    unreachable!("a chunk always has at least one block")
}

fn parent_node(left: [u32; 8], right: [u32; 8], iv: &[u32; 8], flags: u8) -> Node {
    let mut block = [0u32; 16];
    block[..8].copy_from_slice(&left);
    block[8..].copy_from_slice(&right);
    Node {
        cv: *iv,
        block,
        counter: 0,
        block_len: BLOCK_LEN as u32,
        flags: flags | PARENT,
    }
}

fn root_node(input: &[u8], counter: u64, iv: &[u32; 8], flags: u8) -> Node {
    if input.len() <= CHUNK_LEN {
        return chunk_node(input, counter, iv, flags);
    }
    let split = left_len(input.len());
    let left = subtree_cv(&input[..split], counter, iv, flags);
    let right = root_node(
        &input[split..],
        counter + (split / CHUNK_LEN) as u64,
        iv,
        flags,
    );
    parent_node(left, right.into_cv(), iv, flags)
}

fn subtree_cv(input: &[u8], counter: u64, iv: &[u32; 8], flags: u8) -> [u32; 8] {
    if input.len() <= CHUNK_LEN {
        return chunk_node(input, counter, iv, flags).into_cv();
    }
    let split = left_len(input.len());
    let left = subtree_cv(&input[..split], counter, iv, flags);
    let right = subtree_cv(
        &input[split..],
        counter + (split / CHUNK_LEN) as u64,
        iv,
        flags,
    );
    parent_node(left, right, iv, flags).into_cv()
}

/// BLAKE3's hash function with the initial state and the extra flags opened up, which is what both
/// halves of the key schedule are: a hash of the context, then a hash of the material under it.
fn hash_at_once(input: &[u8], iv: &[u32; 8], flags: u8) -> [u8; 32] {
    root_node(input, 0, iv, flags).root()
}

/// BLAKE3's derive-key mode: the context is hashed to an initial state, and the key material is
/// hashed under it. That is `blake3.DeriveKey` in the Go implementation this layer interoperates
/// with - and it is **not** HKDF, which is what §6.2's prose said before the binary settled it.
fn derive_key(context: &[u8], key_material: &[u8]) -> [u8; 32] {
    let context_key = hash_at_once(context, &BLAKE3_IV, DERIVE_KEY_CONTEXT);
    let mut iv = [0u32; 8];
    for (i, word) in iv.iter_mut().enumerate() {
        *word = u32::from_le_bytes(
            context_key[i * 4..i * 4 + 4]
                .try_into()
                .expect("four bytes"),
        );
    }
    hash_at_once(key_material, &iv, DERIVE_KEY_MATERIAL)
}

/// base64url without padding, which is how every key in the config string is written.
fn base64url(text: &str) -> Result<Vec<u8>, String> {
    const ALPHABET: &[u8; 64] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    let mut out = Vec::with_capacity(text.len() * 3 / 4);
    let mut bits = 0u32;
    let mut have = 0u32;
    for byte in text.bytes() {
        let value = match byte {
            b'A'..=b'Z' => byte - b'A',
            b'a'..=b'z' => byte - b'a' + 26,
            b'0'..=b'9' => byte - b'0' + 52,
            b'-' => 62,
            b'_' => 63,
            b'=' => continue,
            other => return Err(format!("{other:?} is not a base64url character")),
        } as u32;
        bits = (bits << 6) | value;
        have += 6;
        if have >= 8 {
            have -= 8;
            out.push((bits >> have) as u8);
        }
    }
    Ok(out)
}

/// AES-256 in counter mode, with a 128-bit big-endian counter bumped per block.
///
/// `cipher.NewCTR` in the reference. This is hand-written because nothing else in the tree needs a
/// bare counter: the U7 envelope wants CBC and every cipher here wants an AEAD.
struct Ctr {
    cipher: aes::Aes256,
    counter: [u8; 16],
    block: [u8; 16],
    used: usize,
}

impl Ctr {
    fn new(key: &[u8], iv: &[u8]) -> Result<Ctr, String> {
        use aes::cipher::KeyInit;
        if iv.len() < 16 {
            return Err(format!(
                "a counter needs a 16-byte iv, and got {}",
                iv.len()
            ));
        }
        let cipher = aes::Aes256::new_from_slice(key)
            .map_err(|_| format!("a counter needs a 32-byte key, and got {}", key.len()))?;
        let mut counter = [0u8; 16];
        counter.copy_from_slice(&iv[..16]);
        Ok(Ctr {
            cipher,
            counter,
            block: [0u8; 16],
            used: 16,
        })
    }

    /// XOR the next keystream bytes over `data`, in place.
    fn apply(&mut self, data: &mut [u8]) {
        use aes::cipher::{Block, BlockCipherEncrypt};
        for byte in data.iter_mut() {
            if self.used == 16 {
                let mut block = Block::<aes::Aes256>::try_from(&self.counter[..])
                    .expect("a counter block is one block");
                self.cipher.encrypt_block(&mut block);
                self.block.copy_from_slice(&block);
                self.used = 0;
                for i in (0..16).rev() {
                    self.counter[i] = self.counter[i].wrapping_add(1);
                    if self.counter[i] != 0 {
                        break;
                    }
                }
            }
            *byte ^= self.block[self.used];
            self.used += 1;
        }
    }
}

/// One direction's AEAD, carrying the nonce the reference keeps inside it.
struct Aead {
    key: ring::aead::LessSafeKey,
    nonce: [u8; 12],
}

impl Aead {
    /// Derive a key from `key_material` under `context`, and wrap it in the AEAD this platform's AES
    /// support selects.
    fn new(context: &[u8], key_material: &[u8], use_aes: bool) -> Result<Aead, String> {
        let derived = derive_key(context, key_material);
        let alg = if use_aes {
            &ring::aead::AES_256_GCM
        } else {
            &ring::aead::CHACHA20_POLY1305
        };
        let key = ring::aead::UnboundKey::new(alg, &derived)
            .map_err(|_| "the derived key did not fit its algorithm".to_string())?;
        Ok(Aead {
            key: ring::aead::LessSafeKey::new(key),
            nonce: [0u8; 12],
        })
    }

    /// The next nonce: counted from the last byte upwards, and used after it is counted.
    fn next(&mut self) -> [u8; 12] {
        for i in (0..12).rev() {
            self.nonce[i] = self.nonce[i].wrapping_add(1);
            if self.nonce[i] != 0 {
                break;
            }
        }
        self.nonce
    }

    fn seal(&mut self, plaintext: &[u8], aad: &[u8]) -> Result<Vec<u8>, String> {
        let nonce = self.next();
        self.seal_under(nonce, plaintext, aad)
    }

    /// The forward-secrecy answer's fixed nonce, which is consumed rather than counted.
    fn seal_max(&self, plaintext: &[u8]) -> Result<Vec<u8>, String> {
        self.seal_under(MAX_NONCE, plaintext, &[])
    }

    fn seal_under(&self, nonce: [u8; 12], plaintext: &[u8], aad: &[u8]) -> Result<Vec<u8>, String> {
        let mut out = plaintext.to_vec();
        self.key
            .seal_in_place_append_tag(
                ring::aead::Nonce::assume_unique_for_key(nonce),
                ring::aead::Aad::from(aad),
                &mut out,
            )
            .map_err(|_| "sealing failed".to_string())?;
        Ok(out)
    }

    fn open(&mut self, record: &mut Vec<u8>, aad: &[u8]) -> Result<(), String> {
        let nonce = self.next();
        self.open_under(nonce, record, aad)
    }

    fn open_max(&self, record: &mut Vec<u8>) -> Result<(), String> {
        self.open_under(MAX_NONCE, record, &[])
    }

    fn open_under(&self, nonce: [u8; 12], record: &mut Vec<u8>, aad: &[u8]) -> Result<(), String> {
        let plain = {
            let opened = self
                .key
                .open_in_place(
                    ring::aead::Nonce::assume_unique_for_key(nonce),
                    ring::aead::Aad::from(aad),
                    record,
                )
                .map_err(|_| "the record did not authenticate".to_string())?;
            opened.len()
        };
        record.truncate(plain);
        Ok(())
    }
}

/// A `17 03 03 <u16 BE>` header for a body of `body` bytes.
fn encode_header(header: &mut [u8; HEADER], body: usize) {
    header[..3].copy_from_slice(&RECORD_KIND);
    header[3] = (body >> 8) as u8;
    header[4] = body as u8;
}

/// The body length a header claims, or an error naming the header.
///
/// The error is what the reference turns into "this session's ticket was refused", so a header that
/// is not one is refused here rather than guessed at.
fn decode_header(header: &[u8; HEADER]) -> Result<usize, String> {
    let length = decode_header_lenient(header);
    if header[..3] != RECORD_KIND || !(MIN_RECORD..=MAX_RECORD).contains(&length) {
        return Err(format!("invalid header: {header:02x?}"));
    }
    Ok(length)
}

/// The same length without the check, because the scrambling pass sees the bytes while they are still
/// scrambled. The reference's own `DecodeHeader` does this and returns zero for a header it dislikes.
fn decode_header_lenient(header: &[u8; HEADER]) -> usize {
    if header[..3] != RECORD_KIND {
        return 0;
    }
    ((header[3] as usize) << 8) | header[4] as usize
}

/// The record-header scrambling of `random` mode, with the skip counters that keep a handshake out.
///
/// A counter is applied five bytes at a time and a record's body is skipped: the body is AEAD output
/// already, and it is the TLS shape that gives this layer away.
struct Scramble {
    out: Ctr,
    peer: Option<Ctr>,
    out_skip: usize,
    out_partial: Vec<u8>,
    in_skip: usize,
    in_partial: Vec<u8>,
}

impl Scramble {
    /// The write direction decodes a header before scrambling it, because it wrote it in the clear.
    fn seal(&mut self, bytes: &mut [u8]) {
        let mut at = 0usize;
        loop {
            if bytes.len() - at <= self.out_skip {
                self.out_skip -= bytes.len() - at;
                break;
            }
            at += self.out_skip;
            self.out_skip = 0;
            let need = HEADER - self.out_partial.len();
            if bytes.len() - at < need {
                self.out_partial.extend_from_slice(&bytes[at..]);
                self.out.apply(&mut bytes[at..]);
                break;
            }
            let mut header = [0u8; HEADER];
            header[..self.out_partial.len()].copy_from_slice(&self.out_partial);
            header[self.out_partial.len()..].copy_from_slice(&bytes[at..at + need]);
            self.out_skip = decode_header_lenient(&header);
            self.out_partial.clear();
            self.out.apply(&mut bytes[at..at + need]);
            at += need;
        }
    }

    /// The read direction is the mirror with the order swapped: a header arrives scrambled, so it is
    /// unscrambled before it can say how long the body is.
    fn open(&mut self, bytes: &mut [u8]) {
        let Some(peer) = self.peer.as_mut() else {
            return;
        };
        let mut at = 0usize;
        loop {
            if bytes.len() - at <= self.in_skip {
                self.in_skip -= bytes.len() - at;
                break;
            }
            at += self.in_skip;
            self.in_skip = 0;
            let need = HEADER - self.in_partial.len();
            if bytes.len() - at < need {
                peer.apply(&mut bytes[at..]);
                self.in_partial.extend_from_slice(&bytes[at..]);
                break;
            }
            peer.apply(&mut bytes[at..at + need]);
            let mut header = [0u8; HEADER];
            header[..self.in_partial.len()].copy_from_slice(&self.in_partial);
            header[self.in_partial.len()..].copy_from_slice(&bytes[at..at + need]);
            self.in_skip = decode_header_lenient(&header);
            self.in_partial.clear();
            at += need;
        }
    }
}

/// A node's key, as the client holds it.
enum Key {
    X25519([u8; X25519_PUBLIC]),
    MlKem(aws_lc_rs::kem::EncapsulationKey),
}

/// What a finished handshake leaves behind, so the next flow through the same node can skip it.
struct Ticket {
    pfs_key: Vec<u8>,
    /// The first sixteen bytes of the node's sealed ticket, which is what it is sent back as.
    handle: Vec<u8>,
    expires: Instant,
}

/// The client half of the layer: one per node, because a ticket belongs to a node.
pub struct Client {
    spec: Spec,
    keys: Vec<Key>,
    /// The relay section's length: every key's worth, less the last one's trailing digest.
    relays: usize,
    use_aes: bool,
    /// A ticket cache, so a second dial can resume instead of paying for the exchange again.
    ///
    /// An `Arc` because the connection shares it: a resumption is not finished when the handshake returns
    /// (the node's half lands on the first read), and that is where a ticket it will not honour is seen -
    /// [`Conn::read`] takes it out of this very cell.
    ticket: Arc<Mutex<Option<Ticket>>>,
}

impl Client {
    /// Build from a config value, refusing anything that is not a shape this can carry.
    pub fn new(value: &str) -> Result<Client, String> {
        let spec = Spec::parse(value)?;
        let mut keys = Vec::with_capacity(spec.keys.len());
        let mut relays = 0usize;
        for key in &spec.keys {
            if key.len() == X25519_PUBLIC {
                keys.push(Key::X25519(
                    key.as_slice().try_into().expect("thirty-two bytes"),
                ));
                relays += X25519_PUBLIC + 32;
            } else {
                let ek = aws_lc_rs::kem::EncapsulationKey::new(&aws_lc_rs::kem::ML_KEM_768, key)
                    .map_err(|_| {
                        format!(
                            "a {MLKEM_PUBLIC}-byte key that is not an ML-KEM-768 encapsulation key"
                        )
                    })?;
                keys.push(Key::MlKem(ek));
                relays += MLKEM_RELAY + 32;
            }
        }
        relays -= 32;
        Ok(Client {
            spec,
            keys,
            relays,
            use_aes: aes_hardware(),
            ticket: Arc::new(Mutex::new(None)),
        })
    }

    /// Whether the config asked to resume at all, for a caller that reports what it built.
    pub fn resumption(&self) -> bool {
        self.spec.resumption
    }

    /// Open a stream to a node: the handshake, then the wrapper every record rides in.
    pub fn handshake(&self, stream: Box<dyn Stream>) -> io::Result<Conn> {
        self.hello(stream).map_err(|e| {
            io::Error::new(
                io::ErrorKind::InvalidData,
                format!("VLESS encryption handshake: {e}"),
            )
        })
    }

    fn hello(&self, stream: Box<dyn Stream>) -> Result<Conn, String> {
        let mut iv = [0u8; 16];
        getrandom::fill(&mut iv).map_err(|e| format!("no randomness for the iv: {e}"))?;

        let (mut lens, gaps) = padding_plan(&self.spec.padding)?;
        let iv_and_relays = 16 + self.relays;
        // Only the iv and the relay section: what follows is appended as the session's own records
        // are built, because their lengths depend on what the exchange turns out to be.
        let mut hello = vec![0u8; iv_and_relays];
        hello[..16].copy_from_slice(&iv);

        // The relay section: one public key or ciphertext per configured key, each tied to the one
        // before it, so a middlebox cannot drop or replace a hop without the client noticing.
        let mut nfs_key: Vec<u8> = Vec::new();
        let mut previous: Option<Ctr> = None;
        let rng = ring::rand::SystemRandom::new();
        {
            let mut at = 16usize;
            for (index, key) in self.keys.iter().enumerate() {
                let (size, secret): (usize, Vec<u8>) = match key {
                    Key::X25519(peer) => {
                        let private = ring::agreement::EphemeralPrivateKey::generate(
                            &ring::agreement::X25519,
                            &rng,
                        )
                        .map_err(|_| "an X25519 key could not be made".to_string())?;
                        let public = private
                            .compute_public_key()
                            .map_err(|_| "an X25519 public key could not be made".to_string())?;
                        hello[at..at + X25519_PUBLIC].copy_from_slice(public.as_ref());
                        (X25519_PUBLIC, x25519_agree(private, peer)?)
                    }
                    Key::MlKem(ek) => {
                        let (ciphertext, secret) = ek
                            .encapsulate()
                            .map_err(|_| "ML-KEM-768 could not encapsulate".to_string())?;
                        hello[at..at + MLKEM_RELAY].copy_from_slice(ciphertext.as_ref());
                        (MLKEM_RELAY, secret.as_ref().to_vec())
                    }
                };
                if self.spec.xor != Xor::Native {
                    // Only a holder of the configuration's key can tell this section from randomness.
                    Ctr::new(&derive_key(CTR_CONTEXT, &self.spec.keys[index]), &iv)?
                        .apply(&mut hello[at..at + size]);
                }
                if let Some(previous) = previous.as_mut() {
                    previous.apply(&mut hello[at..at + X25519_PUBLIC]);
                }
                if index + 1 == self.keys.len() {
                    nfs_key = secret;
                    break;
                }
                // Tie this hop to the next: the next key's digest is written under a counter this
                // hop's own secret seeds.
                let mut next = Ctr::new(&derive_key(CTR_CONTEXT, &secret), &iv)?;
                let mut digest = *blake3::hash(&self.spec.keys[index + 1]).as_bytes();
                next.apply(&mut digest);
                hello[at + size..at + size + X25519_PUBLIC].copy_from_slice(&digest);
                previous = Some(next);
                at += size + X25519_PUBLIC;
            }
        }
        let nfs = Aead::new(&iv, &nfs_key, self.use_aes)?;

        let cached = {
            let mut held = self.ticket.lock().expect("the ticket");
            match held.as_ref() {
                Some(t) if t.expires > Instant::now() => {
                    Some((t.pfs_key.clone(), t.handle.clone()))
                }
                Some(_) => {
                    *held = None;
                    None
                }
                None => None,
            }
        };
        if let Some((pfs_key, handle)) = cached {
            return self.resume(stream, hello, iv, nfs_key, nfs, pfs_key, handle);
        }
        self.fresh(stream, hello, iv, nfs_key, nfs, &mut lens, &gaps, rng)
    }

    /// Forget the cached ticket, if there is one.
    ///
    /// Not just for a refusal: a caller that knows the node restarted (a different node behind the same
    /// name) has the same reason, and the cache is the only thing that has to change.
    pub fn drop_ticket(&self) {
        let mut held = self.ticket.lock().expect("the ticket");
        *held = None;
    }

    /// Whether a ticket is cached, which is what says the next dial will try to resume.
    pub fn has_ticket(&self) -> bool {
        let held = self.ticket.lock().expect("the ticket");
        matches!(held.as_ref(), Some(t) if t.expires > Instant::now())
    }

    /// A ticket the node has to be asked for again, seeded for a test that has no node to ask.
    ///
    /// The policy this exists for - a refusal clears the cache - is not something a server would produce
    /// on request, so the test starts from a ticket and lets the *refusal* be the thing under test.
    #[cfg(test)]
    pub(crate) fn seed_ticket(&self, expires_in: Duration) {
        let mut held = self.ticket.lock().expect("the ticket");
        *held = Some(Ticket {
            pfs_key: vec![0x11u8; 32],
            handle: vec![0x22u8; handle_size()],
            expires: Instant::now() + expires_in,
        });
    }

    /// A resumed session: the node's ticket goes back with a fresh relay section, and the answer
    /// starts with the sixteen bytes the peer's counter and AEAD are derived from.
    #[allow(clippy::too_many_arguments)]
    fn resume(
        &self,
        mut stream: Box<dyn Stream>,
        mut hello: Vec<u8>,
        iv: [u8; 16],
        nfs_key: Vec<u8>,
        mut nfs: Aead,
        pfs_key: Vec<u8>,
        handle: Vec<u8>,
    ) -> Result<Conn, String> {
        let mut united = pfs_key;
        united.extend_from_slice(&nfs_key);
        // Two records on this side: how long the ticket answer is, then the ticket itself. The
        // relay section in front of them is the fresh one the caller just built.
        let length = ipc(nfs.seal(&encode_length(handle.len() + TAG), &[])?);
        let sealed = ipc(nfs.seal(&handle, &[])?);
        let ticket_at = hello.len() + length.len();
        let sent = ticket_at + sealed.len();
        hello.extend_from_slice(&length);
        hello.extend_from_slice(&sealed);
        // The client's own AEAD is derived from that sealed ticket, which is the one piece of the
        // hello both ends can name after the fact.
        let aead = Aead::new(&hello[ticket_at..sent], &united, self.use_aes)?;
        let scramble = match self.spec.xor {
            Xor::Random => Some(Scramble {
                out: Ctr::new(&derive_key(CTR_CONTEXT, &united), &iv)?,
                peer: None,
                out_skip: 0,
                out_partial: Vec::with_capacity(HEADER),
                in_skip: 16,
                in_partial: Vec::with_capacity(HEADER),
            }),
            _ => None,
        };
        stream
            .write_all(&hello[..sent])
            .map_err(|e| format!("the hello could not be sent: {e}"))?;
        stream.flush().ok();
        let mut conn = Conn::new(
            stream,
            // A resumed session has no peer key yet: the node's first sixteen bytes are what it is
            // derived from, which is why this stage exists at all.
            Reader::owed(united.clone(), self.use_aes, Owe::Random(16), None),
            Writer::new(aead, united, self.use_aes),
            scramble,
        );
        // The connection carries the cache it was resumed from, because the resumption is not finished
        // yet: the node's half lands on the first read, and that is where a ticket it will not honour
        // can be seen (`Conn::read` clears the cache there).
        conn.ticket = Some(Arc::clone(&self.ticket));
        Ok(conn)
    }

    /// A fresh session: the forward-secrecy exchange goes out in fragments, and the node answers.
    #[allow(clippy::too_many_arguments)]
    fn fresh(
        &self,
        mut stream: Box<dyn Stream>,
        mut hello: Vec<u8>,
        iv: [u8; 16],
        nfs_key: Vec<u8>,
        mut nfs: Aead,
        lens: &mut [usize],
        gaps: &[Duration],
        rng: ring::rand::SystemRandom,
    ) -> Result<Conn, String> {
        let iv_and_relays = hello.len();
        // The client's own half of the exchange: an ML-KEM-768 pair and an X25519 pair, mixed.
        let decapsulation = aws_lc_rs::kem::DecapsulationKey::generate(&aws_lc_rs::kem::ML_KEM_768)
            .map_err(|_| "an ML-KEM-768 key could not be made".to_string())?;
        let ek = decapsulation
            .encapsulation_key()
            .map_err(|_| "the ML-KEM-768 key has no encapsulation half".to_string())?;
        let ek_bytes = ek
            .key_bytes()
            .map_err(|_| "the ML-KEM-768 key does not encode".to_string())?;
        let x_private =
            ring::agreement::EphemeralPrivateKey::generate(&ring::agreement::X25519, &rng)
                .map_err(|_| "an X25519 key could not be made".to_string())?;
        let x_public = x_private
            .compute_public_key()
            .map_err(|_| "an X25519 public key could not be made".to_string())?;
        let mut pfs_public = Vec::with_capacity(MLKEM_PUBLIC + X25519_PUBLIC);
        pfs_public.extend_from_slice(ek_bytes.as_ref());
        pfs_public.extend_from_slice(x_public.as_ref());

        // The exchange: a length-prefixed record, then the public keys, each sealed in turn.
        let wanted = PFS_EXCHANGE - 18;
        hello.extend_from_slice(&ipc(nfs.seal(&encode_length(wanted), &[])?));
        hello.extend_from_slice(&ipc(nfs.seal(&pfs_public, &[])?));

        // The padding is one record cut into the fragments below, and its plaintext is zeros. What
        // the record carries is the *ciphertext* length of what follows it.
        let padding = lens.iter().sum::<usize>();
        if padding < 34 {
            return Err(format!(
                "the padding came out to {padding} bytes, and the record's own envelope needs 34; \
                 the reference cannot carry this either, so the configuration's padding is the thing \
                 to change"
            ));
        }
        let body = padding - 34;
        hello.extend_from_slice(&ipc(nfs.seal(&encode_length(body + TAG), &[])?));
        hello.extend_from_slice(&ipc(nfs.seal(&vec![0u8; body], &[])?));

        // Out in pieces, with gaps: the first one always carries everything before the padding.
        lens[0] += iv_and_relays + PFS_EXCHANGE;
        let mut rest = hello.as_slice();
        for (i, length) in lens.iter().enumerate() {
            if *length > 0 {
                let (piece, tail) = rest.split_at(*length);
                stream
                    .write_all(piece)
                    .map_err(|e| format!("the hello could not be sent: {e}"))?;
                rest = tail;
            }
            if let Some(gap) = gaps.get(i) {
                if !gap.is_zero() {
                    std::thread::sleep(*gap);
                }
            }
        }
        stream.flush().ok();

        // The node's answer: the exchange, sealed under the fixed nonce. It carries no TLS header -
        // that five-byte one belongs to the data path, where it is also the associated data, and the
        // handshake's own records are opened with none.
        let mut body_bytes = vec![0u8; PFS_REPLY];
        read_exact(&mut *stream, &mut body_bytes).map_err(|e| format!("the answer failed: {e}"))?;
        nfs.open_max(&mut body_bytes)?;

        let mlkem_secret = decapsulation
            .decapsulate(aws_lc_rs::kem::Ciphertext::from(&body_bytes[..MLKEM_RELAY]))
            .map_err(|_| "the ML-KEM-768 ciphertext was refused".to_string())?;
        let x_secret = x25519_agree(
            x_private,
            &body_bytes[MLKEM_RELAY..MLKEM_RELAY + X25519_PUBLIC],
        )?;
        let mut pfs_key = mlkem_secret.as_ref().to_vec();
        pfs_key.extend_from_slice(&x_secret);
        let mut united = pfs_key.clone();
        united.extend_from_slice(&nfs_key);

        let mut reader = Aead::new(&body_bytes[..PFS_REPLY - TAG], &united, self.use_aes)?;
        let writer = Aead::new(&pfs_public, &united, self.use_aes)?;

        // The ticket: sixteen bytes the node sealed, of which the first two say how long it is good
        // for. It is what a resumed session sends back - and what is sent back is the *plaintext*,
        // not the sealed form, because the reference opens it in place and then takes the first
        // sixteen bytes of that same buffer.
        let mut sealed_ticket = vec![0u8; handle_size()];
        read_exact(&mut *stream, &mut sealed_ticket)
            .map_err(|e| format!("the ticket failed: {e}"))?;
        reader.open(&mut sealed_ticket, &[])?;
        let handle = sealed_ticket.clone();
        let seconds = decode_length(&sealed_ticket);

        // Then the padding's length, and the padding itself, which is read on the first read rather
        // than here: the node is allowed to send it slowly, and a dial that waited would not be the
        // shape the reference makes.
        let mut sealed_length = vec![0u8; 18];
        read_exact(&mut *stream, &mut sealed_length)
            .map_err(|e| format!("the padding length failed: {e}"))?;
        reader.open(&mut sealed_length, &[])?;
        let owed = decode_length(&sealed_length) as usize;
        if owed < TAG {
            return Err(format!(
                "the node said its padding is {owed} bytes, which cannot hold a tag"
            ));
        }

        if seconds > 0 {
            let mut held = self.ticket.lock().expect("the ticket");
            *held = Some(Ticket {
                pfs_key,
                // Cloned because the scrambling below still needs the handle as a counter's iv.
                handle: handle.clone(),
                expires: Instant::now() + Duration::from_secs(u64::from(seconds)),
            });
        }
        let scramble = match self.spec.xor {
            Xor::Random => Some(Scramble {
                out: Ctr::new(&derive_key(CTR_CONTEXT, &united), &iv)?,
                peer: Some(Ctr::new(&derive_key(CTR_CONTEXT, &united), &handle)?),
                out_skip: 0,
                out_partial: Vec::with_capacity(HEADER),
                in_skip: owed,
                in_partial: Vec::with_capacity(HEADER),
            }),
            _ => None,
        };
        Ok(Conn::new(
            stream,
            // Two keys, one per direction, and they are not each other's: the writer's context is
            // the public key this client sent, and the reader's is the answer the node sealed under
            // the fixed nonce. The reader keeps the one the handshake already counted two nonces on,
            // because the padding it owes is the third.
            Reader::owed(
                united.clone(),
                self.use_aes,
                Owe::Padding(owed),
                Some(reader),
            ),
            Writer::new(writer, united.clone(), self.use_aes),
            scramble,
        ))
    }
}

/// The sealed ticket's length: a sixteen-byte handle and its tag.
fn handle_size() -> usize {
    16 + TAG
}

/// `[hi, lo]`: the two-byte big-endian length the handshake's own records carry.
fn encode_length(value: usize) -> Vec<u8> {
    vec![(value >> 8) as u8, value as u8]
}

fn decode_length(bytes: &[u8]) -> u16 {
    if bytes.len() < 2 {
        return 0;
    }
    ((bytes[0] as u16) << 8) | bytes[1] as u16
}

/// The inner value of an already-wrapped `Vec`, so a `?` chain does not need a place to put it.
fn ipc(bytes: Vec<u8>) -> Vec<u8> {
    bytes
}

/// Whether to use AES: the reference asks the platform, and leaves ChaCha20 for platforms without it.
fn aes_hardware() -> bool {
    cfg!(any(target_arch = "aarch64", target_arch = "x86_64"))
}

/// A number in `[low, high)`, which is the shape the reference's own draw has: an upper bound it can
/// reach would let the default padding come out empty, and an empty padding record is not a record.
fn rand_between(low: i64, high: i64) -> i64 {
    if high <= low {
        return low;
    }
    let mut raw = [0u8; 8];
    if getrandom::fill(&mut raw).is_err() {
        return low;
    }
    let span = (high - low) as u64;
    low + (u64::from_le_bytes(raw) % span) as i64
}

/// The reference's padding plan: `[chance, low, high]` triples, the even ones lengths and the odd ones
/// gaps, or its own defaults when the config names none.
fn padding_plan(spec: &str) -> Result<(Vec<usize>, Vec<Duration>), String> {
    let mut groups: Vec<[i64; 3]> = Vec::new();
    let mut gap_groups: Vec<[i64; 3]> = Vec::new();
    if spec.is_empty() {
        groups = vec![[100, 111, 1111], [50, 0, 3333]];
        gap_groups = vec![[75, 0, 111]];
    } else {
        for (i, part) in spec.split('.').enumerate() {
            let fields: Vec<&str> = part.split('-').collect();
            let bad = fields.len() < 3 || fields.iter().any(|f| f.is_empty());
            if bad {
                return Err(format!(
                    "{part:?} is not a padding triple; each one is <chance>-<low>-<high>"
                ));
            }
            let mut triple = [0i64; 3];
            for (j, field) in fields.iter().enumerate().take(3) {
                triple[j] = field
                    .parse()
                    .map_err(|_| format!("{field:?} in the padding {part:?} is not a number"))?;
            }
            if i == 0 && (triple[0] < 100 || triple[1] < 35 || triple[2] < 35) {
                return Err(format!(
                    "{part:?} asks for a first padding under 35 bytes, which cannot hold the record \
                     it is part of"
                ));
            }
            if i % 2 == 0 {
                groups.push(triple);
            } else {
                gap_groups.push(triple);
            }
        }
    }
    let mut lens = Vec::with_capacity(groups.len());
    for triple in &groups {
        lens.push(if triple[0] >= rand_between(0, 100) {
            rand_between(triple[1], triple[2] + 1) as usize
        } else {
            0
        });
    }
    if lens.iter().sum::<usize>() > 18 + 65_535 {
        return Err("the padding asks for more than 65553 bytes".to_string());
    }
    let mut gaps = Vec::with_capacity(gap_groups.len());
    for triple in &gap_groups {
        let gap = if triple[0] >= rand_between(0, 100) {
            rand_between(triple[1], triple[2] + 1)
        } else {
            0
        };
        gaps.push(Duration::from_millis(gap.max(0) as u64));
    }
    Ok((lens, gaps))
}

/// Read until `buf` is full, so a short read is not a short record.
fn read_exact(stream: &mut dyn Stream, buf: &mut [u8]) -> io::Result<()> {
    let mut at = 0usize;
    while at < buf.len() {
        match stream.read(&mut buf[at..]) {
            Ok(0) => return Err(io::Error::from(io::ErrorKind::UnexpectedEof)),
            Ok(n) => at += n,
            Err(ref e) if e.kind() == io::ErrorKind::Interrupted => continue,
            Err(e) => return Err(e),
        }
    }
    Ok(())
}

fn x25519_agree(
    private: ring::agreement::EphemeralPrivateKey,
    peer: &[u8],
) -> Result<Vec<u8>, String> {
    ring::agreement::agree_ephemeral(
        private,
        &ring::agreement::UnparsedPublicKey::new(&ring::agreement::X25519, peer),
        |secret| secret.to_vec(),
    )
    .map_err(|_| "the peer's X25519 key did not agree".to_string())
}

/// What the first read still owes before a record: the peer's random half, or its padding.
pub enum Owe {
    /// A resumed session: sixteen bytes the peer's AEAD and counter are derived from.
    Random(usize),
    /// A fresh session: a padding record, which is opened and dropped.
    Padding(usize),
}

/// Where the read side is between records.
#[derive(Clone, Copy, PartialEq, Eq)]
enum Stage {
    /// Nothing in flight, so the next bytes are a record header.
    Idle,
    /// A run that derives the peer's key rather than authenticating anything.
    Key,
    /// A padding record, opened for its own sake.
    Padding,
    /// Five bytes that say how long the record's body is.
    Header,
    /// The body, which authenticates against the header that announced it.
    Body,
}

/// The read direction: one record at a time, resumable at every boundary.
///
/// Resumable because of how this stream is driven. A relay polls the socket and hands over whatever
/// arrived, so a record split across two reads is normal, and a state machine that assumed a whole
/// record would either block or lose the bytes it had. Every stage therefore keeps its own buffer and
/// its own offset, and a would-block leaves both where they are.
struct Reader {
    /// The peer's direction, derived once the handshake says what it is.
    peer: Option<Aead>,
    united: Vec<u8>,
    use_aes: bool,
    stage: Stage,
    /// Bytes still to be read for the current stage.
    want: Vec<u8>,
    want_at: usize,
    /// The header a body authenticates against, which is why it is kept rather than re-read.
    header: [u8; HEADER],
    /// Plaintext the caller has not taken yet.
    plain: Vec<u8>,
    plain_at: usize,
}

impl Reader {
    fn owed(united: Vec<u8>, use_aes: bool, owe: Owe, peer: Option<Aead>) -> Reader {
        let (stage, want) = match owe {
            Owe::Random(n) => (Stage::Key, vec![0u8; n]),
            Owe::Padding(n) => (Stage::Padding, vec![0u8; n]),
        };
        Reader {
            peer,
            united,
            use_aes,
            stage,
            want,
            want_at: 0,
            header: [0; HEADER],
            plain: Vec::new(),
            plain_at: 0,
        }
    }

    /// Whether the peer's half of the key exchange is still owed - the state a resumed session starts in,
    /// and the only state in which a failed read means the ticket.
    fn awaiting_peer_key(&self) -> bool {
        self.stage == Stage::Key
    }

    /// A reader whose peer key is already known, which is what a test needs and what the handshake
    /// paths reach through the two stages above.
    fn with_peer(united: Vec<u8>, use_aes: bool, peer: Aead) -> Reader {
        Reader {
            peer: Some(peer),
            united,
            use_aes,
            stage: Stage::Idle,
            want: Vec::new(),
            want_at: 0,
            header: [0; HEADER],
            plain: Vec::new(),
            plain_at: 0,
        }
    }

    fn read(
        &mut self,
        inner: &mut dyn Stream,
        mut scramble: Option<&mut Scramble>,
        out: &mut [u8],
    ) -> io::Result<usize> {
        if out.is_empty() {
            return Ok(0);
        }
        loop {
            if self.plain_at < self.plain.len() {
                let take = (self.plain.len() - self.plain_at).min(out.len());
                out[..take].copy_from_slice(&self.plain[self.plain_at..self.plain_at + take]);
                self.plain_at += take;
                if self.plain_at == self.plain.len() {
                    self.plain.clear();
                    self.plain_at = 0;
                }
                return Ok(take);
            }
            if self.stage == Stage::Idle && self.want.is_empty() {
                self.want = vec![0u8; HEADER];
                self.want_at = 0;
                self.stage = Stage::Header;
            }
            while self.want_at < self.want.len() {
                match inner.read(&mut self.want[self.want_at..]) {
                    Ok(0) => return Err(io::Error::from(io::ErrorKind::UnexpectedEof)),
                    Ok(n) => self.want_at += n,
                    Err(ref e) if e.kind() == io::ErrorKind::Interrupted => continue,
                    Err(e) => return Err(e),
                }
            }
            if let Some(scramble) = scramble.as_deref_mut() {
                scramble.open(&mut self.want);
            }
            let done = std::mem::take(&mut self.want);
            self.want_at = 0;
            match self.stage {
                Stage::Key => {
                    self.peer = Some(Aead::new(&done, &self.united, self.use_aes).map_err(broken)?);
                    if let Some(scramble) = scramble.as_deref_mut() {
                        scramble.peer = Some(
                            Ctr::new(&derive_key(CTR_CONTEXT, &self.united), &done)
                                .map_err(broken)?,
                        );
                    }
                    self.stage = Stage::Idle;
                }
                Stage::Padding => {
                    let mut done = done;
                    self.peer_mut()?.open(&mut done, &[]).map_err(broken)?;
                    self.stage = Stage::Idle;
                }
                Stage::Header => {
                    self.header.copy_from_slice(&done);
                    let length = decode_header(&self.header).map_err(broken)?;
                    self.want = vec![0u8; length];
                    self.want_at = 0;
                    self.stage = Stage::Body;
                }
                Stage::Body => {
                    let mut done = done;
                    let header = self.header;
                    self.peer_mut()?.open(&mut done, &header).map_err(broken)?;
                    self.plain = done;
                    self.plain_at = 0;
                    self.stage = Stage::Idle;
                }
                Stage::Idle => {}
            }
        }
    }

    fn peer_mut(&mut self) -> io::Result<&mut Aead> {
        self.peer.as_mut().ok_or_else(|| {
            io::Error::new(
                io::ErrorKind::InvalidData,
                "a record arrived before the peer's key was derived",
            )
        })
    }
}

fn broken(e: String) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, e)
}

/// The write direction: plaintext in, records out, with whatever the socket would not take kept.
struct Writer {
    aead: Aead,
    united: Vec<u8>,
    use_aes: bool,
    /// Ciphertext the socket has not accepted yet.
    pending: Vec<u8>,
    pending_at: usize,
}

impl Writer {
    fn new(aead: Aead, united: Vec<u8>, use_aes: bool) -> Writer {
        Writer {
            aead,
            united,
            use_aes,
            pending: Vec::new(),
            pending_at: 0,
        }
    }

    /// One record: the header, then the sealed body, with the header as its own associated data.
    fn seal(&mut self, plaintext: &[u8]) -> Result<Vec<u8>, String> {
        let mut header = [0u8; HEADER];
        encode_header(&mut header, plaintext.len() + TAG);
        // The rekey is the reference's own: the frame that exhausts the counter also names the next
        // key. It cannot happen in a session's lifetime, but a reader who skipped it would be
        // reading a different protocol.
        let rekey = self.aead.nonce == MAX_NONCE;
        let body = self.aead.seal(plaintext, &header)?;
        let mut record = Vec::with_capacity(HEADER + body.len());
        record.extend_from_slice(&header);
        record.extend_from_slice(&body);
        if rekey {
            self.aead = Aead::new(&record, &self.united, self.use_aes)?;
        }
        Ok(record)
    }

    fn flush(&mut self, inner: &mut dyn Stream) -> io::Result<()> {
        while self.pending_at < self.pending.len() {
            match inner.write(&self.pending[self.pending_at..]) {
                Ok(0) => break,
                Ok(n) => self.pending_at += n,
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                Err(ref e) if e.kind() == io::ErrorKind::Interrupted => continue,
                Err(e) => return Err(e),
            }
        }
        if self.pending_at >= self.pending.len() {
            self.pending.clear();
            self.pending_at = 0;
        }
        Ok(())
    }

    fn wants_write(&self) -> bool {
        self.pending_at < self.pending.len()
    }

    fn write(
        &mut self,
        inner: &mut dyn Stream,
        mut scramble: Option<&mut Scramble>,
        buf: &[u8],
    ) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        self.flush(inner)?;
        if self.wants_write() {
            // Nothing is taken while an earlier record is still queued: the caller keeps its bytes
            // and comes back when the descriptor is writable.
            return Ok(0);
        }
        let mut at = 0usize;
        while at < buf.len() {
            let end = (at + MAX_PLAINTEXT).min(buf.len());
            let mut record = self.seal(&buf[at..end]).map_err(broken)?;
            if let Some(scramble) = scramble.as_deref_mut() {
                scramble.seal(&mut record);
            }
            self.pending = record;
            self.pending_at = 0;
            at = end;
            self.flush(inner)?;
            if self.wants_write() {
                break;
            }
        }
        // What the socket refused is held here, and `wants_write` says so, so the input counts as
        // taken: the relay's next pass flushes it rather than the caller sending it again.
        Ok(buf.len())
    }
}

/// The encrypted node: a stream whose bytes are records.
///
/// The socket is behind its own lock because `shutdown_write` and `dup` need it through `&self`, and
/// because a relay may hand the two directions to different threads: a `dup`ed half gets its own
/// socket, which is what makes that safe, and `shareable_across_threads` is the transport's answer
/// rather than this layer's.
pub struct Conn {
    inner: Arc<Mutex<Box<dyn Stream>>>,
    read: Arc<Mutex<Reader>>,
    write: Arc<Mutex<Writer>>,
    scramble: Arc<Mutex<Option<Scramble>>>,
    /// The ticket cache this connection was resumed from, when it was - held so that a resumption that
    /// fails can take the ticket out of it.
    ticket: Option<Arc<Mutex<Option<Ticket>>>>,
}

impl Conn {
    fn new(
        inner: Box<dyn Stream>,
        read: Reader,
        write: Writer,
        scramble: Option<Scramble>,
    ) -> Conn {
        Conn {
            inner: Arc::new(Mutex::new(inner)),
            read: Arc::new(Mutex::new(read)),
            write: Arc::new(Mutex::new(write)),
            scramble: Arc::new(Mutex::new(scramble)),
            ticket: None,
        }
    }
}

impl Read for Conn {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        let mut read = self.read.lock().expect("the reader");
        let mut scramble = self.scramble.lock().expect("the scrambling");
        let mut inner = self.inner.lock().expect("the socket");
        // A resumed session's first read is where the node's half of the ticket exchange arrives, and so
        // the first place a ticket it will not honour can be *seen* - the handshake writes the hello and
        // returns (`resume`), so a dial has nothing to judge. That is why the cache is cleared here: a
        // ticket that failed is worse than none, and clearing it is what makes the next dial a full
        // handshake instead of a repeat of the same failure.
        let awaiting = read.awaiting_peer_key();
        let out_read = read.read(&mut **inner, scramble.as_mut(), out);
        if awaiting && out_read.is_err() {
            drop(read);
            if let Some(ticket) = self.ticket.as_ref() {
                if let Ok(mut held) = ticket.lock() {
                    *held = None;
                }
            }
        }
        out_read
    }
}

impl Write for Conn {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        let mut write = self.write.lock().expect("the writer");
        let mut scramble = self.scramble.lock().expect("the scrambling");
        let mut inner = self.inner.lock().expect("the socket");
        write.write(&mut **inner, scramble.as_mut(), buf)
    }

    fn flush(&mut self) -> io::Result<()> {
        let mut write = self.write.lock().expect("the writer");
        let mut inner = self.inner.lock().expect("the socket");
        write.flush(&mut **inner)
    }
}

impl Stream for Conn {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        // A dup of the transport, not a shared one: the relay only splits a stream that says it can
        // be split, and a socket can because its two directions are two descriptors.
        let inner = self.inner.lock().expect("the socket").dup()?;
        Ok(Box::new(Conn {
            inner: Arc::new(Mutex::new(inner)),
            read: Arc::clone(&self.read),
            write: Arc::clone(&self.write),
            scramble: Arc::clone(&self.scramble),
            // A half of a resumed session is still that session: the ticket it might have to drop is the
            // same cell, and the reader's stage is shared with the other half as well.
            ticket: self.ticket.as_ref().map(Arc::clone),
        }))
    }

    fn shutdown_write(&self) -> io::Result<()> {
        let mut write = self.write.lock().expect("the writer");
        let mut inner = self.inner.lock().expect("the socket");
        write.flush(&mut **inner)?;
        drop(write);
        inner.shutdown_write()
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.inner.lock().expect("the socket").set_nonblocking(on)
    }

    fn shareable_across_threads(&self) -> bool {
        // Read and write hold different counters, but a blocking read holds the socket's lock, so
        // whether two threads may drive this is the transport's answer and not this layer's.
        self.inner
            .lock()
            .expect("the socket")
            .shareable_across_threads()
    }

    #[cfg(unix)]
    fn socket(&self) -> Option<crate::poller::Socket> {
        self.inner.lock().expect("the socket").socket()
    }

    fn wants_write(&self) -> bool {
        self.write.lock().expect("the writer").wants_write()
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::collections::VecDeque;

    /// base64url without padding, so a test's key is written the way a config writes one.
    fn b64url(bytes: &[u8]) -> String {
        const ALPHABET: &[u8; 64] =
            b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
        let mut out = String::new();
        for chunk in bytes.chunks(3) {
            let b = [
                chunk[0],
                chunk.get(1).copied().unwrap_or(0),
                chunk.get(2).copied().unwrap_or(0),
            ];
            let n = ((b[0] as u32) << 16) | ((b[1] as u32) << 8) | b[2] as u32;
            out.push(ALPHABET[(n >> 18) as usize & 63] as char);
            out.push(ALPHABET[(n >> 12) as usize & 63] as char);
            if chunk.len() > 1 {
                out.push(ALPHABET[(n >> 6) as usize & 63] as char);
            }
            if chunk.len() > 2 {
                out.push(ALPHABET[n as usize & 63] as char);
            }
        }
        out
    }

    /// The key schedule, in both directions of evidence: against the crate's own derive-key entry
    /// point for contexts that are text, and against vectors from the Go implementation - which is
    /// what this layer interoperates with - for contexts that are not.
    #[test]
    fn the_key_schedule_is_blake3_s_derive_key_mode() {
        let material = b"key material";
        assert_eq!(
            derive_key(b"a context", material),
            blake3::derive_key("a context", material),
            "hashed context, then the material under it"
        );
        assert_ne!(
            derive_key(b"a context", material),
            derive_key(b"a contexT", material)
        );
        // Longer than a chunk, so the tree the schedule's 1216-byte contexts need is exercised.
        let long = "a context".repeat(200);
        assert_eq!(
            derive_key(long.as_bytes(), material),
            blake3::derive_key(&long, material)
        );

        // `blake3.DeriveKey(out, string(ctx), material)` with `ctx` not valid UTF-8, which is every
        // context this layer actually uses.
        let vectors: [(&[u8], &[u8], &str); 4] = [
            (
                b"",
                b"material",
                "cee19426a06b3703e753380fa558db4a9388860596e99c83763cecb60a903e23",
            ),
            (
                &hex("00ff807f01fe02fd03fc04fb05fa06f9"),
                &hex("deadbeef"),
                "bb085811c1785f06d9118a6c99af95aadfd151de724f031894a092b4598ce1c2",
            ),
            (
                b"VLESS",
                &hex("01020304"),
                "8b6c1228ca5ed291b8ca23997b510e44bbc59f35dee0231394b6adb4a2c17941",
            ),
            (
                &(0..1216u32).map(|i| (i * 7 + 3) as u8).collect::<Vec<u8>>(),
                &[0u8; 96],
                "df70dd2091339a67185654b6e7d03c80943dcb4edfb556ca2c37d924abc20977",
            ),
        ];
        for (context, material, expected) in vectors {
            assert_eq!(
                derive_key(context, material),
                hex(expected).as_slice(),
                "the Go implementation's own answer for a {}-byte context",
                context.len()
            );
        }

        // And the plain hash, which is the same machinery with the standard state and no flags: it
        // pins the chunking and the tree against the crate for inputs the schedule cannot express.
        for len in [0usize, 1, 63, 64, 65, 1024, 1025, 3072, 20_000] {
            let input: Vec<u8> = (0..len).map(|i| (i % 251) as u8).collect();
            assert_eq!(
                hash_at_once(&input, &BLAKE3_IV, 0),
                *blake3::hash(&input).as_bytes(),
                "{len} bytes"
            );
        }
    }

    /// NIST SP 800-38A F.5.5 (AES-256 in counter mode), which is what `cipher.NewCTR` makes - and
    /// which pins the counter as big-endian, the one thing a hand-written CTR gets wrong.
    #[test]
    fn the_counter_is_aes_256_in_counter_mode() {
        let key = hex("603deb1015ca71be2b73aef0857d77811f352c073b6108d72d9810a30914dff4");
        let iv = hex("f0f1f2f3f4f5f6f7f8f9fafbfcfdfeff");
        // Both blocks through one counter, because the second block's keystream is where a counter
        // that did not carry would diverge.
        let mut two = hex("6bc1bee22e409f96e93d7e117393172aae2d8a571e03ac9c9eb76fac45af8e51");
        Ctr::new(&key, &iv).expect("a counter").apply(&mut two);
        assert_eq!(
            two,
            hex("601ec313775789a5b7a7f504bbf3d228f443e3ca4d62b59aca84e990cacaf5c5")
        );
    }

    fn hex(text: &str) -> Vec<u8> {
        (0..text.len() / 2)
            .map(|i| u8::from_str_radix(&text[i * 2..i * 2 + 2], 16).expect("hex"))
            .collect()
    }

    /// The header is a TLS 1.3 application-data record, and a header that is not one is refused
    /// rather than read as a length - the reference leans on that refusal to spot a refused ticket.
    #[test]
    fn a_header_claims_a_tls_record_and_nothing_else() {
        let mut header = [0u8; HEADER];
        encode_header(&mut header, 1232);
        assert_eq!(header, [23, 3, 3, 0x04, 0xd0]);
        assert_eq!(decode_header(&header), Ok(1232));

        let mut wrong = header;
        wrong[0] = 22; // a handshake record, which this layer never writes
        assert!(decode_header(&wrong).is_err());
        // The scrambling pass reads a header it has not unscrambled yet, so it must report a length
        // rather than refuse one: a refusal there would desynchronise the framing, not report it.
        let mut short = header;
        short[3] = 0;
        short[4] = 16;
        assert!(decode_header(&short).is_err(), "under the smallest record");
        assert_eq!(decode_header_lenient(&short), 16);
    }

    /// A record is the plaintext plus twenty-one bytes, and its own header is what authenticates it:
    /// a header changed in flight is a record that does not open.
    #[test]
    fn a_record_is_the_plaintext_plus_its_header_and_tag() {
        let material = b"the session key";
        let context = b"the hello";
        let mut sealer = Aead::new(context, material, true).expect("an AEAD");
        let plaintext = b"a body that goes over the wire";

        let mut header = [0u8; HEADER];
        encode_header(&mut header, plaintext.len() + TAG);
        let body = sealer.seal(plaintext, &header).expect("sealed");
        assert_eq!(header.len() + body.len(), plaintext.len() + 21);

        let mut opener = Aead::new(context, material, true).expect("an AEAD");
        let mut record = body.clone();
        opener.open(&mut record, &header).expect("opened");
        assert_eq!(record, plaintext);

        let mut tampered = header;
        tampered[4] = tampered[4].wrapping_add(1);
        let mut record = body;
        assert!(
            opener.open(&mut record, &tampered).is_err(),
            "the header is the AAD"
        );
    }

    /// The nonce is counted before it is used, which is what makes the node's first answer the one
    /// sealed under nonce 1 - and what a client starting at zero would get wrong.
    #[test]
    fn the_nonce_is_counted_before_it_is_used() {
        let mut aead = Aead::new(b"ctx", b"key", true).expect("an AEAD");
        assert_eq!(aead.next(), {
            let mut n = [0u8; 12];
            n[11] = 1;
            n
        });
        assert_eq!(aead.next()[11], 2, "and it counts, from the last byte up");
        let mut wrapping = Aead {
            key: aead.key.clone(),
            nonce: [0u8; 12],
        };
        wrapping.nonce = [0xff; 12];
        assert_eq!(wrapping.next(), [0u8; 12], "a full counter carries out");
    }

    /// The config string, field by field, including the two ways a key can be written.
    #[test]
    fn a_spec_is_the_three_modes_and_the_two_resumptions() {
        let key = b64url(&[7u8; X25519_PUBLIC]);
        let native = Spec::parse(&format!("{PREFIX}.native.1rtt.{key}")).expect("native");
        assert_eq!(native.xor, Xor::Native);
        assert!(!native.resumption);
        assert_eq!(native.padding, "");
        assert_eq!(native.keys, vec![vec![7u8; X25519_PUBLIC]]);

        let random = Spec::parse(&format!("{PREFIX}.random.0rtt.{key}")).expect("random");
        assert_eq!(random.xor, Xor::Random);
        assert!(random.resumption);
        let scrambled = Spec::parse(&format!("{PREFIX}.xorpub.1rtt.{key}")).expect("xorpub");
        assert_eq!(scrambled.xor, Xor::Pub);

        // The padding comes first and is the run of fields too short to be a key.
        let padded = Spec::parse(&format!(
            "{PREFIX}.native.1rtt.100-111-1111.50-0-3333.{key}"
        ))
        .expect("padded");
        assert_eq!(padded.padding, "100-111-1111.50-0-3333");
        assert_eq!(padded.keys.len(), 1);

        // Two keys, an ML-KEM one and an X25519 one, in that order.
        let mixed = Spec::parse(&format!(
            "{PREFIX}.native.1rtt.{}.{key}",
            b64url(&[3u8; MLKEM_PUBLIC])
        ))
        .expect("two keys");
        assert_eq!(
            mixed.keys.iter().map(Vec::len).collect::<Vec<_>>(),
            vec![MLKEM_PUBLIC, X25519_PUBLIC]
        );
    }

    /// What the parser refuses, because each of these would otherwise become a wire shape.
    #[test]
    fn a_setting_that_is_not_one_is_refused() {
        let key = b64url(&[7u8; X25519_PUBLIC]);
        for bad in [
            "none".to_string(),
            format!("{PREFIX}.native.{key}"),
            format!("mlkem768x25519.{}.1rtt.{key}", "native"),
            format!("{PREFIX}.xor.1rtt.{key}"),
            format!("{PREFIX}.native.600s.{key}"),
            format!("{PREFIX}.native.1rtt.{}", b64url(&[7u8; 33])),
            format!("{PREFIX}.native.1rtt."),
            format!("{PREFIX}.native.1rtt.not*base64"),
        ] {
            assert!(Spec::parse(&bad).is_err(), "{bad:?} should not parse");
        }
        // A key of either size does parse, and the node's key list is what carries it.
        assert!(Spec::parse(&format!("{PREFIX}.native.1rtt.{key}")).is_ok());
        assert!(Spec::parse(&format!(
            "{PREFIX}.native.1rtt.{}",
            b64url(&[1u8; MLKEM_PUBLIC])
        ))
        .is_ok());
    }

    /// The padding defaults are the reference's own, and a first padding too small to hold the record
    /// it is part of is refused rather than truncated.
    #[test]
    fn the_padding_plan_is_the_reference_s() {
        let (lens, gaps) = padding_plan("").expect("the defaults");
        assert_eq!(lens.len(), 2, "two length groups");
        assert_eq!(gaps.len(), 1, "one gap group");
        assert!(
            lens[0] >= 111 && lens[0] <= 1111,
            "the first is the big one: {}",
            lens[0]
        );

        let (lens, gaps) = padding_plan("100-40-40.50-0-10").expect("a written plan");
        assert_eq!(lens, vec![40], "only the even triples are lengths");
        assert_eq!(gaps.len(), 1);
        assert!(
            padding_plan("100-18-18").is_err(),
            "under the envelope's own 34"
        );
        assert!(padding_plan("nonsense").is_err());
    }

    /// A stream the test writes into and reads back, with the same bytes on both sides.
    struct Sink {
        written: Arc<Mutex<Vec<u8>>>,
    }

    impl Read for Sink {
        fn read(&mut self, _: &mut [u8]) -> io::Result<usize> {
            Err(io::Error::from(io::ErrorKind::UnexpectedEof))
        }
    }
    impl Write for Sink {
        fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
            self.written
                .lock()
                .expect("the sink")
                .extend_from_slice(buf);
            Ok(buf.len())
        }
        fn flush(&mut self) -> io::Result<()> {
            Ok(())
        }
    }
    impl Stream for Sink {
        fn dup(&self) -> io::Result<Box<dyn Stream>> {
            Err(io::Error::from(io::ErrorKind::Unsupported))
        }
    }

    /// A two-ended memory pipe that hands over three bytes at a time, so every stage of the reader
    /// has to survive a record arriving in pieces.
    #[derive(Default)]
    struct Wire {
        client_to_node: VecDeque<u8>,
        node_to_client: VecDeque<u8>,
    }

    struct End {
        wire: Arc<Mutex<Wire>>,
        from_client: bool,
    }

    impl End {
        fn pair() -> (End, End) {
            let wire = Arc::new(Mutex::new(Wire::default()));
            (
                End {
                    wire: Arc::clone(&wire),
                    from_client: true,
                },
                End {
                    wire,
                    from_client: false,
                },
            )
        }
    }

    impl Read for End {
        fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
            let mut wire = self.wire.lock().expect("the wire");
            let queue = if self.from_client {
                &mut wire.node_to_client
            } else {
                &mut wire.client_to_node
            };
            let take = out.len().min(3).min(queue.len());
            for byte in out.iter_mut().take(take) {
                *byte = queue.pop_front().expect("a byte in the queue");
            }
            Ok(take)
        }
    }

    impl Write for End {
        fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
            let mut wire = self.wire.lock().expect("the wire");
            let queue = if self.from_client {
                &mut wire.client_to_node
            } else {
                &mut wire.node_to_client
            };
            queue.extend(buf.iter().copied());
            Ok(buf.len())
        }
        fn flush(&mut self) -> io::Result<()> {
            Ok(())
        }
    }

    impl Stream for End {
        fn dup(&self) -> io::Result<Box<dyn Stream>> {
            Ok(Box::new(End {
                wire: Arc::clone(&self.wire),
                from_client: self.from_client,
            }))
        }
    }

    /// The records, both ways, with the scrambling on: what one direction seals the other opens, and a
    /// body larger than one record comes back in order.
    #[test]
    fn records_carry_a_body_both_ways_through_the_scrambling() {
        let material = b"the session key";
        let context = b"the hello";
        let iv = [0x11u8; 16];
        let (client, node) = End::pair();
        let mut out = Conn::new(
            Box::new(client),
            Reader::with_peer(
                material.to_vec(),
                true,
                Aead::new(context, material, true).expect("an AEAD"),
            ),
            Writer::new(
                Aead::new(context, material, true).expect("an AEAD"),
                material.to_vec(),
                true,
            ),
            Some(Scramble {
                out: Ctr::new(&derive_key(CTR_CONTEXT, material), &iv).expect("a counter"),
                peer: Some(Ctr::new(&derive_key(CTR_CONTEXT, material), &iv).expect("a counter")),
                out_skip: 0,
                out_partial: Vec::new(),
                in_skip: 0,
                in_partial: Vec::new(),
            }),
        );
        let mut back = Conn::new(
            Box::new(node),
            Reader::with_peer(
                material.to_vec(),
                true,
                Aead::new(context, material, true).expect("an AEAD"),
            ),
            Writer::new(
                Aead::new(context, material, true).expect("an AEAD"),
                material.to_vec(),
                true,
            ),
            Some(Scramble {
                out: Ctr::new(&derive_key(CTR_CONTEXT, material), &iv).expect("a counter"),
                peer: Some(Ctr::new(&derive_key(CTR_CONTEXT, material), &iv).expect("a counter")),
                out_skip: 0,
                out_partial: Vec::new(),
                in_skip: 0,
                in_partial: Vec::new(),
            }),
        );

        // More than one record's worth, so the 8192-byte cut is exercised as well as the framing.
        let body: Vec<u8> = (0..20_000u32).map(|i| (i % 251) as u8).collect();
        out.write_all(&body).expect("the body goes out");
        let mut got = Vec::new();
        let mut buf = [0u8; 4096];
        while got.len() < body.len() {
            let n = back.read(&mut buf).expect("the body comes back");
            assert!(n > 0);
            got.extend_from_slice(&buf[..n]);
        }
        assert_eq!(got, body);

        // And the other way, so neither direction is the only one tested.
        back.write_all(b"a reply").expect("a reply goes out");
        let mut reply = [0u8; 7];
        let mut filled = 0;
        while filled < reply.len() {
            filled += out
                .read(&mut reply[filled..])
                .expect("the reply comes back");
        }
        assert_eq!(&reply, b"a reply");
    }

    /// The reference's answer to a ticket the node has stopped honouring: forget it, so the next dial is a
    /// full handshake rather than a repeat of something that cannot succeed.
    ///
    /// Where it happens is the finding this test records. The handshake of a resumed session writes the
    /// hello and returns (`resume`): the node's half of the exchange lands on the **first read**, so a
    /// dial has nothing to judge and nothing to redial in. The cache is therefore cleared at that first
    /// read, which is the only point at which the ticket can be known to have failed.
    #[test]
    fn a_resumption_that_fails_its_first_read_drops_the_ticket() {
        let rng = ring::rand::SystemRandom::new();
        let node_private =
            ring::agreement::EphemeralPrivateKey::generate(&ring::agreement::X25519, &rng)
                .expect("a node key");
        let node_public = node_private
            .compute_public_key()
            .expect("its public half")
            .as_ref()
            .to_vec();
        let spec = format!("{PREFIX}.native.1rtt.100-40-40.{}", b64url(&node_public));
        let client = Client::new(&spec).expect("a client");
        client.seed_ticket(Duration::from_secs(60));
        assert!(client.has_ticket(), "seeded, so the next dial resumes");

        // The node is a sink that never answers. The *handshake* still succeeds - it is a write - which
        // is exactly why the refusal cannot be noticed there.
        let mut conn = client
            .handshake(Box::new(Sink {
                written: Arc::new(Mutex::new(Vec::new())),
            }))
            .expect("the hello itself goes out");
        assert!(client.has_ticket(), "nothing has failed yet");

        let mut out = [0u8; 64];
        assert!(
            conn.read(&mut out).is_err(),
            "the node's half never arrives, so the first read fails"
        );
        assert!(
            !client.has_ticket(),
            "and that is where the ticket goes: the next dial will be a full handshake"
        );
    }

    /// An expired ticket is dropped on sight rather than being sent to a node that will refuse it, and the
    /// dial that follows is the fresh one - which is what its error says.
    #[test]
    fn an_expired_ticket_is_not_resumed_from() {
        let rng = ring::rand::SystemRandom::new();
        let node_private =
            ring::agreement::EphemeralPrivateKey::generate(&ring::agreement::X25519, &rng)
                .expect("a node key");
        let node_public = node_private
            .compute_public_key()
            .expect("its public half")
            .as_ref()
            .to_vec();
        let spec = format!("{PREFIX}.native.1rtt.100-40-40.{}", b64url(&node_public));
        let client = Client::new(&spec).expect("a client");
        client.seed_ticket(Duration::from_secs(0));
        assert!(!client.has_ticket(), "zero seconds is already gone");
        // The fresh path reads the padding length *during* the handshake, so a silent node fails here. That
        // `expect` is the whole assertion: a **resumed** handshake writes its hello and returns whatever
        // the node does - it never fails at this point - so an error here says the ticket was not used.
        let e = client
            .handshake(Box::new(Sink {
                written: Arc::new(Mutex::new(Vec::new())),
            }))
            .err()
            .expect("a silent node fails the fresh handshake");
        assert!(
            e.to_string().contains("handshake"),
            "and it is the handshake that failed, which a resumption would not have: {e}"
        );
    }

    /// The hello, byte for byte, against an X25519 NFS key whose private half the test holds: that is
    /// what makes it possible to open the records the client wrote without a node to talk to.
    #[test]
    fn the_hello_is_the_layout_the_reference_writes() {
        let rng = ring::rand::SystemRandom::new();
        let node_private =
            ring::agreement::EphemeralPrivateKey::generate(&ring::agreement::X25519, &rng)
                .expect("a node key");
        let node_public = node_private
            .compute_public_key()
            .expect("its public half")
            .as_ref()
            .to_vec();

        let spec = format!("{PREFIX}.native.1rtt.100-40-40.{}", b64url(&node_public));
        let client = Client::new(&spec).expect("a client");
        let written = Arc::new(Mutex::new(Vec::new()));
        let sink = Sink {
            written: Arc::clone(&written),
        };
        // The handshake fails at its first read, which is fine: every byte it should have written is
        // already in the sink, and that is what this test is about.
        let _ = client.handshake(Box::new(sink));
        let hello = written.lock().expect("the sink").clone();

        // 16 of iv, 32 of relay section, the 1250-byte exchange, then one padding record of 40.
        assert_eq!(hello.len(), 16 + X25519_PUBLIC + PFS_EXCHANGE + 40);
        let iv: [u8; 16] = hello[..16].try_into().expect("an iv");
        let relay = &hello[16..16 + X25519_PUBLIC];

        // The relay section is a real X25519 public key, and the node's half of the exchange is what
        // opens the two records after it. Those records carry no TLS header - that five-byte one
        // belongs to the data path, where it is also the associated data - so they open with none,
        // in the order the client wrote them.
        let nfs_key = x25519_agree(node_private, relay).expect("the relay agrees");
        let mut nfs = Aead::new(&iv, &nfs_key, true).expect("an AEAD");
        let exchange = &hello[16 + X25519_PUBLIC..16 + X25519_PUBLIC + PFS_EXCHANGE];
        let mut first = exchange[..18].to_vec();
        nfs.open(&mut first, &[]).expect("the length opens");
        assert_eq!(decode_length(&first) as usize, PFS_EXCHANGE - 18);

        let mut keys = exchange[18..].to_vec();
        nfs.open(&mut keys, &[]).expect("the keys open");
        assert_eq!(keys.len(), MLKEM_PUBLIC + X25519_PUBLIC);
        assert!(
            aws_lc_rs::kem::EncapsulationKey::new(
                &aws_lc_rs::kem::ML_KEM_768,
                &keys[..MLKEM_PUBLIC]
            )
            .is_ok(),
            "the first 1184 bytes really are an ML-KEM-768 encapsulation key"
        );

        // The padding record: its length record says 18, and its body is the rest of the 40.
        let pad = 16 + X25519_PUBLIC + PFS_EXCHANGE;
        let mut length = hello[pad..pad + 18].to_vec();
        nfs.open(&mut length, &[])
            .expect("the padding length opens");
        assert_eq!(
            decode_length(&length) as usize,
            22,
            "the length record says how long the padding body's *ciphertext* is, not its plaintext"
        );
        let mut padding = hello[pad + 18..].to_vec();
        assert_eq!(padding.len(), 22);
        nfs.open(&mut padding, &[]).expect("the padding opens");
        assert_eq!(padding, vec![0u8; 6], "the reference pads with zeros");
    }
}
