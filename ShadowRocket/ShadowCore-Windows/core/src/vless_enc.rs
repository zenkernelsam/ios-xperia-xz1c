//! VLESS Encryption (`VLESS_ENC_*` / `VLESS_STREAM_set_enc_ctx`): the author's
//! TLS-style record layer over the VLESS head, keyed by a `mlkem768x25519plus`
//! spec string. This slice covers the configuration surface
//! (`vless_enc_parse_key`/`vless_enc_parse_padding`), the wire codec helpers
//! (`vless_enc_encode_header`/`encode_length`/`decode_length`, the 12-byte
//! big-endian record nonce of `vless_enc_aead_increase_nonce`), and the
//! record AEAD construction (`vless_enc_aead_new`: BLAKE3 derive-key under a
//! context string feeding AES-256-GCM, or ChaCha20-Poly1305 when AES hardware
//! is absent — `EVP_has_aes_hardware` in the binary).

/// Base64url without padding (`vless_enc_base64url_decode`): `-`/`_`, any
/// character outside the table — including `=`, `+`, `/` — is rejected, and a
/// tail of exactly one leftover character (`len % 4 == 1`) is invalid.
fn b64url_decode(s: &[u8]) -> Option<Vec<u8>> {
    if s.len() % 4 == 1 {
        return None;
    }
    fn val(c: u8) -> Option<u32> {
        Some(match c {
            b'A'..=b'Z' => (c - b'A') as u32,
            b'a'..=b'z' => (c - b'a' + 26) as u32,
            b'0'..=b'9' => (c - b'0' + 52) as u32,
            b'-' => 62,
            b'_' => 63,
            _ => return None,
        })
    }
    let mut out = Vec::with_capacity(s.len() / 4 * 3 + 3);
    let mut acc = 0u32;
    let mut bits = 0u32;
    for &c in s {
        acc = (acc << 6) | val(c)?;
        bits += 6;
        if bits >= 8 {
            bits -= 8;
            out.push((acc >> bits) as u8);
        }
    }
    Some(out)
}

/// A parsed `A-B-C` padding triplet: `chance%` then `min..=max`.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct PadRule {
    pub chance: u32,
    pub min: u32,
    pub max: u32,
}

/// `vless_enc_parse_padding`: dot-separated `A-B-C` triplets. Segments at even
/// indexes are size rules, odd indexes are gap-delay rules; segment 0 must
/// satisfy `A >= 100, B >= 35, C >= 35`. Each list caps at 8 entries.
fn parse_padding(spec: &str, ctx: &mut EncCtx) -> Result<(), String> {
    ctx.size_rules.clear();
    ctx.gap_rules.clear();
    for (i, seg) in spec.split('.').enumerate() {
        if seg.len() > 0x3f {
            return Err("padding segment over 63 chars".into());
        }
        let mut it = seg.splitn(3, '-');
        let (a, b, c) = (
            it.next().unwrap_or(""),
            it.next().unwrap_or(""),
            it.next().unwrap_or(""),
        );
        if a.is_empty() || b.is_empty() || c.is_empty() {
            return Err("padding segment needs A-B-C".into());
        }
        let rule = PadRule {
            chance: a.parse::<u32>().map_err(|_| "padding field NaN")?,
            min: b.parse::<u32>().map_err(|_| "padding field NaN")?,
            max: c.parse::<u32>().map_err(|_| "padding field NaN")?,
        };
        if i == 0 && (rule.chance < 100 || rule.min < 35 || rule.max < 35) {
            return Err("first padding segment needs 100-35-35 minimum".into());
        }
        if i % 2 == 0 {
            if ctx.size_rules.len() < 8 {
                ctx.size_rules.push(rule);
            }
        } else if ctx.gap_rules.len() < 8 {
            ctx.gap_rules.push(rule);
        }
    }
    Ok(())
}

/// Which anti-probing mask the flight keys get (`*(ctx + 32)`).
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub enum Auth {
    #[default]
    Native = 0,
    XorPub = 1,
    Random = 2,
}

/// One parsed ephemeral key entry — the binary's 6264-byte slot distilled.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct KeyEntry {
    /// `false` = X25519 public key (32 bytes), `true` = ML-KEM-768 encaps
    /// key (1184 bytes).
    pub is_mlkem: bool,
    pub data: Vec<u8>,
    /// `blake3(data)` — the binary stores it for ticket/verify use.
    pub hash: [u8; 32],
}

/// `VLESS_ENC_CTX` config half — everything `vless_enc_parse_key` fills.
#[derive(Clone, Debug, Default)]
pub struct EncCtx {
    pub auth: Auth,
    /// `false` = 1rtt, `true` = 0rtt (ticket resumption allowed).
    pub zero_rtt: bool,
    pub keys: Vec<KeyEntry>,
    /// Accumulated flight budget: +64 per x25519 key, +1120 per ML-KEM key,
    /// minus 32 when at least one key exists (`*(ctx + 24)`).
    pub flight: usize,
    pub size_rules: Vec<PadRule>,
    pub gap_rules: Vec<PadRule>,
}

impl EncCtx {
    /// `vless_enc_parse_key`. `Ok(None)` is the author's `1` return: the spec
    /// was `""`/`"none"`, i.e. encryption off.
    pub fn parse(spec: &str) -> Result<Option<EncCtx>, String> {
        if spec.is_empty() || spec == "none" {
            return Ok(None);
        }
        let rest = spec
            .strip_prefix("mlkem768x25519plus.")
            .ok_or("vless enc key needs the mlkem768x25519plus. prefix")?;
        let (auth_s, rest) = rest.split_once('.').ok_or("missing auth field")?;
        let auth = match auth_s {
            "native" => Auth::Native,
            "xorpub" => Auth::XorPub,
            "random" => Auth::Random,
            _ => return Err("unknown auth mode".into()),
        };
        let (rtt_s, rest) = rest.split_once('.').ok_or("missing rtt field")?;
        let zero_rtt = match rtt_s {
            "1rtt" => false,
            "0rtt" => true,
            _ => return Err("unknown rtt mode".into()),
        };

        let mut ctx = EncCtx {
            auth,
            zero_rtt,
            ..Default::default()
        };
        let mut padding_segs: Vec<&str> = Vec::new();
        for field in rest.split('.') {
            if field.is_empty() {
                // The binary walks until a NUL; an empty tail ends the list.
                break;
            }
            if field.len() > 0x13 {
                let raw = b64url_decode(field.as_bytes()).ok_or("bad key base64url")?;
                let (is_mlkem, extra) = match raw.len() {
                    1184 => (true, 1120),
                    32 => (false, 64),
                    _ => return Err("key blob must be 1184 or 32 bytes".into()),
                };
                let hash = *blake3::hash(&raw).as_bytes();
                ctx.keys.push(KeyEntry {
                    is_mlkem,
                    data: raw,
                    hash,
                });
                ctx.flight += extra;
            } else {
                padding_segs.push(field);
            }
        }
        if !ctx.keys.is_empty() {
            ctx.flight -= 32;
        }
        if !padding_segs.is_empty() {
            parse_padding(&padding_segs.join("."), &mut ctx)?;
        }
        if ctx.keys.is_empty() {
            return Err("vless enc spec carried no key".into());
        }
        Ok(Some(ctx))
    }
}

/// `vless_enc_encode_header`: a 5-byte TLS-1.2 application-data disguise.
pub fn encode_header(len: u16) -> [u8; 5] {
    [0x17, 0x03, 0x03, (len >> 8) as u8, len as u8]
}

/// `vless_enc_decode_header`: `Err(-10)` equivalent — the binary refuses
/// anything but `[17 03 03]` and a length `<= 17000`.
pub fn decode_header(hdr: &[u8; 5]) -> Option<u16> {
    if hdr[..3] != [0x17, 0x03, 0x03] {
        return None;
    }
    let len = u16::from_be_bytes([hdr[3], hdr[4]]);
    (len <= 17000).then_some(len)
}

/// `vless_enc_encode_length` / `decode_length`: big-endian u16.
pub fn encode_length(len: u16) -> [u8; 2] {
    len.to_be_bytes()
}

/// `vless_enc_hash256`: plain BLAKE3-256 (unkeyed).
pub fn hash256(data: &[u8]) -> [u8; 32] {
    *blake3::hash(data).as_bytes()
}

/// `vless_enc_derive_key`: `blake3_derive_key(ctx_str, data)` —
/// BLAKE3 keyed-derivation XOF read for `out_len` bytes.
pub fn derive_key(ctx_str: &str, data: &[u8], out_len: usize) -> Vec<u8> {
    let mut h = blake3::Hasher::new_derive_key(ctx_str);
    h.update(data);
    let mut out = vec![0u8; out_len];
    h.finalize_xof().fill(&mut out);
    out
}

/// `blake3_hasher_init_derive_key_raw`: the same derive-key chain with a raw
/// byte context (the binary feeds random/opaque blobs, not UTF-8).
fn derive_key_raw(ctx: &[u8], data: &[u8], out: &mut [u8]) {
    // SAFETY-JUSTIFIED: blake3 hashes `context.as_bytes()` only — the &str
    // bound is a Rust API nicety, nothing in the library ever reads it as
    // UTF-8. The C library's `_raw` entry point takes exactly (ptr, len).
    let ctx = unsafe { std::str::from_utf8_unchecked(ctx) };
    let ck = blake3::hazmat::hash_derive_key_context(ctx);
    let mut h: blake3::Hasher = blake3::hazmat::HasherExt::new_from_context_key(&ck);
    h.update(data);
    h.finalize_xof().fill(out);
}

/// A record-layer AEAD context (`vless_enc_aead_new` + the nonce bump of
/// `vless_enc_aead_increase_nonce`): BLAKE3-derive a 32-byte key under the
/// context string, then AES-256-GCM (AES hardware) or ChaCha20-Poly1305.
pub struct EncAead {
    inner: Box<dyn crate::cipher::Aead>,
    /// The auto nonce at ctx+576, 12 bytes bumped big-endian from the tail.
    nonce: [u8; 12],
}

impl EncAead {
    pub fn new(ctx_str: &[u8], key_data: &[u8], aes_hardware: bool) -> Result<Self, String> {
        // `blake3_init_derive_key_raw(ctx)` + update(key_data) + 32B finalize.
        let mut key = [0u8; 32];
        derive_key_raw(ctx_str, key_data, &mut key);
        let name = if aes_hardware {
            "aes-256-gcm"
        } else {
            "chacha20-ietf-poly1305"
        };
        let (_, _, ctor) = crate::cipher::row_by_name(name)
            .ok_or_else(|| format!("cipher {name} missing from the table"))?;
        Ok(EncAead {
            inner: ctor(&key)?,
            nonce: [0u8; 12],
        })
    }

    /// `vless_enc_aead_increase_nonce`: byte 11 first, carry left.
    fn bump(&mut self) {
        for i in (0..12).rev() {
            self.nonce[i] = self.nonce[i].wrapping_add(1);
            if self.nonce[i] != 0 {
                break;
            }
        }
    }

    /// `vless_enc_aead_seal` with the internal nonce path (`nonce == NULL` arm).
    pub fn seal(&mut self, aad: &[u8], pt: &[u8]) -> Result<Vec<u8>, String> {
        self.bump();
        self.inner.seal_aad(&self.nonce, aad, pt)
    }

    /// Explicit-nonce seal (`nonce != NULL` arm — used for the handshake's
    /// `VLESS_ENC_MAX_NONCE` flights).
    pub fn seal_with(&self, nonce: &[u8], aad: &[u8], pt: &[u8]) -> Result<Vec<u8>, String> {
        if nonce.len() != 12 {
            return Err("vless enc aead nonce is 12 bytes".into());
        }
        self.inner.seal_aad(nonce, aad, pt)
    }

    /// `vless_enc_aead_open` — explicit nonce.
    pub fn open_with(
        &self,
        nonce: &[u8],
        aad: &[u8],
        ct: &[u8],
    ) -> Result<Option<Vec<u8>>, String> {
        if nonce.len() != 12 {
            return Err("vless enc aead nonce is 12 bytes".into());
        }
        self.inner.open_aad(nonce, aad, ct)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn unhex(s: &str) -> Vec<u8> {
        (0..s.len())
            .step_by(2)
            .map(|i| u8::from_str_radix(&s[i..i + 2], 16).unwrap())
            .collect()
    }

    #[test]
    fn b64url_is_unpadded_and_strict() {
        assert_eq!(b64url_decode(b""), Some(vec![]));
        assert_eq!(b64url_decode(b"QUJD"), Some(b"ABC".to_vec()));
        assert_eq!(b64url_decode(b"QUJDRA"), Some(b"ABCD".to_vec()));
        assert_eq!(b64url_decode(b"QUJD"), Some(b"ABC".to_vec()));
        assert_eq!(b64url_decode(b"-_-_"), Some(unhex("fbffbf")));
        assert_eq!(b64url_decode(b"QUJD="), None);
        assert_eq!(b64url_decode(b"QUJD+A"), None);
        assert_eq!(b64url_decode(b"QUJD/A"), None);
        assert_eq!(b64url_decode(b"A"), None);
    }

    #[test]
    fn parse_key_walks_the_binarys_spec() {
        // "" / "none" → encryption off.
        assert!(EncCtx::parse("").unwrap().is_none());
        assert!(EncCtx::parse("none").unwrap().is_none());

        // One x25519 key (32B) + no padding segments.
        let x = "A".repeat(43); // 43 chars > 19 -> key field; 43*6/8 = 32 bytes.
        let spec = format!("mlkem768x25519plus.native.1rtt.{x}");
        let ctx = EncCtx::parse(&spec).unwrap().unwrap();
        assert_eq!(ctx.auth, Auth::Native);
        assert!(!ctx.zero_rtt);
        assert_eq!(ctx.keys.len(), 1);
        assert!(!ctx.keys[0].is_mlkem);
        assert_eq!(ctx.keys[0].data.len(), 32);
        assert_eq!(ctx.flight, 64 - 32);

        // An ML-KEM key (1184B -> 1579 b64 chars) bumps the flight by 1120.
        let m = "B".repeat(1579);
        let ctx = EncCtx::parse(&format!("mlkem768x25519plus.xorpub.0rtt.{x}.{m}"))
            .unwrap()
            .unwrap();
        assert_eq!(ctx.auth, Auth::XorPub);
        assert!(ctx.zero_rtt);
        assert_eq!(ctx.keys.len(), 2);
        assert!(ctx.keys[1].is_mlkem);
        assert_eq!(ctx.flight, 64 + 1120 - 32);

        // No key at all is an error; so is a bad mode word.
        assert!(EncCtx::parse("mlkem768x25519plus.native.1rtt").is_err());
        assert!(EncCtx::parse("mlkem768x25519plus.bogus.1rtt.x").is_err());
        assert!(EncCtx::parse("aes128gcm.native.1rtt.x").is_err());
    }

    #[test]
    fn padding_rules_split_even_and_odd() {
        // Even segments -> size rules; odd -> gap rules.
        let spec = format!(
            "mlkem768x25519plus.native.1rtt.{}.100-50-500.20-10-40.80-5-15",
            "A".repeat(43)
        );
        let ctx = EncCtx::parse(&spec).unwrap().unwrap();
        assert_eq!(
            ctx.size_rules,
            vec![
                PadRule {
                    chance: 100,
                    min: 50,
                    max: 500
                },
                PadRule {
                    chance: 80,
                    min: 5,
                    max: 15
                },
            ]
        );
        assert_eq!(
            ctx.gap_rules,
            vec![PadRule {
                chance: 20,
                min: 10,
                max: 40
            }]
        );

        // First segment must clear 100-35-35.
        let bad = format!(
            "mlkem768x25519plus.native.1rtt.{}.99-50-500",
            "A".repeat(43)
        );
        assert!(EncCtx::parse(&bad).is_err());
        let bad = format!(
            "mlkem768x25519plus.native.1rtt.{}.100-34-500",
            "A".repeat(43)
        );
        assert!(EncCtx::parse(&bad).is_err());
    }

    #[test]
    fn header_codec_is_tls_disguise() {
        let h = encode_header(1234);
        assert_eq!(h, [0x17, 0x03, 0x03, 0x04, 0xd2]);
        assert_eq!(decode_header(&h), Some(1234));
        assert_eq!(decode_header(&[0x16, 0x03, 0x03, 0, 1]), None);
        assert_eq!(decode_header(&encode_header(17000)), Some(17000));
        assert_eq!(decode_header(&encode_header(17001)), None);
    }

    #[test]
    fn enc_aead_nonce_counts_big_endian() {
        let mut a = EncAead::new(b"ctx", b"key-material", false).unwrap();
        let n0 = a.nonce;
        a.bump();
        assert_eq!(a.nonce[11], 1);
        assert_ne!(a.nonce, n0);
        a.nonce[11] = 0xff;
        a.bump();
        assert_eq!(&a.nonce[10..12], &[1, 0]);
        // seal() bumps then seals; a peer holding the same derived key opens it.
        let sealed = a.seal(b"ad", b"hello").unwrap();
        let peer = EncAead::new(b"ctx", b"key-material", false).unwrap();
        assert_eq!(
            peer.open_with(&a.nonce, b"ad", &sealed).unwrap().as_deref(),
            Some(&b"hello"[..])
        );
    }
}

/// `vless_enc_rand_between(lo, hi)`: rejection-sampled uniform in `[lo, hi]`
/// (the binary sorts the args first and redraws on `v >= u64::MAX/n*n`).
pub fn rand_between(lo: u64, hi: u64) -> u64 {
    let (lo, hi) = if lo <= hi { (lo, hi) } else { (hi, lo) };
    if lo == hi {
        return lo;
    }
    let span = hi - lo + 1;
    let cap = u64::MAX / span * span;
    let mut buf = [0u8; 8];
    loop {
        getrandom::fill(&mut buf).expect("getrandom");
        let v = u64::from_le_bytes(buf);
        if v < cap {
            return lo + v % span;
        }
    }
}

/// `vless_enc_create_padding`: rolls each size rule — `rand(0..=100) <
/// chance` gates a `rand(min..=max)` draw, else 0 — and likewise each gap
/// rule. With no rules configured the default is sizes [111..=1111,
/// 0..=3333] and a single gap (74% chance of 0..=111, else 0).
pub fn create_padding(ctx: &EncCtx) -> (Vec<u64>, Vec<u64>) {
    let mut roll = |rules: &[PadRule]| -> Vec<u64> {
        rules
            .iter()
            .map(|r| {
                if r.chance as u64 <= rand_between(0, 100) {
                    0
                } else {
                    rand_between(r.min as u64, r.max as u64)
                }
            })
            .collect()
    };
    if ctx.size_rules.is_empty() {
        let sizes = vec![rand_between(111, 1111), rand_between(0, 3333)];
        let gap = if rand_between(0, 100) > 74 {
            0
        } else {
            rand_between(0, 111)
        };
        (sizes, vec![gap])
    } else {
        (roll(&ctx.size_rules), roll(&ctx.gap_rules))
    }
}

/// `vless_enc_ctr_*`: the AES-256-CTR mask keyed by `derive_key("VLESS",
/// seed)` with the 16-byte client nonce as IV — BoringSSL ctr128 semantics
/// (big-endian 128-bit counter), used for the xorpub/random anti-probing
/// mask and the 0-RTT ticket stream.
pub struct CtrMask {
    cipher: ctr::Ctr128BE<aes::Aes256>,
}

impl CtrMask {
    pub fn new(seed: &[u8], iv: &[u8; 16]) -> Self {
        let key = derive_key("VLESS", seed, 32);
        use ctr::cipher::{KeyIvInit, StreamCipher};
        CtrMask {
            cipher: ctr::Ctr128BE::<aes::Aes256>::new(
                aes::cipher::Key::<ctr::Ctr128BE<aes::Aes256>>::from_slice(&key),
                aes::cipher::Iv::<ctr::Ctr128BE<aes::Aes256>>::from_slice(iv),
            ),
        }
    }

    /// `vless_enc_ctr_xor`: xor `buf` in place with the keystream.
    pub fn xor(&mut self, buf: &mut [u8]) {
        use ctr::cipher::StreamCipher;
        self.cipher.apply_keystream(buf);
    }

    /// XOR `input` into a fresh Vec (the masked-copy use in the flight).
    pub fn xor_copy(&mut self, input: &[u8]) -> Vec<u8> {
        let mut out = input.to_vec();
        self.xor(&mut out);
        out
    }
}

#[cfg(test)]
mod mask_tests {
    use super::*;

    #[test]
    fn rand_between_stays_in_range() {
        for _ in 0..200 {
            let v = rand_between(5, 42);
            assert!((5..=42).contains(&v));
        }
        assert_eq!(rand_between(7, 7), 7);
        // The binary tolerates swapped bounds.
        let v = rand_between(42, 5);
        assert!((5..=42).contains(&v));
    }

    #[test]
    fn create_padding_defaults_and_rules() {
        let mut ctx = EncCtx::default();
        let (sizes, gaps) = create_padding(&ctx);
        assert_eq!(sizes.len(), 2);
        assert!((111..=1111).contains(&sizes[0]));
        assert!(sizes[1] <= 3333);
        assert_eq!(gaps.len(), 1);
        assert!(gaps[0] <= 111);

        ctx.size_rules.push(PadRule {
            chance: 100,
            min: 40,
            max: 60,
        });
        ctx.size_rules.push(PadRule {
            chance: 0,
            min: 40,
            max: 60,
        });
        ctx.gap_rules.push(PadRule {
            chance: 100,
            min: 7,
            max: 9,
        });
        let (sizes, gaps) = create_padding(&ctx);
        assert!((40..=60).contains(&sizes[0]));
        assert_eq!(sizes[1], 0); // 0% chance always rolls 0
        assert!((7..=9).contains(&gaps[0]));
    }

    #[test]
    fn ctr_mask_is_involutory() {
        let iv = [9u8; 16];
        let mut a = CtrMask::new(b"seed", &iv);
        let mut b = CtrMask::new(b"seed", &iv);
        let orig = b"maskable flight bytes!!".to_vec();
        let masked = a.xor_copy(&orig);
        assert_ne!(masked, orig);
        assert_eq!(b.xor_copy(&masked), orig);
        // Distinct seeds diverge.
        let mut c = CtrMask::new(b"other", &iv);
        assert_ne!(c.xor_copy(&orig), masked);
    }
}
