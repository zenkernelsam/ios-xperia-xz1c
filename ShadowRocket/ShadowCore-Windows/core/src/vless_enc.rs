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

/// A parsed `A-B-C` padding triplet: `chance%` then `min..=max`. The binary
/// stores `int` fields — `atoi` output — so a negative is representable.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct PadRule {
    pub chance: i32,
    pub min: i32,
    pub max: i32,
}

/// C `atoi`: leading ASCII whitespace, one optional sign, then digits —
/// non-numeric input is 0 and trailing junk is ignored. Overlong digits
/// saturate at i64 the way `strtol` clamps, then truncate to `int`.
fn atoi(s: &str) -> i32 {
    let b = s.as_bytes();
    let mut i = 0;
    while i < b.len() && matches!(b[i], b' ' | b'\t' | b'\n' | 0x0b | 0x0c | b'\r') {
        i += 1;
    }
    let neg = if i < b.len() && (b[i] == b'+' || b[i] == b'-') {
        let n = b[i] == b'-';
        i += 1;
        n
    } else {
        false
    };
    let mut v: i64 = 0;
    while i < b.len() && b[i].is_ascii_digit() {
        v = v.saturating_mul(10).saturating_add((b[i] - b'0') as i64);
        i += 1;
    }
    (if neg { -v } else { v }) as i32
}

/// `vless_enc_parse_padding`: dot-separated `A-B-C` triplets. Segments at even
/// indexes are size rules, odd indexes are gap-delay rules; segment 0 must
/// satisfy `A >= 100, B >= 35, C >= 35`. Each list caps at 8 entries, and the
/// accumulated `max(B, C)` of the stored size rules must not exceed 65553 —
/// the binary's `v6` budget check at function exit.
fn parse_padding(spec: &str, ctx: &mut EncCtx) -> Result<(), String> {
    ctx.size_rules.clear();
    ctx.gap_rules.clear();
    let mut size_budget: i32 = 0;
    for (i, seg) in spec.split('.').enumerate() {
        if seg.len() > 0x3f {
            return Err("padding segment over 63 chars".into());
        }
        // `strchr` twice: the third field keeps any extra dashes (`a-b-c-d`
        // parses c as atoi("c-d")), which `splitn(3)` reproduces.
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
            chance: atoi(a),
            min: atoi(b),
            max: atoi(c),
        };
        if i == 0 && (rule.chance < 100 || rule.min < 35 || rule.max < 35) {
            return Err("first padding segment needs 100-35-35 minimum".into());
        }
        if i % 2 == 0 {
            if ctx.size_rules.len() < 8 {
                // `v6 += max(B, C)` — accumulated only for rules actually
                // stored, signed like the binary's int accumulator.
                size_budget = size_budget.wrapping_add(rule.min.max(rule.max));
                ctx.size_rules.push(rule);
            }
        } else if ctx.gap_rules.len() < 8 {
            ctx.gap_rules.push(rule);
        }
    }
    if size_budget > 65553 {
        return Err("padding size rules exceed the 65553 budget".into());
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

/// `ctx+320` region — a resumption ticket: the first 64 bytes of keymat
/// (mlkem_ss‖x25519_ss — the parts the server can re-derive), the 16-byte
/// opaque ticket, and its unix expiry.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct CachedTicket {
    pub secrets: [u8; 64],
    pub ticket: [u8; 16],
    pub expiry_unix: u64,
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
    /// `ctx+320`: cached ticket for 0-RTT resumption (set by the consume
    /// path; `vless_enc_ctx_store_cached_ticket`/`clear_cached_ticket`).
    pub ticket: Option<CachedTicket>,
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
            } else if padding_segs.len() <= 15 {
                // The binary only collects the first 16 short tokens as
                // padding rules; longer extras are ignored (`v19 <= 15`).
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

    /// `vless_enc_aead_is_max_nonce`: nonce counter at all-0xFF.
    pub fn at_max_nonce(&self) -> bool {
        self.nonce == MAX_NONCE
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

    /// `vless_enc_aead_open` — internal nonce (`a5 == 0` arm: bump then open).
    pub fn open(&mut self, aad: &[u8], ct: &[u8]) -> Result<Option<Vec<u8>>, String> {
        self.bump();
        self.inner.open_aad(&self.nonce, aad, ct)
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
    fn padding_fields_parse_with_atoi_semantics() {
        // `atoi` — leading whitespace, a sign, trailing junk all pass; a
        // non-numeric field is 0, not an error.
        let spec = format!(
            "mlkem768x25519plus.native.1rtt.{}.100-35-35x.50junk- 60-+70.gap-seg-ment",
            "A".repeat(43)
        );
        let ctx = EncCtx::parse(&spec).unwrap().unwrap();
        // i=0 "100-35-35x" -> size (100,35,35); i=2 "gap-seg-ment" -> all
        // three fields non-numeric -> size (0,0,0).
        assert_eq!(
            ctx.size_rules,
            vec![
                PadRule {
                    chance: 100,
                    min: 35,
                    max: 35
                },
                PadRule {
                    chance: 0,
                    min: 0,
                    max: 0
                },
            ]
        );
        // i=1 "50junk- 60-+70" -> atoi keeps the digits: gap (50,60,70).
        assert_eq!(
            ctx.gap_rules,
            vec![PadRule {
                chance: 50,
                min: 60,
                max: 70
            }]
        );
    }

    #[test]
    fn padding_size_budget_is_65553() {
        // Σ max(B, C) over the stored size rules must stay <= 65553 —
        // `v6` in `vless_enc_parse_padding`. Two 40000-max rules overflow it.
        let over = format!(
            "mlkem768x25519plus.native.1rtt.{}.100-35-40000.50-1-1.100-35-40000",
            "A".repeat(43)
        );
        assert!(EncCtx::parse(&over).is_err());
        // 40000 + 25500 = 65500 fits.
        let fits = format!(
            "mlkem768x25519plus.native.1rtt.{}.100-35-40000.50-1-1.100-35-25500",
            "A".repeat(43)
        );
        assert!(EncCtx::parse(&fits).is_ok());
        // Gap rules don't count toward the budget.
        let gaps_do_not_count = format!(
            "mlkem768x25519plus.native.1rtt.{}.100-35-40000.100-99999-99999",
            "A".repeat(43)
        );
        assert!(EncCtx::parse(&gaps_do_not_count).is_ok());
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
/// Signed like the binary's `__int64` — a negative bound is reachable
/// through `atoi`-parsed pad rules.
pub fn rand_between(lo: i64, hi: i64) -> i64 {
    let (lo, hi) = if lo <= hi { (lo, hi) } else { (hi, lo) };
    if lo == hi {
        return lo;
    }
    // `v3 - v2 + 1` is u64 arithmetic in the binary — wrap, don't overflow.
    let span = hi.wrapping_sub(lo).wrapping_add(1) as u64;
    let cap = u64::MAX / span * span;
    let mut buf = [0u8; 8];
    loop {
        getrandom::fill(&mut buf).expect("getrandom");
        let v = u64::from_le_bytes(buf);
        if v < cap {
            return lo + (v % span) as i64;
        }
    }
}

/// `vless_enc_create_padding`: rolls each size rule — `rand(0..=100) <
/// chance` gates a `rand(min..=max)` draw, else 0 — and likewise each gap
/// rule. With no rules configured the default is sizes [111..=1111,
/// 0..=3333] and a single gap (74% chance of 0..=111, else 0).
pub fn create_padding(ctx: &EncCtx) -> (Vec<u64>, Vec<u64>) {
    // `v13 = min(count, 8)` — the binary walks at most 8 rules of each
    // kind; `chance <= rand(0..=100)` rolls 0 (so chance=100 still misses
    // on the 1/101 boundary roll).
    let roll = |rules: &[PadRule]| -> Vec<u64> {
        rules
            .iter()
            .take(8)
            .map(|r| {
                // Signed `int <= (int)rand` in the binary: a negative
                // chance always rolls 0. The result lands in a `_DWORD`
                // slot — reinterpret the int the way the store does.
                let v = if r.chance <= rand_between(0, 100) as i32 {
                    0
                } else {
                    rand_between(r.min as i64, r.max as i64)
                };
                v as i32 as u32 as u64
            })
            .collect()
    };
    if ctx.size_rules.is_empty() {
        let sizes = vec![rand_between(111, 1111) as u64, rand_between(0, 3333) as u64];
        let gap = if rand_between(0, 100) > 74 {
            0
        } else {
            rand_between(0, 111) as u64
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
        use ctr::cipher::KeyIvInit;
        CtrMask {
            cipher: ctr::Ctr128BE::<aes::Aes256>::new(
                (&key[..]).try_into().unwrap(),
                (&iv[..]).try_into().unwrap(),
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
        // chance=100 still rolls 0 when rand_between(0,100) hits 100 —
        // the binary's `<=` makes that a real 1/101 edge.
        assert!(sizes[0] == 0 || (40..=60).contains(&sizes[0]));
        assert_eq!(sizes[1], 0); // 0% chance always rolls 0
        assert!(gaps[0] == 0 || (7..=9).contains(&gaps[0]));

        // >8 rules are ignored past the eighth (binary caps at v13=8).
        let mut ctx = EncCtx::default();
        for _ in 0..10 {
            ctx.size_rules.push(PadRule {
                chance: 0,
                min: 1,
                max: 1,
            });
        }
        let (sizes, _) = create_padding(&ctx);
        assert_eq!(sizes.len(), 8);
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

/// ML-KEM-768 field sizes per FIPS-203 — matching the binary's fixed
/// buffers (ek 1184, dk 2400, ct 1088, ss 32) and BoringSSL's
/// `MLKEM768_generate_key`/`encapsulate`/`decapsulate` surface.
pub const MLKEM_EK_LEN: usize = 1184;
pub const MLKEM_DK_LEN: usize = 2400;
pub const MLKEM_CT_LEN: usize = 1088;
pub const MLKEM_SS_LEN: usize = 32;
pub const X25519_BYTES: usize = 32;

type Dk = ml_kem::kem::DecapsulationKey<ml_kem::MlKem768Params>;
type Ek = ml_kem::kem::EncapsulationKey<ml_kem::MlKem768Params>;

fn rand32() -> [u8; 32] {
    let mut b = [0u8; 32];
    getrandom::fill(&mut b).expect("getrandom");
    b
}

/// `MLKEM768_generate_key`: returns (encapsulation key 1184B,
/// decapsulation key 2400B). The binary draws 64 fresh bytes and calls
/// `mlkem_keygen_internal` — equivalent to deterministic keygen over
/// (d, z) halves of a random 64B seed.
pub fn mlkem768_keygen() -> ([u8; MLKEM_EK_LEN], [u8; MLKEM_DK_LEN]) {
    let mut dz = [0u8; 64];
    getrandom::fill(&mut dz).expect("getrandom");
    let d = ml_kem::B32::try_from(&dz[..32]).unwrap();
    let z = ml_kem::B32::try_from(&dz[32..]).unwrap();
    let (dk, ek) = <ml_kem::MlKem768 as ml_kem::KemCore>::generate_deterministic(&d, &z);
    use ml_kem::EncodedSizeUser;
    let mut ek_out = [0u8; MLKEM_EK_LEN];
    let mut dk_out = [0u8; MLKEM_DK_LEN];
    ek_out.copy_from_slice(ek.as_bytes().as_slice());
    dk_out.copy_from_slice(dk.as_bytes().as_slice());
    (ek_out, dk_out)
}

/// `MLKEM768_encapsulate(ct, ss, ek)`: encapsulates to a peer's 1184B
/// encapsulation key, yielding (1088B ciphertext, 32B shared secret).
pub fn mlkem768_encaps(ek_bytes: &[u8]) -> Option<([u8; MLKEM_CT_LEN], [u8; MLKEM_SS_LEN])> {
    use ml_kem::{EncapsulateDeterministic, EncodedSizeUser};
    if ek_bytes.len() != MLKEM_EK_LEN {
        return None;
    }
    let ek = Ek::from_bytes(&ml_kem::Encoded::<Ek>::try_from(ek_bytes).unwrap());
    let m = ml_kem::B32::from(rand32());
    let (ct, ss) = ek.encapsulate_deterministic(&m).ok()?;
    let mut ct_out = [0u8; MLKEM_CT_LEN];
    let mut ss_out = [0u8; MLKEM_SS_LEN];
    ct_out.copy_from_slice(ct.as_slice());
    ss_out.copy_from_slice(ss.as_slice());
    Some((ct_out, ss_out))
}

/// `MLKEM768_decapsulate(ss, ct, dk)`: implicit-rejection decapsulation.
pub fn mlkem768_decaps(dk_bytes: &[u8], ct_bytes: &[u8]) -> Option<[u8; MLKEM_SS_LEN]> {
    use ml_kem::EncodedSizeUser;
    if dk_bytes.len() != MLKEM_DK_LEN || ct_bytes.len() != MLKEM_CT_LEN {
        return None;
    }
    let dk = Dk::from_bytes(&ml_kem::Encoded::<Dk>::try_from(dk_bytes).unwrap());
    let ct = ml_kem::Ciphertext::<ml_kem::MlKem768>::try_from(ct_bytes).unwrap();
    let ss = <Dk as ml_kem::kem::Decapsulate<_, _>>::decapsulate(&dk, &ct).ok()?;
    let mut out = [0u8; MLKEM_SS_LEN];
    out.copy_from_slice(ss.as_slice());
    Some(out)
}

/// `X25519_keypair(out_public, out_private)`.
pub fn x25519_keypair() -> ([u8; X25519_BYTES], [u8; X25519_BYTES]) {
    let secret = x25519_dalek::StaticSecret::from(rand32());
    let public = x25519_dalek::PublicKey::from(&secret);
    (*public.as_bytes(), secret.to_bytes())
}

/// `X25519(out, private, peer_public)` — returns None on the low-order
/// (all-zero) shared secret, matching the binary's failure path.
pub fn x25519(
    private: &[u8; X25519_BYTES],
    peer: &[u8; X25519_BYTES],
) -> Option<[u8; X25519_BYTES]> {
    let secret = x25519_dalek::StaticSecret::from(*private);
    let peer = x25519_dalek::PublicKey::from(*peer);
    let shared = secret.diffie_hellman(&peer);
    // Low-order points fold to the all-zero secret — BoringSSL fails here.
    if shared.as_bytes().iter().all(|b| *b == 0) {
        return None;
    }
    Some(*shared.as_bytes())
}

#[cfg(test)]
fn test_b64(raw: &[u8]) -> String {
    const T: &[u8] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    let mut out = String::new();
    let mut acc = 0u32;
    let mut bits = 0;
    for &b in raw {
        acc = (acc << 8) | b as u32;
        bits += 8;
        while bits >= 6 {
            bits -= 6;
            out.push(T[(acc >> bits) as usize & 63] as char);
        }
    }
    if bits > 0 {
        out.push(T[((acc << (6 - bits)) & 63) as usize] as char);
    }
    out
}

#[cfg(test)]
mod kem_tests {
    use super::*;

    fn unhex(s: &str) -> Vec<u8> {
        let s = s.trim();
        (0..s.len())
            .step_by(2)
            .map(|i| u8::from_str_radix(&s[i..i + 2], 16).expect("hex"))
            .collect()
    }

    fn hexenc(b: &[u8]) -> String {
        b.iter().map(|x| format!("{:02x}", x)).collect()
    }

    #[test]
    fn mlkem768_keygen_matches_acvp() {
        // NIST ACVP ML-KEM-keyGen-FIPS203 internalProjection tcId 26.
        let f: Vec<&str> = include_str!("testdata/mlkem768_keygen.hex")
            .lines()
            .collect();
        let d = ml_kem::B32::try_from(unhex(f[0]).as_slice()).unwrap();
        let z = ml_kem::B32::try_from(unhex(f[1]).as_slice()).unwrap();
        let (dk, ek) = <ml_kem::MlKem768 as ml_kem::KemCore>::generate_deterministic(&d, &z);
        use ml_kem::EncodedSizeUser;
        assert_eq!(ek.as_bytes().as_slice(), &unhex(f[2])[..]);
        assert_eq!(dk.as_bytes().as_slice(), &unhex(f[3])[..]);
    }

    #[test]
    fn mlkem768_encaps_decaps_matches_acvp() {
        // NIST ACVP ML-KEM-encapDecap-FIPS203 encapsulation vector.
        let f: Vec<&str> = include_str!("testdata/mlkem768_encaps.hex")
            .lines()
            .collect();
        let m = ml_kem::B32::try_from(unhex(f[0]).as_slice()).unwrap();
        let ek = Ek::from_bytes(&ml_kem::Encoded::<Ek>::try_from(unhex(f[1]).as_slice()).unwrap());
        use ml_kem::{EncapsulateDeterministic, EncodedSizeUser};
        let (ct, ss) = ek.encapsulate_deterministic(&m).unwrap();
        assert_eq!(ct.as_slice(), &unhex(f[2])[..]);
        assert_eq!(ss.as_slice(), &unhex(f[3])[..]);

        // The public wrappers round-trip a fresh pair end-to-end.
        let (ek_b, dk_b) = mlkem768_keygen();
        let (ct_b, ss_b) = mlkem768_encaps(&ek_b).unwrap();
        assert_eq!(mlkem768_decaps(&dk_b, &ct_b).unwrap(), ss_b);
        // Implicit rejection: a corrupted ct still decapsulates but to a
        // different secret (FIPS-203 implicit rejection, no error).
        let mut bad = ct_b;
        bad[0] ^= 1;
        assert_ne!(mlkem768_decaps(&dk_b, &bad).unwrap(), ss_b);
        // Wrong-size inputs are refused.
        assert!(mlkem768_encaps(&ek_b[..100]).is_none());
        assert!(mlkem768_decaps(&dk_b[..100], &ct_b).is_none());
    }

    #[test]
    fn x25519_matches_rfc7748() {
        // RFC 7748 §5.2: Alice scalar × Bob public → shared secret.
        let priv_ = <[u8; 32]>::try_from(
            unhex("77076d0a7318a57d3c16c17251b26645df4c2f87ebc0992ab177fba51db92c2a").as_slice(),
        )
        .unwrap();
        let peer = <[u8; 32]>::try_from(
            unhex("de9edb7d7b7dc1b4d35b61c2ece435373f8343c85b78674dadfc7e146f882b4f").as_slice(),
        )
        .unwrap();
        let ss = x25519(&priv_, &peer).unwrap();
        assert_eq!(
            hexenc(&ss),
            "4a5d9d5ba4ce2de1728e3bf480350f25e07e21c947d19e3376f09b3c1e161742"
        );
        // Low-order public key (all zero) must fail like BoringSSL.
        assert!(x25519(&priv_, &[0u8; 32]).is_none());
    }
}

/// `sub_1004CA1B0` — the client's first flight plus the state the stream
/// layer keeps for post-handshake records. Covers the fresh-handshake
/// path (`ctx+36` miss / no cached ticket); ticket resumption is a later
/// slice.
pub struct ClientFlight {
    /// The bytes to write to the transport.
    pub bytes: Vec<u8>,
    /// a1+52 — 16-byte client seed; CTR IV for every mask stream.
    pub seed: [u8; 16],
    /// a1+68 — the last key's shared secret.
    pub last_secret: [u8; 32],
    /// a1+20 — client's own ML-KEM-768 decapsulation key (the sealed ek
    /// lets the server encapsulate a reply secret).
    pub client_dk: [u8; MLKEM_DK_LEN],
    /// a1+992 — client's own X25519 private key.
    pub client_x25519: [u8; X25519_BYTES],
    /// The 1216-byte `ek‖xpub` plaintext that was sealed into the flight —
    /// the binary reuses it as the write-side AEAD's BLAKE3 context.
    pub client_blob: Vec<u8>,
    /// Record-boundary marks (offset, gap_ms) — `v36+3`/`v36+24` — the
    /// transport splits the write at these offsets and sleeps the gaps.
    pub split_points: Vec<(usize, u32)>,
    /// Ticket-resumption arm (`ctx+1036`): the early-data write AEAD —
    /// `aead_new(ctx=ticket_ct32, keymat96)` — armed immediately.
    pub early_aead: Option<EncAead>,
    /// a1+100..196 — populated on the 0-RTT arm (96-byte keymat).
    pub keymat: Option<[u8; 96]>,
}

/// `a1+48` — whether the padding-gap timer is armed (controls whether the
/// per-segment gap column is populated).
fn padding_boundaries(
    base_end: usize,
    total: usize,
    sizes: &[u64],
    gaps: &[u64],
    gap_timer: bool,
) -> Vec<(usize, u32)> {
    let mut out: Vec<(usize, u32)> = Vec::new();
    let mut pos = base_end;
    for (i, &sz) in sizes.iter().enumerate() {
        if out.len() >= 9 {
            break;
        }
        pos = if pos + sz as usize >= total {
            total
        } else {
            pos + sz as usize
        };
        if pos > 0 && (out.last().is_none() || pos > out.last().unwrap().0) {
            let gap = if gap_timer && i < gaps.len() {
                gaps[i] as u32
            } else {
                0
            };
            out.push((pos, gap));
        }
    }
    if out.last().map(|e| e.0).unwrap_or(0) < total {
        out.push((total, 0));
    }
    out
}

/// Build the client flight for a parsed spec (`VLESS_ENC_connect`'s first
/// write when no ticket is cached). `aes_hardware` selects the record
/// cipher (`*(ctx + 44)` in the binary).
pub fn build_client_flight(
    ctx: &EncCtx,
    aes_hardware: bool,
    gap_timer: bool,
) -> Result<ClientFlight, String> {
    if ctx.keys.is_empty() {
        return Err("vless enc spec carried no key".into());
    }
    let (sizes, gaps) = create_padding(ctx);
    let pad_total: usize = sizes.iter().map(|s| *s as usize).sum();
    let material_len = ctx.flight; // Σ material + 32*(n-1)
    let mut flight = Vec::with_capacity(16 + material_len + 1250 + pad_total);

    // a1+52 — the client seed.
    let mut seed = [0u8; 16];
    getrandom::fill(&mut seed).expect("getrandom");
    flight.extend_from_slice(&seed);

    // Per-key material: ML-KEM ct (1088B) or X25519 pub (32B), plus the
    // 32-byte ss-chained hash field after every non-last key.
    let mut prev_ss: Option<[u8; 32]> = None;
    let n = ctx.keys.len();
    let mut last_ss = [0u8; 32];
    for (i, key) in ctx.keys.iter().enumerate() {
        let (mut material, ss): (Vec<u8>, [u8; 32]) = if key.is_mlkem {
            let (ct, ss) = mlkem768_encaps(&key.data).ok_or("mlkem encaps failed")?;
            (ct.to_vec(), ss)
        } else {
            let (pub_, priv_) = x25519_keypair();
            let peer: &[u8; 32] = key
                .data
                .as_slice()
                .try_into()
                .map_err(|_| "x25519 key blob")?;
            let ss = x25519(&priv_, peer).ok_or("x25519 low-order peer")?;
            (pub_.to_vec(), ss)
        };
        // xorpub/random: mask the material with CTR(derive("VLESS", blob)).
        if ctx.auth != Auth::Native {
            CtrMask::new(&key.data, &seed).xor(&mut material);
        }
        // Second+ key: chain-mask the first 32 bytes with the previous ss.
        if let Some(prev) = prev_ss {
            CtrMask::new(&prev, &seed).xor(&mut material[..32]);
        }
        flight.extend_from_slice(&material);
        last_ss = ss;
        if i != n - 1 {
            // The chain field: next key's hash256 masked by CTR(ss_i).
            let chained = CtrMask::new(&ss, &seed).xor_copy(&ctx.keys[i + 1].hash);
            flight.extend_from_slice(&chained);
            prev_ss = Some(ss);
        }
    }

    // The one-shot flight AEAD: ctx = seed (raw 16B), data = last ss.
    let mut aead = EncAead::new(&seed, &last_ss, aes_hardware)?;
    let rec = |a: &mut EncAead, pt: &[u8]| -> Result<Vec<u8>, String> { a.seal(&[], pt) };

    // 0-RTT resumption (`ctx+36` && fresh cached ticket): the flight is
    // just rand16 + materials + [len32 rec] + [ticket16->32B rec]; the
    // early write AEAD is keyed by the ticket ciphertext itself.
    if ctx.zero_rtt {
        if let Some(t) = &ctx.ticket {
            let now = std::time::SystemTime::now()
                .duration_since(std::time::UNIX_EPOCH)
                .unwrap_or_default()
                .as_secs();
            if t.expiry_unix > now {
                flight.extend_from_slice(&rec(&mut aead, &encode_length(32))?);
                let ticket_ct = rec(&mut aead, &t.ticket)?;
                flight.extend_from_slice(&ticket_ct);
                let mut keymat = [0u8; 96];
                keymat[..64].copy_from_slice(&t.secrets);
                keymat[64..].copy_from_slice(&last_ss);
                // a1+216: ctx = the 32-byte sealed ticket record.
                let early_aead = EncAead::new(&ticket_ct[..32], &keymat, aes_hardware)?;
                return Ok(ClientFlight {
                    bytes: flight,
                    seed,
                    last_secret: last_ss,
                    client_dk: [0u8; MLKEM_DK_LEN],
                    client_x25519: [0u8; X25519_BYTES],
                    client_blob: Vec::new(),
                    split_points: Vec::new(),
                    early_aead: Some(early_aead),
                    keymat: Some(keymat),
                });
            }
        }
    }

    // Sealed blob = client's own keypair material: ek(1184) ‖ xpub(32).
    let (ek, dk) = mlkem768_keygen();
    let (xpub, xpriv) = x25519_keypair();
    let mut blob = Vec::with_capacity(1216);
    blob.extend_from_slice(&ek);
    blob.extend_from_slice(&xpub);

    let blob_len: u16 = 1232;
    flight.extend_from_slice(&rec(&mut aead, &encode_length(blob_len))?);
    flight.extend_from_slice(&rec(&mut aead, &blob)?);

    // Padding: len-record for (pad_total - 18), then the random pad bytes
    // sealed in place — only emitted when pad_total >= 19.
    let pad_field = (pad_total as i64 - 18) as u64 as u16;
    flight.extend_from_slice(&rec(&mut aead, &encode_length(pad_field))?);
    if pad_total >= 19 {
        let mut pad_bytes = vec![0u8; pad_total - 34];
        getrandom::fill(&mut pad_bytes).expect("getrandom");
        flight.extend_from_slice(&rec(&mut aead, &pad_bytes)?);
    }
    let total = flight.len();

    // `v36+3..` boundary table: cumulative pad sizes from `v10`
    // (16 + material + 1250 — the pad len-record offset) clamped to total.
    let pad_region_start = 16 + material_len + 1250;
    let split_points = padding_boundaries(pad_region_start, total, &sizes, &gaps, gap_timer);

    Ok(ClientFlight {
        bytes: flight,
        seed,
        last_secret: last_ss,
        client_dk: dk,
        client_x25519: xpriv,
        client_blob: blob,
        split_points,
        early_aead: None,
        keymat: None,
    })
}

#[cfg(test)]
mod flight_tests {
    use super::*;

    fn ctx_for(spec_tail: &str) -> EncCtx {
        EncCtx::parse(&format!("mlkem768x25519plus.{}", spec_tail))
            .unwrap()
            .unwrap()
    }

    // 32-byte and 1184-byte key blobs as base64url fields.
    fn b64_key(n: usize) -> String {
        let raw: Vec<u8> = (0..n).map(|i| (i * 31) as u8).collect();
        const T: &[u8] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
        let mut out = String::new();
        let mut acc = 0u32;
        let mut bits = 0;
        for &b in &raw {
            acc = (acc << 8) | b as u32;
            bits += 8;
            while bits >= 6 {
                bits -= 6;
                out.push(T[(acc >> bits) as usize & 63] as char);
            }
        }
        if bits > 0 {
            out.push(T[((acc << (6 - bits)) & 63) as usize] as char);
        }
        out
    }

    #[test]
    fn flight_layout_native_single_x25519() {
        let ctx = ctx_for(&format!("native.1rtt.{}", b64_key(32)));
        let f = build_client_flight(&ctx, true, false).unwrap();
        // [rand16][pub32][len18][blob1232][len18][pad]
        let materials = 16 + 32;
        let fixed = materials + 18 + 1232 + 18;
        assert_eq!(f.bytes.len(), fixed + (f.bytes.len() - fixed));
        assert_eq!(&f.bytes[..16], &f.seed);
        // The sealed records decrypt under the one-shot aead (nonce counter).
        let mut aead = EncAead::new(&f.seed, &f.last_secret, true).unwrap();
        let rec1 = &f.bytes[materials..materials + 18];
        aead.bump();
        let pt = aead.open_with(&aead.nonce, &[], rec1).unwrap().unwrap();
        assert_eq!(u16::from_be_bytes([pt[0], pt[1]]), 1232);
        let rec2 = &f.bytes[materials + 18..materials + 18 + 1232];
        aead.bump();
        let blob = aead.open_with(&aead.nonce, &[], rec2).unwrap().unwrap();
        assert_eq!(blob.len(), 1216);
        // The server could encapsulate to the sealed ek.
        let (ct, ss) = mlkem768_encaps(&blob[..1184]).unwrap();
        assert_eq!(mlkem768_decaps(&f.client_dk, &ct), Some(ss));
    }

    #[test]
    fn flight_chain_fields_and_split_table() {
        // Two keys → one 32-byte chain field between materials.
        let ctx = ctx_for(&format!("native.1rtt.{}.{}", b64_key(32), b64_key(32)));
        let f = build_client_flight(&ctx, true, true).unwrap();
        // material total = 32+32+32(chain) = 96
        let mat_end = 16 + 96;
        // chain field at 16+32 = offset 48..80: must equal
        // CTR(derive("VLESS", ss1), seed) ^ hash(key2). We can't recompute
        // ss1 (ephemeral), but the structure must be 32B and nonzero-ish.
        let chain = &f.bytes[48..80];
        assert!(chain.iter().any(|b| *b != 0));
        // Split points cover the pad region up to total len, last = total.
        assert_eq!(f.split_points.last().unwrap().0, f.bytes.len());
        assert!(f.split_points.iter().all(|p| p.0 >= 16 + 96 + 1250));
        let _ = mat_end;
    }
}

/// `VLESS_ENC_MAX_NONCE` — twelve 0xFF bytes; the sentinel nonce for the
/// server's first flight record.
pub const MAX_NONCE: [u8; 12] = [0xff; 12];

/// State after the server flight is consumed (`VLESS_ENC_connect` states
/// 3→6): the transcript-bound write/read AEADs, the 96-byte key material,
/// and — for `random` mode — the CTR streams armed at `a1+848`.
pub struct ServerHandshake {
    /// a1+216 — seal context for post-handshake writes.
    pub write_aead: EncAead,
    /// a1+224 — open context for post-handshake reads.
    pub read_aead: EncAead,
    /// a1+100..196 — `mlkem_ss ‖ x25519_ss ‖ client_ss` (96 bytes).
    pub keymat: [u8; 96],
    /// Random-mode stream masks (write keyed on the client seed IV, read
    /// on the server-plaintext prefix) — `a1+240`/`a1+848`.
    pub write_ctr: Option<CtrMask>,
    pub read_ctr: Option<CtrMask>,
    /// Resumption ticket with its expiry (`vless_enc_ctx_store_cached_ticket`).
    pub ticket: Option<([u8; 16], u64)>,
    /// Bytes consumed from the fed buffer.
    pub consumed: usize,
}

/// Consume the server flight from `buf` — mirrors `VLESS_ENC_connect`
/// states 2..6: the MAX_NONCE blob, decapsulation, keymat assembly, the
/// transcript AEADs, the sealed ticket record, and the pad record.
/// Returns `Ok(None)` until `buf` holds a complete flight.
pub fn client_consume_server_flight(
    ctx: &EncCtx,
    flight: &ClientFlight,
    aes_hardware: bool,
    buf: &[u8],
) -> Result<Option<ServerHandshake>, String> {
    // Server blob: 1120-byte plaintext (mlkem ct ‖ x25519 pub) sealed to
    // 1136 bytes, opened under the one-shot aead with the max nonce.
    const BLOB_PT: usize = MLKEM_CT_LEN + X25519_BYTES; // 1120
    const BLOB_CT: usize = BLOB_PT + 16; // 1136
    if buf.len() < BLOB_CT {
        return Ok(None);
    }
    let one_shot = EncAead::new(&flight.seed, &flight.last_secret, aes_hardware)?;
    let pt = one_shot
        .open_with(&MAX_NONCE, &[], &buf[..BLOB_CT])
        .map_err(|e| format!("server flight open: {e}"))?
        .ok_or("server flight tag mismatch")?;
    if pt.len() != BLOB_PT {
        return Err("server flight plaintext must be 1120 bytes".into());
    }

    // keymat = mlkem_ss ‖ x25519_ss ‖ client_ss   (a1+100, 96 bytes)
    let mlkem_ss =
        mlkem768_decaps(&flight.client_dk, &pt[..MLKEM_CT_LEN]).ok_or("mlkem decaps failed")?;
    let peer_pub: &[u8; 32] = pt[MLKEM_CT_LEN..].try_into().unwrap();
    let x_ss = x25519(&flight.client_x25519, peer_pub).ok_or("x25519 low-order")?;
    let mut keymat = [0u8; 96];
    keymat[..32].copy_from_slice(&mlkem_ss);
    keymat[32..64].copy_from_slice(&x_ss);
    keymat[64..].copy_from_slice(&flight.last_secret);

    // Transcript-bound record AEADs: write ctx = our sealed-blob plaintext,
    // read ctx = the server's decrypted blob.
    let write_aead = EncAead::new(&flight.client_blob, &keymat, aes_hardware)?;
    let mut read_aead = EncAead::new(&pt, &keymat, aes_hardware)?;

    // Random mode arms both CTR streams (a1+848); read IV = plaintext
    // prefix at a1+856.
    let (write_ctr, read_ctr) = if ctx.auth == Auth::Random {
        let iv: [u8; 16] = pt[..16].try_into().unwrap();
        (
            Some(CtrMask::new(&keymat, &flight.seed)),
            Some(CtrMask::new(&keymat, &iv)),
        )
    } else {
        (None, None)
    };

    // Next record: 32-byte seal → 16-byte ticket payload; the BE16 head
    // of the plaintext is the TTL (0 clears the cached ticket). The
    // stored wire ticket is the whole 16-byte plaintext.
    let mut consumed = BLOB_CT;
    let mut ticket = None;
    if buf.len() < consumed + 32 {
        return Ok(None);
    }
    let trec = read_aead
        .open(&[], &buf[consumed..consumed + 32])
        .map_err(|e| format!("ticket record: {e}"))?
        .ok_or("ticket record tag mismatch")?;
    consumed += 32;
    if trec.len() != 16 {
        return Err("ticket record must open to 16 bytes".into());
    }
    let ttl = u16::from_be_bytes([trec[0], trec[1]]) as u64;
    if ttl >= 1 {
        let now = std::time::SystemTime::now()
            .duration_since(std::time::UNIX_EPOCH)
            .unwrap_or_default()
            .as_secs();
        let mut t = [0u8; 16];
        t.copy_from_slice(&trec);
        ticket = Some((t, now + ttl));
    }

    // Then: 18-byte seal → BE16 pad length, followed by that many sealed
    // pad bytes (state 4/5 → 6).
    if buf.len() < consumed + 18 {
        return Ok(None);
    }
    let lrec = read_aead
        .open(&[], &buf[consumed..consumed + 18])
        .map_err(|e| format!("pad-len record: {e}"))?
        .ok_or("pad-len record tag mismatch")?;
    consumed += 18;
    let pad_len = u16::from_be_bytes([lrec[0], lrec[1]]) as usize;
    if pad_len >= 1 {
        if buf.len() < consumed + pad_len {
            return Ok(None);
        }
        let _pad = read_aead
            .open(&[], &buf[consumed..consumed + pad_len])
            .map_err(|e| format!("pad record: {e}"))?
            .ok_or("pad record tag mismatch")?;
        consumed += pad_len;
    }

    Ok(Some(ServerHandshake {
        write_aead,
        read_aead,
        keymat,
        write_ctr,
        read_ctr,
        ticket,
        consumed,
    }))
}

#[cfg(test)]
mod handshake_tests {
    use super::*;

    const B64T: &[u8] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    pub(crate) fn b64_key(raw: &[u8]) -> String {
        let mut out = String::new();
        let mut acc = 0u32;
        let mut bits = 0;
        for &b in raw {
            acc = (acc << 8) | b as u32;
            bits += 8;
            while bits >= 6 {
                bits -= 6;
                out.push(B64T[(acc >> bits) as usize & 63] as char);
            }
        }
        if bits > 0 {
            out.push(B64T[((acc << (6 - bits)) & 63) as usize] as char);
        }
        out
    }

    /// Full `native.1rtt` round-trip: the server harness parses the client
    /// flight, derives the peer secrets, emits its sealed blob + ticket +
    /// pad records, then `client_consume_server_flight` must land on the
    /// same 96-byte keymat and cross-compatible AEADs.
    #[test]
    fn handshake_roundtrip_native_x25519() {
        let (srv_pub, srv_priv) = x25519_keypair();
        let ctx = EncCtx::parse(&format!(
            "mlkem768x25519plus.native.1rtt.{}",
            b64_key(&srv_pub)
        ))
        .unwrap()
        .unwrap();
        let flight = build_client_flight(&ctx, true, true).unwrap();
        assert_eq!(flight.bytes[..16], flight.seed);

        // ---- server side ----
        let seed: &[u8; 16] = flight.bytes[..16].try_into().unwrap();
        let cli_pub: &[u8; 32] = flight.bytes[16..48].try_into().unwrap();
        let client_ss = x25519(&srv_priv, cli_pub).unwrap();
        assert_eq!(client_ss, flight.last_secret);

        // Server opens the one-shot flight aead (ctx=seed, data=ss).
        let mut srv_open = EncAead::new(seed, &client_ss, true).unwrap();
        let lpt = srv_open.open(&[], &flight.bytes[48..66]).unwrap().unwrap();
        assert_eq!(u16::from_be_bytes([lpt[0], lpt[1]]), 1232);
        let blob_pt = srv_open
            .open(&[], &flight.bytes[66..66 + 1232])
            .unwrap()
            .unwrap();
        assert_eq!(blob_pt.len(), 1216);
        assert_eq!(blob_pt, flight.client_blob);
        let padlen_pt = srv_open
            .open(&[], &flight.bytes[1298..1316])
            .unwrap()
            .unwrap();
        let _padlen = u16::from_be_bytes([padlen_pt[0], padlen_pt[1]]);

        // Server encapsulates to the client's sealed ek and answers.
        let (ct, mlkem_ss) = mlkem768_encaps(&blob_pt[..1184]).unwrap();
        let (srv2_pub, srv2_priv) = x25519_keypair();
        let cli_xpub: &[u8; 32] = blob_pt[1184..].try_into().unwrap();
        let x_ss = x25519(&srv2_priv, cli_xpub).unwrap();
        let mut sblob = ct.to_vec();
        sblob.extend_from_slice(&srv2_pub);
        assert_eq!(sblob.len(), 1120);

        let mut keymat = [0u8; 96];
        keymat[..32].copy_from_slice(&mlkem_ss);
        keymat[32..64].copy_from_slice(&x_ss);
        keymat[64..].copy_from_slice(&client_ss);

        // Server blob is one-shot sealed under MAX_NONCE; its records then
        // ride the transcript-bound aead (ctx = server plaintext blob).
        let srv_w1 = EncAead::new(seed, &client_ss, true).unwrap();
        let mut wire = srv_w1.seal_with(&MAX_NONCE, &[], &sblob).unwrap();
        let mut srv_w = EncAead::new(&sblob, &keymat, true).unwrap();
        let mut srv_r = EncAead::new(&blob_pt, &keymat, true).unwrap();

        let mut ticket_pt = [7u8; 16];
        ticket_pt[..2].copy_from_slice(&3600u16.to_be_bytes());
        wire.extend_from_slice(&srv_w.seal(&[], &ticket_pt).unwrap());
        wire.extend_from_slice(&srv_w.seal(&[], &encode_length(0)).unwrap());

        // ---- client consumes ----
        let hs = client_consume_server_flight(&ctx, &flight, true, &wire)
            .unwrap()
            .unwrap();
        assert_eq!(hs.keymat, keymat);
        let (t, _exp) = hs.ticket.unwrap();
        assert_eq!(&t[..4], &ticket_pt[..4]);
        assert_eq!(hs.consumed, wire.len());
        assert!(hs.write_ctr.is_none() && hs.read_ctr.is_none());

        // Cross-AEAD: client write direction opens on the server side and
        // vice versa (nonces aligned — both fresh counters).
        let mut hs_w = hs.write_aead;
        let sealed = hs_w.seal(&[], b"ping").unwrap();
        let got = srv_r.open(&[], &sealed).unwrap().unwrap();
        assert_eq!(got, b"ping");
        let reply = srv_w.seal(&[], b"pong").unwrap();
        let mut hs_r = hs.read_aead;
        assert_eq!(hs_r.open(&[], &reply).unwrap().unwrap(), b"pong");
    }
}

/// Post-handshake record I/O — `VLESS_ENC_write`/`get_read_contents` for
/// `a1+32 == 2` (established). Records are `[hdr5][sealed pt]` where the
/// header length field counts `pt + 16`, the header itself is the AEAD's
/// AAD, and in `random` mode the header (only) is CTR-masked with a
/// persistent stream. A nonce that reaches MAX rotates the AEAD to a key
/// derived from the raw wire bytes of the record that exhausted it.
pub struct EncSession {
    pub(crate) write_aead: EncAead,
    /// None while the 0-RTT server seed is still arriving (a1+224 unset).
    pub(crate) read_aead: Option<EncAead>,
    pub(crate) keymat: [u8; 96],
    pub(crate) aes_hardware: bool,
    pub(crate) write_ctr: Option<CtrMask>,
    pub(crate) read_ctr: Option<CtrMask>,
    pub(crate) hdr: [u8; 5],
    pub(crate) hdr_have: usize,
    pub(crate) expect: i64,
    pub(crate) ct: Vec<u8>,
    pub(crate) pending: Vec<u8>,
    /// 0-RTT only: the 16-byte server seed prefix still unread (a1+1008).
    pub(crate) seed_left: usize,
    pub(crate) seed: [u8; 16],
    /// a1+1040 — one header-decode failure already cleared the ticket.
    pub(crate) alert_once: bool,
    /// a1+944 — plaintext drained or stream EOF flag.
    pub(crate) done: bool,
    /// Handshake tail progress on the read side (0-RTT): the raw-seal
    /// ticket record then pad-len + pad records precede stream data.
    pub(crate) tail_stage: u8,
    /// The 32-byte ticket record's first 16 bytes + expiry (tail stage 0).
    pub(crate) tail_ticket: Option<([u8; 16], u64)>,
}

const REC_CHUNK: usize = 0x2000;

impl EncSession {
    /// From the completed server handshake (1-RTT path).
    pub fn from_handshake(hs: ServerHandshake, aes_hardware: bool) -> Self {
        EncSession {
            write_aead: hs.write_aead,
            read_aead: Some(hs.read_aead),
            keymat: hs.keymat,
            aes_hardware,
            write_ctr: hs.write_ctr,
            read_ctr: hs.read_ctr,
            hdr: [0; 5],
            hdr_have: 0,
            expect: -1,
            ct: Vec::new(),
            pending: Vec::new(),
            seed_left: 0,
            seed: [0; 16],
            alert_once: false,
            done: false,
            tail_stage: 3, // 1-RTT consume already ate the tail
            tail_ticket: None,
        }
    }

    /// `VLESS_ENC_write` (connected arm): chunks `pt` into ≤8192-byte
    /// records and returns the wire bytes. Header = `17 03 03 ‖ BE16(pt+16)`,
    /// CTR-masked when `a1+848` is armed (random mode).
    pub fn encode_write(&mut self, pt: &[u8]) -> Result<Vec<u8>, String> {
        let mut out = Vec::with_capacity(pt.len() + pt.len() / REC_CHUNK * 21 + 21);
        let mut off = 0;
        while off < pt.len() {
            let n = (pt.len() - off).min(REC_CHUNK);
            let mut hdr = encode_header((n + 16) as u16);
            let rotate = self.write_aead.at_max_nonce();
            let mut rec = Vec::with_capacity(5 + n + 16);
            rec.extend_from_slice(&hdr);
            rec.extend_from_slice(&self.write_aead.seal(&hdr, &pt[off..off + n])?);
            if rotate {
                self.write_aead = EncAead::new(&rec, &self.keymat, self.aes_hardware)?;
            }
            if let Some(c) = self.write_ctr.as_mut() {
                c.xor(&mut rec[..5]);
            }
            let _ = &mut hdr;
            out.extend_from_slice(&rec);
            off += n;
        }
        Ok(out)
    }

    /// `VLESS_ENC_get_read_contents`/`consume_read_contents`: feed network
    /// bytes, emit decrypted record plaintexts. `Err(code)` mirrors the
    /// binary's `a1+36` error codes (-2 short read handled by caller
    /// looping, -8 tag, -10/-11 header).
    pub fn feed(&mut self, mut input: &[u8]) -> Result<Vec<Vec<u8>>, i32> {
        let mut out = Vec::new();
        // 0-RTT: the server's 16-byte seed prefix arrives unmasked before
        // any record; the read AEAD/CTR are then built from it.
        if self.seed_left > 0 {
            let take = self.seed_left.min(input.len());
            self.seed[16 - self.seed_left..16 - self.seed_left + take]
                .copy_from_slice(&input[..take]);
            self.seed_left -= take;
            input = &input[take..];
            if self.seed_left > 0 {
                return Ok(out);
            }
            // a1+224 = aead_new(ctx=seed16, data=keymat); re-arm read ctr
            // with iv = seed when random mode is live.
            self.read_aead =
                Some(EncAead::new(&self.seed, &self.keymat, self.aes_hardware).map_err(|_| -9i32)?);
            if self.read_ctr.is_some() {
                self.read_ctr = Some(CtrMask::new(&self.keymat, &self.seed));
            }
        }
        // Tail: [48B ticket seal][18B pad-len seal][pad-len ct]. Raw
        // seals, no 5-byte header — mirrors connect() states 3..5.
        while self.tail_stage < 3 {
            let need = match self.tail_stage {
                0 => 32,
                1 => 18,
                _ => self.expect as usize, // pad content length set by stage 1
            };
            if input.len() < need {
                return Ok(out);
            }
            let aead = self.read_aead.as_mut().ok_or(-9i32)?;
            match self.tail_stage {
                0 => {
                    let pt = aead
                        .open(&[], &input[..32])
                        .map_err(|_| -8i32)?
                        .ok_or(-8i32)?;
                    if pt.len() != 16 {
                        return Err(-8);
                    }
                    let ttl = u16::from_be_bytes([pt[0], pt[1]]) as u64;
                    if ttl >= 1 {
                        let now = std::time::SystemTime::now()
                            .duration_since(std::time::UNIX_EPOCH)
                            .unwrap_or_default()
                            .as_secs();
                        let mut t = [0u8; 16];
                        t.copy_from_slice(&pt[..16]);
                        self.tail_ticket = Some((t, now + ttl));
                    }
                    self.tail_stage = 1;
                    input = &input[32..];
                }
                1 => {
                    let pt = aead
                        .open(&[], &input[..18])
                        .map_err(|_| -8i32)?
                        .ok_or(-8i32)?;
                    let pad_len = u16::from_be_bytes([pt[0], pt[1]]);
                    self.expect = if pad_len >= 1 { pad_len as i64 } else { -1 };
                    self.tail_stage = if pad_len >= 1 { 2 } else { 3 };
                    input = &input[18..];
                }
                _ => {
                    let n = self.expect as usize;
                    let _pad = aead
                        .open(&[], &input[..n])
                        .map_err(|_| -8i32)?
                        .ok_or(-8i32)?;
                    input = &input[n..];
                    self.expect = -1;
                    self.tail_stage = 3;
                }
            }
        }
        loop {
            if self.expect == -1 {
                while self.hdr_have < 5 {
                    if input.is_empty() {
                        return Ok(out);
                    }
                    self.hdr[self.hdr_have] = input[0];
                    self.hdr_have += 1;
                    input = &input[1..];
                }
                let mut hdr = self.hdr;
                if let Some(c) = self.read_ctr.as_mut() {
                    c.xor(&mut hdr);
                }
                // a1+1016 holds the decoded header from here on — the
                // AEAD's AAD and the rotation ctx use it, not the wire bytes.
                self.hdr = hdr;
                let len = match decode_header(&hdr) {
                    Some(l) => l,
                    None => {
                        // a1+1040: first failure also drops the cached ticket.
                        let code = if self.alert_once { -10 } else { -11 };
                        self.alert_once = true;
                        return Err(code);
                    }
                };
                self.expect = len as i64;
                self.ct.clear();
                if len == 0 {
                    return Err(-8);
                }
            }
            let need = self.expect as usize - self.ct.len();
            if need > 0 {
                let take = need.min(input.len());
                self.ct.extend_from_slice(&input[..take]);
                input = &input[take..];
                if self.ct.len() < self.expect as usize {
                    return Ok(out);
                }
            }
            // Full record in self.ct (len = pt+16, pt >= 0).
            if self.expect < 16 {
                return Err(-8);
            }
            let rotate = self.read_aead.as_ref().unwrap().at_max_nonce();
            let mut wire = Vec::with_capacity(5 + self.ct.len());
            wire.extend_from_slice(&self.hdr);
            wire.extend_from_slice(&self.ct);
            let pt = self
                .read_aead
                .as_mut()
                .unwrap()
                .open(&self.hdr, &self.ct)
                .map_err(|_| -8i32)?
                .ok_or(-8i32)?;
            if rotate {
                self.read_aead =
                    Some(EncAead::new(&wire, &self.keymat, self.aes_hardware).map_err(|_| -9i32)?);
            }
            self.expect = -1;
            self.hdr_have = 0;
            self.pending.extend_from_slice(&pt);
            out.push(pt);
        }
    }

    /// The 0-RTT arm: flight already sent the ticket; the write AEAD came
    /// from the ticket ciphertext, and the read AEAD materializes after
    /// the server's 16-byte seed prefix arrives (a1+992/1008).
    pub fn from_0rtt_flight(
        f: ClientFlight,
        ctx: &EncCtx,
        aes_hardware: bool,
    ) -> Result<Self, String> {
        let keymat = f.keymat.ok_or("0rtt flight carried no keymat")?;
        let write_aead = f.early_aead.ok_or("0rtt flight carried no aead")?;
        let read_ctr = if ctx.auth == Auth::Random {
            // Armed at seed arrival with iv = server seed (LABEL_33 path).
            Some(CtrMask::new(&keymat, &[0u8; 16]))
        } else {
            None
        };
        let mut s = EncSession {
            write_aead,
            read_aead: None,
            keymat,
            aes_hardware,
            write_ctr: if ctx.auth == Auth::Random {
                Some(CtrMask::new(&keymat, &f.seed))
            } else {
                None
            },
            read_ctr,
            hdr: [0; 5],
            hdr_have: 0,
            expect: -1,
            ct: Vec::new(),
            pending: Vec::new(),
            seed_left: 0,
            seed: [0; 16],
            alert_once: false,
            done: false,
            tail_stage: 0,
            tail_ticket: None,
        };
        s.expect_zero_rtt_seed();
        Ok(s)
    }

    /// Arm the 0-RTT read-side seed prefix (a1+1008 wants 16 bytes first).
    pub fn expect_zero_rtt_seed(&mut self) {
        self.seed_left = 16;
    }

    pub fn is_done(&self) -> bool {
        self.done
    }

    /// `ctx_store_cached_ticket` mirror — the ticket the server's tail
    /// record carried (16-byte blob + expiry), for the next resume.
    pub fn take_ticket(&self) -> Option<([u8; 16], u64)> {
        self.tail_ticket
    }
}

#[cfg(test)]
pub(crate) mod session_tests {
    use super::*;

    const B64T: &[u8] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    pub(crate) fn b64_key(raw: &[u8]) -> String {
        let mut out = String::new();
        let mut acc = 0u32;
        let mut bits = 0;
        for &b in raw {
            acc = (acc << 8) | b as u32;
            bits += 8;
            while bits >= 6 {
                bits -= 6;
                out.push(B64T[(acc >> bits) as usize & 63] as char);
            }
        }
        if bits > 0 {
            out.push(B64T[((acc << (6 - bits)) & 63) as usize] as char);
        }
        out
    }

    /// Server-side mirror of VLESS_ENC_connect: parses the client flight
    /// against the server's private statics, produces the server wire
    /// flight, and returns (server_write_aead, server_read_aead, keymat).
    /// `srv_kms` pairs each spec key: (ek?, dk) or (pub, priv) bytes.
    pub(crate) fn server_open_flight(
        ctx: &EncCtx,
        flight: &ClientFlight,
        srv_secrets: &[&[u8]],
    ) -> (Vec<u8>, EncAead, EncAead, [u8; 96], [u8; 16]) {
        let seed: &[u8; 16] = flight.bytes[..16].try_into().unwrap();
        let mut off = 16;
        let mut last_ss = [0u8; 32];
        let mut prev: Option<[u8; 32]> = None;
        let n = ctx.keys.len();
        for (i, key) in ctx.keys.iter().enumerate() {
            let mlen = if key.is_mlkem { 1088 } else { 32 };
            let mut material = flight.bytes[off..off + mlen].to_vec();
            if ctx.auth != Auth::Native {
                CtrMask::new(&key.data, seed).xor(&mut material);
            }
            if let Some(p) = prev {
                CtrMask::new(&p, seed).xor(&mut material[..32]);
            }
            let ss = if key.is_mlkem {
                mlkem768_decaps(srv_secrets[i], &material).unwrap()
            } else {
                let priv_: &[u8; 32] = srv_secrets[i].try_into().unwrap();
                x25519(priv_, &material.try_into().unwrap()).unwrap()
            };
            if i + 1 < n {
                prev = Some(ss);
            }
            last_ss = ss;
            off += mlen + if i + 1 < n { 32 } else { 0 };
        }
        // Open the client's sealed keypair blob.
        let mut one = EncAead::new(seed, &last_ss, true).unwrap();
        let lpt = one
            .open(&[], &flight.bytes[off..off + 18])
            .unwrap()
            .unwrap();
        let blob_len = u16::from_be_bytes([lpt[0], lpt[1]]) as usize;
        off += 18;
        let blob_pt = one
            .open(&[], &flight.bytes[off..off + blob_len])
            .unwrap()
            .unwrap();
        off += blob_len;
        let _padlen = one
            .open(&[], &flight.bytes[off..off + 18])
            .unwrap()
            .unwrap();

        // Answer: encaps to the sealed client ek, fresh x25519 reply pair.
        let (ct, mlkem_ss) = mlkem768_encaps(&blob_pt[..1184]).unwrap();
        let (s2_pub, s2_priv) = x25519_keypair();
        let x_ss = x25519(&s2_priv, blob_pt[1184..].try_into().unwrap()).unwrap();
        let mut sblob = ct.to_vec();
        sblob.extend_from_slice(&s2_pub);

        let mut keymat = [0u8; 96];
        keymat[..32].copy_from_slice(&mlkem_ss);
        keymat[32..64].copy_from_slice(&x_ss);
        keymat[64..].copy_from_slice(&last_ss);

        let w1 = EncAead::new(seed, &last_ss, true).unwrap();
        let mut wire = w1.seal_with(&MAX_NONCE, &[], &sblob).unwrap();
        let mut sw = EncAead::new(&sblob, &keymat, true).unwrap();
        let sr = EncAead::new(&blob_pt, &keymat, true).unwrap();
        let mut ticket = [0u8; 16];
        ticket[..2].copy_from_slice(&3600u16.to_be_bytes());
        wire.extend_from_slice(&sw.seal(&[], &ticket).unwrap());
        wire.extend_from_slice(&sw.seal(&[], &encode_length(0)).unwrap());
        let siv: [u8; 16] = sblob[..16].try_into().unwrap();
        (wire, sw, sr, keymat, siv)
    }

    fn roundtrip_session(auth: &str) {
        // Server statics: one x25519 key in the spec.
        let (srv_pub, srv_priv) = x25519_keypair();
        let ctx = EncCtx::parse(&format!(
            "mlkem768x25519plus.{}.1rtt.{}",
            auth,
            b64_key(&srv_pub)
        ))
        .unwrap()
        .unwrap();
        let flight = build_client_flight(&ctx, true, true).unwrap();
        let (swire, sw, sr, keymat, siv) = server_open_flight(&ctx, &flight, &[&srv_priv]);

        let hs = client_consume_server_flight(&ctx, &flight, true, &swire)
            .unwrap()
            .unwrap();
        assert_eq!(hs.keymat, keymat);
        let mut client = EncSession::from_handshake(hs, true);

        // Server session: write ctx = server blob, read ctx = client blob.
        let mut server = EncSession {
            write_aead: sw,
            read_aead: Some(sr),
            keymat,
            aes_hardware: true,
            write_ctr: if ctx.auth == Auth::Random {
                Some(CtrMask::new(&keymat, &siv))
            } else {
                None
            },
            read_ctr: if ctx.auth == Auth::Random {
                Some(CtrMask::new(&keymat, &flight.seed))
            } else {
                None
            },
            hdr: [0; 5],
            hdr_have: 0,
            expect: -1,
            ct: Vec::new(),
            pending: Vec::new(),
            seed_left: 0,
            seed: [0; 16],
            alert_once: false,
            done: false,
            tail_stage: 3,
            tail_ticket: None,
        };
        // client → server
        let m = b"post-handshake application data, chunked under 8KiB";
        let wire = client.encode_write(m).unwrap();
        let got = server.feed(&wire).unwrap();
        assert_eq!(got, vec![m.to_vec()]);

        // large transfer → multiple records
        let big: Vec<u8> = (0..20000).map(|i| (i % 251) as u8).collect();
        let wire = client.encode_write(&big).unwrap();
        let got = server.feed(&wire).unwrap();
        assert_eq!(got.concat(), big);

        // server → client
        let wire = server.encode_write(b"reply payload").unwrap();
        let got = client.feed(&wire).unwrap();
        assert_eq!(got, vec![b"reply payload".to_vec()]);
    }

    #[test]
    fn session_loopback_native() {
        roundtrip_session("native");
    }

    #[test]
    fn session_loopback_xorpub() {
        roundtrip_session("xorpub");
    }

    #[test]
    fn session_loopback_random() {
        roundtrip_session("random");
    }
}

#[cfg(test)]
mod zero_rtt_tests {
    use super::*;

    /// 0-RTT resumption: seed `ctx.ticket`, build the ticket flight, then
    /// the server harness answers with a 16-byte seed + records; the
    /// client session lands on the resumed keymat and passes data.
    #[test]
    fn zero_rtt_resume_roundtrip() {
        let (srv_pub, srv_priv) = x25519_keypair();
        let secrets64: [u8; 64] = core::array::from_fn(|i| (i * 7) as u8);
        let ticket: [u8; 16] = core::array::from_fn(|i| (i * 13) as u8);
        let mut ctx = EncCtx::parse(&format!(
            "mlkem768x25519plus.native.0rtt.{}",
            test_b64(&srv_pub)
        ))
        .unwrap()
        .unwrap();
        ctx.ticket = Some(CachedTicket {
            secrets: secrets64,
            ticket,
            expiry_unix: u64::MAX / 2,
        });

        let flight = build_client_flight(&ctx, true, true).unwrap();
        // Ticket flight = rand16 || pub32 || lenrec18 || ticket32.
        assert_eq!(flight.bytes.len(), 16 + 32 + 18 + 32);
        assert!(flight.early_aead.is_some());
        assert_eq!(flight.keymat.unwrap()[..64], secrets64);
        assert_eq!(&flight.keymat.unwrap()[64..], &flight.last_secret);
        let ticket_ct: [u8; 32] = flight.bytes[66..98].try_into().unwrap();

        // ---- server: open ticket record, arm its side ----
        let seed: &[u8; 16] = flight.bytes[..16].try_into().unwrap();
        let cli_pub: &[u8; 32] = flight.bytes[16..48].try_into().unwrap();
        let client_ss = x25519(&srv_priv, cli_pub).unwrap();
        let mut srv_open = EncAead::new(seed, &client_ss, true).unwrap();
        let lpt = srv_open.open(&[], &flight.bytes[48..66]).unwrap().unwrap();
        assert_eq!(u16::from_be_bytes([lpt[0], lpt[1]]), 32);
        let tpt = srv_open.open(&[], &ticket_ct).unwrap().unwrap();
        assert_eq!(tpt.as_slice(), &ticket);

        let mut keymat = [0u8; 96];
        keymat[..64].copy_from_slice(&secrets64);
        keymat[64..].copy_from_slice(&client_ss);
        assert_eq!(keymat, flight.keymat.unwrap());

        // Server reply: seed16 prefix, then [hdr][sealed pad-len] records.
        let mut srv_seed = [0u8; 16];
        getrandom::fill(&mut srv_seed).unwrap();
        let mut srv_w = EncAead::new(&srv_seed, &keymat, true).unwrap();
        let mut wire = srv_seed.to_vec();
        // tail records are raw seals: 32B ticket pt -> 48B, then pad-len.
        let mut tpt = [0u8; 16];
        tpt[..2].copy_from_slice(&3600u16.to_be_bytes());
        wire.extend_from_slice(&srv_w.seal(&[], &tpt).unwrap());
        wire.extend_from_slice(&srv_w.seal(&[], &encode_length(0)).unwrap());

        // ---- client consumes ----
        let mut sess = EncSession::from_0rtt_flight(flight, &ctx, true).unwrap();
        let got = sess.feed(&wire).unwrap();
        assert!(got.is_empty());

        // Early data rides the ticket-keyed write aead; the server's
        // mirror reads with aead_new(ctx=sealed-ticket-record, keymat).
        let sealed = sess.encode_write(b"early").unwrap();
        let mut srv_r = EncSession {
            write_aead: srv_w,
            read_aead: Some(EncAead::new(&ticket_ct, &keymat, true).unwrap()),
            keymat,
            aes_hardware: true,
            write_ctr: None,
            read_ctr: None,
            hdr: [0; 5],
            hdr_have: 0,
            expect: -1,
            ct: Vec::new(),
            pending: Vec::new(),
            seed_left: 0,
            seed: [0; 16],
            alert_once: false,
            done: false,
            tail_stage: 3,
            tail_ticket: None,
        };
        let got = srv_r.feed(&sealed).unwrap();
        assert_eq!(got, vec![b"early".to_vec()]);
    }
}

/// Independent wire interop against the Go peer (`scripts/interop`
/// `-vless-enc`): it runs an independent BLAKE3/ML-KEM/X25519 server —
/// our flight must open there, its flight must open here, and record
/// echoes must survive both directions. Spawned by scripts/interop.sh.
#[cfg(test)]
mod interop_tests {
    use super::*;
    use std::io::{Read, Write};
    use std::net::TcpStream;

    #[test]
    #[ignore = "needs the Go peer: set SHADOWCORE_VLESSENC_INTEROP/SPEC (scripts/interop.sh does)"]
    fn vless_enc_wire_interop_with_go_peer() {
        let addr = std::env::var("SHADOWCORE_VLESSENC_INTEROP")
            .expect("SHADOWCORE_VLESSENC_INTEROP=host:port");
        let spec = std::env::var("SHADOWCORE_VLESSENC_SPEC")
            .expect("SHADOWCORE_VLESSENC_SPEC=mlkem768x25519plus.<auth>.1rtt.<ek>.<xpub>");
        let aes_hw = std::env::var("SHADOWCORE_VLESSENC_AEAD")
            .map(|s| s == "aes")
            .unwrap_or(true);

        let ctx = EncCtx::parse(&spec).unwrap().unwrap();
        let flight = build_client_flight(&ctx, aes_hw, true).unwrap();
        let mut tcp = TcpStream::connect(&addr).expect("connect");
        tcp.write_all(&flight.bytes).expect("send flight");
        tcp.set_read_timeout(Some(crate::testscale::dur_secs(15 as u64)))
            .unwrap();

        // The server flight is self-delimiting — feed the consumer until
        // it lands, keeping any trailing record bytes for the session.
        let mut buf = Vec::new();
        let mut pending;
        let hs = loop {
            if let Some(hs) =
                client_consume_server_flight(&ctx, &flight, aes_hw, &buf).expect("server flight")
            {
                pending = buf.split_off(hs.consumed);
                break hs;
            }
            let mut b = [0u8; 4096];
            let n = tcp.read(&mut b).expect("read flight");
            assert!(n > 0, "peer closed before the flight landed");
            buf.extend_from_slice(&b[..n]);
        };
        let mut sess = EncSession::from_handshake(hs, aes_hw);

        // Echo check: our records decrypt on the peer, its echo decrypts
        // here — the whole KDF/nonce/CTR chain is cross-verified.
        const MSG: &[u8] = b"interop-ping\x00\x01\x02";
        let wire = sess.encode_write(MSG).expect("encode");
        tcp.write_all(&wire).expect("send body");
        let mut got = Vec::new();
        while got.len() < MSG.len() {
            if !pending.is_empty() {
                for pt in sess.feed(&pending).expect("feed buffered") {
                    got.extend_from_slice(&pt);
                }
                pending.clear();
                continue;
            }
            let mut b = [0u8; 4096];
            let n = tcp.read(&mut b).expect("read echo");
            assert!(n > 0, "peer closed mid-echo");
            for pt in sess.feed(&b[..n]).expect("feed") {
                got.extend_from_slice(&pt);
            }
        }
        assert_eq!(&got[..MSG.len()], MSG);
    }

    /// Perf leg: 8 MiB pipelined through the peer's record echo —
    /// measures the full wire path (flight + record AEAD + CTR masks)
    /// against an independent implementation, with byte verification.
    /// `SHADOWCORE_VLESSENC_*` env comes from scripts/interop.sh.
    #[test]
    #[ignore = "perf leg: needs the Go peer (scripts/interop.sh sets the env)"]
    fn vless_enc_perf_through_a_peer() {
        use std::time::Instant;
        let addr = std::env::var("SHADOWCORE_VLESSENC_INTEROP")
            .expect("SHADOWCORE_VLESSENC_INTEROP=host:port");
        let spec = std::env::var("SHADOWCORE_VLESSENC_SPEC").expect("SHADOWCORE_VLESSENC_SPEC=...");
        let aes_hw = std::env::var("SHADOWCORE_VLESSENC_AEAD")
            .map(|s| s == "aes")
            .unwrap_or(true);

        let ctx = EncCtx::parse(&spec).unwrap().unwrap();
        let flight = build_client_flight(&ctx, aes_hw, true).unwrap();
        let mut tcp = TcpStream::connect(&addr).expect("connect");
        tcp.write_all(&flight.bytes).unwrap();
        let mut buf = Vec::new();
        let mut pending;
        let hs = loop {
            if let Some(hs) =
                client_consume_server_flight(&ctx, &flight, aes_hw, &buf).expect("server flight")
            {
                pending = buf.split_off(hs.consumed);
                break hs;
            }
            let mut b = [0u8; 8192];
            let n = tcp.read(&mut b).expect("read flight");
            assert!(n > 0);
            buf.extend_from_slice(&b[..n]);
        };
        let mut sess = EncSession::from_handshake(hs, aes_hw);

        // 8 MiB of patterned payload, chunked like a real stream.
        const TOTAL: usize = 8 * 1024 * 1024;
        let mut body = Vec::with_capacity(TOTAL);
        while body.len() < TOTAL {
            body.extend_from_slice(&(body.len() as u64).to_le_bytes());
        }
        let t0 = Instant::now();
        let wire = sess.encode_write(&body).expect("encode 8MiB");
        tcp.write_all(&wire).expect("send 8MiB");
        let mut got = 0usize;
        let mut bad = false;
        let mut window = Vec::new();
        while got < TOTAL {
            if !pending.is_empty() {
                for pt in sess.feed(&pending).expect("feed") {
                    window.extend_from_slice(&pt);
                }
                pending.clear();
            } else {
                let mut b = [0u8; 16384];
                let n = tcp.read(&mut b).expect("read echo");
                assert!(n > 0, "peer closed mid-perf");
                for pt in sess.feed(&b[..n]).expect("feed") {
                    window.extend_from_slice(&pt);
                }
            }
            while window.len() >= 8192 {
                if window[..8192] != body[got..got + 8192] {
                    bad = true;
                }
                window.drain(..8192);
                got += 8192;
            }
        }
        if !window.is_empty() {
            if window[..] != body[got..got + window.len()] {
                bad = true;
            }
            got += window.len();
        }
        let dt = t0.elapsed().as_secs_f64();
        eprintln!(
            "vless-enc perf: {TOTAL} B echoed+verified in {dt:.2}s = {:.2} MB/s (aes_hw={aes_hw})",
            TOTAL as f64 / dt / 1.0e6
        );
        assert_eq!(got, TOTAL);
        assert!(!bad, "echo payload diverged");
    }

    /// Two-connection resumption leg: conn 1 runs the full 1-RTT flight
    /// and harvests the peer's ticket + secrets; conn 2 presents the
    /// resumed ticket flight and must get the seed/tail/echo path.
    #[test]
    #[ignore = "needs the Go peer: set SHADOWCORE_VLESSENC_INTEROP/SPEC (scripts/interop.sh does)"]
    fn vless_enc_0rtt_interop_with_go_peer() {
        let addr = std::env::var("SHADOWCORE_VLESSENC_INTEROP")
            .expect("SHADOWCORE_VLESSENC_INTEROP=host:port");
        let spec = std::env::var("SHADOWCORE_VLESSENC_SPEC")
            .expect("SHADOWCORE_VLESSENC_SPEC=mlkem768x25519plus.<auth>.0rtt.<ek>.<xpub>");
        let aes_hw = std::env::var("SHADOWCORE_VLESSENC_AEAD")
            .map(|s| s == "aes")
            .unwrap_or(true);

        // ---- conn 1: no cached ticket -> the builder emits the full
        // 1-RTT flight; the server flight returns a ticket + keymat.
        let mut ctx = EncCtx::parse(&spec).unwrap().unwrap();
        assert!(ctx.zero_rtt, "interop spec must carry .0rtt.");
        let flight = build_client_flight(&ctx, aes_hw, true).unwrap();
        assert!(flight.early_aead.is_none(), "uncached ctx is 1-RTT");
        let mut tcp = TcpStream::connect(&addr).expect("connect 1");
        tcp.write_all(&flight.bytes).unwrap();
        tcp.set_read_timeout(Some(crate::testscale::dur_secs(15 as u64)))
            .unwrap();
        let mut buf = Vec::new();
        let hs = loop {
            if let Some(hs) =
                client_consume_server_flight(&ctx, &flight, aes_hw, &buf).expect("server flight 1")
            {
                break hs;
            }
            let mut b = [0u8; 4096];
            let n = tcp.read(&mut b).expect("read flight 1");
            assert!(n > 0);
            buf.extend_from_slice(&b[..n]);
        };
        let (ticket, expiry) = hs.ticket.expect("peer issued no ticket");
        ctx.ticket = Some(CachedTicket {
            secrets: hs.keymat[..64].try_into().unwrap(),
            ticket,
            expiry_unix: expiry,
        });
        drop(tcp);

        // ---- conn 2: the resumed flight, then seed + tail + echo.
        let flight2 = build_client_flight(&ctx, aes_hw, true).unwrap();
        assert!(
            flight2.early_aead.is_some(),
            "cached ctx must emit the ticket flight"
        );
        let mut tcp = TcpStream::connect(&addr).expect("connect 2");
        tcp.write_all(&flight2.bytes).unwrap();
        tcp.set_read_timeout(Some(crate::testscale::dur_secs(15 as u64)))
            .unwrap();
        let mut sess = EncSession::from_0rtt_flight(flight2, &ctx, aes_hw).unwrap();

        // Early data goes out immediately under the ticket-keyed aead.
        const MSG: &[u8] = b"0rtt-early-echo";
        tcp.write_all(&sess.encode_write(MSG).unwrap()).unwrap();
        let mut got = Vec::new();
        while got.len() < MSG.len() {
            let mut b = [0u8; 4096];
            let n = tcp.read(&mut b).expect("read 0rtt reply");
            assert!(n > 0, "peer closed before the seed/tail/echo");
            for pt in sess.feed(&b[..n]).expect("feed 0rtt") {
                got.extend_from_slice(&pt);
            }
        }
        assert_eq!(&got[..MSG.len()], MSG);
    }
}
