//! Snell v6's *shaped* profile: the numbers both ends derive from the pre-shared key alone.
//!
//! v6's `default` mode does not put a plain record on the wire. Both ends hash a fixed seed together
//! with the key and get thirty-two secret bytes; from those they derive, by a SplitMix64-based PRF
//! under seven namespaces, everything that shapes a connection - how long a salt block is and how its
//! sixteen real bytes are hidden in it, how long each record's random prefix is, whether and how much
//! padding a frame carries, and how the padding's bytes are mixed into the ciphertext.
//!
//! The evidence is the engine's own code, taken with IDA (`py_val`) and cross-checked against
//! `sing-snell/snellv6/profile.go` - every constant and label below is in both:
//!
//! - `sub_1001585CC` builds the context: `crypto_generichash_init(32)` over the 24-byte seed at
//!   `0x10055FB50` (byte for byte `profileSeed`) followed by the PSK, and the four little-endian
//!   `u64`s of the digest are the profile secret;
//! - `sub_10015A34C` is the namespace derivation (`deriveNamespace`: one `domainMul` term, the seed
//!   plus `namespaceAdd`, and the four secret words mixed with `goldenGamma` and two rotations);
//! - `sub_10015A1EC` is the labelled PRF (`prf32Fold`: `b*coefB+addB`, `label*goldenGamma`,
//!   `a*coefA+addA`, then SplitMix64 and fold);
//! - `sub_100159018` is the AES key's own derivation, which is v5's (`Argon2id(psk, salt)`, first
//!   sixteen bytes) and lives in `crate::snell`.
//!
//! **What this module deliberately does not have**, because the engine does not have it either: the
//! shaped *fill* of padding (the engine writes random bytes; sing-box's later `fillPadding` generator
//! is a Surge 6.7.0 addition), a growing frame size (the engine frames at a fixed `0x3fff`), and the
//! first-record padding step. See `ENGINE_FIRST.md` §4 for the decision: where the engine and a peer
//! disagree, the engine wins, and the differences that remain are ones the receiver ignores.

/// The real salt is the v5 one; only its carriage in the shaped block is new.
pub const SALT: usize = crate::snell::SALT;

/// A frame of the sealed records this profile shapes is at most the whole sixteen-bit length field.
pub const FRAME_MAX: usize = 0xffff;

/// Surge's own arithmetic constants (`FUN_1000130ac`, `sub_100014910`/`sub_1000149c4`).
const GOLDEN_GAMMA: u64 = 0x9e37_79b9_7f4a_7c15;
const DOMAIN_MUL: u64 = 0xd6e8_feb8_6659_fd93;
const NAMESPACE_ADD: u64 = 0xa076_1d64_78bd_642f;
const COEF_B: u64 = 0x5899_65cc_7537_4cc3;
const ADD_B: u64 = 0x33a2_13ec_50ff_e2e9;
const COEF_A: u64 = 0xe703_7ed1_a0b4_28db;
const ADD_A: u64 = 0x8f39_07f7_b2b8_0c35;
/// The most padding a frame may be raised by above what the record itself asks for.
const MAX_EXTRA_PADDING: usize = 0x02da;
/// The salt's own namespace is masked with this before it is shuffled.
const SALT_NS_XOR: u64 = 0xdaa6_6d2c_7ddf_743f;
/// The PRF's labels, which are the engine's and the reference's alike.
const LABEL_PADDING: u32 = 0;
const LABEL_MOTIF: u32 = 2;
const LABEL_MIX_OFFSET: u32 = 3;
const LABEL_SALT: u32 = 3;
const LABEL_PROFILE_ID: u32 = 5;
const LABEL_PAD_MIN: u32 = 7;
const LABEL_PAD_MAX: u32 = 8;
const LABEL_PAD_COUNT: u32 = 9;
const LABEL_PAD_INTERVAL: u32 = 10;
const LABEL_SMALL_LIMIT: u32 = 11;
const LABEL_PREFIX_MIN: u32 = 14;
const LABEL_PREFIX_MAX: u32 = 15;
const LABEL_MIX_MODE: u32 = 16;
const LABEL_MIX_ROUNDS: u32 = 17;
const LABEL_MIX_STRIDE: u32 = 18;
const LABEL_MIX_OFFSET_BASE: u32 = 19;
const LABEL_MIX_BLOCK: u32 = 20;
const LABEL_CHUNK_POLICY: u32 = 21;
const LABEL_WRITE_POLICY: u32 = 28;
const LABEL_WRITE_FIRST: u32 = 29;
const LABEL_WRITE_BUCKET: u32 = 30;
const LABEL_WRITE_SEQ: u32 = 31;
const LABEL_WRITE_JITTER: u32 = 32;
const LABEL_RECORD_PREFIX: u32 = 33;
const LABEL_PAYLOAD_PAD: u32 = 34;
const LABEL_WRITE_TARGET: u32 = 35;
const LABEL_WRITE_JITTER_V: u32 = 36;
const LABEL_WRITE_NEXT: u32 = 37;

/// The two domain separators the handshake and the mixing use.
const HANDSHAKE_DOMAIN: u32 = 0x7053;
const MIX_HANDSHAKE_DOMAIN: u32 = 0x51a7;

/// The namespace seeds, each added to `NAMESPACE_ADD` inside the derivation.
const NS_SEED_PROFILE: u64 = 0xb46c_2e7d_9a15_38f1;
const NS_SEED_PREFIX: u64 = 0x5d92_17c0_83e6_4ab9;
const NS_SEED_MOTIF: u64 = 0xa71f_0c54_d839_6e2b;
const NS_SEED_SALT: u64 = 0x3e8a_91b5_2740_f6cd;
const NS_SEED_MIX: u64 = 0xc9f4_260b_7d1e_835a;
const NS_SEED_CHUNK: u64 = 0x62d0_b5e1_9c4a_783f;
const NS_SEED_WRITE: u64 = 0x917b_3c48_e6a2_05d4;

/// The seed the secret is hashed with: the engine's 24 bytes at `0x10055FB50`, byte for byte.
const PROFILE_SEED: [u8; 24] = [
    0x8d, 0x41, 0xa7, 0x13, 0x5c, 0xe2, 0x09, 0xbb, 0x70, 0x2f, 0xd6, 0x94, 0x33, 0x18, 0xc0, 0x6e,
    0x4a, 0x91, 0x25, 0xfd, 0xb8, 0x03, 0x77, 0xac,
];

/// SplitMix64, which is the mixer under every PRF here.
pub fn splitmix64(mut x: u64) -> u64 {
    x ^= x >> 30;
    x = x.wrapping_mul(0xbf58_476d_1ce4_e5b9);
    x ^= x >> 27;
    x = x.wrapping_mul(0x94d0_49bb_1331_11eb);
    x ^ (x >> 31)
}

/// The labelled PRF: a namespace, a label, and two values folded into one 32-bit draw.
fn prf32_fold(namespace: u64, label: u32, a: u64, b: u64) -> u32 {
    let x = namespace
        ^ (b.wrapping_mul(COEF_B).wrapping_add(ADD_B))
        ^ ((label as u64).wrapping_mul(GOLDEN_GAMMA))
        ^ (a.wrapping_mul(COEF_A).wrapping_add(ADD_A));
    let y = splitmix64(x);
    (y ^ (y >> 32)) as u32
}

/// `lo + raw % (hi-lo+1)`: the only way any of these numbers is chosen.
fn pick(raw: u32, lo: usize, hi: usize) -> usize {
    assert!(
        hi >= lo,
        "a profile range with its ends the wrong way round"
    );
    lo + (raw as usize) % (hi - lo + 1)
}

/// The narrowing `min`, for the derivations that cap a value.
fn min(a: usize, b: usize) -> usize {
    if a < b {
        a
    } else {
        b
    }
}

/// The thirty-two secret bytes: `BLAKE2b-256(seed || psk)`.
pub fn secret(psk: &[u8]) -> [u8; 32] {
    use blake2::digest::{Update, VariableOutput};
    let mut hasher = blake2::Blake2bVar::new(32).expect("thirty-two bytes is a BLAKE2b size");
    hasher.update(&PROFILE_SEED);
    hasher.update(psk);
    let mut out = [0u8; 32];
    hasher
        .finalize_variable(&mut out)
        .expect("the output buffer is the size asked for");
    out
}

/// The seven namespaces everything below is drawn from.
struct Namespaces {
    profile: u64,
    prefix: u64,
    motif: u64,
    salt: u64,
    mix: u64,
    chunk: u64,
    write: u64,
}

impl Namespaces {
    /// One seed constant's namespace: the secret's four words mixed with the label and the seed.
    fn derive(secret: &[u8; 32], label: u32, seed: u64) -> u64 {
        let word = |at: usize| u64::from_le_bytes(secret[at..at + 8].try_into().expect("eight"));
        let mixed = (label as u64).wrapping_mul(DOMAIN_MUL)
            ^ seed.wrapping_add(NAMESPACE_ADD)
            ^ word(0)
            ^ word(8).wrapping_add(GOLDEN_GAMMA)
            ^ word(16).rotate_left(17)
            ^ word(24).rotate_right(11);
        splitmix64(mixed)
    }

    fn new(secret: &[u8; 32]) -> Namespaces {
        Namespaces {
            profile: Namespaces::derive(secret, LABEL_PROFILE_ID, NS_SEED_PROFILE),
            prefix: Namespaces::derive(secret, LABEL_PADDING, NS_SEED_PREFIX),
            motif: Namespaces::derive(secret, LABEL_MOTIF, NS_SEED_MOTIF),
            salt: Namespaces::derive(secret, LABEL_SALT, NS_SEED_SALT),
            mix: Namespaces::derive(secret, LABEL_MIX_MODE, NS_SEED_MIX),
            chunk: Namespaces::derive(secret, LABEL_CHUNK_POLICY, NS_SEED_CHUNK),
            write: Namespaces::derive(secret, LABEL_WRITE_POLICY, NS_SEED_WRITE),
        }
    }

    /// Which namespace a label belongs to: the engine's own normalisation.
    fn for_label(&self, label: u32) -> u64 {
        match label {
            LABEL_PADDING | 1 | LABEL_PREFIX_MIN | LABEL_PREFIX_MAX | LABEL_RECORD_PREFIX
            | LABEL_PAYLOAD_PAD => self.prefix,
            LABEL_MOTIF => self.motif,
            LABEL_MIX_OFFSET
            | LABEL_MIX_MODE
            | LABEL_MIX_ROUNDS
            | LABEL_MIX_STRIDE
            | LABEL_MIX_OFFSET_BASE
            | LABEL_MIX_BLOCK => self.mix,
            LABEL_CHUNK_POLICY..=26 => self.chunk,
            LABEL_WRITE_POLICY | LABEL_WRITE_FIRST | LABEL_WRITE_BUCKET | LABEL_WRITE_SEQ
            | LABEL_WRITE_JITTER | LABEL_WRITE_TARGET | LABEL_WRITE_JITTER_V => self.write,
            _ => self.profile,
        }
    }

    fn prf32(&self, label: u32, a: u32, b: u32) -> u32 {
        prf32_fold(self.for_label(label), label, a as u64, b as u64)
    }

    /// A draw with no record in it: the profile's own values are all of this shape.
    fn prf_static(&self, label: u32, domain: u32) -> u32 {
        prf32_fold(self.for_label(label), label, 0, domain as u64)
    }
}

/// Everything about a connection that is derived from the key.
///
/// The fields are the engine's own (its context at `+120..+232`); the ones a later reference has and
/// the engine does not - a padding *generator*, a growing chunk size, a first-record padding step -
/// are deliberately absent, and `padding_len` says so where it would have been.
pub struct Profile {
    namespaces: Namespaces,
    pad_min: usize,
    pad_max: usize,
    pad_count: u32,
    pad_interval: u32,
    small_limit: usize,
    prefix_min_record: usize,
    prefix_max_record: usize,
    mix_mode: u32,
    mix_rounds: u32,
    mix_stride: usize,
    mix_offset_base: usize,
    mix_block: usize,
    write_policy: u32,
    write_first: u32,
    write_jitter: usize,
    write_jitter_pct: usize,
    write_buckets: [usize; 8],
    write_seq: [usize; 8],
    /// How long the first record's salt block is, and how the salt is hidden in it.
    salt_block_len: usize,
    mix_rounds_handshake: u32,
    mix_stride_handshake: usize,
}

impl Profile {
    pub fn new(psk: &[u8]) -> Profile {
        let secret = secret(psk);
        let ns = Namespaces::new(&secret);

        let pad_min = pick(ns.prf_static(LABEL_PAD_MIN, 0), 0x18, 0xa0);
        let pad_max = min(
            pad_min + pick(ns.prf_static(LABEL_PAD_MAX, 0), 0xa0, 0x3c0),
            MAX_EXTRA_PADDING,
        );

        // The handshake's own prefix bounds, which the salt block is sized from.
        let mut prefix_min_hs = pick(
            ns.prf_static(LABEL_PREFIX_MIN, HANDSHAKE_DOMAIN),
            0x10,
            0x60,
        );
        let prefix_max_hs = min(
            prefix_min_hs
                + pick(
                    ns.prf_static(LABEL_PREFIX_MAX, HANDSHAKE_DOMAIN),
                    0x10,
                    0xa0,
                ),
            0x80,
        );
        prefix_min_hs = min(prefix_min_hs, prefix_max_hs);
        let salt_prefix_len = pick(
            ns.prf_static(LABEL_RECORD_PREFIX, HANDSHAKE_DOMAIN),
            prefix_min_hs,
            prefix_max_hs,
        );

        let mut prefix_min_record = pick(ns.prf_static(LABEL_PREFIX_MIN, 0), 0x08, 0x50);
        let prefix_max_record = min(
            prefix_min_record + pick(ns.prf_static(LABEL_PREFIX_MAX, 0), 0x10, 0xa0),
            0x80,
        );
        prefix_min_record = min(prefix_min_record, prefix_max_record);

        let mut write_buckets = [0usize; 8];
        let mut write_seq = [0usize; 8];
        for index in 0..8 {
            write_buckets[index] = pick(
                ns.prf_static(LABEL_WRITE_BUCKET, index as u32),
                0x140,
                0x5b4,
            );
            write_seq[index] = pick(ns.prf_static(LABEL_WRITE_SEQ, index as u32), 0x168, 0x5b4);
        }

        Profile {
            pad_min,
            pad_max,
            pad_count: pick32(ns.prf_static(LABEL_PAD_COUNT, 0), 2, 8),
            pad_interval: pick32(ns.prf_static(LABEL_PAD_INTERVAL, 0), 2, 0x0b),
            small_limit: pick(ns.prf_static(LABEL_SMALL_LIMIT, 0), 0x60, 0x300),
            prefix_min_record,
            prefix_max_record,
            mix_mode: ns.prf_static(LABEL_MIX_MODE, 0) % 3,
            mix_rounds: pick32(ns.prf_static(LABEL_MIX_ROUNDS, 0), 1, 3),
            mix_stride: pick(ns.prf_static(LABEL_MIX_STRIDE, 0), 2, 13),
            mix_offset_base: pick(ns.prf_static(LABEL_MIX_OFFSET_BASE, 0), 0, 15),
            mix_block: pick(ns.prf_static(LABEL_MIX_BLOCK, 0), 8, 0x40),
            write_policy: ns.prf_static(LABEL_WRITE_POLICY, 0) % 3,
            write_first: pick32(ns.prf_static(LABEL_WRITE_FIRST, 0), 4, 8),
            write_jitter: pick(ns.prf_static(LABEL_WRITE_JITTER, 0), 0x08, 0x60),
            write_jitter_pct: pick(ns.prf_static(LABEL_WRITE_POLICY, 0x504c), 8, 0x30),
            write_buckets,
            write_seq,
            salt_block_len: SALT + salt_prefix_len,
            mix_rounds_handshake: pick32(
                ns.prf_static(LABEL_MIX_ROUNDS, MIX_HANDSHAKE_DOMAIN),
                1,
                4,
            ),
            mix_stride_handshake: pick(
                ns.prf_static(LABEL_MIX_STRIDE, MIX_HANDSHAKE_DOMAIN),
                0x11,
                0xfb,
            ),
            namespaces: ns,
        }
    }

    /// How long the first record's salt block is.
    pub fn salt_block_len(&self) -> usize {
        self.salt_block_len
    }

    /// Hide this connection's salt in a block of that length, which is what goes on the wire in front
    /// of the first record.
    pub fn write_salt(&self, salt: &[u8; SALT], block: &mut [u8]) {
        let perm = self.shuffle_perm(self.mix_rounds_handshake, block.len());
        for index in 0..SALT {
            block[perm[index]] = self.salt_mask(self.mix_stride_handshake, index) ^ salt[index];
        }
    }

    /// The other end's: take the salt back out of the block the peer sent.
    pub fn read_salt(&self, block: &[u8]) -> Result<[u8; SALT], String> {
        if block.len() < self.salt_block_len {
            return Err(format!(
                "snell v6: a salt block is {} bytes, not {}",
                self.salt_block_len,
                block.len()
            ));
        }
        let perm = self.shuffle_perm(self.mix_rounds_handshake, self.salt_block_len);
        let mut salt = [0u8; SALT];
        for index in 0..SALT {
            salt[index] = self.salt_mask(self.mix_stride_handshake, index) ^ block[perm[index]];
        }
        Ok(salt)
    }

    /// One salt byte's mask, which is a stride over the index and a draw from the salt namespace under
    /// the handshake's own domain.
    fn salt_mask(&self, stride: usize, index: usize) -> u8 {
        let prf = prf32_fold(
            self.namespaces.salt,
            LABEL_MOTIF,
            MIX_HANDSHAKE_DOMAIN as u64,
            index as u64,
        );
        (index as u8).wrapping_mul(stride as u8) ^ (prf as u8)
    }

    /// The permutation the salt's bytes are placed by: a Fisher-Yates whose draws come from the salt's
    /// own namespace and a domain per round.
    fn shuffle_perm(&self, rounds: u32, length: usize) -> Vec<usize> {
        let mut out: Vec<usize> = (0..length).collect();
        if length == 0 {
            return out;
        }
        for round in 0..rounds.max(1) {
            let domain = MIX_HANDSHAKE_DOMAIN + round;
            for i in 0..length {
                let span = (length - i) as u64;
                let raw = salt_shuffle_prf(self.namespaces.salt, domain, i) as u64;
                let j = i + (raw % span) as usize;
                out.swap(i, j);
            }
        }
        out
    }

    /// How long this record's random prefix is.
    pub fn record_prefix_len(&self, seq: u32) -> usize {
        pick(
            self.namespaces.prf32(LABEL_RECORD_PREFIX, seq, 0),
            self.prefix_min_record,
            self.prefix_max_record,
        )
    }

    /// How much padding this frame carries.
    ///
    /// The engine's rule, and deliberately not the reference's fuller one: there is no generator to
    /// fill it with (the bytes are random) and no first-record step to raise it (`firstRecordPadding`
    /// is a Surge 6.7.0 addition) - see `ENGINE_FIRST.md` §4. `total_len` is the salt block's length
    /// on the first record and zero after it, which is what the frame is measured from.
    pub fn padding_len(
        &self,
        seq: u32,
        payload_len: usize,
        prefix_len: usize,
        total_len: usize,
    ) -> usize {
        let mut padding = 0usize;
        if seq < self.pad_count
            || (payload_len > 0 && payload_len <= self.small_limit)
            || (self.pad_interval > 0 && seq.is_multiple_of(self.pad_interval))
        {
            padding = pick(
                self.namespaces
                    .prf32(LABEL_PAYLOAD_PAD, seq, payload_len as u32),
                self.pad_min,
                self.pad_max,
            );
        }
        let tag = if payload_len > 0 { snell_tag() } else { 0 };
        let frame = total_len + prefix_len + header_cipher() + padding + payload_len + tag;
        let target = self.write_target(seq, frame);
        if target > frame {
            padding += min(target - frame, MAX_EXTRA_PADDING);
        }
        min(padding, FRAME_MAX)
    }

    /// The frame length the padding is aimed at, which is what makes a connection's records the sizes
    /// a browser's would be rather than the sizes the payload asked for.
    fn write_target(&self, seq: u32, frame_len: usize) -> usize {
        if frame_len > 0x05b3 {
            return min(frame_len, FRAME_MAX);
        }
        let mut target = if seq < self.write_first {
            self.write_seq[(seq as usize).min(self.write_seq.len() - 1)]
        } else {
            let index = self
                .namespaces
                .prf32(LABEL_WRITE_TARGET, seq, frame_len as u32) as usize
                % self.write_buckets.len();
            self.write_buckets[index]
        };
        if self.write_policy == 2 {
            let raw = self.namespaces.prf32(LABEL_WRITE_JITTER_V, seq, 0) as usize;
            let jitter = raw % (self.write_jitter * 2 + 1);
            target = target
                .saturating_sub(self.write_jitter)
                .saturating_add(jitter)
                .max(1);
        }
        let spread = min(
            MAX_EXTRA_PADDING,
            frame_len.saturating_mul(self.write_jitter_pct) / 100,
        );
        if self
            .namespaces
            .prf32(LABEL_WRITE_TARGET, seq, spread as u32)
            & 1
            == 0
        {
            target = min(target + spread, FRAME_MAX);
        } else {
            target = target.saturating_sub(spread >> 1);
        }
        while frame_len > target {
            let index = self.namespaces.prf32(LABEL_WRITE_NEXT, seq, target as u32) as usize
                % self.write_buckets.len();
            let next = self.write_buckets[index];
            target = if next <= target {
                let raised = target + self.pad_max;
                if raised > FRAME_MAX {
                    return FRAME_MAX;
                }
                raised
            } else {
                next
            };
        }
        target
    }

    /// Mix a frame's padding and its payload ciphertext, which both ends do: the operation is its own
    /// inverse, so the receiver runs the same one before opening the payload.
    ///
    /// The engine's own mix is `sub_10015A02C(ctx, seq, padding, padLen, payloadCipher, cipherLen)`, and
    /// it takes **no handshake flag**: one mode (`+151`), one round count (`+152`), one block (`+153`),
    /// one stride (`+154`) and one offset base (`+155`) serve every record of the connection. Its mode 2
    /// folds `3 * goldenGamma` - which is byte for byte the `0xDAA66D2C7DDF743F` it XORs in, so the term
    /// the compiler folded away was `label * goldenGamma` for the offset label - into the mix namespace,
    /// which is the same draw `mixing.go`'s `prf32(labelMixOffset, seq, round)` makes.
    pub fn mix(&self, seq: u32, padding: &mut [u8], payload: &mut [u8]) {
        let n = min(padding.len(), payload.len());
        if n == 0 {
            return;
        }
        let rounds = self.mix_rounds;
        let stride = self.mix_stride;
        let offset_base = self.mix_offset_base;
        for round in 0..rounds {
            match self.mix_mode {
                0 => {
                    let step = usize::max(stride + (round % 3) as usize, 1);
                    let mut at = offset_base % step;
                    while at < n {
                        core::mem::swap(&mut padding[at], &mut payload[at]);
                        at += step;
                    }
                }
                1 => {
                    let block = self.mix_block;
                    let mut at = (round as usize & 1) * block;
                    while at + block <= n {
                        for i in at..at + block {
                            core::mem::swap(&mut padding[i], &mut payload[i]);
                        }
                        at += block * 2;
                    }
                }
                _ => {
                    let step = usize::max(stride + (round % 3) as usize, 1);
                    let raw = self.namespaces.prf32(LABEL_MIX_OFFSET, seq, round) as usize;
                    let mut at = (raw + offset_base) % step;
                    while at < n {
                        core::mem::swap(&mut padding[at], &mut payload[at]);
                        at += step;
                    }
                }
            }
        }
    }
}

/// The salt's shuffle draw: the index, the seed and the round's domain folded together.
fn salt_shuffle_prf(ns_salt: u64, domain: u32, index: usize) -> u32 {
    let rdx = (index as u64).wrapping_mul(COEF_B).wrapping_add(ADD_B);
    let rdi = ns_salt ^ SALT_NS_XOR;
    let rsi = (domain as u64).wrapping_mul(COEF_A).wrapping_add(ADD_A);
    let y = splitmix64(rdx ^ rdi ^ rsi);
    (y ^ (y >> 32)) as u32
}

/// `lo + raw % (hi-lo+1)` for the 32-bit draws.
fn pick32(raw: u32, lo: u32, hi: u32) -> u32 {
    assert!(
        hi >= lo,
        "a profile range with its ends the wrong way round"
    );
    lo + raw % (hi - lo + 1)
}

/// The header and tag lengths of the record layer this profile shapes.
fn header_cipher() -> usize {
    crate::snell::HEADER_CIPHER
}

fn snell_tag() -> usize {
    crate::snell::TAG
}

#[cfg(test)]
mod tests {
    use super::*;

    /// Everything about a connection comes from the key, so the same key gives the same profile on both
    /// ends - which is the whole point of deriving it rather than sending it - and a different key
    /// gives a different one.
    #[test]
    fn the_profile_is_a_function_of_the_key() {
        let a = Profile::new(b"shadowcore-interop");
        let b = Profile::new(b"shadowcore-interop");
        assert_eq!(a.salt_block_len(), b.salt_block_len());
        assert_eq!(a.pad_min, b.pad_min);
        assert_eq!(a.write_seq, b.write_seq);
        assert_eq!(a.mix_block, b.mix_block);

        let other = Profile::new(b"shadowcore-interoper");
        let differs = a.salt_block_len() != other.salt_block_len()
            || a.pad_min != other.pad_min
            || a.write_seq != other.write_seq
            || a.mix_block != other.mix_block;
        assert!(differs, "a one-byte change in the key moves something");
    }

    /// Every derived value falls inside the range the engine's own code picks from; a derivation that
    /// could produce a nonsense length is the failure this test exists for.
    #[test]
    fn every_value_is_inside_the_range_the_engine_picks_from() {
        for psk in [
            &b"shadowcore-interop"[..],
            &b"a"[..],
            &b"another-key-here"[..],
        ] {
            let profile = Profile::new(psk);
            let salt = profile.salt_block_len();
            assert!((32..=144).contains(&salt), "salt block: {salt}");
            assert!((24..=160).contains(&profile.pad_min), "pad min");
            assert!(profile.pad_max >= profile.pad_min && profile.pad_max <= 730);
            assert!((2..=8).contains(&profile.pad_count));
            assert!((2..=11).contains(&profile.pad_interval));
            assert!((96..=768).contains(&profile.small_limit));
            assert!(profile.mix_mode <= 2);
            assert!((1..=3).contains(&profile.mix_rounds));
            assert!((2..=13).contains(&profile.mix_stride));
            assert!(profile.mix_offset_base <= 15);
            assert!((8..=64).contains(&profile.mix_block));
            assert!((8..=96).contains(&profile.write_jitter));
            assert!((8..=48).contains(&profile.write_jitter_pct));
            assert!((4..=8).contains(&profile.write_first));
            assert!((1..=4).contains(&profile.mix_rounds_handshake));
            assert!((17..=251).contains(&profile.mix_stride_handshake));
            for bucket in profile.write_buckets {
                assert!((320..=1460).contains(&bucket), "write bucket: {bucket}");
            }
            for seq in profile.write_seq {
                assert!((360..=1460).contains(&seq), "write sequence: {seq}");
            }
            for record in 0..8u32 {
                let prefix = profile.record_prefix_len(record);
                assert!((8..=128).contains(&prefix), "record prefix: {prefix}");
            }
        }
    }

    /// The salt goes into a block of a derived length and comes back out of it: the shuffle and the
    /// mask are each other's inverse, which is what the first record depends on.
    #[test]
    fn the_salt_round_trips_through_its_block() {
        let profile = Profile::new(b"shadowcore-interop");
        let salt = [0x5au8; SALT];
        let mut block = vec![0u8; profile.salt_block_len()];
        profile.write_salt(&salt, &mut block);
        assert!(
            !block[..SALT].iter().all(|byte| *byte == 0x5a),
            "the salt is not sitting in the clear at the front"
        );
        assert_eq!(profile.read_salt(&block).expect("reads back"), salt);
        assert!(
            profile.read_salt(&block[..SALT]).is_err(),
            "a block that is too short is refused"
        );
    }

    /// Mixing is its own inverse - the property the record layer relies on, since the receiver runs the
    /// same pass before opening a payload.
    #[test]
    fn mixing_is_its_own_inverse() {
        let profile = Profile::new(b"shadowcore-interop");
        for seq in 0..4u32 {
            // The two regions take disjoint values, so *any* swap shows up: a swap of equal bytes is a
            // no-op and would make this test pass for the wrong reason.
            let mut padding = vec![0x00u8; 96];
            let mut payload = vec![0xffu8; 96];
            let (before_padding, before_payload) = (padding.clone(), payload.clone());
            profile.mix(seq, &mut padding, &mut payload);
            assert_ne!(padding, before_padding, "seq {seq}: something moved");
            profile.mix(seq, &mut padding, &mut payload);
            assert_eq!(padding, before_padding, "seq {seq}: and it moves back");
            assert_eq!(payload, before_payload);
        }
    }

    /// The first records always carry padding, which is the part of the rule that is unconditional.
    #[test]
    fn the_first_records_always_carry_padding() {
        let profile = Profile::new(b"shadowcore-interop");
        for seq in 0..profile.pad_count {
            let padding = profile.padding_len(seq, 1200, 40, 0);
            assert!(
                padding >= profile.pad_min,
                "seq {seq}: {padding} is less than the minimum the rule picks from"
            );
            assert!(padding <= FRAME_MAX);
        }
        // And a frame that is already longer than anything the profile aims at is left alone.
        let long = profile.padding_len(9, 0xffff - 64, 8, 0);
        assert!(long <= FRAME_MAX);
    }
}
