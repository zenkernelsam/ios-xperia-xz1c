//! U2: the VMess wire codec (§6.11 of the port spec).
//!
//! The author puts both VMess and VLESS behind one class (`DLWVmessBackend`) and
//! one C object per protocol. For VMess that object is reached through
//! `backendEncodePacketWithBuffer:data:`, which lays the header and the address
//! into a single buffer, `backendWriteVmessData` which pushes it, and on the read
//! side `backendParseData` driven by a `packetParser`.
//!
//! This module is that shape rather than a reader/writer composition: each codec
//! is a function over a buffer plus an explicit state, so the layer above holds
//! one buffer per connection and moves bytes through it in place. Sealing and
//! opening one chunk are the same transform with the direction as an argument,
//! which is `...Bytes:length:operation:` on the author's side.
//!
//! On where the format comes from: §6.11 records the author's *buffer* view of
//! VMess and then says the AEAD details are the next layer down. The bytes below
//! therefore follow the published VMess-AEAD protocol, which is what any real
//! node speaks and what the author's engine must speak to interoperate with one.
//! The verdict on whether that is right comes from an independent implementation,
//! never from the reverse-engineered offsets. Nothing here links or imports a
//! third-party proxy: the protocol is a published format.

use md5::Md5;
use ring::aead::{Aad, LessSafeKey, Nonce, UnboundKey, AES_128_GCM};
use sha2::{Digest, Sha256};

/// Protocol KDF salts. Two implementations can only agree on a key if both use
/// the same bytes, so these belong to the wire format rather than being
/// engine-private constants.
pub mod salt {
    pub const AUTH_ID_KEY: &str = "AES Auth ID Encryption";
    pub const RESP_LEN_KEY: &str = "AEAD Resp Header Len Key";
    pub const RESP_LEN_IV: &str = "AEAD Resp Header Len IV";
    pub const RESP_PAYLOAD_KEY: &str = "AEAD Resp Header Key";
    pub const RESP_PAYLOAD_IV: &str = "AEAD Resp Header IV";
    pub const KDF: &str = "VMess AEAD KDF";
    pub const HEADER_PAYLOAD_KEY: &str = "VMess Header AEAD Key";
    pub const HEADER_PAYLOAD_IV: &str = "VMess Header AEAD Nonce";
    pub const HEADER_LEN_KEY: &str = "VMess Header AEAD Key_Length";
    pub const HEADER_LEN_IV: &str = "VMess Header AEAD Nonce_Length";
}

/// Version byte for VMess. VLESS has its own (0) and its own module.
pub const VERSION: u8 = 1;
/// The command byte both protocols use for a TCP flow.
pub const CMD_TCP: u8 = 0x01;

/// `Mux`: the command a datagram flow is asked for with. Xray's `RequestCommandMux`, which is what a
/// request for `v1.mux.cool:666` carries - see `crate::xudp`.
pub const CMD_MUX: u8 = 0x03;
/// Security numbering for the header's low nibble.
pub const SEC_AES128_GCM: u8 = 3;
/// Option bit 0: chunk-stream framing. The bits that ask for length masking and
/// global padding stay clear, because both need a length obfuscator defined only
/// for that case; with them clear both directions carry a plain two-byte length,
/// which is what a peer expects when the header says so.
pub const OPT_CHUNK_STREAM: u8 = 0x01;

/// A 16-byte authentication tag, which every sealed record here adds.
pub const TAG: usize = 16;

/// How many bytes the sealed response *length* occupies: two plaintext bytes plus
/// a tag. Note that this record's decrypted value is a *plaintext* length, where a
/// body chunk's prefix counts the sealed size - the two are framed the same way and
/// mean different things, which is the sort of thing only a peer can settle.
pub const RESP_LEN_RECORD: usize = 18;
/// The four bytes the response header carries before any command data.
pub const RESP_HEAD_BYTES: usize = 4;

/// The protocol's KDF: a nested HMAC-SHA-256 chain.
///
/// The innermost level is `HMAC(key = "VMess AEAD KDF")` over SHA-256 and each
/// path element becomes the *hash function* of the level above it, so
/// `kdf16(k, [b"a"])` is `HMAC_{key="a", H=HMAC_{key="VMess AEAD KDF", H=SHA256}}(k)`.
/// Recursive because that is the shape; it runs once per connection, never per
/// byte, so the copy per level is not on a path that matters.
///
/// The path is byte slices and not strings on purpose: two of the elements are
/// the auth id and the connection nonce, which are random bytes. Converting those
/// through a lossy string would replace the bytes that are not valid UTF-8 and
/// quietly derive a different key - the same trap the handover records for byte
/// assertions, here with worse consequences than a wrong offset.
enum Hashing {
    Sha256,
    Mac(Vec<u8>, Box<Hashing>),
}

impl Hashing {
    /// Every level has SHA-256's block size: each level is an HMAC whose
    /// underlying hash is the level below, and SHA-256 is at the bottom.
    const BLOCK: usize = 64;

    fn hash(&self, data: &[u8]) -> [u8; 32] {
        match self {
            Hashing::Sha256 => Sha256::digest(data).into(),
            Hashing::Mac(key, inner) => {
                let mut k = [0u8; Self::BLOCK];
                if key.len() > Self::BLOCK {
                    k[..32].copy_from_slice(&inner.hash(key));
                } else {
                    k[..key.len()].copy_from_slice(key);
                }
                let mut ipad = [0x36u8; Self::BLOCK];
                let mut opad = [0x5cu8; Self::BLOCK];
                for i in 0..Self::BLOCK {
                    ipad[i] ^= k[i];
                    opad[i] ^= k[i];
                }
                let mut m = Vec::with_capacity(Self::BLOCK + data.len());
                m.extend_from_slice(&ipad);
                m.extend_from_slice(data);
                let ih = inner.hash(&m);
                let mut o = Vec::with_capacity(Self::BLOCK + 32);
                o.extend_from_slice(&opad);
                o.extend_from_slice(&ih);
                inner.hash(&o)
            }
        }
    }
}

/// `KDF(key, path...)` of the protocol.
pub fn kdf(key: &[u8], path: &[&[u8]]) -> [u8; 32] {
    let mut h = Hashing::Mac(salt::KDF.as_bytes().to_vec(), Box::new(Hashing::Sha256));
    for p in path {
        h = Hashing::Mac(p.to_vec(), Box::new(h));
    }
    h.hash(key)
}

/// `KDF16(key, path...)`: the same chain, truncated to the block size AES wants.
pub fn kdf16(key: &[u8], path: &[&[u8]]) -> [u8; 16] {
    let full = kdf(key, path);
    let mut out = [0u8; 16];
    out.copy_from_slice(&full[..16]);
    out
}

/// CRC-32 as IEEE 802.3 defines it, which is what the auth id carries. Written
/// out rather than pulled in: it runs once per connection over twelve bytes.
fn crc32_ieee(data: &[u8]) -> u32 {
    let mut crc = 0xFFFF_FFFFu32;
    for &b in data {
        crc ^= b as u32;
        for _ in 0..8 {
            let mask = (crc & 1).wrapping_neg();
            crc = (crc >> 1) ^ (0xEDB8_8320 & mask);
        }
    }
    !crc
}

/// FNV-1a 32-bit, the checksum the request header ends with.
fn fnv1a32(data: &[u8]) -> u32 {
    let mut h = 0x811c_9dc5u32;
    for &b in data {
        h ^= b as u32;
        h = h.wrapping_mul(0x0100_0193);
    }
    h
}

/// One AES-128 block, raw. The auth id is the block cipher with no mode around
/// it, so this is a block encrypt and not GCM with an odd nonce.
fn aes128_block_encrypt(key: &[u8; 16], block: &[u8; 16]) -> Result<[u8; 16], String> {
    use aes::cipher::{BlockCipherEncrypt, KeyInit};
    let cipher = aes::Aes128::new_from_slice(key).map_err(|_| "bad AES-128 key".to_string())?;
    let mut b = aes::cipher::Block::<aes::Aes128>::try_from(&block[..])
        .map_err(|_| "a 16-byte block was refused".to_string())?;
    cipher.encrypt_block(&mut b);
    let mut out = [0u8; 16];
    out.copy_from_slice(&b[..]);
    Ok(out)
}

fn gcm(key: &[u8; 16]) -> Result<LessSafeKey, String> {
    Ok(LessSafeKey::new(
        UnboundKey::new(&AES_128_GCM, key).map_err(|_| "bad AES-128-GCM key".to_string())?,
    ))
}

fn seal(key: &[u8; 16], nonce: [u8; 12], aad: &[u8], plain: &[u8]) -> Result<Vec<u8>, String> {
    let mut out = plain.to_vec();
    gcm(key)?
        .seal_in_place_append_tag(
            Nonce::assume_unique_for_key(nonce),
            Aad::from(aad),
            &mut out,
        )
        .map_err(|_| "seal failed".to_string())?;
    Ok(out)
}

fn open(key: &[u8; 16], nonce: [u8; 12], aad: &[u8], ct: &[u8]) -> Result<Vec<u8>, String> {
    let mut buf = ct.to_vec();
    let plain = gcm(key)?
        .open_in_place(
            Nonce::assume_unique_for_key(nonce),
            Aad::from(aad),
            &mut buf,
        )
        .map_err(|_| "authentication failed".to_string())?;
    Ok(plain.to_vec())
}

/// The command key: a hash of the credential, not the credential.
///
/// The protocol does not use the uuid itself as a key. It hashes the uuid together
/// with a fixed constant and seeds every KDF in the header with the result - the
/// auth id's key, the length key and the payload key alike. Using the uuid
/// directly produces a header a real node reads as an unknown user; that is how
/// this was found, after an independent node answered `user do not exist` to a
/// request whose auth id was otherwise well-formed.
const CMD_KEY_SALT: &str = "c48619fe-8f02-49e0-b9e9-edf763e17e21";

fn cmd_key(uuid: &[u8; 16]) -> [u8; 16] {
    let mut h = Md5::new();
    h.update(uuid);
    h.update(CMD_KEY_SALT.as_bytes());
    let mut key = [0u8; 16];
    key.copy_from_slice(&h.finalize());
    key
}

/// The auth id: `CreateAuthID` of the protocol, and the first bytes of the
/// author's `backendEncodePacketWithBuffer:` buffer.
///
/// The plaintext is a timestamp, a random tail and a CRC over both, so the
/// receiver can tell a block decrypted with the right key from noise without
/// having to trust either field. The timestamp is an argument rather than a call
/// to the clock, because the protocol picks one within a minute of now so that
/// headers differ, and a test has to be able to pin one.
pub fn auth_id(cmd_key: &[u8; 16], unix_secs: i64) -> Result<[u8; 16], String> {
    let mut plain = [0u8; 16];
    plain[..8].copy_from_slice(&unix_secs.to_be_bytes());
    getrandom::fill(&mut plain[8..12]).map_err(|e| e.to_string())?;
    let crc = crc32_ieee(&plain[..12]);
    plain[12..].copy_from_slice(&crc.to_be_bytes());
    aes128_block_encrypt(&kdf16(cmd_key, &[salt::AUTH_ID_KEY.as_bytes()]), &plain)
}

/// The address table of both protocols, split into the two parts whose *order*
/// the two protocols disagree about, and with the type byte renamed.
///
/// SOCKS5 numbers IPv4 = 1, domain = 3, IPv6 = 4; VMess and VLESS number
/// IPv4 = 1, domain = 2, IPv6 = 3. The layout around those numbers is identical,
/// so the SOCKS5 encoder is reused and only the type byte is renamed. A second
/// parser would be one more place for the two to drift apart, and the rename is
/// pinned by a test.
///
/// The halves come back apart because the callers do not agree on their order: a
/// node rejected this port's address outright while the port came last, and a
/// window shifted by those two bytes is what a failed checksum looks like from the
/// outside.
pub fn addr_and_port(target: &str) -> Result<(Vec<u8>, [u8; 2]), String> {
    let mut out = crate::socks::encode_addr(target)?;
    out[0] = match out[0] {
        1 => 1,
        3 => 2,
        4 => 3,
        other => return Err(format!("address type {other} has no equivalent here")),
    };
    let tail = out.split_off(out.len() - 2);
    let mut port = [0u8; 2];
    port.copy_from_slice(&tail);
    Ok((out, port))
}

/// A VMess or VLESS credential is a UUID: text in a config, sixteen bytes on the
/// wire.
pub fn parse_uuid(text: &str) -> Result<[u8; 16], String> {
    let digits: Vec<u8> = text.bytes().filter(|b| *b != b'-').collect();
    if digits.len() != 32 {
        return Err(format!(
            "a uuid is 32 hex digits, this one has {}",
            digits.len()
        ));
    }
    let mut out = [0u8; 16];
    for (i, pair) in digits.chunks(2).enumerate() {
        let hi = (pair[0] as char)
            .to_digit(16)
            .ok_or_else(|| format!("{text:?} is not a uuid"))?;
        let lo = (pair[1] as char)
            .to_digit(16)
            .ok_or_else(|| format!("{text:?} is not a uuid"))?;
        out[i] = (hi * 16 + lo) as u8;
    }
    Ok(out)
}

/// What one connection has to keep once its request header is on the wire.
///
/// The response direction is keyed by a hash of the request's keys, so neither
/// side sends them: both derive them, which is why the request carrying them is
/// the only place they exist.
pub struct Keys {
    pub body_key: [u8; 16],
    pub body_iv: [u8; 16],
    pub resp_key: [u8; 16],
    pub resp_iv: [u8; 16],
    /// The random byte the request carries and the response must repeat. It is
    /// the only end-to-end proof that the node read *this* request.
    pub response_auth: u8,
}

/// The VMess request header, sealed the way the protocol requires, plus the keys
/// the rest of the connection needs.
///
/// The plaintext layout, in order: version, body IV, body key, response auth,
/// options, `(padding << 4) | security`, a reserved byte, the command, the
/// address and port, that many padding bytes, and an FNV-1a checksum over
/// everything preceding it. The sealed form is the auth id, the sealed length,
/// the connection nonce and the sealed header - the fixed prefix the author's
/// buffer view describes, with the address riding inside it.
pub fn request_header(
    uuid: &[u8; 16],
    target: &str,
    unix_secs: i64,
) -> Result<(Vec<u8>, Keys), String> {
    request_header_with(uuid, target, unix_secs, CMD_TCP)
}

/// The same header with the command chosen: `Mux` asks for datagrams rather than a connection.
pub fn request_header_with(
    uuid: &[u8; 16],
    target: &str,
    unix_secs: i64,
    command: u8,
) -> Result<(Vec<u8>, Keys), String> {
    let mut body_iv = [0u8; 16];
    let mut body_key = [0u8; 16];
    let mut auth_byte = [0u8; 1];
    let mut pad_len_byte = [0u8; 1];
    getrandom::fill(&mut body_iv).map_err(|e| e.to_string())?;
    getrandom::fill(&mut body_key).map_err(|e| e.to_string())?;
    getrandom::fill(&mut auth_byte).map_err(|e| e.to_string())?;
    getrandom::fill(&mut pad_len_byte).map_err(|e| e.to_string())?;
    let response_auth = auth_byte[0];
    // Random padding before the checksum, which is what keeps two headers from
    // having the same length.
    let pad_len = (pad_len_byte[0] & 0x0f) as usize;

    let mut plain = Vec::with_capacity(38 + 2 + 32 + pad_len);
    plain.push(VERSION);
    plain.extend_from_slice(&body_iv);
    plain.extend_from_slice(&body_key);
    plain.push(response_auth);
    plain.push(OPT_CHUNK_STREAM);
    plain.push(((pad_len as u8) << 4) | SEC_AES128_GCM);
    plain.push(0);
    plain.push(command);
    // Port before address, as the format's own field table lists it. Getting this
    // backwards does not fail loudly: the node reads two bytes as a port, finds an
    // address family it does not know, and the checksum window lands two bytes off,
    // which the node reports as an invalid checksum.
    //
    // A mux request writes **neither**: Xray's own encoder skips both for `RequestCommandMux`, because
    // the node makes the destination up from the command. Writing them puts the port's bytes where the
    // first mux frame is read, which the peer reports as a bad metadata length.
    if command != CMD_MUX {
        let (addr, port) = addr_and_port(target)?;
        plain.extend_from_slice(&port);
        plain.extend_from_slice(&addr);
    }
    if pad_len > 0 {
        let mut pad = vec![0u8; pad_len];
        getrandom::fill(&mut pad).map_err(|e| e.to_string())?;
        plain.extend_from_slice(&pad);
    }
    plain.extend_from_slice(&fnv1a32(&plain).to_be_bytes());

    let key = cmd_key(uuid);
    let auth = auth_id(&key, unix_secs)?;
    let mut nonce = [0u8; 8];
    getrandom::fill(&mut nonce).map_err(|e| e.to_string())?;

    let len_path: [&[u8]; 3] = [salt::HEADER_LEN_IV.as_bytes(), &auth, &nonce];
    let payload_path: [&[u8]; 3] = [salt::HEADER_PAYLOAD_IV.as_bytes(), &auth, &nonce];

    let mut len_nonce = [0u8; 12];
    len_nonce.copy_from_slice(&kdf(&key, &len_path)[..12]);
    let len_key = kdf16(&key, &[salt::HEADER_LEN_KEY.as_bytes(), &auth, &nonce]);
    let sealed_len = seal(
        &len_key,
        len_nonce,
        &auth,
        &(plain.len() as u16).to_be_bytes(),
    )?;

    let mut body_nonce = [0u8; 12];
    body_nonce.copy_from_slice(&kdf(&key, &payload_path)[..12]);
    let body_header_key = kdf16(&key, &[salt::HEADER_PAYLOAD_KEY.as_bytes(), &auth, &nonce]);
    let sealed_header = seal(&body_header_key, body_nonce, &auth, &plain)?;

    let mut wire = Vec::with_capacity(16 + sealed_len.len() + 8 + sealed_header.len());
    wire.extend_from_slice(&auth);
    wire.extend_from_slice(&sealed_len);
    wire.extend_from_slice(&nonce);
    wire.extend_from_slice(&sealed_header);

    let mut resp_key = [0u8; 16];
    let mut resp_iv = [0u8; 16];
    resp_key.copy_from_slice(&Sha256::digest(body_key)[..16]);
    resp_iv.copy_from_slice(&Sha256::digest(body_iv)[..16]);
    Ok((
        wire,
        Keys {
            body_key,
            body_iv,
            resp_key,
            resp_iv,
            response_auth,
        },
    ))
}

/// One direction of a VMess body: `[2B length][sealed payload]`.
///
/// The nonce is not sent. It is the IV with the chunk counter written over its
/// first two bytes, bumped per chunk, which is the protocol's
/// `GenerateChunkNonce` and the reason seal and open run as a transform with a
/// counter each. Keeping the key parsed rather than rebuilding it per chunk
/// matters: a chunk is a data-path operation, not a per-connection one.
pub struct Chunked {
    key: LessSafeKey,
    iv: [u8; 16],
    counter: u16,
}

impl Chunked {
    pub fn new(key: [u8; 16], iv: [u8; 16]) -> Result<Chunked, String> {
        Ok(Chunked {
            key: gcm(&key)?,
            iv,
            counter: 0,
        })
    }

    fn next_nonce(&mut self) -> [u8; 12] {
        let mut n = [0u8; 12];
        n.copy_from_slice(&self.iv[..12]);
        n[..2].copy_from_slice(&self.counter.to_be_bytes());
        self.counter = self.counter.wrapping_add(1);
        n
    }

    /// Seal one chunk, length prefix included, straight into the caller's queue.
    ///
    /// The length prefix is the *sealed* size - plaintext plus tag - and not the
    /// plaintext size. That is not guessable from the shape of the frame and it is
    /// not what the plain-length intuition says: a peer reads exactly that many
    /// bytes and opens them as one record, so a prefix that counted only the
    /// plaintext leaves it one tag short and the record fails. An independent node
    /// closing the connection the moment the first body chunk arrived is what this
    /// looked like from the outside.
    ///
    /// The tag comes back separately rather than appended, which is what lets the
    /// payload be sealed where it already sits in the queue instead of in a buffer
    /// of its own. A chunk is a data-path operation; a copy per chunk would be the
    /// kind of cost this port is supposed to avoid.
    pub fn seal_into(&mut self, plain: &[u8], out: &mut Vec<u8>) -> Result<(), String> {
        let sealed_len = plain
            .len()
            .checked_add(TAG)
            .ok_or_else(|| "chunk larger than the format".to_string())?;
        let sealed_len =
            u16::try_from(sealed_len).map_err(|_| "chunk larger than the format".to_string())?;
        let nonce = self.next_nonce();
        out.extend_from_slice(&sealed_len.to_be_bytes());
        let start = out.len();
        out.extend_from_slice(plain);
        let tag = self
            .key
            .seal_in_place_separate_tag(
                Nonce::assume_unique_for_key(nonce),
                Aad::from(&[][..]),
                &mut out[start..],
            )
            .map_err(|_| "seal failed".to_string())?;
        out.extend_from_slice(tag.as_ref());
        Ok(())
    }

    /// Open one chunk payload, tag included. How many bytes make a payload is the
    /// caller's business, because only the caller knows what has arrived.
    pub fn open(&mut self, sealed: &[u8]) -> Result<Vec<u8>, String> {
        let nonce = self.next_nonce();
        let mut buf = sealed.to_vec();
        let plain = self
            .key
            .open_in_place(
                Nonce::assume_unique_for_key(nonce),
                Aad::from(&[][..]),
                &mut buf,
            )
            .map_err(|_| "chunk failed authentication".to_string())?;
        Ok(plain.to_vec())
    }
}

/// The sealed response length, which says how long the sealed header is.
pub fn open_response_len(keys: &Keys, sealed: &[u8]) -> Result<usize, String> {
    let key = kdf16(&keys.resp_key, &[salt::RESP_LEN_KEY.as_bytes()]);
    let mut nonce = [0u8; 12];
    nonce.copy_from_slice(&kdf(&keys.resp_iv, &[salt::RESP_LEN_IV.as_bytes()])[..12]);
    let plain = open(&key, nonce, &[], sealed)?;
    if plain.len() != 2 {
        return Err(format!("the length record opened to {} bytes", plain.len()));
    }
    Ok(u16::from_be_bytes([plain[0], plain[1]]) as usize)
}

/// The sealed response header. Only its first byte is load-bearing here: it must
/// repeat the random byte the request carried, which is the only end-to-end proof
/// that the node read this request rather than merely accepting a connection.
pub fn open_response_head(keys: &Keys, sealed: &[u8]) -> Result<usize, String> {
    let key = kdf16(&keys.resp_key, &[salt::RESP_PAYLOAD_KEY.as_bytes()]);
    let mut nonce = [0u8; 12];
    nonce.copy_from_slice(&kdf(&keys.resp_iv, &[salt::RESP_PAYLOAD_IV.as_bytes()])[..12]);
    let plain = open(&key, nonce, &[], sealed)?;
    if plain.len() < RESP_HEAD_BYTES {
        return Err(format!(
            "the response header opened to {} bytes",
            plain.len()
        ));
    }
    if plain[0] != keys.response_auth {
        return Err(format!(
            "the node answered with response auth {} instead of {}",
            plain[0], keys.response_auth
        ));
    }
    Ok(plain.len())
}

#[cfg(test)]
mod tests {
    use super::*;

    fn hex(s: &str) -> Vec<u8> {
        (0..s.len() / 2)
            .map(|i| u8::from_str_radix(&s[i * 2..i * 2 + 2], 16).expect("hex"))
            .collect()
    }

    fn seq(n: usize, start: u8) -> Vec<u8> {
        (0..n).map(|i| start.wrapping_add(i as u8)).collect()
    }

    fn seq16(start: u8) -> [u8; 16] {
        let mut out = [0u8; 16];
        out.copy_from_slice(&seq(16, start));
        out
    }

    /// The raw block call, against the published FIPS-197 vector for AES-128.
    ///
    /// The auth id is the only place this port uses the block cipher with no mode
    /// around it, and a wrong call there is invisible everywhere except at the node,
    /// where it looks like an unknown user rather than a broken crypto call. An
    /// externally published vector is the only kind of check that can tell the two
    /// apart.
    #[test]
    fn the_raw_block_call_matches_the_published_aes128_vector() {
        let key: [u8; 16] = hex("000102030405060708090a0b0c0d0e0f")
            .try_into()
            .expect("16 bytes");
        let plain: [u8; 16] = hex("00112233445566778899aabbccddeeff")
            .try_into()
            .expect("16 bytes");
        assert_eq!(
            aes128_block_encrypt(&key, &plain).expect("block").to_vec(),
            hex("69c4e0d86a7b0430d8cdb78070b4c55a")
        );
    }

    /// The command key against values Python's hashlib produces for the same two
    /// inputs - a different language's MD5 and a different reading of the same
    /// documented transformation.
    #[test]
    fn the_command_key_is_a_hash_of_the_credential() {
        assert_eq!(
            cmd_key(&seq16(0x00)).to_vec(),
            hex("8e12bc156ecaf05b7f0a83a21aa77742")
        );
        let uuid = parse_uuid("de305d54-75b4-431b-adb2-eb6b9e546014").expect("uuid");
        assert_eq!(
            cmd_key(&uuid).to_vec(),
            hex("cec646f87c62b6dba283881bc99c68d7")
        );
    }

    /// The KDF against vectors produced by the Go standard library
    /// (`scripts/kat/main.go`), which is a separate authoring pass over the same
    /// published chain. This is the check worth having: a KDF that is subtly wrong
    /// still round-trips against its own server, and does not reproduce these
    /// bytes.
    #[test]
    fn the_kdf_matches_go_standard_library_vectors() {
        let uuid = seq16(0x00);
        let cases = [
            ("AES Auth ID Encryption", "9fa4289c41650861a45b34aeab3879fe"),
            (
                "VMess Header AEAD Key_Length",
                "bfe170fd22c38b5b9f83e4d441768d40",
            ),
            (
                "VMess Header AEAD Nonce_Length",
                "d96beac4d44598a62e77f4bdf5f5bd1e",
            ),
            ("VMess Header AEAD Key", "90391d0416ca9c23cc981d19276771be"),
            (
                "VMess Header AEAD Nonce",
                "36ae01be8c7e4b23a8bfcf900c07ebcc",
            ),
        ];
        for (path, want) in cases {
            assert_eq!(
                kdf16(&uuid, &[path.as_bytes()]).to_vec(),
                hex(want),
                "{path}"
            );
        }

        // The same chain with binary path elements, which is the case that must not
        // be routed through a string.
        let auth = seq16(0xa0);
        let nonce = seq(8, 0x30);
        assert_eq!(
            kdf16(
                &uuid,
                &[salt::HEADER_LEN_KEY.as_bytes(), &auth[..], &nonce[..]]
            )
            .to_vec(),
            hex("ef88906c0ec110e512518bdda283393d")
        );
        assert_eq!(
            kdf(
                &uuid,
                &[salt::HEADER_LEN_IV.as_bytes(), &auth[..], &nonce[..]]
            )[..12]
                .to_vec(),
            hex("acddcb7ce09cc0cfc2f64953")
        );
        assert_eq!(
            kdf16(&seq16(0xd0), &[salt::AUTH_ID_KEY.as_bytes()]).to_vec(),
            hex("b15c7b0f539b5c119ec51250b7bd2be2")
        );
    }

    /// The address tables differ, that the two halves come apart, and that only the
    /// type byte is ours. Pinning both sides means neither can drift.
    #[test]
    fn the_address_type_table_is_the_other_one() {
        let (addr, port) = addr_and_port("example.com:443").expect("addr");
        let socks = crate::socks::encode_addr("example.com:443").expect("addr");
        assert_eq!(addr[0], 2, "a domain is 2 here");
        assert_eq!(socks[0], 3, "and 3 in SOCKS5");
        assert_eq!(
            &addr[1..],
            &socks[1..socks.len() - 2],
            "only the type byte differs, and the port is not part of the address"
        );
        assert_eq!(port, [0x01, 0xbb]);

        assert_eq!(addr_and_port("1.2.3.4:80").unwrap().0[0], 1);
        assert_eq!(addr_and_port("[::1]:80").unwrap().0[0], 3);
        assert_eq!(crate::socks::encode_addr("[::1]:80").unwrap()[0], 4);
    }

    /// FNV-1a against values computed from the published definition in Python, so
    /// the checksum is pinned by something other than the code that computes it.
    #[test]
    fn the_checksum_matches_the_published_definition() {
        assert_eq!(fnv1a32(b"hello"), 0x4f9f2cab);
        assert_eq!(fnv1a32(b""), 0x811c_9dc5, "the offset basis, for nothing");
        assert_eq!(fnv1a32(b"the quick brown fox"), 0x338f_85c2);
        assert_eq!(fnv1a32(&seq(8, 0x00)), 0x6bf6_a41d);
    }

    /// A chunk round-trips, and the counter is what keeps the two directions and
    /// two connections apart: opening the same bytes twice must fail, because the
    /// nonce has advanced.
    #[test]
    fn a_chunk_round_trips_and_the_counter_must_advance() {
        let key = seq16(0x11);
        let iv = seq16(0x40);
        let mut sender = Chunked::new(key, iv).expect("sender");

        let mut wire = Vec::new();
        sender.seal_into(b"first", &mut wire).expect("seal");
        sender.seal_into(b"second", &mut wire).expect("seal");
        assert_eq!(
            &wire[..2],
            &[0, 21],
            "five bytes of plaintext and a tag: the prefix counts the sealed size"
        );

        let mut receiver = Chunked::new(key, iv).expect("receiver");
        let mut off = 0;
        for want in [&b"first"[..], b"second"] {
            let len = u16::from_be_bytes([wire[off], wire[off + 1]]) as usize;
            off += 2;
            assert_eq!(receiver.open(&wire[off..off + len]).expect("open"), want);
            off += len;
        }
        assert_eq!(off, wire.len(), "the queue holds exactly the two chunks");

        let mut fresh = Chunked::new(key, iv).expect("fresh");
        assert!(fresh.open(&wire[2..2 + 5 + 16]).is_ok());
        assert!(
            fresh.open(&wire[2..2 + 5 + 16]).is_err(),
            "the same bytes are not the same nonce once the counter moved"
        );
    }

    /// One byte of a sealed payload flipped is a different chunk, which is what
    /// tells a real node from a wrong key rather than from noise.
    #[test]
    fn a_tampered_chunk_is_refused() {
        let mut sender = Chunked::new(seq16(0x11), seq16(0x40)).expect("sender");
        let mut wire = Vec::new();
        sender.seal_into(b"payload", &mut wire).expect("seal");
        wire[5] ^= 0x01;
        let mut receiver = Chunked::new(seq16(0x11), seq16(0x40)).expect("receiver");
        assert!(receiver.open(&wire[2..]).is_err());
    }

    #[test]
    fn a_uuid_is_read_the_way_a_config_spells_it() {
        let u = parse_uuid("de305d54-75b4-431b-adb2-eb6b9e546014").expect("uuid");
        assert_eq!(u[0], 0xde);
        assert_eq!(u[15], 0x14);
        assert!(parse_uuid("de305d54-75b4-431b-adb2-eb6b9e54601").is_err());
        assert!(parse_uuid("ze305d54-75b4-431b-adb2-eb6b9e546014").is_err());
    }

    /// The auth id is one AES block over a timestamp, and the random tail is there
    /// so two headers for the same second are not the same bytes. Whether the block
    /// is the *right* block is what interop decides; that its input shape and its key
    /// are right is what the vector above pins.
    #[test]
    fn auth_ids_for_one_second_differ_but_stay_the_same_size() {
        let key = seq16(0x00);
        let a = auth_id(&key, 1_700_000_000).expect("auth id");
        let b = auth_id(&key, 1_700_000_000).expect("auth id");
        assert_ne!(a, b);
        assert_eq!(a.len(), 16);
    }

    /// The request header is sealed, so its plaintext cannot be read back without
    /// the KDF - which is the point. What can be pinned is the shape: the auth id,
    /// the length record, the connection nonce and the sealed header, in that order
    /// and those sizes.
    #[test]
    fn the_request_head_has_the_sealed_shape() {
        let uuid = seq16(0x00);
        let (wire, keys) = request_header(&uuid, "example.com:443", 1_700_000_000).expect("header");

        // The auth id leads, and it is not a fixed value even for one second: its
        // tail is random so two headers never match.
        let (again, _) = request_header(&uuid, "example.com:443", 1_700_000_000).expect("again");
        assert_ne!(wire[..16], again[..16]);

        // Fixed prefix plus the plaintext header: the fixed thirty-eight bytes, the
        // port, the address, a four-byte checksum, and up to fifteen bytes of padding
        // that the header itself declares - plus the tag that seals it.
        let addr = addr_and_port("example.com:443").expect("addr").0;
        let base = 16 + RESP_LEN_RECORD + 8 + 38 + 2 + addr.len() + 4 + TAG;
        assert!(
            wire.len() >= base && wire.len() <= base + 15,
            "sealed header ran to {} bytes, expected {base}..{}",
            wire.len(),
            base + 15
        );

        assert_ne!(
            keys.resp_key, keys.body_key,
            "the response is keyed by a hash"
        );
        assert_ne!(keys.resp_iv, keys.body_iv);
    }
}
