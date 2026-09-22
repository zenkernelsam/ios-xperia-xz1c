//! Snell's record layer: what runs under a Snell tunnel (`DLWSnellBackend`, Snell v4 and v5).
//!
//! Snell is Surge's protocol, and this is the part of it that is not a request: a byte stream carried
//! in AEAD records whose *sizes* are shaped to look like bulk transfer rather than like a protocol
//! with messages. The version is a knob rather than a different format - v4 and v5 use the same record
//! layer down to the constants, written decimal in one and hexadecimal in the other (1460/55/39
//! against 0x5b4/0x37/0x27) - which is why one module serves both.
//!
//! The evidence is two-sided, which is this project's habit for a wire format:
//!
//! - **the engine's own code** (`analysis/.ida-mcp/raw/-_DLWSnellBackend_*.c`): the request layout in
//!   `handshakeBuffer:`, the record header in `sub_100157E34`, the nonce counter in `sub_1001583B4`,
//!   the Argon2id parameters in `sub_100157C30`, the per-connection salt in `sub_100157B90`.
//! - **an independent implementation** (`github.com/sagernet/sing-snell`, which interops with Surge's
//!   own servers): `crypto.go`'s `DeriveKey`/`IncreaseNonce`, `record.go`'s `sealHeader` and
//!   `ReadRecord`, `snellv5/record.go`'s `nextPayloadLimit`/`fillPadding`.
//!
//! The two agree byte for byte on the framing, the key derivation, the AEAD and the address encoding.
//! Where they do *not* agree - Surge's `proto=1` (whose v1-v3 path sing-box does not implement at
//! all) and the engine's `isMux` (which turns the record layer off, and is not sing-box's reuse) -
//! this kernel refuses by name rather than guessing: see `backend/snell.rs`.
//!
//! What is here is the layer and nothing that touches a socket. [`Sealer`] and [`Opener`] are state
//! machines over byte slices, and time is a parameter because the shaping envelope is measured against
//! wall-clock seconds - the one place in this kernel where that is true, and it is true because the
//! peer resets its envelope on the same schedule, so a different clock would be a different shape.

// AES-128-GCM through `aes-gcm`, the crate the Shadowsocks oracle already uses. Not the kernel's own
// `cipher::Dispatch`: that one owns a counter and advances it once per call, while this layer's nonce
// advances *twice* per record - once for the header and once for the payload - and it is the layer
// that has to keep that count under control.
use aes_gcm::aead::{Aead as _, KeyInit, Nonce as AeadNonce, Payload};
use aes_gcm::Aes128Gcm;

/// The cipher Snell uses, by the name a config or a log would call it.
pub const CIPHER: &str = "aes-128-gcm";

/// The cipher's nonce type: `aead` 0.6's `Nonce` alias takes the *cipher* as its parameter rather
/// than the length, so it is spelled through the cipher this layer uses.
type Nonce = AeadNonce<Aes128Gcm>;

/// The cipher's view of the counter.
fn nonce(counter: &[u8; NONCE]) -> Nonce {
    Nonce::from(*counter)
}

/// The plaintext header of a record: `04 00 00 | padding | payload`, before it is sealed.
pub const HEADER_PLAIN: usize = 7;

/// The length of an AEAD tag.
pub const TAG: usize = 16;

/// The header as it appears on the wire: its plaintext plus its tag.
pub const HEADER_CIPHER: usize = HEADER_PLAIN + TAG;

/// A connection's salt: drawn per connection, and carried in front of the first record.
pub const SALT: usize = 16;

/// The nonce's length: a counter that starts at zero on every connection and never repeats per key.
pub const NONCE: usize = 12;

/// The most a single record may carry.
pub const MAX_PAYLOAD: usize = 0x3fff;

/// The first byte of a record header, which is checked rather than assumed.
pub const HEADER_VERSION: u8 = 0x04;

/// The first byte of a request.
pub const REQUEST_VERSION: u8 = 0x01;

/// Connect and let the server open the target (`CommandConnect`). The other commands are the server's
/// own: `0x05` is the reuse handshake and `0x06` is the datagram tunnel, neither of which this layer
/// speaks.
pub const COMMAND_CONNECT: u8 = 0x01;

/// The server's reply byte in front of the first payload it sends: the tunnel is up.
pub const REPLY_TUNNEL: u8 = 0x00;

/// A refusal, with `code | length | message` behind it, in place of the first payload.
pub const REPLY_ERROR: u8 = 0x02;

/// The sizing the envelope is built from: a TCP maximum segment size, the overhead a first record
/// carries (salt, header and tag), and the overhead a later one does.
const FRAME_SIZE: usize = 1460;
const FIRST_RECORD_OVERHEAD: usize = 55;
const RESET_RECORD_OVERHEAD: usize = 39;
/// How much a frame's payload allowance grows per frame.
const FRAME_PAYLOAD_STEP: usize = FRAME_SIZE - RESET_RECORD_OVERHEAD;

/// The first record always carries padding, between these bounds.
const INITIAL_PADDING_MIN: usize = 0x100;
const INITIAL_PADDING_SPAN: usize = 0x100;

/// The envelope advances once per this many bytes of a stream, not once per write: the server's own
/// pacing works in batches of three 64 KiB reads.
const STREAM_BATCH: usize = 3 * 64 * 1024;

/// An idle connection's envelope resets after this many seconds.
const FRAME_RESET_SECS: u64 = 31;

/// The AEAD key a connection's salt derives from the pre-shared key.
///
/// Argon2id with the parameters Surge's own client uses: three passes, eight KiB, one lane, and the
/// first sixteen bytes of a thirty-two byte output. The memory-hardness is what makes the key
/// unrecoverable from a recording of a handshake, and eight KiB is small enough that a connection
/// pays for it in noise.
pub fn derive_key(psk: &[u8], salt: &[u8]) -> Result<[u8; 16], String> {
    let params = argon2::Params::new(8, 3, 1, Some(32)).map_err(|e| e.to_string())?;
    let kdf = argon2::Argon2::new(argon2::Algorithm::Argon2id, argon2::Version::V0x13, params);
    let mut out = [0u8; 32];
    kdf.hash_password_into(psk, salt, &mut out)
        .map_err(|e| e.to_string())?;
    let mut key = [0u8; 16];
    key.copy_from_slice(&out[..16]);
    Ok(key)
}

/// Advance the counter by one, least significant byte first: `IncreaseNonce`, which is also what
/// Surge's own client does. Wrapping is the point - a counter that has run out of one byte carries
/// into the next rather than repeating a nonce under the same key.
pub fn increase_nonce(nonce: &mut [u8; NONCE]) {
    for byte in nonce.iter_mut() {
        *byte = byte.wrapping_add(1);
        if *byte != 0 {
            return;
        }
    }
}

/// The request that opens a tunnel: `01 | command | clientIdLen | hostlen | host | port`.
///
/// The host is the *string* that was dialled even when it is a literal address - the engine's
/// `SNConnectorV4::targetHandshakeData:` writes a literal the same way - and the port is big-endian.
/// No client id is sent: this kernel has no user keys, and an empty one is what a server without them
/// expects.
pub fn request(host: &str, port: u16) -> Result<Vec<u8>, String> {
    if host.is_empty() || host.len() > 255 {
        return Err(format!(
            "snell: the target's host must be 1 to 255 bytes, got {}",
            host.len()
        ));
    }
    let mut out = Vec::with_capacity(6 + host.len());
    out.extend_from_slice(&[REQUEST_VERSION, COMMAND_CONNECT, 0]);
    out.push(host.len() as u8);
    out.extend_from_slice(host.as_bytes());
    out.extend_from_slice(&port.to_be_bytes());
    Ok(out)
}

/// The padding the first record carries, drawn per connection.
pub fn draw_initial_padding() -> Result<usize, String> {
    let mut bytes = [0u8; 2];
    getrandom::fill(&mut bytes)
        .map_err(|e| format!("no randomness for the first record's padding: {e}"))?;
    Ok(INITIAL_PADDING_MIN + u16::from_le_bytes(bytes) as usize % INITIAL_PADDING_SPAN)
}

/// One record's shape, read out of its header.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Record {
    /// How much padding sits in front of the payload.
    pub padding: usize,
    /// How much payload the record carries. Zero is the end of the stream.
    pub payload: usize,
}

impl Record {
    /// How many bytes the whole record takes: the header, the padding, the payload and its tag.
    pub fn total(&self) -> usize {
        HEADER_CIPHER + self.padding + self.payload + TAG
    }
}

/// The sending half: one key, one nonce and the shaping envelope.
///
/// Everything about it is a function of what was configured and what the clock says, which is what
/// makes the envelope testable: the same [key, padding, seed, now] produces the same bytes, so a
/// record's size can be pinned by a test and a mistake in the growth rule cannot hide behind timing.
pub struct Sealer {
    aead: Aes128Gcm,
    nonce: [u8; NONCE],
    /// When the last frame went out, in seconds, or zero for "none yet" - which is also the state the
    /// envelope starts from.
    last_frame: u64,
    /// How much the next frame of the current batch may carry, and how much a frame is capped at.
    frame_limit: usize,
    batch_limit: usize,
    /// How much of the current batch is left.
    batch_left: usize,
    /// The first record's padding length.
    padding: usize,
    /// The padding's content comes from this seeded stream rather than from the system's, because
    /// nothing ever reads it back: only its *length* is part of the protocol. A seed also makes the
    /// shaping something a test can look at.
    rng: u64,
}

impl Sealer {
    /// A sealer for one direction of one connection.
    pub fn new(key: &[u8; 16], padding: usize, seed: u64) -> Result<Sealer, String> {
        Ok(Sealer {
            aead: Aes128Gcm::new(key.into()),
            nonce: [0u8; NONCE],
            last_frame: 0,
            frame_limit: 0,
            batch_limit: 0,
            batch_left: 0,
            padding,
            rng: seed,
        })
    }

    /// Append the first record: the salt, then one sealed record carrying `payload` behind the
    /// connection's padding. The padding is on the first record only.
    pub fn seal_first(&mut self, out: &mut Vec<u8>, salt: &[u8; SALT], payload: &[u8], now: u64) {
        out.extend_from_slice(salt);
        self.seal_stream(out, payload, now, true);
    }

    /// Append records for the rest of the stream.
    pub fn seal(&mut self, out: &mut Vec<u8>, payload: &[u8], now: u64) {
        self.seal_stream(out, payload, now, false);
    }

    /// Append an empty record, which is how this side ends the stream: the peer reads it as the end,
    /// and everything already written has been sent.
    pub fn seal_end(&mut self, out: &mut Vec<u8>, now: u64) {
        self.seal_stream(out, &[], now, false);
    }

    /// Split a write into batches and each batch into records. An empty payload is the end-of-stream
    /// record, which still consumes a frame - the server's own writer does that too.
    fn seal_stream(&mut self, out: &mut Vec<u8>, payload: &[u8], now: u64, first: bool) {
        if payload.is_empty() {
            self.batch_left = 0;
            self.next_limit(now);
            self.seal_record(out, &[], 0);
            return;
        }
        let mut padding = first;
        let mut rest = payload;
        while !rest.is_empty() {
            let (limit, batch) = self.next_batch(rest.len(), now);
            let mut taken = 0;
            while taken < batch {
                let n = (batch - taken).min(limit);
                let pad = if padding { self.padding } else { 0 };
                self.seal_record(out, &rest[taken..taken + n], pad);
                padding = false;
                taken += n;
            }
            rest = &rest[batch..];
        }
    }

    /// How much the next frame may carry, and how much of this write belongs to its batch.
    fn next_batch(&mut self, data: usize, now: u64) -> (usize, usize) {
        if self.batch_left == 0
            || (self.last_frame != 0 && now.saturating_sub(self.last_frame) >= FRAME_RESET_SECS)
        {
            self.batch_limit = self.next_limit(now);
            self.batch_left = STREAM_BATCH;
        } else {
            self.last_frame = now;
        }
        let take = data.min(self.batch_left);
        self.batch_left -= take;
        (self.batch_limit, take)
    }

    /// The frame allowance: it grows by one step per frame, and starts over when the connection has
    /// been quiet for longer than the interval.
    fn next_limit(&mut self, now: u64) -> usize {
        let limit = if self.last_frame == 0 {
            // The first frame starts under the first record's own overhead and its padding.
            FRAME_SIZE - FIRST_RECORD_OVERHEAD - self.padding
        } else if now.saturating_sub(self.last_frame) < FRAME_RESET_SECS {
            if self.frame_limit == 0 {
                FRAME_PAYLOAD_STEP
            } else {
                self.frame_limit
            }
        } else {
            FRAME_PAYLOAD_STEP
        };
        self.last_frame = now;
        self.frame_limit = (limit + FRAME_PAYLOAD_STEP).min(MAX_PAYLOAD);
        limit
    }

    /// Seal one record into `out`: the header, then the padding, then the payload and its tag.
    fn seal_record(&mut self, out: &mut Vec<u8>, payload: &[u8], padding: usize) {
        let mut header = [0u8; HEADER_PLAIN];
        header[0] = HEADER_VERSION;
        header[3..5].copy_from_slice(&(padding as u16).to_be_bytes());
        header[5..7].copy_from_slice(&(payload.len() as u16).to_be_bytes());
        let sealed = self
            .aead
            .encrypt(
                &nonce(&self.nonce),
                Payload {
                    msg: &header,
                    aad: &[],
                },
            )
            .expect("a record header seals under a twelve-byte nonce");
        out.extend_from_slice(&sealed);
        increase_nonce(&mut self.nonce);

        let padding_at = out.len();
        out.resize(padding_at + padding, 0);
        let payload_at = out.len();
        let sealed = self
            .aead
            .encrypt(
                &nonce(&self.nonce),
                Payload {
                    msg: payload,
                    aad: &[],
                },
            )
            .expect("a record payload seals under a twelve-byte nonce");
        out.extend_from_slice(&sealed);
        increase_nonce(&mut self.nonce);

        if padding > 0 {
            self.shape_padding(&mut out[..], padding_at, padding, payload_at);
            // And then the two regions trade their even bytes, so that the padding is not a run of
            // noise sitting next to a run of ciphertext: half of what reads as padding is the
            // payload's own bytes and half of the payload's is the padding's. The receiver trades
            // them back before opening the payload.
            let limit = padding.min(out.len() - payload_at);
            for index in (0..limit).step_by(2) {
                out.swap(padding_at + index, payload_at + index);
            }
        }
    }

    /// Fill the padding so that its bit density matches what it is hiding next to.
    ///
    /// This is the engine's own trick (`FUN_00138af0`, ported in `snellv5/record.go`'s
    /// `fillPadding`): uniform noise is *not* what the bytes beside it look like, so the padding is
    /// drawn with the same proportion of set bits as the ciphertext behind it, and only when that
    /// proportion is in a plausible range - outside it the payload is unusual enough that imitating
    /// it would be worse than not.
    fn shape_padding(
        &mut self,
        out: &mut [u8],
        padding_at: usize,
        padding: usize,
        payload_at: usize,
    ) {
        let payload_len = out.len() - payload_at;
        // The count is taken over whole four-byte chunks while the zero count is against the whole
        // length, which is what the server's own function does.
        let counted = payload_len & !3;
        let mut ones = 0usize;
        for byte in &out[payload_at..payload_at + counted] {
            ones += byte.count_ones() as usize;
        }
        let zeros = 8 * payload_len - ones;
        if zeros == 0 {
            self.fill_random(out, padding_at, padding);
            return;
        }
        let ratio = ones as f64 / zeros as f64;
        if !(0.5..1.6).contains(&ratio) {
            self.fill_random(out, padding_at, padding);
            return;
        }
        let base = if zeros < ones { 0.4 } else { 1.6 };
        let target = base + self.rand31() as f64 / 2_147_483_647.0 / 10.0;
        let wanted = (8 * (payload_len + padding)) as f64 * target / (target + 1.0) - ones as f64;
        let wanted = wanted as i64;
        if !(0..=(8 * padding as i64)).contains(&wanted) {
            self.fill_random(out, padding_at, padding);
            return;
        }
        for (index, bit) in self
            .shuffled_bits(wanted as usize, 8 * padding)
            .iter()
            .enumerate()
        {
            if *bit == 1 {
                out[padding_at + index / 8] |= 1 << (index % 8);
            }
        }
    }

    /// `one` of `total` bits set at random positions: the density has to hold at every offset, not
    /// only overall.
    fn shuffled_bits(&mut self, one: usize, total: usize) -> Vec<u8> {
        let mut bits = vec![0u8; total];
        for slot in bits.iter_mut().take(one) {
            *slot = 1;
        }
        let mut position = 0;
        let mut remaining = total;
        while remaining > 1 {
            let random = self.rand31();
            let divisor = 0x7fff_ffff / remaining as u32;
            let swap = position + (random / (divisor + 1)) as usize;
            if swap < bits.len() {
                bits.swap(swap, position);
            }
            position += 1;
            remaining -= 1;
        }
        bits
    }

    fn fill_random(&mut self, out: &mut [u8], padding_at: usize, padding: usize) {
        for index in 0..padding {
            out[padding_at + index] = (self.rand31() >> 7) as u8;
        }
    }

    /// A 31-bit draw, the width the engine's own `rand()` gives it.
    fn rand31(&mut self) -> u32 {
        self.rng = self.rng.wrapping_add(0x9E37_79B9_7F4A_7C15);
        let mut z = self.rng;
        z = (z ^ (z >> 30)).wrapping_mul(0xBF58_476D_1CE4_E5B9);
        z = (z ^ (z >> 27)).wrapping_mul(0x94D0_49BB_1331_11EB);
        (((z ^ (z >> 31)) >> 33) as u32) & 0x7fff_ffff
    }
}

/// The receiving half: one key and one nonce, and nothing else - the shaping is the sender's.
pub struct Opener {
    aead: Aes128Gcm,
    nonce: [u8; NONCE],
}

impl Opener {
    pub fn new(key: &[u8; 16]) -> Result<Opener, String> {
        Ok(Opener {
            aead: Aes128Gcm::new(key.into()),
            nonce: [0u8; NONCE],
        })
    }

    /// Read a record's header **without consuming it**, so a record that has only partly arrived can
    /// be waited for rather than mis-parsed.
    ///
    /// `None` means there are not yet enough bytes for a header. The opener's state is untouched
    /// either way: the header is opened against a *copy* of the nonce, because a caller that gave up
    /// halfway through a record must not have spent the nonce on it.
    pub fn peek(&self, buf: &[u8]) -> Result<Option<Record>, String> {
        if buf.len() < HEADER_CIPHER {
            return Ok(None);
        }
        // The probe opens the header against a *copy* of the counter: the opener's own nonce is not
        // spent by a record that has not arrived yet.
        let plain = self
            .aead
            .decrypt(
                &nonce(&self.nonce),
                Payload {
                    msg: &buf[..HEADER_CIPHER],
                    aad: &[],
                },
            )
            .map_err(|_| "snell: the record header did not authenticate".to_string())?;
        if plain[0] != HEADER_VERSION {
            return Err(format!("snell: unknown record version {:#04x}", plain[0]));
        }
        let padding = u16::from_be_bytes([plain[3], plain[4]]) as usize;
        let payload = u16::from_be_bytes([plain[5], plain[6]]) as usize;
        if padding > MAX_PAYLOAD || payload > MAX_PAYLOAD {
            return Err(format!(
                "snell: a record claims {padding} bytes of padding and {payload} of payload"
            ));
        }
        Ok(Some(Record { padding, payload }))
    }

    /// Open the record [`Opener::peek`] described, in place: the plaintext lands where the payload's
    /// ciphertext was, and the returned range says which bytes they are.
    ///
    /// A tag that does not verify is an error and not a panic: a middlebox that flips a bit is a
    /// normal event on a hostile link, and what it means is that the record is not this stream's.
    pub fn open(
        &mut self,
        buf: &mut [u8],
        record: Record,
    ) -> Result<std::ops::Range<usize>, String> {
        let total = record.total();
        if buf.len() < total {
            return Err("snell: the record is not all here".to_string());
        }
        // The header's nonce is spent here: peek did not spend it.
        increase_nonce(&mut self.nonce);
        let padding_at = HEADER_CIPHER;
        let payload_at = padding_at + record.padding;
        if record.padding > 0 {
            let limit = record.padding.min(record.payload + TAG);
            for index in (0..limit).step_by(2) {
                buf.swap(padding_at + index, payload_at + index);
            }
        }
        let plain = self
            .aead
            .decrypt(
                &nonce(&self.nonce),
                Payload {
                    msg: &buf[payload_at..total],
                    aad: &[],
                },
            )
            .map_err(|_| "snell: the record did not authenticate".to_string())?;
        let n = plain.len();
        // The plaintext lands where the ciphertext was, which is what the signature promises.
        buf[payload_at..payload_at + n].copy_from_slice(&plain);
        increase_nonce(&mut self.nonce);
        Ok(payload_at..payload_at + n)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// The salt the Go peer uses, and the key it prints: two implementations of the same published
    /// KDF (`core/scripts/snell-peer` uses Go's own Argon2id, not this crate).
    fn peer_salt() -> [u8; SALT] {
        let mut salt = [0u8; SALT];
        for (index, byte) in salt.iter_mut().enumerate() {
            *byte = index as u8;
        }
        salt
    }

    fn unhex(text: &str) -> Vec<u8> {
        assert_eq!(text.len() % 2, 0, "{text} is not whole bytes");
        (0..text.len() / 2)
            .map(|i| u8::from_str_radix(&text[i * 2..i * 2 + 2], 16).expect("hex"))
            .collect()
    }

    fn key() -> [u8; 16] {
        derive_key(b"shadowcore-interop", &peer_salt()).expect("the kdf")
    }

    /// Walk a sealed stream with the opener and report each record's shape.
    fn records(key: &[u8; 16], wire: &[u8]) -> Vec<Record> {
        let mut opener = Opener::new(key).expect("the cipher");
        let mut buf = wire.to_vec();
        let mut at = SALT;
        let mut seen = Vec::new();
        while at < buf.len() {
            let record = opener
                .peek(&buf[at..])
                .expect("a header")
                .expect("all here");
            seen.push(record);
            opener.open(&mut buf[at..], record).expect("opens");
            at += record.total();
        }
        seen
    }

    /// The key, the two seals and the request are the ones an independent implementation computes.
    #[test]
    fn the_key_the_header_and_the_request_are_the_ones_an_independent_implementation_computes() {
        let salt = peer_salt();
        assert_eq!(
            key().to_vec(),
            unhex("a782201b4f808973ca8db2668aaeeb35"),
            "Argon2id(psk, salt, 3, 8 KiB, 1) truncated to sixteen bytes"
        );

        // The first record's two sealed pieces: a header saying "no padding, four bytes" and a
        // four-byte payload, sealed with the record's own nonce and then the next one.
        let payload = [0x01u8, 0x01, 0x00, 0x01];
        let mut out = Vec::new();
        Sealer::new(&key(), 0, 1)
            .expect("the cipher")
            .seal_first(&mut out, &salt, &payload, 1000);
        assert_eq!(out.len(), SALT + HEADER_CIPHER + payload.len() + TAG);
        assert_eq!(&out[..SALT], &salt, "the salt goes in front");
        assert_eq!(
            out[SALT..SALT + HEADER_CIPHER].to_vec(),
            unhex("7eb8fde4f30be158da169d368d94f3e06266dc3a3385b2"),
            "the sealed header"
        );
        assert_eq!(
            out[SALT + HEADER_CIPHER..].to_vec(),
            unhex("27e17ea4fab8cd340dd6f877b1b0fe11ec27ec7a"),
            "the sealed payload"
        );

        assert_eq!(
            request("example.com", 443).expect("a request"),
            unhex("0101000b6578616d706c652e636f6d01bb"),
            "01 | 01 | 00 | len | host | port"
        );
    }

    /// The request refuses what the wire format cannot express rather than truncating it.
    #[test]
    fn a_request_carries_a_name_of_expressible_length() {
        assert!(request("", 443).is_err(), "an empty host");
        assert!(
            request(&"a".repeat(256), 443).is_err(),
            "256 bytes is too many"
        );
        assert!(request(&"a".repeat(255), 443).is_ok(), "255 is the most");
        assert_eq!(
            request("a", 1).expect("a request"),
            vec![0x01, 0x01, 0x00, 0x01, b'a', 0x00, 0x01]
        );
    }

    #[test]
    fn a_record_round_trips_through_the_sealer_and_the_opener() {
        let body = b"GET / HTTP/1.0\r\nHost: example\r\n\r\n".to_vec();
        let mut wire = Vec::new();
        Sealer::new(&key(), 300, 7).expect("the cipher").seal_first(
            &mut wire,
            &peer_salt(),
            &body,
            1000,
        );

        let mut opener = Opener::new(&key()).expect("the cipher");
        let mut buf = wire[SALT..].to_vec();
        let record = opener.peek(&buf).expect("a header").expect("all here");
        assert_eq!(record.payload, body.len());
        assert_eq!(record.padding, 300);
        assert_eq!(record.total(), buf.len(), "one record and nothing else");
        let range = opener.open(&mut buf, record).expect("opens");
        assert_eq!(&buf[range], &body[..], "the padding came off unread");
    }

    /// The padding is not by itself why the bytes differ - the *swap* is, and this is the test that
    /// says so: the same payload sealed with padding looks different on the wire and reads back the
    /// same.
    #[test]
    fn the_padding_hides_the_payload_on_the_wire_and_comes_off_again() {
        let body = vec![0xa5u8; 64];
        let mut bare = Vec::new();
        Sealer::new(&key(), 0, 7).expect("the cipher").seal_first(
            &mut bare,
            &peer_salt(),
            &body,
            1000,
        );
        let mut padded = Vec::new();
        Sealer::new(&key(), 300, 7).expect("the cipher").seal_first(
            &mut padded,
            &peer_salt(),
            &body,
            1000,
        );

        assert_ne!(
            bare[SALT + HEADER_CIPHER..].to_vec(),
            padded[SALT + HEADER_CIPHER + 300..].to_vec(),
            "the payload's first bytes on the wire are not its own"
        );
        assert_eq!(records(&key(), &bare)[0].payload, 64);
        assert_eq!(records(&key(), &padded)[0].payload, 64, "and it reads back");
    }

    /// A record that has only partly arrived is waited for, and waiting for it costs nothing: the
    /// opener's nonce is not spent until the record is opened.
    #[test]
    fn a_record_that_is_not_all_here_is_waited_for() {
        let body = b"the whole thing".to_vec();
        let mut wire = Vec::new();
        Sealer::new(&key(), 0, 7).expect("the cipher").seal_first(
            &mut wire,
            &peer_salt(),
            &body,
            1000,
        );

        let mut opener = Opener::new(&key()).expect("the cipher");
        assert!(
            opener
                .peek(&wire[SALT..SALT + 10])
                .expect("no error")
                .is_none(),
            "ten bytes is not a header"
        );
        let record = opener
            .peek(&wire[SALT..])
            .expect("a header")
            .expect("all here");
        assert_eq!(record.total(), wire.len() - SALT);
        let mut buf = wire[SALT..].to_vec();
        let range = opener.open(&mut buf, record).expect("opens");
        assert_eq!(&buf[range], &body[..], "the nonce was still unspent");
    }

    /// An empty record is how a stream ends, and it is a real record: it carries a tag like any other.
    #[test]
    fn an_empty_record_is_the_end_of_the_stream() {
        let mut wire = Vec::new();
        let mut sealer = Sealer::new(&key(), 0, 7).expect("the cipher");
        sealer.seal_first(&mut wire, &peer_salt(), b"body", 1000);
        sealer.seal_end(&mut wire, 1000);
        let seen = records(&key(), &wire);
        assert_eq!(seen.len(), 2);
        assert_eq!(seen[1].payload, 0, "the end of the stream");
        assert_eq!(seen[1].total(), HEADER_CIPHER + TAG, "and it is sealed too");
    }

    /// The envelope the engine shapes with: a frame's allowance grows by one step per frame, and a
    /// batch is three 64 KiB reads rather than one write.
    #[test]
    fn the_envelope_grows_per_frame_and_resets_after_the_interval() {
        let padding = 200;
        let body = vec![0x5au8; 200 * 1024];
        let mut wire = Vec::new();
        Sealer::new(&key(), padding, 7)
            .expect("the cipher")
            .seal_first(&mut wire, &peer_salt(), &body, 1000);
        let seen = records(&key(), &wire);

        let first = FRAME_SIZE - FIRST_RECORD_OVERHEAD - padding;
        assert_eq!(seen[0].payload, first, "the first frame carries the least");
        assert_eq!(
            seen[0].padding, padding,
            "and the connection's only padding"
        );
        // 163 whole frames fill the batch; the 164th carries its remainder.
        assert_eq!(seen[162].payload, first);
        assert_eq!(seen[163].payload, STREAM_BATCH - 163 * first);
        assert_eq!(
            seen[164].payload,
            first + FRAME_PAYLOAD_STEP,
            "the next batch starts one step higher"
        );
        let total: usize = seen.iter().map(|r| r.payload).sum();
        assert_eq!(total, body.len(), "every byte went out once");

        // Quiet for longer than the interval: the envelope starts over. A reset is the *step*, not the
        // first frame's smaller allowance, because that one existed only because the first record had
        // the salt and the padding in front of it.
        let mut wire = Vec::new();
        let mut sealer = Sealer::new(&key(), padding, 7).expect("the cipher");
        sealer.seal_first(&mut wire, &peer_salt(), &body, 1000);
        let before = records(&key(), &wire).len();
        sealer.seal(&mut wire, &body, 1000 + FRAME_RESET_SECS);
        let seen = records(&key(), &wire);
        assert_eq!(
            seen[before].payload, FRAME_PAYLOAD_STEP,
            "after an idle interval the allowance is back to one step"
        );
    }

    /// A record whose bytes were changed does not open, and that is an error rather than a panic.
    #[test]
    fn a_changed_record_does_not_authenticate() {
        let mut wire = Vec::new();
        Sealer::new(&key(), 0, 7).expect("the cipher").seal_first(
            &mut wire,
            &peer_salt(),
            b"a body",
            1000,
        );
        let mut buf = wire[SALT..].to_vec();
        let last = buf.len() - 1;
        buf[last] ^= 0x01;
        let mut opener = Opener::new(&key()).expect("the cipher");
        let record = opener.peek(&buf).expect("a header").expect("all here");
        assert!(opener.open(&mut buf, record).is_err(), "the tag says no");

        // And a header that is not this key's is refused before a length is believed.
        let other = Opener::new(&[0u8; 16]).expect("the cipher");
        assert!(other.peek(&wire[SALT..]).is_err(), "another key's header");
    }

    /// The counter carries rather than repeating a nonce under the same key.
    #[test]
    fn the_nonce_counter_carries() {
        let mut nonce = [0xffu8; NONCE];
        increase_nonce(&mut nonce);
        assert_eq!(nonce, [0u8; NONCE], "every byte carried");
        increase_nonce(&mut nonce);
        assert_eq!(nonce[0], 1, "and the counter keeps going");
    }
}
