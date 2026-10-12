//! F7 dispatch + U1 ciphers.
//!
//! §2.8: the author does not pick a cipher by name at the call site. A method
//! carries a small integer id and a single switch turns it into a concrete
//! implementation, with the nonce advanced after every operation. That shape
//! keeps the hot path branch-predictable and makes adding a cipher a one-row
//! change instead of a core edit.
//!
//! The primitives are RustCrypto's (the author links libsodium for the same
//! algorithms); the dispatch, the nonce machinery and the Shadowsocks framing
//! on top are ours.

/// Method ids, as observed in the binary's dispatch table.
///
/// The ids are the `+112` method byte `sub_10010EA00` switches on; they equal
/// the `off_1007E7A60` name-table indices. Ids 21/22/36 are the
/// `2022-blake3-*` names the ctor (`sub_10017AC88`) remaps onto their base
/// methods; the rows exist so `by_name` resolves the alias.
pub mod method {
    /// `none`: the identity transform.
    pub const NONE: u8 = 0x00;
    /// `aes-256-gcm` — id 18 (class 2 in the binary: EVP, not sodium).
    pub const AES_256_GCM: u8 = 0x12;
    /// `aes-192-gcm` — id 19.
    pub const AES_192_GCM: u8 = 0x13;
    /// `aes-128-gcm` — id 20.
    pub const AES_128_GCM: u8 = 0x14;
    /// `2022-blake3-aes-128-gcm` — id 21, remapped to `aes-128-gcm`.
    pub const BLAKE3_AES_128_GCM: u8 = 0x15;
    /// `2022-blake3-aes-256-gcm` — id 22, remapped to `aes-256-gcm`.
    pub const BLAKE3_AES_256_GCM: u8 = 0x16;
    /// `chacha20-ietf-poly1305` — id 35 (`case '#'` → `sub_100004484`,
    /// libsodium `crypto_aead_chacha20poly1305_ietf_encrypt`).
    pub const CHACHA20_IETF_POLY1305: u8 = 0x23;
    /// `2022-blake3-chacha20-poly1305` — id 36, remapped to
    /// `chacha20-ietf-poly1305`.
    pub const BLAKE3_CHACHA20_POLY1305: u8 = 0x24;
    /// `chacha20-poly1305` — id 37 (`case '%'` → `sub_100004288`,
    /// libsodium's original 8-byte-nonce variant).
    pub const CHACHA20_POLY1305: u8 = 0x25;
    /// `xchacha20-ietf-poly1305` — id 38 (`case '&'` → `sub_1000049B8`,
    /// `crypto_core_hchacha20` + the IETF variant).
    pub const XCHACHA20_IETF_POLY1305: u8 = 0x26;
    /// `sodium-aes-256-gcm` — id 39 (`crypto_aead_aes256gcm_encrypt`).
    pub const SODIUM_AES_256_GCM: u8 = 0x27;
    /// `aegis-128l` — id 40 (`_aegis128l_soft_implementation`).
    pub const AEGIS_128L: u8 = 0x28;
    /// `aegis-256` — id 41 (`_aegis256_soft_implementation`).
    pub const AEGIS_256: u8 = 0x29;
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
    /// `deoxys-ii-256-128`.
    pub const DEOXYS_II_256: u8 = 0x2F;
}

/// An authenticated cipher, one direction.
///
/// `seal`/`open` are the Shadowsocks hot path and use no associated data,
/// which is what the writer does (`NULL, 0` for the AAD arguments); the
/// `_aad` forms exist so that path is the same code the known-answer vectors
/// exercise rather than a second, untested one.
pub trait Aead: Send + Sync {
    /// Key length this algorithm requires.
    fn key_len(&self) -> usize;
    /// Bytes of nonce (IV) consumed per message.
    fn nonce_len(&self) -> usize;
    /// Authentication tag length appended to the ciphertext.
    fn tag_len(&self) -> usize;

    /// Encrypt, authenticating `aad`; the tag is appended to the ciphertext.
    fn seal_aad(&self, nonce: &[u8], aad: &[u8], plaintext: &[u8]) -> Result<Vec<u8>, String>;
    /// Verify and decrypt. `None` means the tag did not match.
    fn open_aad(
        &self,
        nonce: &[u8],
        aad: &[u8],
        ciphertext: &[u8],
    ) -> Result<Option<Vec<u8>>, String>;

    fn seal(&self, nonce: &[u8], plaintext: &[u8]) -> Result<Vec<u8>, String> {
        self.seal_aad(nonce, b"", plaintext)
    }

    fn open(&self, nonce: &[u8], ciphertext: &[u8]) -> Result<Option<Vec<u8>>, String> {
        self.open_aad(nonce, b"", ciphertext)
    }

    /// Encrypt `buf` in place, writing the tag to `tag`. The allocating default
    /// keeps the test ciphers simple.
    fn seal_detached(
        &self,
        nonce: &[u8],
        aad: &[u8],
        buf: &mut [u8],
        tag: &mut [u8],
    ) -> Result<(), String> {
        let out = self.seal_aad(nonce, aad, buf)?;
        let split = out.len() - tag.len();
        buf.copy_from_slice(&out[..split]);
        tag.copy_from_slice(&out[split..]);
        Ok(())
    }

    /// Decrypt `buf` in place using `tag`. `false` means the tag did not match.
    ///
    /// The record path calls this per record; an implementation that avoids the
    /// allocating `open_aad` keeps the steady state free of allocation, which
    /// is what the author's in-place cipher call does.
    fn open_detached(
        &self,
        nonce: &[u8],
        aad: &[u8],
        buf: &mut [u8],
        tag: &[u8],
    ) -> Result<bool, String> {
        let mut joined = Vec::with_capacity(buf.len() + tag.len());
        joined.extend_from_slice(buf);
        joined.extend_from_slice(tag);
        match self.open_aad(nonce, aad, &joined)? {
            Some(plain) => {
                buf.copy_from_slice(&plain);
                Ok(true)
            }
            None => Ok(false),
        }
    }

    /// Decrypt `buf` = ciphertext||tag in place, returning the plaintext length.
    /// `None` means the tag did not match.
    ///
    /// This is the shape a record already sits in on the wire, so an engine that
    /// verifies without first prying the tag off avoids a copy per record; the
    /// default splits them and goes through `open_detached`.
    fn open_in_place(
        &self,
        nonce: &[u8],
        aad: &[u8],
        buf: &mut [u8],
    ) -> Result<Option<usize>, String> {
        let tag_len = self.tag_len();
        if buf.len() < tag_len {
            return Err("buffer is shorter than its tag".into());
        }
        let body = buf.len() - tag_len;
        let (b, t) = buf.split_at_mut(body);
        match self.open_detached(nonce, aad, b, t)? {
            true => Ok(Some(body)),
            false => Ok(None),
        }
    }
}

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
    fn seal_aad(&self, _nonce: &[u8], _aad: &[u8], plaintext: &[u8]) -> Result<Vec<u8>, String> {
        Ok(plaintext.to_vec())
    }
    fn open_aad(
        &self,
        _nonce: &[u8],
        _aad: &[u8],
        ciphertext: &[u8],
    ) -> Result<Option<Vec<u8>>, String> {
        Ok(Some(ciphertext.to_vec()))
    }
}

/// The real AEADs, over RustCrypto primitives.
///
/// Kept as the second, independent implementation: the bench below compares it
/// against the engine that actually ships, and agreement between two unrelated
/// libraries is a stronger statement than either one passing its own tests.
#[cfg(test)]
mod rustcrypto {
    use super::Aead;
    // `aead` is re-exported by these crates, so it is not a direct dependency.
    // `AeadInPlace` is deprecated in aead 0.6 in favour of `AeadInOut`, but it
    // is the one whose detached calls work on a plain slice, which is what keeps
    // the record path allocation free.
    #[allow(deprecated)]
    use aes_gcm::aead::{
        Aead as _, AeadCore, AeadInPlace, Key, KeyInit, KeySizeUser, Nonce, Payload, Tag,
    };
    use aes_gcm::{Aes128Gcm, Aes256Gcm};
    use chacha20poly1305::ChaCha20Poly1305;

    macro_rules! aead_impl {
        ($name:ident, $cipher:ty) => {
            pub struct $name {
                inner: $cipher,
            }

            impl $name {
                pub fn new(key: &[u8]) -> Result<Box<dyn Aead>, String> {
                    let inner = <$cipher>::new_from_slice(key)
                        .map_err(|_| format!("needs a {}-byte key", key_len::<$cipher>()))?;
                    Ok(Box::new($name { inner }))
                }
            }

            impl Aead for $name {
                fn key_len(&self) -> usize {
                    key_len::<$cipher>()
                }
                fn nonce_len(&self) -> usize {
                    nonce_len::<$cipher>()
                }
                fn tag_len(&self) -> usize {
                    tag_len::<$cipher>()
                }

                fn seal_aad(
                    &self,
                    nonce: &[u8],
                    aad: &[u8],
                    plaintext: &[u8],
                ) -> Result<Vec<u8>, String> {
                    // The turbofish picks the borrowing conversion; without
                    // it inference chooses the by-value one and copies.
                    let n = <&Nonce<$cipher>>::try_from(nonce)
                        .map_err(|_| format!("needs a {}-byte nonce", nonce_len::<$cipher>()))?;
                    self.inner
                        .encrypt(
                            n,
                            Payload {
                                msg: plaintext,
                                aad,
                            },
                        )
                        .map_err(|e| e.to_string())
                }

                /// Encrypt `buf` in place, writing the tag to `tag`: the write
                /// path's counterpart to `open_detached`, and the reason a
                /// stream of records costs no allocation.
                #[allow(deprecated)]
                fn seal_detached(
                    &self,
                    nonce: &[u8],
                    aad: &[u8],
                    buf: &mut [u8],
                    tag: &mut [u8],
                ) -> Result<(), String> {
                    let n = <&Nonce<$cipher>>::try_from(nonce)
                        .map_err(|_| format!("needs a {}-byte nonce", nonce_len::<$cipher>()))?;
                    let out = self
                        .inner
                        .encrypt_in_place_detached(n, aad, buf)
                        .map_err(|e| e.to_string())?;
                    if tag.len() != out.len() {
                        return Err(format!(
                            "tag buffer is {} bytes, expected {}",
                            tag.len(),
                            out.len()
                        ));
                    }
                    tag.copy_from_slice(&out);
                    Ok(())
                }

                fn open_aad(
                    &self,
                    nonce: &[u8],
                    aad: &[u8],
                    ciphertext: &[u8],
                ) -> Result<Option<Vec<u8>>, String> {
                    if ciphertext.len() < self.tag_len() {
                        return Err("ciphertext is shorter than its tag".into());
                    }
                    // The turbofish picks the borrowing conversion; without
                    // it inference chooses the by-value one and copies.
                    let n = <&Nonce<$cipher>>::try_from(nonce)
                        .map_err(|_| format!("needs a {}-byte nonce", nonce_len::<$cipher>()))?;
                    match self.inner.decrypt(
                        n,
                        Payload {
                            msg: ciphertext,
                            aad,
                        },
                    ) {
                        Ok(plain) => Ok(Some(plain)),
                        // A tag mismatch is a normal outcome on a hostile or
                        // damaged link, not an internal error.
                        Err(_) => Ok(None),
                    }
                }

                /// The in-place call the record path uses: no second buffer,
                /// which is what keeps a stream of records allocation free.
                ///
                /// `decrypt_in_place_detached` is deprecated in aead 0.6 in
                /// favour of an `InOutBuf` API, but it is the one that works on
                /// a plain slice.
                #[allow(deprecated)]
                fn open_detached(
                    &self,
                    nonce: &[u8],
                    aad: &[u8],
                    buf: &mut [u8],
                    tag: &[u8],
                ) -> Result<bool, String> {
                    let n = <&Nonce<$cipher>>::try_from(nonce)
                        .map_err(|_| format!("needs a {}-byte nonce", nonce_len::<$cipher>()))?;
                    let t = <&Tag<$cipher>>::try_from(tag).map_err(|_| {
                        format!(
                            "tag is {} bytes, expected {}",
                            tag.len(),
                            tag_len::<$cipher>()
                        )
                    })?;
                    match self.inner.decrypt_in_place_detached(n, aad, buf, t) {
                        Ok(()) => Ok(true),
                        Err(_) => Ok(false),
                    }
                }
            }
        };
    }

    aead_impl!(Aes128GcmCipher, Aes128Gcm);
    aead_impl!(Aes256GcmCipher, Aes256Gcm);
    aead_impl!(ChaCha20Cipher, ChaCha20Poly1305);

    fn key_len<C: KeySizeUser>() -> usize {
        core::mem::size_of::<Key<C>>()
    }
    fn nonce_len<C: AeadCore>() -> usize {
        core::mem::size_of::<Nonce<C>>()
    }
    fn tag_len<C: AeadCore>() -> usize {
        core::mem::size_of::<Tag<C>>()
    }
}

/// The engine the shipped ciphers use: `ring`.
///
/// Fidelity, not taste. The author's engine links libsodium's armcrypto paths,
/// so the same-cipher comparison in the benchmark is only fair if our side runs
/// the hardware instructions too. Measured on this machine, ring's AES-256-GCM
/// and ChaCha20-Poly1305 are about 1.8x the pure-Rust implementations the
/// dispatch table first pointed at - see `bench_aead_throughput_against_ring`,
/// which is the evidence for that claim and how to re-check it.
mod ring_aead {
    use super::Aead;
    use ::ring::aead::{
        Aad, Algorithm, LessSafeKey, Nonce, UnboundKey, AES_128_GCM, AES_256_GCM, CHACHA20_POLY1305,
    };

    /// The nonce length every AEAD here uses (both families are 96-bit).
    const NONCE_LEN: usize = 12;

    pub struct RingCipher {
        key: LessSafeKey,
        name: &'static str,
        key_len: usize,
    }

    impl RingCipher {
        fn new(alg: &'static Algorithm, name: &'static str, key: &[u8]) -> Result<Self, String> {
            let key_len = alg.key_len();
            if key.len() != key_len {
                return Err(format!(
                    "{name} needs a {key_len}-byte key, got {}",
                    key.len()
                ));
            }
            let unbound =
                UnboundKey::new(alg, key).map_err(|_| format!("{name} rejected the key"))?;
            Ok(RingCipher {
                key: LessSafeKey::new(unbound),
                name,
                key_len,
            })
        }

        fn nonce(&self, n: &[u8]) -> Result<Nonce, String> {
            Nonce::try_assume_unique_for_key(n).map_err(|_| {
                format!(
                    "{} needs a {NONCE_LEN}-byte nonce, got {}",
                    self.name,
                    n.len()
                )
            })
        }
    }

    impl Aead for RingCipher {
        fn key_len(&self) -> usize {
            self.key_len
        }
        fn nonce_len(&self) -> usize {
            NONCE_LEN
        }
        fn tag_len(&self) -> usize {
            self.key.algorithm().tag_len()
        }

        fn seal_aad(&self, nonce: &[u8], aad: &[u8], plaintext: &[u8]) -> Result<Vec<u8>, String> {
            let mut out = plaintext.to_vec();
            let tag = self
                .key
                .seal_in_place_separate_tag(self.nonce(nonce)?, Aad::from(aad), &mut out)
                .map_err(|_| format!("{} seal failed", self.name))?;
            out.extend_from_slice(tag.as_ref());
            Ok(out)
        }

        fn open_aad(
            &self,
            nonce: &[u8],
            aad: &[u8],
            ciphertext: &[u8],
        ) -> Result<Option<Vec<u8>>, String> {
            let mut buf = ciphertext.to_vec();
            match self
                .key
                .open_in_place(self.nonce(nonce)?, Aad::from(aad), &mut buf)
            {
                Ok(plain) => {
                    // Read the length before the buffer is borrowed again.
                    let n = plain.len();
                    buf.truncate(n);
                    Ok(Some(buf))
                }
                // A tag mismatch is a normal outcome on a hostile link.
                Err(_) => Ok(None),
            }
        }

        fn seal_detached(
            &self,
            nonce: &[u8],
            aad: &[u8],
            buf: &mut [u8],
            tag: &mut [u8],
        ) -> Result<(), String> {
            let produced = self
                .key
                .seal_in_place_separate_tag(self.nonce(nonce)?, Aad::from(aad), buf)
                .map_err(|_| format!("{} seal failed", self.name))?;
            let produced = produced.as_ref();
            if produced.len() != tag.len() {
                return Err(format!(
                    "{} produced a {}-byte tag, the caller reserved {}",
                    self.name,
                    produced.len(),
                    tag.len()
                ));
            }
            tag.copy_from_slice(produced);
            Ok(())
        }

        fn open_in_place(
            &self,
            nonce: &[u8],
            aad: &[u8],
            buf: &mut [u8],
        ) -> Result<Option<usize>, String> {
            match self
                .key
                .open_in_place(self.nonce(nonce)?, Aad::from(aad), buf)
            {
                Ok(plain) => Ok(Some(plain.len())),
                Err(_) => Ok(None),
            }
        }
    }

    pub fn aes128gcm_new(key: &[u8]) -> Result<Box<dyn Aead>, String> {
        Ok(Box::new(RingCipher::new(&AES_128_GCM, "aes-128-gcm", key)?))
    }
    pub fn aes256gcm_new(key: &[u8]) -> Result<Box<dyn Aead>, String> {
        Ok(Box::new(RingCipher::new(&AES_256_GCM, "aes-256-gcm", key)?))
    }
    pub fn chacha20_new(key: &[u8]) -> Result<Box<dyn Aead>, String> {
        Ok(Box::new(RingCipher::new(
            &CHACHA20_POLY1305,
            "chacha20-ietf-poly1305",
            key,
        )?))
    }
}

/// RustCrypto-backed rows for the methods `ring` does not carry:
/// `aes-192-gcm` (no 192-bit alias in ring) and `xchacha20-ietf-poly1305`
/// (a 24-byte nonce ring has no shape for). Same `aead`-crate surface the
/// test oracle uses, so the two implementations cannot drift in behaviour
/// the KATs would not catch.
///
/// `AeadInPlace` is deprecated in aead 0.6 in favour of `AeadInOut`, but it
/// is the one whose detached calls work on a plain slice, which is what
/// keeps the record path free of a second buffer.
#[allow(deprecated)]
mod rc {
    use super::Aead;
    use aes_gcm::aead::{AeadCore, AeadInPlace, Key, KeyInit, KeySizeUser, Nonce, Payload, Tag};

    /// Any `aead`-crate cipher behind our trait surface.
    pub struct Cipher<C> {
        inner: C,
        name: &'static str,
        key_len: usize,
        nonce_len: usize,
        tag_len: usize,
    }

    impl<C> Cipher<C>
    where
        C: KeyInit + KeySizeUser + AeadCore + aes_gcm::aead::Aead + AeadInPlace + Send + Sync,
    {
        pub fn new(key: &[u8], name: &'static str) -> Result<Cipher<C>, String> {
            let key_len = core::mem::size_of::<Key<C>>();
            let inner = <C as KeyInit>::new_from_slice(key)
                .map_err(|_| format!("{name} needs a {key_len}-byte key"))?;
            Ok(Cipher {
                inner,
                name,
                key_len,
                nonce_len: core::mem::size_of::<Nonce<C>>(),
                tag_len: core::mem::size_of::<Tag<C>>(),
            })
        }

        fn nonce<'a>(&self, n: &'a [u8]) -> Result<&'a Nonce<C>, String> {
            <&Nonce<C>>::try_from(n).map_err(|_| {
                format!(
                    "{} needs a {}-byte nonce, got {}",
                    self.name,
                    self.nonce_len,
                    n.len()
                )
            })
        }
    }

    impl<C> Aead for Cipher<C>
    where
        C: KeyInit + KeySizeUser + AeadCore + aes_gcm::aead::Aead + AeadInPlace + Send + Sync,
    {
        fn key_len(&self) -> usize {
            self.key_len
        }
        fn nonce_len(&self) -> usize {
            self.nonce_len
        }
        fn tag_len(&self) -> usize {
            self.tag_len
        }

        fn seal_aad(&self, nonce: &[u8], aad: &[u8], plaintext: &[u8]) -> Result<Vec<u8>, String> {
            self.inner
                .encrypt(
                    self.nonce(nonce)?,
                    Payload {
                        msg: plaintext,
                        aad,
                    },
                )
                .map_err(|e| e.to_string())
        }

        #[allow(deprecated)]
        fn seal_detached(
            &self,
            nonce: &[u8],
            aad: &[u8],
            buf: &mut [u8],
            tag: &mut [u8],
        ) -> Result<(), String> {
            let out = self
                .inner
                .encrypt_in_place_detached(self.nonce(nonce)?, aad, buf)
                .map_err(|e| e.to_string())?;
            if tag.len() != out.len() {
                return Err(format!(
                    "{} produced a {}-byte tag, the caller reserved {}",
                    self.name,
                    out.len(),
                    tag.len()
                ));
            }
            tag.copy_from_slice(&out);
            Ok(())
        }

        fn open_aad(
            &self,
            nonce: &[u8],
            aad: &[u8],
            ciphertext: &[u8],
        ) -> Result<Option<Vec<u8>>, String> {
            if ciphertext.len() < self.tag_len {
                return Err("ciphertext is shorter than its tag".into());
            }
            match self.inner.decrypt(
                self.nonce(nonce)?,
                Payload {
                    msg: ciphertext,
                    aad,
                },
            ) {
                Ok(plain) => Ok(Some(plain)),
                // A tag mismatch is a normal outcome on a hostile link.
                Err(_) => Ok(None),
            }
        }

        #[allow(deprecated)]
        fn open_detached(
            &self,
            nonce: &[u8],
            aad: &[u8],
            buf: &mut [u8],
            tag: &[u8],
        ) -> Result<bool, String> {
            let t = <&Tag<C>>::try_from(tag)
                .map_err(|_| format!("tag is {} bytes, expected {}", tag.len(), self.tag_len))?;
            match self
                .inner
                .decrypt_in_place_detached(self.nonce(nonce)?, aad, buf, t)
            {
                Ok(()) => Ok(true),
                Err(_) => Ok(false),
            }
        }
    }
}

type Aes192Gcm = aes_gcm::AesGcm<aes_gcm::aes::Aes192, aes_gcm::aead::consts::U12>;

/// `chacha20-poly1305` — the original libsodium variant (`sub_100004288` →
/// `sub_100004130`), not the IETF one: an 8-byte nonce, a 64-bit DJB counter,
/// and a Poly1305 input of `ad ‖ le64(adlen) ‖ ct ‖ le64(ctlen)` with *no*
/// 16-byte padding (padding via `unk_10055F000` appears only in the IETF
/// helper `sub_1000042E4`).
///
/// The Poly1305 key is the first 32 bytes of the counter-0 keystream; the
/// payload is XORed with the keystream from counter 1 on.
struct ChaCha20Poly1305Orig {
    key: [u8; 32],
}

impl ChaCha20Poly1305Orig {
    fn new(key: &[u8]) -> Result<Self, String> {
        Ok(ChaCha20Poly1305Orig {
            key: key
                .try_into()
                .map_err(|_| "chacha20-poly1305 needs a 32-byte key".to_string())?,
        })
    }

    fn cipher(&self, nonce: &[u8; 8]) -> chacha20::ChaCha20Legacy {
        use cipher05::KeyIvInit;
        chacha20::ChaCha20Legacy::new_from_slices(&self.key, nonce)
            .expect("32-byte key, 8-byte nonce")
    }

    /// Poly1305 key material: `ChaCha20(key, ctr=0, nonce)` block 0.
    fn mac(&self, nonce: &[u8; 8], aad: &[u8], ct: &[u8]) -> [u8; 16] {
        use cipher05::StreamCipher;
        use poly1305::universal_hash::KeyInit as _;
        let mut poly_key = [0u8; 64];
        self.cipher(nonce).apply_keystream(&mut poly_key);
        let mut input = Vec::with_capacity(aad.len() + ct.len() + 16);
        input.extend_from_slice(aad);
        input.extend_from_slice(&(aad.len() as u64).to_le_bytes());
        input.extend_from_slice(ct);
        input.extend_from_slice(&(ct.len() as u64).to_le_bytes());
        let key: &[u8; 32] = poly_key[..32].try_into().unwrap();
        poly1305::Poly1305::new(key.into())
            .compute_unpadded(&input)
            .into()
    }

    fn seal_inner(&self, nonce: &[u8], aad: &[u8], pt: &[u8]) -> Result<Vec<u8>, String> {
        let nonce: &[u8; 8] = nonce
            .try_into()
            .map_err(|_| "chacha20-poly1305 needs an 8-byte nonce".to_string())?;
        use cipher05::{StreamCipher, StreamCipherSeek};
        let mut ct = pt.to_vec();
        let mut c = self.cipher(nonce);
        c.seek(64u64);
        c.apply_keystream(&mut ct);
        let tag = self.mac(nonce, aad, &ct);
        ct.extend_from_slice(&tag);
        Ok(ct)
    }

    fn open_inner(&self, nonce: &[u8], aad: &[u8], data: &[u8]) -> Result<Option<Vec<u8>>, String> {
        let nonce: &[u8; 8] = nonce
            .try_into()
            .map_err(|_| "chacha20-poly1305 needs an 8-byte nonce".to_string())?;
        let Some(body) = data.len().checked_sub(16) else {
            return Err("ciphertext is shorter than its tag".into());
        };
        let want = self.mac(nonce, aad, &data[..body]);
        // Constant-time compare, like the binary's sodium_memcmp.
        let mut diff = 0u8;
        for (a, b) in want.iter().zip(data[body..].iter()) {
            diff |= a ^ b;
        }
        if diff != 0 {
            return Ok(None);
        }
        use cipher05::{StreamCipher, StreamCipherSeek};
        let mut pt = data[..body].to_vec();
        let mut c = self.cipher(nonce);
        c.seek(64u64);
        c.apply_keystream(&mut pt);
        Ok(Some(pt))
    }
}

impl Aead for ChaCha20Poly1305Orig {
    fn key_len(&self) -> usize {
        32
    }
    fn nonce_len(&self) -> usize {
        8
    }
    fn tag_len(&self) -> usize {
        16
    }
    fn seal_aad(&self, nonce: &[u8], aad: &[u8], plaintext: &[u8]) -> Result<Vec<u8>, String> {
        self.seal_inner(nonce, aad, plaintext)
    }
    fn open_aad(
        &self,
        nonce: &[u8],
        aad: &[u8],
        ciphertext: &[u8],
    ) -> Result<Option<Vec<u8>>, String> {
        self.open_inner(nonce, aad, ciphertext)
    }
}

fn plain_new(_key: &[u8]) -> Result<Box<dyn Aead>, String> {
    Ok(Box::new(Plain))
}

fn aes128gcm_new(key: &[u8]) -> Result<Box<dyn Aead>, String> {
    ring_aead::aes128gcm_new(key)
}
fn aes192gcm_new(key: &[u8]) -> Result<Box<dyn Aead>, String> {
    // `ring` has no 192-bit alias; the binary's engine (libsodium's
    // aes256gcm/EQP AES code) covers all three key sizes, so the RustCrypto
    // engine fills this one gap.
    Ok(Box::new(rc::Cipher::<Aes192Gcm>::new(key, "aes-192-gcm")?))
}
fn aes256gcm_new(key: &[u8]) -> Result<Box<dyn Aead>, String> {
    ring_aead::aes256gcm_new(key)
}
fn chacha20_new(key: &[u8]) -> Result<Box<dyn Aead>, String> {
    ring_aead::chacha20_new(key)
}
fn chacha20_orig_new(key: &[u8]) -> Result<Box<dyn Aead>, String> {
    Ok(Box::new(ChaCha20Poly1305Orig::new(key)?))
}
fn xchacha20_new(key: &[u8]) -> Result<Box<dyn Aead>, String> {
    Ok(Box::new(
        rc::Cipher::<chacha20poly1305::XChaCha20Poly1305>::new(key, "xchacha20-ietf-poly1305")?,
    ))
}

/// Not wired to an implementation yet.
fn pending(name: &'static str) -> Result<Box<dyn Aead>, String> {
    Err(format!("cipher {name} is not implemented yet"))
}
fn aez384_new(key: &[u8]) -> Result<Box<dyn Aead>, String> {
    Ok(Box::new(crate::aez::Aez384::new(key)?))
}
fn lea_gcm_new(key: &[u8]) -> Result<Box<dyn Aead>, String> {
    crate::lea::new(key)
}
fn rabbit_new(key: &[u8]) -> Result<Box<dyn Aead>, String> {
    Ok(Box::new(crate::rabbit::RabbitPoly::new(key)?))
}
fn deoxys_new(key: &[u8]) -> Result<Box<dyn Aead>, String> {
    Ok(Box::new(crate::deoxys::DeoxysAead::new(key)?))
}
fn aegis128l_new(key: &[u8]) -> Result<Box<dyn Aead>, String> {
    if key.len() != 16 {
        return Err("aegis-128l needs a 16-byte key".into());
    }
    Ok(Box::new(crate::aegis::Aegis128L::new(key)))
}
fn aegis256_new(key: &[u8]) -> Result<Box<dyn Aead>, String> {
    if key.len() != 32 {
        return Err("aegis-256 needs a 32-byte key".into());
    }
    Ok(Box::new(crate::aegis::Aegis256::new(key)))
}

/// Builds a cipher for a key. A row of the dispatch table.
pub type Ctor = fn(key: &[u8]) -> Result<Box<dyn Aead>, String>;

/// A dispatch row: method id, canonical name, constructor.
pub type Row = (u8, &'static str, Ctor);

/// Every method the SS family needs; the ids marked in `method` as unobserved
/// are selected by config name.
///
/// Adding a cipher is one row here; nothing else in the core changes.
pub static TABLE: &[Row] = &[
    (method::NONE, "none", plain_new),
    (method::AES_256_GCM, "aes-256-gcm", aes256gcm_new),
    (method::AES_192_GCM, "aes-192-gcm", aes192gcm_new),
    (method::AES_128_GCM, "aes-128-gcm", aes128gcm_new),
    (
        method::BLAKE3_AES_128_GCM,
        "2022-blake3-aes-128-gcm",
        aes128gcm_new,
    ),
    (
        method::BLAKE3_AES_256_GCM,
        "2022-blake3-aes-256-gcm",
        aes256gcm_new,
    ),
    (
        method::CHACHA20_IETF_POLY1305,
        "chacha20-ietf-poly1305",
        chacha20_new,
    ),
    (
        method::BLAKE3_CHACHA20_POLY1305,
        "2022-blake3-chacha20-poly1305",
        chacha20_new,
    ),
    (
        method::CHACHA20_POLY1305,
        "chacha20-poly1305",
        chacha20_orig_new,
    ),
    (
        method::XCHACHA20_IETF_POLY1305,
        "xchacha20-ietf-poly1305",
        xchacha20_new,
    ),
    (
        method::SODIUM_AES_256_GCM,
        "sodium-aes-256-gcm",
        aes256gcm_new,
    ),
    (method::AEGIS_128L, "aegis-128l", aegis128l_new),
    (method::AEGIS_256, "aegis-256", aegis256_new),
    (method::AEZ_384, "aez-384", aez384_new),
    (method::LEA_128_GCM, "lea-128-gcm", lea_gcm_new),
    (method::LEA_192_GCM, "lea-192-gcm", lea_gcm_new),
    (method::LEA_256_GCM, "lea-256-gcm", lea_gcm_new),
    (method::RABBIT128_POLY1305, "rabbit128-poly1305", rabbit_new),
    (method::DEOXYS_II_256, "deoxys-ii-256-128", deoxys_new),
];

/// The key (and therefore salt) length a Shadowsocks method uses.
///
/// Deriving the master key needs this before any cipher exists, so it cannot be
/// asked of an instance. It is the Shadowsocks method table, nothing more.
pub fn key_len_for(method: &str) -> Option<usize> {
    match method.to_ascii_lowercase().as_str() {
        "aes-128-gcm" | "2022-blake3-aes-128-gcm" | "aegis-128l" => Some(16),
        "aes-192-gcm" => Some(24),
        "aes-256-gcm" | "2022-blake3-aes-256-gcm" | "sodium-aes-256-gcm" | "aegis-256" => Some(32),
        "chacha20-ietf-poly1305"
        | "2022-blake3-chacha20-poly1305"
        | "chacha20-poly1305"
        | "xchacha20-ietf-poly1305" => Some(32),
        "aez-384" => Some(48),
        "lea-128-gcm" => Some(16),
        "lea-192-gcm" => Some(24),
        "lea-256-gcm" => Some(32),
        "rabbit128-poly1305" => Some(16),
        "deoxys-ii-256-128" => Some(32),
        _ => None,
    }
}

/// The wire salt length — `dword_10055F540`, read into `crypto+27` by
/// `sub_10017B274`. Identical to the key length for every method except
/// `sodium-aes-256-gcm`, whose 32-byte key runs on a 16-byte salt.
pub fn salt_len_for(method: &str) -> Option<usize> {
    match method.to_ascii_lowercase().as_str() {
        "sodium-aes-256-gcm" => Some(16),
        _ => key_len_for(method),
    }
}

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
    /// Current nonce: the IV from the handshake, incremented in place after
    /// every operation. Appending a counter would make the nonce longer than
    /// the cipher accepts, and incrementing is what the author does.
    nonce: Vec<u8>,
    counter: u64,
    tag_len: usize,
}

impl Dispatch {
    /// Build from a method id and key material.
    pub fn new(id: u8, key: &[u8]) -> Result<Dispatch, String> {
        Dispatch::with_table(TABLE, id, key)
    }

    /// Build by the method name a config uses.
    pub fn by_name(name: &str, key: &[u8]) -> Result<Dispatch, String> {
        let (id, _, _) =
            *row_by_name(name).ok_or_else(|| format!("unknown cipher method {name:?}"))?;
        Dispatch::new(id, key)
    }

    /// Same, against a caller-supplied table (the extension point).
    pub fn with_table(table: &[Row], id: u8, key: &[u8]) -> Result<Dispatch, String> {
        let (_, name, ctor) =
            row_in(table, id).ok_or_else(|| format!("unknown cipher method id 0x{id:02x}"))?;
        let aead = ctor(key).map_err(|e| format!("{name}: {e}"))?;
        if key.len() != aead.key_len() {
            return Err(format!(
                "{name}: key is {} bytes, expected {}",
                key.len(),
                aead.key_len()
            ));
        }
        let tag_len = aead.tag_len();
        let nonce = vec![0u8; aead.nonce_len()];
        Ok(Dispatch {
            nonce,
            counter: 0,
            tag_len,
            aead,
        })
    }

    /// Set the IV taken from the handshake.
    pub fn set_iv(&mut self, iv: &[u8]) -> Result<(), String> {
        if iv.len() != self.nonce.len() {
            return Err(format!(
                "iv is {} bytes, expected {}",
                iv.len(),
                self.nonce.len()
            ));
        }
        self.nonce.copy_from_slice(iv);
        Ok(())
    }

    pub fn tag_len(&self) -> usize {
        self.tag_len
    }

    /// Messages processed so far.
    pub fn counter(&self) -> u64 {
        self.counter
    }

    /// The nonce the next message will use.
    pub fn nonce(&self) -> &[u8] {
        &self.nonce
    }

    /// Encrypt one message and advance the nonce.
    pub fn seal(&mut self, plaintext: &[u8]) -> Result<Vec<u8>, String> {
        let out = self.aead.seal(&self.nonce, plaintext)?;
        ss::inc_nonce(&mut self.nonce);
        self.counter = self.counter.wrapping_add(1);
        Ok(out)
    }

    /// Encrypt in place under the current nonce and advance it.
    pub fn seal_detached(&mut self, buf: &mut [u8], tag: &mut [u8]) -> Result<(), String> {
        self.aead.seal_detached(&self.nonce, b"", buf, tag)?;
        ss::inc_nonce(&mut self.nonce);
        self.counter = self.counter.wrapping_add(1);
        Ok(())
    }

    /// Decrypt in place under the current nonce, advancing it only on success.
    pub fn open_detached(&mut self, buf: &mut [u8], tag: &[u8]) -> Result<bool, String> {
        match self.aead.open_detached(&self.nonce, b"", buf, tag)? {
            true => {
                ss::inc_nonce(&mut self.nonce);
                self.counter = self.counter.wrapping_add(1);
                Ok(true)
            }
            false => Ok(false),
        }
    }

    /// Decrypt `ciphertext || tag` in place, returning the plaintext length.
    ///
    /// Same nonce discipline as `open_detached`: a record that fails
    /// authentication must not consume a nonce.
    pub fn open_in_place(&mut self, record: &mut [u8]) -> Result<Option<usize>, String> {
        match self.aead.open_in_place(&self.nonce, b"", record)? {
            Some(n) => {
                ss::inc_nonce(&mut self.nonce);
                self.counter = self.counter.wrapping_add(1);
                Ok(Some(n))
            }
            None => Ok(None),
        }
    }

    /// Decrypt one message and advance the nonce. `None` means a bad tag.
    ///
    /// The nonce only moves for a record that authenticated: a tampered or
    /// replayed record must not consume a nonce, or one bad record would
    /// desynchronise every record after it.
    pub fn open(&mut self, ciphertext: &[u8]) -> Result<Option<Vec<u8>>, String> {
        match self.aead.open(&self.nonce, ciphertext)? {
            Some(plain) => {
                ss::inc_nonce(&mut self.nonce);
                self.counter = self.counter.wrapping_add(1);
                Ok(Some(plain))
            }
            None => Ok(None),
        }
    }
}

/// Shadowsocks AEAD framing (§2.8 wire format).
///
/// `[salt][enc(len)+tag][enc(payload)+tag]`, with the subkey derived per
/// connection as HKDF-SHA1(master, salt, "ss-subkey") and the nonce counting up
/// in little-endian. The master key is OpenSSL's EVP_BytesToKey(MD5) of the
/// password, which is what the author's nodes and every SS implementation use.
pub mod ss {
    use super::Dispatch;
    use hkdf::Hkdf;
    use md5::{Digest, Md5};
    use sha1::Sha1;

    /// Chunk size the writer uses: one maximum-size TCP segment per record, so
    /// a record never spans two segments.
    pub const MAX_CHUNK: usize = 0x3FFF;

    /// `sub_10017AC88` consumes a trailing `#BLACKSTONE` (eleven bytes,
    /// gated on `strlen ≥ 12`) before any classic key derivation sees the
    /// password — SS *and* SSR (`sub_10017ABB8` delegates to it).
    pub fn classic_password(password: &str) -> &str {
        match password.len() >= 12 {
            true => password.strip_suffix("#BLACKSTONE").unwrap_or(password),
            false => password,
        }
    }

    /// OpenSSL `EVP_BytesToKey(MD5, salt = none, 1 iteration)`.
    pub fn evp_bytes_to_key(password: &[u8], key_len: usize) -> Vec<u8> {
        let mut out = Vec::with_capacity(key_len + 16);
        let mut prev: Vec<u8> = Vec::new();
        while out.len() < key_len {
            let mut h = Md5::new();
            h.update(&prev);
            h.update(password);
            prev = h.finalize().to_vec();
            out.extend_from_slice(&prev);
        }
        out.truncate(key_len);
        out
    }

    /// Per-connection subkey: HKDF-SHA1 with the salt from the wire.
    pub fn subkey(master: &[u8], salt: &[u8], key_len: usize) -> Result<Vec<u8>, String> {
        subkey_label(master, salt, b"ss-subkey", key_len)
    }

    /// `sub_1001B52FC` parameterized: HKDF-SHA1 with a caller's label —
    /// `+114` derives `info="ps-subkey"`, `+115`-less AEAD stays `ss-subkey`.
    pub fn subkey_label(
        ikm: &[u8],
        salt: &[u8],
        info: &[u8],
        key_len: usize,
    ) -> Result<Vec<u8>, String> {
        let hk = Hkdf::<Sha1>::new(Some(salt), ikm);
        let mut okm = vec![0u8; key_len];
        hk.expand(info, &mut okm)
            .map_err(|_| format!("hkdf expand to {key_len} bytes failed"))?;
        Ok(okm)
    }

    /// `sub_10017AC88`'s `+114` gate: an exactly-64-character password on a
    /// key_len-32 method (outside the `+115` 2022 aliases, which dispatch
    /// earlier) is raw key material — `sodium_hex2bin` fills cipher+32
    /// directly and the `EVP_BytesToKey` fallback is skipped.
    pub fn hex_key(password: &[u8], key_len: usize) -> Option<[u8; 32]> {
        fn nibble(c: u8) -> Option<u8> {
            match c {
                b'0'..=b'9' => Some(c - b'0'),
                b'a'..=b'f' => Some(c - b'a' + 10),
                b'A'..=b'F' => Some(c - b'A' + 10),
                _ => None,
            }
        }
        if key_len != 32 || password.len() != 64 {
            return None;
        }
        let mut out = [0u8; 32];
        for i in 0..32 {
            out[i] = (nibble(password[2 * i])? << 4) | nibble(password[2 * i + 1])?;
        }
        Some(out)
    }

    /// `sub_10017B458`'s per-session `+114` block (`calloc(0x88)`): the
    /// 32-byte wire prefix (`v6+8`) and the direction ikms — enc from
    /// `v6+104`, dec from `v6+72` — that `sub_10010FBF0` feeds HKDF
    /// `"ps-subkey"`.
    pub struct HexKeys {
        /// Bytes written before the salt on the first send: the ephemeral
        /// client public key on TCP, zeros on the UDP arm.
        pub prefix: [u8; 32],
        /// `v6+104` — tx/session ikm for `ps-subkey`.
        pub enc: [u8; 32],
        /// `v6+72` — rx ikm.
        pub dec: [u8; 32],
    }

    impl HexKeys {
        /// TCP arm — `crypto_kx_keypair` + `crypto_kx_client_session_keys`:
        /// `q = scalarmult(eph_sk, server_pk)`; `BLAKE2b-512(q ‖ eph_pk ‖
        /// server_pk)` splits into rx `[0..32)` and tx `[32..64)`. The
        /// password itself is the server's X25519 public key. A
        /// non-contributory shared secret leaves the ikm slots zeroed,
        /// matching the unchecked `crypto_kx` return upstream.
        pub fn tcp(server_pk: &[u8; 32]) -> HexKeys {
            use blake2::Digest as _;
            let mut sk = [0u8; 32];
            crate::ssr::rand_bytes(&mut sk);
            let eph_sk = x25519_dalek::StaticSecret::from(sk);
            let eph_pk = x25519_dalek::PublicKey::from(&eph_sk);
            let shared = eph_sk.diffie_hellman(&x25519_dalek::PublicKey::from(*server_pk));
            let mut keys = HexKeys {
                prefix: *eph_pk.as_bytes(),
                enc: [0u8; 32],
                dec: [0u8; 32],
            };
            if shared.was_contributory() {
                let mut h = blake2::Blake2b512::new();
                h.update(shared.as_bytes());
                h.update(eph_pk.as_bytes());
                h.update(server_pk);
                let okm = h.finalize();
                keys.dec.copy_from_slice(&okm[..32]);
                keys.enc.copy_from_slice(&okm[32..]);
            }
            keys
        }

        /// UDP arm (`session+25` set): `EVP_BytesToKey(cipher32, md5, nil
        /// salt, hex64-text, count 1)` — both direction slots take the same
        /// key (`v6+72 = v6+104`) and the prefix stays zeros.
        pub fn udp(server_pk: &[u8; 32]) -> HexKeys {
            const H: &[u8; 16] = b"0123456789abcdef";
            let mut text = [0u8; 64];
            for (i, b) in server_pk.iter().enumerate() {
                text[2 * i] = H[(b >> 4) as usize];
                text[2 * i + 1] = H[(b & 15) as usize];
            }
            let ikm = evp_bytes_to_key(&text, 32);
            let mut enc = [0u8; 32];
            enc.copy_from_slice(&ikm);
            HexKeys {
                prefix: [0u8; 32],
                enc,
                dec: enc,
            }
        }
    }

    /// Brook's per-connection subkey: HKDF-SHA256 keyed by the raw password,
    /// salted by the 12-byte wire salt, with `info` as the derivation label —
    /// the author's `sub_10010FBF0` mode-8 branch, `HKDF(ikm=password,
    /// salt=salt, info="brook")`.
    pub fn subkey_sha256(
        master: &[u8],
        salt: &[u8],
        info: &[u8],
        key_len: usize,
    ) -> Result<Vec<u8>, String> {
        let hk = Hkdf::<sha2::Sha256>::new(Some(salt), master);
        let mut okm = vec![0u8; key_len];
        hk.expand(info, &mut okm)
            .map_err(|_| format!("hkdf expand to {key_len} bytes failed"))?;
        Ok(okm)
    }

    /// Little-endian nonce counter, the increment the author applies after
    /// every operation.
    pub fn inc_nonce(nonce: &mut [u8]) {
        for b in nonce.iter_mut() {
            *b = b.wrapping_add(1);
            if *b != 0 {
                return;
            }
        }
    }

    /// The encrypting half of an AEAD connection.
    ///
    /// It owns the `Dispatch` rather than a bare cipher, so the nonce is
    /// advanced in exactly one place - the same one the per-message dispatch
    /// uses.
    pub struct Sealer {
        dispatch: Dispatch,
        /// Salt sent once, before the first record. Writing it is the caller's
        /// job: only the caller knows when the socket is ready for it.
        salt: Vec<u8>,
        /// Largest plaintext one record may carry. Shadowsocks uses
        /// `MAX_CHUNK`; Brook's stream splits at 2014 (`sub_100110228`'s
        /// settings-mode-8 branch).
        cap: usize,
        /// Width of the encrypted length field — `sub_100110228`'s `+114`
        /// arm writes `be32(len & 0x3FFF)`; everyone else writes `be16(len)`.
        len_width: usize,
    }

    impl Sealer {
        pub fn new(dispatch: Dispatch, salt: Vec<u8>) -> Sealer {
            Sealer {
                dispatch,
                salt,
                cap: MAX_CHUNK,
                len_width: 2,
            }
        }

        /// Same sealer, different record cap — Brook's 2014-byte chunks.
        pub fn with_cap(dispatch: Dispatch, salt: Vec<u8>, cap: usize) -> Sealer {
            Sealer {
                dispatch,
                salt,
                cap,
                len_width: 2,
            }
        }

        /// `+114` framing: the same records with a four-byte length field.
        pub fn with_len_width(
            dispatch: Dispatch,
            salt: Vec<u8>,
            cap: usize,
            len_width: usize,
        ) -> Sealer {
            Sealer {
                dispatch,
                salt,
                cap,
                len_width,
            }
        }

        /// The plaintext limit one record carries.
        pub fn cap(&self) -> usize {
            self.cap
        }

        /// The salt that must precede the first record. Each direction has its
        /// own, so a reply is not encrypted under the request's key.
        pub fn salt(&self) -> &[u8] {
            &self.salt
        }

        /// Signal end of stream with a zero-length record, which is how the
        /// reader's length decoder spells EOF.
        pub fn seal_eof(&mut self) -> Result<Vec<u8>, String> {
            self.seal_record(&[])
        }

        /// Bytes a record of `payload_len` plaintext will occupy on the wire.
        pub fn record_len(&self, payload_len: usize) -> usize {
            let tag = self.dispatch.tag_len();
            self.len_width + tag + payload_len + tag
        }

        /// Wrap one plaintext record: `enc(len) || enc(payload)`, both sealed,
        /// with the nonce advanced after each.
        pub fn seal_record(&mut self, payload: &[u8]) -> Result<Vec<u8>, String> {
            if payload.len() > self.cap {
                return Err(format!(
                    "record of {} bytes exceeds the {}-byte chunk limit",
                    payload.len(),
                    self.cap
                ));
            }
            let mut out = Vec::with_capacity(self.record_len(payload.len()));
            self.seal_record_into(payload, &mut out)?;
            Ok(out)
        }

        /// SIP022's non-length-framed first record (`sub_100110228`'s
        /// request header): one bare AEAD seal, nonce-advancing like any
        /// other record but with no `enc(len)` half preceding it.
        pub fn seal_raw(&mut self, pt: &[u8]) -> Result<Vec<u8>, String> {
            self.dispatch.seal(pt)
        }

        /// Same, appending to a buffer the caller reuses.
        ///
        /// Both halves are sealed in place in `out`, so a steady stream of
        /// records allocates nothing at all - the write path's counterpart to
        /// `Opener::payload_in_place`.
        pub fn seal_record_into(
            &mut self,
            payload: &[u8],
            out: &mut Vec<u8>,
        ) -> Result<(), String> {
            if payload.len() > self.cap {
                return Err(format!(
                    "record of {} bytes exceeds the {}-byte chunk limit",
                    payload.len(),
                    self.cap
                ));
            }
            let tag_len = self.dispatch.tag_len();
            let mut tag = [0u8; 16];
            if tag_len > tag.len() {
                return Err(format!(
                    "a {tag_len}-byte tag is larger than this path supports"
                ));
            }
            let tag = &mut tag[..tag_len];

            // The length record: staged in `out`, sealed where it sits.
            if self.len_width == 4 {
                out.extend_from_slice(&(payload.len() as u32 & 0x3FFF).to_be_bytes());
            } else {
                out.extend_from_slice(&(payload.len() as u16).to_be_bytes());
            }
            let at = out.len() - self.len_width;
            self.dispatch.seal_detached(&mut out[at..], tag)?;
            out.extend_from_slice(tag);

            // The payload: appended, then sealed in place, then its tag.
            out.extend_from_slice(payload);
            let at = out.len() - payload.len();
            self.dispatch.seal_detached(&mut out[at..], tag)?;
            out.extend_from_slice(tag);
            Ok(())
        }
    }

    /// What one record yielded.
    #[derive(Debug, PartialEq, Eq)]
    pub enum Record {
        /// A payload of this length followed.
        Payload(usize),
        /// The peer closed cleanly.
        Eof,
    }

    /// The decrypting half of an AEAD connection.
    pub struct Opener {
        dispatch: Dispatch,
        /// Largest declared payload accepted. A safety bound only — the wire
        /// field is a u16, so `u16::MAX` accepts anything the format can say.
        cap: usize,
        /// Width of the decrypted length field — `sub_100110978`'s `+114`
        /// arm reads four bytes: payload `be32 & 0x3FFF` plus a raw skip
        /// count in the upper half.
        len_width: usize,
        /// `a1[0xAA]` — raw wire bytes to discard between the length record
        /// and the payload record (`+114`'s second 15-bit field).
        skip: usize,
    }

    impl Opener {
        pub fn new(dispatch: Dispatch) -> Opener {
            Opener {
                dispatch,
                cap: MAX_CHUNK,
                len_width: 2,
                skip: 0,
            }
        }

        /// Same opener, different payload bound — Brook reads accept any
        /// authenticated length, so its cap is the u16 field's own maximum.
        pub fn with_cap(dispatch: Dispatch, cap: usize) -> Opener {
            Opener {
                dispatch,
                cap,
                len_width: 2,
                skip: 0,
            }
        }

        /// `+114` framing — four-byte length records.
        pub fn with_len_width(dispatch: Dispatch, cap: usize, len_width: usize) -> Opener {
            Opener {
                dispatch,
                cap,
                len_width,
                skip: 0,
            }
        }

        /// Bytes of the length record: the field plus the tag.
        pub fn length_record_len(&self) -> usize {
            self.len_width + self.dispatch.tag_len()
        }

        /// Raw wire bytes the last length record marked for discard before
        /// the payload record — `sub_100110978`'s `a1[0xAA]` lane, always 0
        /// for two-byte lengths.
        pub fn take_skip(&mut self) -> usize {
            std::mem::take(&mut self.skip)
        }

        /// Bytes a payload record of `n` plaintext bytes occupies.
        pub fn payload_record_len(&self, n: usize) -> usize {
            n + self.dispatch.tag_len()
        }

        /// How many payload bytes follow a decrypted length record.
        pub fn payload_len(&mut self, length_record: &[u8]) -> Result<Record, String> {
            if length_record.len() != self.length_record_len() {
                return Err(format!(
                    "length record is {} bytes, expected {}",
                    length_record.len(),
                    self.length_record_len()
                ));
            }
            // The field is 2 bytes (4 in +114 mode) plus the 16-byte tag.
            // Opening it through the allocating API created a Vec for every
            // data record, even though the stream kept its payload buffers.
            let mut record = [0u8; 4 + 16];
            if length_record.len() > record.len() {
                return Err("length record exceeds the supported field width".into());
            }
            record[..length_record.len()].copy_from_slice(length_record);
            match self
                .dispatch
                .open_in_place(&mut record[..length_record.len()])?
            {
                Some(len) => {
                    let plain = &record[..len];
                    let n = if self.len_width == 4 {
                        if plain.len() != 4 {
                            return Err("length record did not decrypt to 4 bytes".into());
                        }
                        let v = u32::from_be_bytes(plain.try_into().unwrap());
                        // `sub_100110978`: payload in the low 14 bits; the
                        // upper 15 are a raw skip length, dropped when it
                        // reaches 0x201.
                        self.skip = match (v >> 16) & 0x7FFF {
                            hi if hi < 0x201 => hi as usize,
                            _ => 0,
                        };
                        (v & 0x3FFF) as usize
                    } else {
                        if plain.len() != 2 {
                            return Err("length record did not decrypt to 2 bytes".into());
                        }
                        u16::from_be_bytes([plain[0], plain[1]]) as usize
                    };
                    if n == 0 {
                        return Ok(Record::Eof);
                    }
                    // The length authenticated, so an over-limit payload is a
                    // non-conforming peer rather than corruption: the writer's
                    // chunk boundary holds on this side too, and the payload
                    // buffer is never sized beyond it.
                    if n > self.cap {
                        return Err(format!(
                            "record of {n} bytes exceeds the {}-byte chunk limit",
                            self.cap
                        ));
                    }
                    Ok(Record::Payload(n))
                }
                // A bad tag on the length record is what a wrong key or a
                // tampered stream looks like: report it, do not guess.
                None => Err("length record failed authentication".into()),
            }
        }

        /// Consume a payload record of `n` bytes plus its tag.
        pub fn payload(&mut self, record: &[u8]) -> Result<Vec<u8>, String> {
            match self.dispatch.open(record)? {
                Some(plain) => Ok(plain),
                None => Err("payload record failed authentication".into()),
            }
        }

        /// Consume a payload record held in `buf` (payload || tag), leaving the
        /// plaintext in it. `false` means the tag did not match.
        ///
        /// This is the call the stream path uses: the record is decrypted where
        /// it already sits, so one record costs no allocation and no second
        /// copy.
        pub fn payload_in_place(&mut self, buf: &mut Vec<u8>) -> Result<bool, String> {
            let tag_len = self.dispatch.tag_len();
            if buf.len() < tag_len {
                return Err("payload record is shorter than its tag".into());
            }
            match self.dispatch.open_in_place(buf)? {
                Some(n) => {
                    buf.truncate(n);
                    Ok(true)
                }
                None => Ok(false),
            }
        }

        /// SIP022's non-length-framed record: a single AEAD open, no leading
        /// length block — the opener half of `sub_100110978`'s response
        /// preamble, which the caller bounds itself.
        pub fn open_raw(&mut self, record: &[u8]) -> Result<Option<Vec<u8>>, String> {
            self.dispatch.open(record)
        }
    }
}

/// SIP022 / shadowsocks-2022 session crypto — the `sub_10017AC88` `+115`
/// arm of the cipher ctor, `unk_10055F6C0`'s "chunked 2022" method set.
///
/// What the binary does differently from classic SS:
///
/// * `sub_10017B08C` parses the password as `b64(psk)[:b64(userPsk)]` —
///   the key is the decoded material itself, not `EVP_BytesToKey`. The
///   user part sets `+116`; `#BLACKSTONE` marks `+117` (EIH) and is only
///   honoured together with a user key, whose 16-byte seed is
///   `MD5(userPsk-b64-string)`. Method 35 ignores the user part.
/// * `sub_10010FBF0`'s `+115` arm derives the session subkey with BLAKE3:
///   `derive_key("shadowsocks 2022 session subkey", key ‖ salt)` where the
///   key is the user psk when `+116`, the psk otherwise.
/// * TCP write (`sub_100110228`): `[salt][+116: EID16][AEAD{0‖time8‖
///   padlen16‖+117:seed16}][AEAD{chunk}…]` — the header is one
///   non-length-framed record; chunks are the classic `[enc(len16)]
///   [enc(payload)]` pair. `EID = AES-ECB(identity-subkey, blake3(userPsk)
///   [..16])` with `identity-subkey = derive_key("shadowsocks 2022
///   identity subkey", psk ‖ salt)` (`sub_1001100FC`).
/// * TCP read (`sub_100110978`): after the peer salt the first record is
///   a response header of `key_len + 11` plaintext bytes; the first
///   chunk's length sits at `pt[25..27]` (`pt[33..35]` for method 35,
///   whose plaintext carries a 16-byte prefix), then classic chunks.
/// * UDP (`sub_10010F918`/`sub_100110608`): a per-session 8-byte salt;
///   the datagram is `ECB(salt8 ‖ counter8) [‖ +116:EID16] ‖
///   AEAD{0‖time8‖padlen16‖+117:seed16‖payload}` where the AEAD IV is
///   plaintext block0 `[4..16]` and the ECB mask key is the raw psk —
///   `sub_100294E80`/`sub_100294EB4` on the `sub_10017B380` ctx, keyed
///   by psk for the encrypt direction and by the user psk for decrypt
///   when `+116`. The response carries `1‖time8‖echo8‖padlen16‖pad‖
///   payload` (35 for method 35's 16-byte plaintext prefix).
/// * Method 35 UDP replaces the ECB mask with a 24-byte keyed-BLAKE3 XOF
///   block (`sub_10017B380`): `hasher_keyed(psk)`, session salt =
///   `xof[0..8]`, packet pad `n` = `xof[8+24n .. 8+24n+24]`.
pub mod ss2022 {
    use super::Dispatch;
    use aes04::cipher::{generic_array::GenericArray, BlockDecrypt, BlockEncrypt, KeyInit};
    use md5::{Digest, Md5};

    /// `sub_1000EAC88`'s 2022 aliases → the stored base method the ctor
    /// remaps to (21→20, 22→18, 36→35).
    pub fn base_name(method: &str) -> Option<&'static str> {
        match method.to_ascii_lowercase().as_str() {
            "2022-blake3-aes-128-gcm" => Some("aes-128-gcm"),
            "2022-blake3-aes-256-gcm" => Some("aes-256-gcm"),
            "2022-blake3-chacha20-poly1305" => Some("chacha20-ietf-poly1305"),
            _ => None,
        }
    }

    /// `sub_1000EAD0C`'s table answer for the chunked-2022 classes: the
    /// UDP masked-prefix length — 24 for method 35, 16 for the AES arms.
    pub fn udp_prefix_len(method: &str) -> Option<usize> {
        match base_name(method)? {
            "chacha20-ietf-poly1305" => Some(24),
            _ => Some(16),
        }
    }

    /// Is the method one of the three `+115` names.
    pub fn is_2022(method: &str) -> bool {
        base_name(method).is_some()
    }

    /// `sub_10017AC88`'s `+115` key state.
    pub struct Keys {
        /// `cipher+32` — the base64-decoded psk.
        pub psk: Vec<u8>,
        /// `cipher+32+key_len` — `+116`'s second key, absent for method 35.
        pub user_psk: Option<Vec<u8>>,
        /// `cipher+118` — `+117`'s 16-byte EIH seed: calloc zero until a
        /// decoded user key fills it with `MD5(userPsk-b64)`.
        pub eih_seed: Option<[u8; 16]>,
    }

    /// `sub_10017B08C` — split `b64[:b64]` at the first colon and decode
    /// both parts with `sodium_base642bin`. The binary never rejects a
    /// password: a failed decode leaves `cipher+32`/`+32+key_len` at their
    /// calloc zeros and the ctor proceeds with a zeroed key, a short or
    /// over-long decode is truncated/padded at `cipher+24` (key_len)
    /// bytes, and a trailing `:` (`v9 == 0`) counts as no user part.
    pub fn parse_password(password: &str, key_len: usize, method: &str) -> Keys {
        let base = base_name(method).expect("parse_password is a +115 helper");
        // `sub_10017AC88` only tests the LAST eleven bytes when the string
        // is ≥ twelve bytes — `password == "#BLACKSTONE"` is literal.
        let (pw, eih) = match password.len() >= 12 {
            true => match password.strip_suffix("#BLACKSTONE") {
                Some(head) => (head, true),
                None => (password, false),
            },
            false => (password, false),
        };
        let (psk_b64, user_b64) = match pw.find(':') {
            Some(at) => (&pw[..at], Some(&pw[at + 1..])),
            None => (pw, None),
        };
        let mut psk = vec![0u8; key_len];
        if let Some(d) = crate::ssr::base64_decode(psk_b64) {
            psk[..d.len().min(key_len)].copy_from_slice(&d[..d.len().min(key_len)]);
        }
        // `a1+117`: `sub_10017AC88`'s `if (v4)` arm runs
        // `md5(pw_body‖"_onesocks") → a1+118` only for NON-2022 methods
        // (`v4` is cleared by the 21/22/36 remap) — for +115 the slot
        // stays calloc zero unless `sub_10017B08C`'s `+116` arm fills it
        // with `md5(user-b64)` below.
        let mut eih_seed = eih.then_some([0u8; 16]);
        // `*a1+112 != 35` — chacha never parses a user key. A failed
        // decode skips the whole `+116` arm, leaving the zero seed.
        let mut user_psk = None;
        if base != "chacha20-ietf-poly1305" {
            if let Some(u) = user_b64.filter(|u| !u.is_empty()) {
                if let Some(d) = crate::ssr::base64_decode(u) {
                    let mut key = vec![0u8; key_len];
                    key[..d.len().min(key_len)].copy_from_slice(&d[..d.len().min(key_len)]);
                    user_psk = Some(key);
                    if eih {
                        let mut s = [0u8; 16];
                        s.copy_from_slice(&Md5::digest(u.as_bytes()));
                        eih_seed = Some(s);
                    }
                }
            }
        }
        Keys {
            psk,
            user_psk,
            eih_seed,
        }
    }

    /// BLAKE3 `derive_key` streaming to an arbitrary length — the
    /// `sub_10010FBF0` `+115` arm's `init_derive_key → update(psk) →
    /// update(salt) → finalize_xof`.
    fn blake3_derive(context: &str, key: &[u8], salt: &[u8], out_len: usize) -> Vec<u8> {
        let mut h = blake3::Hasher::new_derive_key(context);
        h.update(key);
        h.update(salt);
        let mut out = vec![0u8; out_len];
        h.finalize_xof().fill(&mut out);
        out
    }

    /// The per-session record key, BLAKE3-derived. `key` is the user psk
    /// under `+116`, the psk otherwise — `sub_10010FBF0` reads
    /// `cipher+32(+key_len)`.
    pub fn session_subkey(key: &[u8], salt: &[u8], key_len: usize) -> Vec<u8> {
        blake3_derive("shadowsocks 2022 session subkey", key, salt, key_len)
    }

    /// `sub_1001100FC`'s EID key.
    pub fn identity_subkey(psk: &[u8], salt: &[u8], key_len: usize) -> Vec<u8> {
        blake3_derive("shadowsocks 2022 identity subkey", psk, salt, key_len)
    }

    /// `blake3(userPsk)[..16]` — the identity hash both EID flavours mask.
    pub fn user_hash(user_psk: &[u8]) -> [u8; 16] {
        let h = blake3::hash(user_psk);
        let mut out = [0u8; 16];
        out.copy_from_slice(&h.as_bytes()[..16]);
        out
    }

    /// One AES-ECB block — `sub_100294E80`/`sub_100294EB4`, the cipher's
    /// own key size selecting AES-128/192/256.
    pub fn ecb_block(key: &[u8], block: &mut [u8; 16], decrypt: bool) -> Result<(), String> {
        macro_rules! ecb {
            ($ty:ty) => {{
                let c = <$ty>::new(GenericArray::from_slice(key));
                if decrypt {
                    c.decrypt_block(GenericArray::from_mut_slice(block));
                } else {
                    c.encrypt_block(GenericArray::from_mut_slice(block));
                }
            }};
        }
        match key.len() {
            16 => ecb!(aes04::Aes128),
            24 => ecb!(aes04::Aes192),
            32 => ecb!(aes04::Aes256),
            n => return Err(format!("AES-ECB key of {n} bytes is not 16/24/32")),
        }
        Ok(())
    }

    /// `sub_1001100FC` — TCP `+116`'s 16-byte identity block:
    /// `AES-ECB(identity-subkey, blake3(userPsk)[..16])`.
    pub fn eid_tcp(identity_key: &[u8], user_psk: &[u8]) -> Result<[u8; 16], String> {
        let mut block = user_hash(user_psk);
        ecb_block(identity_key, &mut block, false)?;
        Ok(block)
    }

    /// The TCP write header's plaintext — `sub_100110228`'s `+115` arm:
    /// `[0][u64be time][u16be first-payload-len][+117: seed16]`, 11 or 27
    /// bytes. `v31` — the length this write seals as the first record —
    /// goes at offset 9, so the peer's `sub_100110978` learns the first
    /// chunk's size from the header itself.
    pub fn request_head(eih_seed: Option<&[u8; 16]>, unix_time: u64, payload_len: u16) -> Vec<u8> {
        let mut head = Vec::with_capacity(27);
        head.push(0);
        head.extend_from_slice(&unix_time.to_be_bytes());
        head.extend_from_slice(&payload_len.to_be_bytes());
        if let Some(seed) = eih_seed {
            head.extend_from_slice(seed);
        }
        head
    }

    /// `sub_100110978`'s response-header read: the `key_len + 11`
    /// plaintext is field-read `type1 ‖ time8 ‖ key_len bytes ‖ len16`
    /// (the `0C1808` consume sizes are 1, 8, `a1[27]` = salt len and 2),
    /// so the first chunk's length is the TRAILING u16, not a fixed
    /// offset. The next record carries exactly `len` plaintext.
    pub fn response_head(pt: &[u8], key_len: usize) -> Result<u16, String> {
        if pt.len() != key_len + 11 {
            return Err(format!(
                "2022 response header is {} bytes, expected {}",
                pt.len(),
                key_len + 11
            ));
        }
        Ok(u16::from_be_bytes([pt[key_len + 9], pt[key_len + 10]]))
    }

    /// `sub_100110228`'s `+115` first write — `salt ‖ EID? ‖ seal(hdr) ‖
    /// seal(first-payload)`. The header's len16 covers the first payload,
    /// which rides as a single non-length-framed record; only later
    /// writes are `[enc(len16)‖enc(payload)]` chunks (`v6 != 0` arm).
    /// Returns `EID ‖ seal(hdr) ‖ seal(pt)` — the salt is the caller's.
    pub fn first_write(
        sealer: &mut super::ss::Sealer,
        keys: &Keys,
        pt: &[u8],
        unix_time: u64,
    ) -> Result<Vec<u8>, String> {
        if pt.len() > u16::MAX as usize {
            return Err(format!(
                "2022 first record of {} bytes exceeds u16",
                pt.len()
            ));
        }
        let mut out = Vec::with_capacity(16 + 27 + pt.len() + 48);
        if let Some(user) = &keys.user_psk {
            let ikey = identity_subkey(&keys.psk, sealer.salt(), keys.psk.len());
            out.extend_from_slice(&eid_tcp(&ikey, user)?);
        }
        let head = request_head(keys.eih_seed.as_ref(), unix_time, pt.len() as u16);
        out.extend_from_slice(&sealer.seal_raw(&head)?);
        out.extend_from_slice(&sealer.seal_raw(pt)?);
        Ok(out)
    }

    /// UDP session — `sub_10017B380` + `sub_10010F918`'s write half and
    /// `sub_100110608`'s read half, both directions.
    pub struct UdpSession {
        /// Raw psk — the ECB mask key (enc dir always; dec too unless +116).
        psk: Vec<u8>,
        /// The subkey source — user psk under `+116`.
        subkey_key: Vec<u8>,
        user_psk: Option<Vec<u8>>,
        eih_seed: Option<[u8; 16]>,
        key_len: usize,
        base: &'static str,
        chacha: bool,
        /// Session salt — 8 random bytes for AES; for method 35 the
        /// deterministic `xof(keyed(psk))[0..8]`.
        salt8: [u8; 8],
        counter: u64,
        /// Method 35's keyed XOF, drawn 24 bytes per packet from offset 8.
        chacha_xof: Option<blake3::Hasher>,
        /// `None` until the first response arrives: the decrypt direction
        /// is keyed by the peer's own salt8 like TCP's opener, and the
        /// stored salt is what `memcmp(a1+32, v6, 8)` re-derives on.
        dec_dispatch: Option<Dispatch>,
        dec_salt: [u8; 8],
        dec_salt_set: bool,
    }

    impl UdpSession {
        /// `sub_10017B380`: salt8, the counter, the key split, and method
        /// 35's keyed-BLAKE3 state. `salt8` is caller-supplied randomness.
        pub fn new(
            method: &str,
            keys: &Keys,
            key_len: usize,
            mut salt8: [u8; 8],
        ) -> Result<UdpSession, String> {
            let base = base_name(method)
                .ok_or_else(|| format!("{method:?} is not a shadowsocks-2022 method"))?;
            let chacha = base == "chacha20-ietf-poly1305";
            let chacha_xof = if chacha {
                let mut psk32 = [0u8; 32];
                psk32.copy_from_slice(&keys.psk[..32.min(keys.psk.len())]);
                let h = blake3::Hasher::new_keyed(&psk32);
                let mut r = h.finalize_xof();
                r.set_position(0);
                r.fill(&mut salt8);
                Some(h)
            } else {
                None
            };
            Ok(UdpSession {
                subkey_key: keys.user_psk.clone().unwrap_or_else(|| keys.psk.clone()),
                psk: keys.psk.clone(),
                user_psk: keys.user_psk.clone(),
                eih_seed: keys.eih_seed,
                key_len,
                base,
                chacha,
                salt8,
                counter: 0,
                chacha_xof,
                dec_dispatch: None,
                dec_salt: [0u8; 8],
                dec_salt_set: false,
            })
        }

        /// `sub_10010F918` — seal `pt` (the caller's `addr‖payload`) into
        /// one datagram.
        pub fn seal(&mut self, pt: &[u8], unix_time: u64) -> Result<Vec<u8>, String> {
            let mut head = request_head(self.eih_seed.as_ref(), unix_time, 0);
            head.extend_from_slice(pt);
            if self.chacha {
                return self.seal_chacha(&head);
            }
            // block0 = salt8 ‖ counter8 — `a1[20]` goes out big-endian via
            // `bswap64` (`sub_10010F918`), the pre-increment value.
            let mut block0 = [0u8; 16];
            block0[..8].copy_from_slice(&self.salt8);
            block0[8..].copy_from_slice(&self.counter.to_be_bytes());
            self.counter = self.counter.wrapping_add(1);
            let iv = block0[4..16].to_vec();
            let mut out = Vec::with_capacity(16 + 16 + head.len() + 16);
            out.extend_from_slice(&block0);
            if let Some(user) = &self.user_psk {
                // `sub_10010F80C`: hash ⊕ first-16 material, AES under the
                // session key — here block0 is still plaintext.
                let mut eid = user_hash(user);
                for (b, m) in eid.iter_mut().zip(block0.iter()) {
                    *b ^= m;
                }
                ecb_block(&self.psk, &mut eid, false)?;
                out.extend_from_slice(&eid);
            }
            let mut d = Dispatch::by_name(self.base, &self.enc_subkey())?;
            d.set_iv(&iv)?;
            out.extend_from_slice(&d.seal(&head)?);
            // The mask goes on last: `sub_100294E80(dst, dst, enc_ctx)`.
            let mut mask = [0u8; 16];
            mask.copy_from_slice(&out[..16]);
            ecb_block(&self.psk, &mut mask, false)?;
            out[..16].copy_from_slice(&mask);
            Ok(out)
        }

        /// `sub_100110608` — open one datagram, returning the payload
        /// (the `addr‖data` block the caller strips itself), or `None`
        /// for a bad tag — the binary's drop. `unix_time` is the wall
        /// clock for the binary's ±31-second freshness window.
        pub fn open(&mut self, packet: &[u8], unix_time: u64) -> Result<Option<Vec<u8>>, String> {
            if self.chacha {
                return self.open_chacha(packet, unix_time);
            }
            // `v13 < v12 + v14`: the minimum wire shape is the 19-byte
            // response head plus block0 and the tag.
            if packet.len() < 16 + 19 + 16 {
                return Ok(None);
            }
            let mut block0 = [0u8; 16];
            block0.copy_from_slice(&packet[..16]);
            // `sub_100294EB4` on the dec ctx — `+116` keys it by userPsk.
            let ecb_key = self.user_psk.as_deref().unwrap_or(&self.psk);
            ecb_block(ecb_key, &mut block0, true)?;
            if !self.dec_salt_set || block0[..8] != self.dec_salt {
                // `memcmp(a1+32, v6, 8)`: a fresh peer salt re-derives the
                // subkey — `sub_10010FBF0(a1, 0)` on the decrypted block.
                let sub = session_subkey(&self.subkey_key, &block0[..8], self.key_len);
                let mut d = Dispatch::by_name(self.base, &sub)?;
                d.set_iv(&block0[4..16])?;
                self.dec_dispatch = Some(d);
                self.dec_salt.copy_from_slice(&block0[..8]);
                self.dec_salt_set = true;
            }
            let d = self.dec_dispatch.as_mut().expect("dec dispatch");
            d.set_iv(&block0[4..16])?;
            let pt = match d.open(&packet[16..])? {
                Some(p) => p,
                None => return Ok(None),
            };
            response_payload(&pt, 0, unix_time)
        }

        /// The blake3 subkey feeding the write direction's AEAD.
        fn enc_subkey(&self) -> Vec<u8> {
            session_subkey(
                if self.user_psk.is_some() {
                    &self.subkey_key
                } else {
                    &self.psk
                },
                &self.salt8,
                self.key_len,
            )
        }

        /// Method 35 write — `sub_10010F918`'s chacha arm: the wire is
        /// `xof24 ‖ XChaCha20-Poly1305(subkey, nonce=xof24){inner}` where
        /// `inner = salt8 ‖ counter_be8 ‖ hdr ‖ payload` — the salt and
        /// counter ride *inside* the sealed region (`v4 = 24`). The pad is
        /// `xof(keyed(psk))[8+24n..+24]` and doubles as the nonce —
        /// `sub_1000049B8` is the `case '&'` xchacha primitive.
        fn seal_chacha(&mut self, head: &[u8]) -> Result<Vec<u8>, String> {
            let h = self.chacha_xof.as_ref().expect("chacha xof");
            let mut pad = [0u8; 24];
            let mut r = h.finalize_xof();
            r.set_position(8 + self.counter * 24);
            r.fill(&mut pad);
            let mut inner = Vec::with_capacity(16 + head.len());
            inner.extend_from_slice(&self.salt8);
            inner.extend_from_slice(&self.counter.to_be_bytes());
            self.counter = self.counter.wrapping_add(1);
            inner.extend_from_slice(head);
            let sub = session_subkey(&self.psk, &self.salt8, self.key_len);
            let mut d = Dispatch::by_name("xchacha20-ietf-poly1305", &sub)?;
            d.set_iv(&pad[..])?;
            let mut out = Vec::with_capacity(24 + inner.len() + 16);
            out.extend_from_slice(&pad);
            out.extend_from_slice(&d.seal(&inner)?);
            Ok(out)
        }

        /// Method 35 read — `sub_100110608`'s `v9 == 3` arm: the 24-byte
        /// pad is the xchacha nonce; the opened plaintext leads with its
        /// own `salt8‖counter8` (`v11 = 16`) before the response fields.
        fn open_chacha(
            &mut self,
            packet: &[u8],
            unix_time: u64,
        ) -> Result<Option<Vec<u8>>, String> {
            if packet.len() < 24 + 16 + 19 + 16 {
                return Ok(None);
            }
            let pad = &packet[..24];
            if self.dec_dispatch.is_none() {
                let sub = session_subkey(&self.psk, &self.salt8, self.key_len);
                self.dec_dispatch = Some(Dispatch::by_name("xchacha20-ietf-poly1305", &sub)?);
            }
            let d = self.dec_dispatch.as_mut().expect("dec dispatch");
            d.set_iv(pad)?;
            let pt = match d.open(&packet[24..])? {
                Some(p) => p,
                None => return Ok(None),
            };
            response_payload(&pt, 16, unix_time)
        }
    }

    /// `sub_100110608`'s `LABEL_22` — the response fields after the opened
    /// plaintext's `shift`-byte prefix (`v11`: 0 for AES, 16 for method
    /// 35): `[type=1][time8][echo8][padlen16][pad][payload]`, the time
    /// accepted only inside ±31 s (`v25 >= 0x1F` is error code 2).
    fn response_payload(
        pt: &[u8],
        shift: usize,
        unix_time: u64,
    ) -> Result<Option<Vec<u8>>, String> {
        if pt.len() < shift + 19 || pt[shift] != 1 {
            return Ok(None);
        }
        let stamp = u64::from_be_bytes(pt[shift + 1..shift + 9].try_into().expect("8 bytes"));
        if stamp.abs_diff(unix_time) >= 0x1F {
            return Ok(None);
        }
        let pad = u16::from_be_bytes([pt[shift + 17], pt[shift + 18]]) as usize;
        if pt.len() < shift + 19 + pad {
            return Ok(None);
        }
        Ok(Some(pt[shift + 19 + pad..].to_vec()))
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn unhex(s: &str) -> Vec<u8> {
        assert!(s.len() % 2 == 0, "odd hex length");
        (0..s.len())
            .step_by(2)
            .map(|i| u8::from_str_radix(&s[i..i + 2], 16).expect("hex"))
            .collect()
    }

    /// Known-answer vectors generated by Go's standard library, which is an
    /// independent implementation: `cd scripts/kat && go run main.go`.
    ///
    /// Layout: (name, key, nonce, aad, plaintext, ciphertext, tag).
    const KAT: &[(&str, &str, &str, &str, &str, &str, &str)] = &[
        (
            "AES-128-GCM",
            "000102030405060708090a0b0c0d0e0f",
            "000102030405060708090a0b",
            "736861646f77636f72652d616164",
            "736861646f77636f72652055312041454144206b6e6f776e2d616e7377657220766563746f720001feff",
            "e004c6aa096c943b39b741df0783314df2623a8d3d828a98cb409f5e6321d04cf3c1b8839bf2b7e2be0b",
            "fdd7b75b439e2ca5fe7acd347ad0644d",
        ),
        (
            "AES-192-GCM",
            "000102030405060708090a0b0c0d0e0f1011121314151617",
            "000102030405060708090a0b",
            "736861646f77636f72652d616164",
            "736861646f77636f72652055312041454144206b6e6f776e2d616e7377657220766563746f720001feff",
            "959143fff6ceaa61a256fcd7ce899d354fdb136056ce21d0523e054bbaf3537ca1119405752e0d0a0d58",
            "71fceaf7bb4adc38c4c2ad8eba9bc77a",
        ),
        (
            "AES-256-GCM",
            "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f",
            "000102030405060708090a0b",
            "736861646f77636f72652d616164",
            "736861646f77636f72652055312041454144206b6e6f776e2d616e7377657220766563746f720001feff",
            "346ab77faa92a174ff24b7de80c93928c292a75f9e14281215068bf66a0c72927775cd88c0b312998a5b",
            "9a1f266b4766a4588ce15b12bb5f3e92",
        ),
        (
            "AES-256-GCM/1-byte/no-aad",
            "202122232425262728292a2b2c2d2e2f303132333435363738393a3b3c3d3e3f",
            "0b0c0d0e0f10111213141516",
            "",
            "42",
            "cd",
            "ef026921b7ce399a29a891046781e873",
        ),
        (
            "XCHACHA20-IETF-POLY1305",
            "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f",
            "000102030405060708090a0b0c0d0e0f1011121314151617",
            "736861646f77636f72652d616164",
            "736861646f77636f72652055312041454144206b6e6f776e2d616e7377657220766563746f720001feff",
            "edaa6e1bffa5eec14121069bfa72e9ad0a0308ce93b96a85527b51c54ac887792863d5902e1509652b6a",
            "40e32e9abb9240ae6708c07d10a7fc50",
        ),
        (
            "XCHACHA20-IETF-POLY1305/empty",
            "202122232425262728292a2b2c2d2e2f303132333435363738393a3b3c3d3e3f",
            "303132333435363738393a3b3c3d3e3f4041424344454647",
            "",
            "",
            "",
            "e62fc627f72eacc6f89bebbb108c97fa",
        ),
        // The original 8-byte-nonce variant: the generator's Go oracle
        // reproduces libsodium's published vector, then emits these.
        (
            "CHACHA20-POLY1305",
            "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f",
            "5051525354555657",
            "00070e151c232a31383f",
            "00070e151c232a31383f",
            "ca568187cc09887f6302",
            "0d58eeb7033263ddaec27bb132745f22",
        ),
        (
            "CHACHA20-POLY1305/empty",
            "0102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f20",
            "5152535455565758",
            "",
            "",
            "",
            "7be143c5fd399fbb1e7154ea18a5e43f",
        ),
        (
            "CHACHA20-POLY1305/114B",
            "02030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f2021",
            "5253545556575859",
            "00070e151c232a31383f464d",
            "00070e151c232a31383f464d545b626970777e858c939aa1a8afb6bdc4cbd2d9e0e7eef5fc030a11181f262d343b424950575e656c737a81888f969da4abb2b9c0c7ced5dce3eaf1f8ff060d141b222930373e454c535a61686f767d848b9299a0a7aeb5bcc3cad1d8dfe6edf4fb02091017",
            "306e2b92c917eb82ac3478d0d14a176006390f8ba426c7b569507b5501e716c3dc51d76853099a2333da0628ee5be3511daaea717ac636b737a900889925e3f54d4cb62059fa96fc77dab1d31d96cca004567912f8f07b636191ba53d49f5b93966b244c5be08ad0746eee71099b875d9891",
            "7fdcc571c506531cc5201103024f27a8",
        ),
    ];

    /// The vector label carries a description after '/' (".../1500/no-aad");
    /// the method name is the part before it.
    fn method_of(label: &str) -> &str {
        label.split('/').next().expect("label")
    }

    fn kat_cipher(label: &str, key: &[u8]) -> Box<dyn Aead> {
        Dispatch::by_name(method_of(label), key)
            .unwrap_or_else(|e| panic!("{label}: {e}"))
            .into_aead()
    }

    #[test]
    fn aes_gcm_matches_an_independent_implementation() {
        for (name, key, nonce, aad, plain, ct, tag) in KAT {
            let cipher = kat_cipher(name, &unhex(key));
            let (nonce, aad, plain) = (unhex(nonce), unhex(aad), unhex(plain));
            let mut expected = unhex(ct);
            expected.extend_from_slice(&unhex(tag));

            let sealed = cipher.seal_aad(&nonce, &aad, &plain).expect("seal");
            assert_eq!(sealed, expected, "{name}: ciphertext+tag differs from Go");

            let opened = cipher
                .open_aad(&nonce, &aad, &sealed)
                .expect("open")
                .expect("tag should verify");
            assert_eq!(opened, plain, "{name}: round trip differs");
        }
    }

    /// The 1500-byte record, the size the SS hot path carries.
    #[test]
    fn aes_gcm_matches_the_large_vector() {
        let cipher = kat_cipher(
            "AES-256-GCM",
            &unhex("404142434445464748494a4b4c4d4e4f505152535455565758595a5b5c5d5e5f"),
        );
        let nonce = unhex("808182838485868788898a8b");
        let plain: Vec<u8> = (0..1500).map(|i| (i * 7) as u8).collect();
        let sealed = cipher.seal(&nonce, &plain).expect("seal");
        // Only the tag is compared: the vector's body is 1500 bytes of hex and
        // a mismatch shows up in the tag.
        assert_eq!(
            hex(&sealed[sealed.len() - 16..]),
            "91c9cf952e6752f0d3ff6c655cc92cd2"
        );
        assert_eq!(cipher.open(&nonce, &sealed).unwrap().unwrap(), plain);
    }

    fn hex(b: &[u8]) -> String {
        b.iter().map(|x| format!("{x:02x}")).collect()
    }

    /// A changed bit anywhere must be refused, including in the tag itself.
    #[test]
    fn every_aead_refuses_a_tampered_record() {
        for (name, _, _, _, _, _, _) in KAT {
            let key_len = if name.starts_with("AES-128") {
                16
            } else if name.starts_with("AES-192") {
                24
            } else {
                32
            };
            let cipher = kat_cipher(name, &vec![7u8; key_len]);
            let nonce = vec![1u8; cipher.nonce_len()];
            let sealed = cipher
                .seal(&nonce, b"payload that must stay authentic")
                .unwrap();
            assert!(cipher.open(&nonce, &sealed).unwrap().is_some());

            for i in 0..sealed.len() {
                let mut bad = sealed.clone();
                bad[i] ^= 0x01;
                assert!(
                    cipher.open(&nonce, &bad).unwrap().is_none(),
                    "{name}: byte {i} was not authenticated"
                );
            }
            // A truncated record must not verify either, and must not panic.
            let short = cipher.open(&nonce, &sealed[..sealed.len() - 1]);
            assert!(
                !matches!(short, Ok(Some(_))),
                "{name}: a truncated record was accepted"
            );
        }
    }

    #[test]
    fn chacha20_round_trips_and_authenticates() {
        let key: Vec<u8> = (0..32).collect();
        let cipher = Dispatch::by_name("chacha20-ietf-poly1305", &key)
            .unwrap()
            .into_aead();
        assert_eq!(cipher.key_len(), 32);
        assert_eq!(cipher.nonce_len(), 12);
        assert_eq!(cipher.tag_len(), 16);

        let nonce = [0u8; 12];
        let sealer = cipher.seal(&nonce, b"a zero-copy handoff").unwrap();
        assert_eq!(sealer.len(), 19 + 16);
        assert_eq!(
            cipher.open(&nonce, &sealer).unwrap().unwrap(),
            b"a zero-copy handoff"
        );
        // Cross-cipher confusion must not verify.
        let aes = Dispatch::by_name("aes-256-gcm", &key).unwrap().into_aead();
        assert!(aes.open(&nonce, &sealer).unwrap().is_none());
    }

    #[test]
    fn the_table_covers_every_id_the_binary_dispatches_on() {
        // The `+112` byte in `sub_10010EA00` switches on 0x23..=0x2F, and the
        // AES-GCM ids 0x12..=0x16 take the EVP path before it. All of them are
        // rows now; nothing in either range should be absent.
        let ids = [
            0x12u8, 0x13, 0x14, 0x15, 0x16, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B,
            0x2C, 0x2D, 0x2E, 0x2F,
        ];
        for id in ids {
            let (_, name, _) = row(id).unwrap_or_else(|| panic!("id 0x{id:02x} missing"));
            assert!(!name.is_empty());
        }
        assert_eq!(row(0x30), None);
    }

    #[test]
    fn names_resolve_to_the_same_rows() {
        assert_eq!(row_by_name("aes-256-gcm").unwrap().0, method::AES_256_GCM);
        assert_eq!(row_by_name("AES-256-GCM").unwrap().0, method::AES_256_GCM);
        assert_eq!(
            row_by_name("chacha20-ietf-poly1305").unwrap().2 as *const (),
            chacha20_new as *const ()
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

    /// The nonce stays the IV's length and is incremented in place, byte 0
    /// first - the counter the author advances after every operation.
    #[test]
    fn the_nonce_is_the_iv_incremented_in_place() {
        let mut d = Dispatch::new(method::AES_256_GCM, &[0u8; 32]).unwrap();
        assert_eq!(
            d.nonce().len(),
            12,
            "a 12-byte cipher needs a 12-byte nonce"
        );
        d.set_iv(&[0xa0; 12]).unwrap();
        assert_eq!(d.nonce(), &[0xa0; 12]);

        d.seal(b"x").unwrap();
        let mut want = [0xa0u8; 12];
        want[0] = 0xa1;
        assert_eq!(d.nonce(), &want[..], "byte 0 increments first");
        assert_eq!(d.counter(), 1);

        // And the increment carries into the next byte rather than growing
        // the nonce: 0xff wraps to 0x00 and bumps byte 1.
        d.set_iv(&[0xff, 0x7f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0])
            .unwrap();
        d.seal(b"x").unwrap();
        let mut want = [0u8; 12];
        want[1] = 0x80;
        assert_eq!(d.nonce(), &want[..]);
        assert_eq!(d.nonce().len(), 12);
    }

    #[test]
    fn unknown_ids_and_wrong_keys_are_refused() {
        assert!(Dispatch::new(0x7f, &[]).is_err());
        // `none` takes no key, so any key material is a configuration error.
        assert!(Dispatch::new(method::NONE, &[1, 2, 3]).is_err());
        assert!(Dispatch::by_name("no-such-method", &[]).is_err());
        // AES-256 needs 32 bytes; 16 must be refused with a usable message.
        let e = Dispatch::new(method::AES_256_GCM, &[0u8; 16])
            .err()
            .expect("short key");
        assert!(e.contains("32-byte key"), "got: {e}");
        // Every dispatched id now has an implementation; aegis-128l takes a
        // 16-byte key and refuses the wrong size.
        assert!(Dispatch::new(method::AEGIS_128L, &[0u8; 16]).is_ok());
        assert!(Dispatch::new(method::AEGIS_128L, &[0u8; 32]).is_err());
        // aes-192-gcm is served by the RustCrypto engine, which means a
        // 24-byte key must build and the wrong size must still be refused.
        assert!(Dispatch::new(method::AES_192_GCM, &[0u8; 24]).is_ok());
        assert!(Dispatch::new(method::AES_192_GCM, &[0u8; 16]).is_err());
    }

    /// A record that fails authentication must not consume a nonce.
    ///
    /// Without this, anyone able to inject one corrupt record could knock every
    /// following record out of step, which is a remote desynchronisation of a
    /// stream they cannot otherwise read.
    #[test]
    fn a_failed_decryption_does_not_consume_a_nonce() {
        let key = [7u8; 32];
        let mut sender = Dispatch::by_name("aes-256-gcm", &key).unwrap();
        let mut receiver = Dispatch::by_name("aes-256-gcm", &key).unwrap();
        sender.set_iv(&[1u8; 12]).unwrap();
        receiver.set_iv(&[1u8; 12]).unwrap();

        let good = sender.seal(b"first").unwrap();
        let mut bad = good.clone();
        let last = bad.len() - 1;
        bad[last] ^= 1;
        assert!(
            receiver.open(&bad).unwrap().is_none(),
            "a tampered record was accepted"
        );
        assert_eq!(
            receiver.counter(),
            0,
            "a failed open must not count as a message"
        );

        // The stream stays in step, so the genuine records still open.
        assert_eq!(receiver.open(&good).unwrap().unwrap(), b"first");
        let second = sender.seal(b"second").unwrap();
        assert_eq!(receiver.open(&second).unwrap().unwrap(), b"second");
        assert_eq!(sender.counter(), receiver.counter());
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
            fn seal_aad(&self, nonce: &[u8], _aad: &[u8], p: &[u8]) -> Result<Vec<u8>, String> {
                Ok(p.iter().map(|b| b ^ self.0 ^ nonce[0]).collect())
            }
            fn open_aad(
                &self,
                nonce: &[u8],
                aad: &[u8],
                c: &[u8],
            ) -> Result<Option<Vec<u8>>, String> {
                self.seal_aad(nonce, aad, c).map(Some)
            }
        }
        fn xor_new(key: &[u8]) -> Result<Box<dyn Aead>, String> {
            Ok(Box::new(Xor(key[0])))
        }

        static EXTRA: &[Row] = &[(0x7e, "xor-test", xor_new as Ctor)];
        // Two dispatches, as a real connection has: each direction keeps its
        // own nonce counter, so a sender cannot desynchronise the receiver by
        // sealing twice in a row.
        let mut sender = Dispatch::with_table(EXTRA, 0x7e, &[0x5a]).unwrap();
        let mut receiver = Dispatch::with_table(EXTRA, 0x7e, &[0x5a]).unwrap();
        sender.set_iv(&[0x03]).unwrap();
        receiver.set_iv(&[0x03]).unwrap();

        let mask = 0x5a ^ 0x03;
        let first = sender.seal(b"abc").unwrap();
        assert_eq!(first, vec![mask ^ b'a', mask ^ b'b', mask ^ b'c']);
        assert_eq!(receiver.open(&first).unwrap().unwrap(), b"abc");

        // Records must be consumed in lockstep: skipping one on the receiver
        // would leave its nonce behind and every later record would fail.
        let second = sender.seal(b"round trip").unwrap();
        assert_eq!(receiver.open(&second).unwrap().unwrap(), b"round trip");
        assert_eq!(
            sender.counter(),
            receiver.counter(),
            "counters stay in step"
        );
    }

    impl Dispatch {
        /// Hand out the cipher for a known-answer check.
        fn into_aead(self) -> Box<dyn Aead> {
            self.aead
        }
    }

    // ---- Shadowsocks framing ---------------------------------------------

    #[test]
    fn salt_len_follows_dword_10055f540() {
        // Only `sodium-aes-256-gcm` runs key and salt at different sizes.
        assert_eq!(salt_len_for("sodium-aes-256-gcm"), Some(16));
        assert_eq!(key_len_for("sodium-aes-256-gcm"), Some(32));
        for (m, l) in [
            ("aes-128-gcm", 16),
            ("aes-192-gcm", 24),
            ("aes-256-gcm", 32),
            ("chacha20-ietf-poly1305", 32),
            ("xchacha20-ietf-poly1305", 32),
            ("aez-384", 48),
            ("rabbit128-poly1305", 16),
            ("deoxys-ii-256-128", 32),
        ] {
            assert_eq!(salt_len_for(m), Some(l), "{m}");
        }
    }

    #[test]
    fn evp_bytes_to_key_matches_its_definition() {
        // MD5(password) is the first block; a second block is MD5(block1 || password).
        let k = ss::evp_bytes_to_key(b"password", 32);
        assert_eq!(hex(&k[..16]), "5f4dcc3b5aa765d61d8327deb882cf99");
        // Deterministic and length-honouring.
        assert_eq!(k.len(), 32);
        assert_eq!(ss::evp_bytes_to_key(b"password", 16), k[..16]);
        assert_eq!(ss::evp_bytes_to_key(b"", 8).len(), 8);
    }

    #[test]
    fn subkey_derivation_is_stable_and_salt_dependent() {
        let master = ss::evp_bytes_to_key(b"pw", 32);
        let a = ss::subkey(&master, &[1u8; 32], 32).unwrap();
        let b = ss::subkey(&master, &[1u8; 32], 32).unwrap();
        let c = ss::subkey(&master, &[2u8; 32], 32).unwrap();
        assert_eq!(a, b, "same salt must give the same subkey");
        assert_ne!(a, c, "a different salt must give a different subkey");
        assert_eq!(a.len(), 32);
        assert_ne!(a, master, "the subkey is not the master key");
    }

    #[test]
    fn the_nonce_counter_carries_like_a_little_endian_integer() {
        let mut n = [0xffu8, 0xff, 0, 0];
        ss::inc_nonce(&mut n);
        assert_eq!(n, [0, 0, 1, 0], "byte 0 carries into byte 1");
    }

    #[test]
    fn the_record_framing_round_trips_through_the_wire_format() {
        let key: Vec<u8> = (0..32).collect();
        let salt = vec![0x5au8; 32];
        let subkey = ss::subkey(&key, &salt, 32).unwrap();

        let mut sealer = ss::Sealer::new(
            Dispatch::by_name("aes-256-gcm", &subkey).unwrap(),
            salt.clone(),
        );
        let mut opener = ss::Opener::new(Dispatch::by_name("aes-256-gcm", &subkey).unwrap());
        // The reader reads the salt off the wire before anything else.
        assert_eq!(sealer.salt(), &salt[..]);

        for payload in [b"a".as_slice(), b"a full segment of payload"] {
            let record = sealer.seal_record(payload).unwrap();
            assert_eq!(
                record.len(),
                opener.length_record_len() + opener.payload_record_len(payload.len())
            );

            let (len_rec, rest) = record.split_at(opener.length_record_len());
            match opener.payload_len(len_rec).unwrap() {
                ss::Record::Payload(n) => assert_eq!(n, payload.len()),
                ss::Record::Eof => panic!("payload {payload:?} was reported as EOF"),
            }
            assert_eq!(opener.payload(rest).unwrap(), payload);

            // The next record must use the next nonce, so a replayed record
            // cannot verify twice.
            let replay = opener.payload(rest);
            assert!(replay.is_err(), "a replayed record was accepted");
        }

        // A zero-length record is how the peer says "done", so an empty
        // payload is not a legitimate record and the reader spells it EOF.
        let eof = sealer.seal_eof().unwrap();
        let (len_rec, _) = eof.split_at(opener.length_record_len());
        assert_eq!(opener.payload_len(len_rec).unwrap(), ss::Record::Eof);
    }

    #[test]
    fn a_tampered_record_fails_authentication() {
        let key = vec![9u8; 32];
        let subkey = ss::subkey(&key, &[3u8; 32], 32).unwrap();
        let mut sealer = ss::Sealer::new(
            Dispatch::by_name("aes-256-gcm", &subkey).unwrap(),
            vec![3u8; 32],
        );
        let mut opener = ss::Opener::new(Dispatch::by_name("aes-256-gcm", &subkey).unwrap());

        let mut record = sealer.seal_record(b"authentic").unwrap();
        let last = record.len() - 1;
        record[last] ^= 1;
        let (len_rec, rest) = record.split_at(opener.length_record_len());
        opener.payload_len(len_rec).unwrap();
        assert!(opener.payload(rest).is_err());
    }

    /// The writer refuses a payload over MAX_CHUNK; the reader must enforce
    /// the same boundary, or a conforming-looking peer could push an
    /// arbitrarily large allocation through an authentic record.
    #[test]
    fn an_over_limit_length_record_is_refused() {
        let key = vec![7u8; 32];
        let subkey = ss::subkey(&key, &[5u8; 32], 32).unwrap();

        // Seal a length record by hand: `Sealer` itself refuses to produce
        // one, which is the boundary this test checks from the other side.
        // The tag is authentic, so a refusal is about the limit, not tampering.
        let mut enc = Dispatch::by_name("aes-256-gcm", &subkey).unwrap();
        let mut len = ((ss::MAX_CHUNK + 1) as u16).to_be_bytes();
        let mut tag = [0u8; 16];
        enc.seal_detached(&mut len, &mut tag).unwrap();
        let mut len_rec = len.to_vec();
        len_rec.extend_from_slice(&tag);
        let mut opener = ss::Opener::new(Dispatch::by_name("aes-256-gcm", &subkey).unwrap());
        assert!(opener.payload_len(&len_rec).is_err());

        // The largest in-boundary length still parses.
        let mut enc = Dispatch::by_name("aes-256-gcm", &subkey).unwrap();
        let mut len = (ss::MAX_CHUNK as u16).to_be_bytes();
        let mut tag = [0u8; 16];
        enc.seal_detached(&mut len, &mut tag).unwrap();
        let mut len_rec = len.to_vec();
        len_rec.extend_from_slice(&tag);
        let mut opener = ss::Opener::new(Dispatch::by_name("aes-256-gcm", &subkey).unwrap());
        assert_eq!(
            opener.payload_len(&len_rec).unwrap(),
            ss::Record::Payload(ss::MAX_CHUNK)
        );
    }

    /// `sub_10017AC88`'s `+114` gate: exactly 64 hex chars on a key_len-32
    /// method — no shorter, no longer, and never on a smaller key.
    #[test]
    fn hex_key_accepts_only_a_64_char_hex_password_on_a_32_byte_method() {
        let pw = b"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
        assert_eq!(pw.len(), 64);
        let pk = ss::hex_key(pw, 32).unwrap();
        assert_eq!(pk[0], 0x01);
        assert_eq!(pk[1], 0x23);
        assert_eq!(pk[31], 0xef);

        // `sodium_hex2bin` is case-insensitive.
        let upper = b"AB".repeat(32);
        assert_eq!(ss::hex_key(&upper, 32).unwrap(), [0xAB; 32]);

        assert!(ss::hex_key(&pw[..62], 32).is_none(), "62 chars");
        assert!(ss::hex_key(&b"zz".repeat(32), 32).is_none(), "non-hex");
        assert!(ss::hex_key(pw, 16).is_none(), "key_len 16 has no +114");
        assert!(ss::hex_key(&pw[..64], 32).is_some());
    }

    /// `sub_10017B458`'s UDP arm: both direction slots carry
    /// `EVP_BytesToKey(md5, lowercase-hex-text)` and `v6+8` stays zeros.
    #[test]
    fn hex_session_udp_derives_evp_bytes_to_key_of_the_lowercase_hex() {
        let pk = [0xABu8; 32];
        let h = ss::HexKeys::udp(&pk);
        assert_eq!(h.prefix, [0u8; 32]);
        assert_eq!(h.enc, h.dec);
        let text = b"ab".repeat(32);
        assert_eq!(&h.enc[..], &ss::evp_bytes_to_key(&text, 32)[..]);
    }

    /// `sub_10017B458`'s TCP arm is `crypto_kx_client_session_keys`:
    /// `BLAKE2b-512(q ‖ client_pk ‖ server_pk)`, client rx `[0..32)`, tx
    /// `[32..64)`. Verified by completing the exchange server-side.
    #[test]
    fn hex_session_tcp_is_a_crypto_kx_client_exchange() {
        use blake2::Digest as _;
        use x25519_dalek::{PublicKey, StaticSecret};

        let server_sk = StaticSecret::from([0x42u8; 32]);
        let server_pk = PublicKey::from(&server_sk);
        let c = ss::HexKeys::tcp(server_pk.as_bytes());
        assert_ne!(c.enc, [0u8; 32]);
        assert_ne!(c.prefix, [0u8; 32]);

        // `crypto_kx_server_session_keys`: q = scalarmult(server_sk,
        // client_pk); the hash inputs are `q ‖ client_pk ‖ server_pk` on
        // both sides and the server's slots are the client's swapped.
        let q = server_sk.diffie_hellman(&PublicKey::from(c.prefix));
        let mut h = blake2::Blake2b512::new();
        h.update(q.as_bytes());
        h.update(c.prefix);
        h.update(server_pk.as_bytes());
        let okm = h.finalize();
        assert_eq!(&c.dec[..], &okm[..32], "client rx = server tx");
        assert_eq!(&c.enc[..], &okm[32..], "client tx = server rx");
    }

    /// `sub_100110228`/`sub_100110978`'s `+114` records: `be32(len)` length
    /// fields, and a packed upper half the reader drains as raw padding.
    #[test]
    fn len_width_four_records_round_trip_and_report_the_skip_field() {
        let key = vec![1u8; 32];
        let subkey = ss::subkey(&key, &[7u8; 32], 32).unwrap();
        let mut sealer = ss::Sealer::with_len_width(
            Dispatch::by_name("aes-256-gcm", &subkey).unwrap(),
            vec![7u8; 32],
            ss::MAX_CHUNK,
            4,
        );
        let mut opener = ss::Opener::with_len_width(
            Dispatch::by_name("aes-256-gcm", &subkey).unwrap(),
            ss::MAX_CHUNK,
            4,
        );
        assert_eq!(opener.length_record_len(), 4 + 16);

        let record = sealer.seal_record(b"payload").unwrap();
        let (len_rec, rest) = record.split_at(opener.length_record_len());
        match opener.payload_len(len_rec).unwrap() {
            ss::Record::Payload(n) => assert_eq!(n, 7),
            ss::Record::Eof => panic!("payload reported as EOF"),
        }
        assert_eq!(opener.take_skip(), 0, "the writer's hi field stays 0");
        assert_eq!(opener.payload(rest).unwrap(), b"payload");

        // A peer record whose `be32` packs `pad<<16 | len` reports the pad
        // for a raw drain before the payload. `seal_raw` stages a peer's
        // hand-built length field on the same nonce schedule.
        let peer_len = sealer.seal_raw(&((3u32 << 16) | 5).to_be_bytes()).unwrap();
        let peer_pay = sealer.seal_raw(b"12345").unwrap();
        match opener.payload_len(&peer_len).unwrap() {
            ss::Record::Payload(n) => assert_eq!(n, 5),
            ss::Record::Eof => panic!(),
        }
        assert_eq!(opener.take_skip(), 3);
        assert_eq!(opener.payload(&peer_pay).unwrap(), b"12345");

        // `hi >= 0x201` drops the skip, per `sub_100110978`'s bound.
        let peer_len = sealer
            .seal_raw(&((0x205u32 << 16) | 1).to_be_bytes())
            .unwrap();
        let peer_pay = sealer.seal_raw(b"X").unwrap();
        match opener.payload_len(&peer_len).unwrap() {
            ss::Record::Payload(n) => assert_eq!(n, 1),
            ss::Record::Eof => panic!(),
        }
        assert_eq!(opener.take_skip(), 0);
        assert_eq!(opener.payload(&peer_pay).unwrap(), b"X");
    }

    #[test]
    fn a_wrong_password_cannot_decrypt() {
        let right = ss::subkey(&ss::evp_bytes_to_key(b"right", 32), &[0u8; 32], 32).unwrap();
        let wrong = ss::subkey(&ss::evp_bytes_to_key(b"wrong", 32), &[0u8; 32], 32).unwrap();
        assert_ne!(right, wrong);

        let mut sealer = ss::Sealer::new(
            Dispatch::by_name("aes-256-gcm", &right).unwrap(),
            vec![0u8; 32],
        );
        let mut opener = ss::Opener::new(Dispatch::by_name("aes-256-gcm", &wrong).unwrap());
        let record = sealer.seal_record(b"secret").unwrap();
        let (len_rec, _) = record.split_at(opener.length_record_len());
        assert!(opener.payload_len(len_rec).is_err());
    }

    /// Interop with an implementation that is not this one: `scripts/interop.sh`
    /// builds and starts a Shadowsocks AEAD server written in Go, then runs this
    /// test against it. The vectors above prove the primitives agree; this proves
    /// the whole framing - salt, subkey, record boundaries, both counters - is
    /// what a different SS implementation expects on the wire.
    #[test]
    #[ignore = "needs the Go server: run scripts/interop.sh"]
    fn interops_with_the_go_shadowsocks_server() {
        use std::io::{Read, Write};

        fn read_record(opener: &mut ss::Opener, tcp: &mut std::net::TcpStream) -> Vec<u8> {
            let mut len_rec = vec![0u8; opener.length_record_len()];
            tcp.read_exact(&mut len_rec).expect("length record");
            let n = match opener.payload_len(&len_rec).expect("open length record") {
                ss::Record::Payload(n) => n,
                ss::Record::Eof => return Vec::new(),
            };
            let mut pay = vec![0u8; opener.payload_record_len(n)];
            tcp.read_exact(&mut pay).expect("payload record");
            opener.payload(&pay).expect("open payload record")
        }

        let addr = std::env::var("SHADOWCORE_SS_INTEROP")
            .expect("set SHADOWCORE_SS_INTEROP=host:port (scripts/interop.sh does)");
        // The script runs this once per cipher family, so both are checked
        // against the Go side rather than only the first.
        let method = std::env::var("SHADOWCORE_SS_METHOD").unwrap_or_else(|_| "aes-256-gcm".into());
        let master = ss::evp_bytes_to_key(b"shadowcore-interop", 32);

        let mut tcp = std::net::TcpStream::connect(&addr).expect("connect to the Go server");

        // Client direction: its own salt, then the address header and payload
        // in the first record, which is how SS carries the request line.
        let salt = vec![0x11u8; 32];
        let subkey = ss::subkey(&master, &salt, 32).expect("subkey");
        let mut sealer =
            ss::Sealer::new(Dispatch::by_name(&method, &subkey).expect("cipher"), salt);
        let mut request = crate::socks::encode_addr("example.com:443").expect("encode");
        request.extend_from_slice(b"ping");
        tcp.write_all(sealer.salt()).expect("write salt");
        tcp.write_all(&sealer.seal_record(&request).expect("seal"))
            .expect("write record");

        // Server direction: keyed by the salt it chose, not by ours.
        let mut server_salt = [0u8; 32];
        tcp.read_exact(&mut server_salt).expect("server salt");
        let server_subkey = ss::subkey(&master, &server_salt, 32).expect("server subkey");
        let mut opener =
            ss::Opener::new(Dispatch::by_name(&method, &server_subkey).expect("cipher"));

        assert_eq!(
            read_record(&mut opener, &mut tcp),
            b"SHADOWCORE-SS-OK",
            "the Go server did not acknowledge the address header"
        );
        assert_eq!(
            read_record(&mut opener, &mut tcp),
            b"ping",
            "the Go server did not echo the first payload"
        );

        // A second record, so both directions have advanced their counters and
        // a nonce desync would show up here rather than in production.
        tcp.write_all(&sealer.seal_record(b"second record").expect("seal"))
            .expect("write");
        assert_eq!(read_record(&mut opener, &mut tcp), b"second record");
    }

    #[test]
    fn an_oversized_record_is_refused_rather_than_split() {
        let subkey = ss::subkey(&[1u8; 32], &[1u8; 32], 32).unwrap();
        let mut sealer = ss::Sealer::new(
            Dispatch::by_name("aes-256-gcm", &subkey).unwrap(),
            vec![1u8; 32],
        );
        assert!(sealer.seal_record(&vec![0u8; ss::MAX_CHUNK + 1]).is_err());
        assert!(sealer.seal_record(&vec![0u8; ss::MAX_CHUNK]).is_ok());
    }

    /// The shipped engine and the independent one must agree, in both
    /// directions, on every method and a range of lengths.
    ///
    /// Each library passing its own vectors only shows it is self-consistent.
    /// This is the check that the two disagree nowhere on the record shapes the
    /// backend actually produces, including the empty and non-block-aligned
    /// ones, and that a tag from one is accepted by the other.
    #[test]
    fn the_two_engines_interoperate() {
        let key = [0x11u8; 32];
        let short_key = [0x22u8; 16];

        struct Pair {
            shipped: Box<dyn Aead>,
            oracle: Box<dyn Aead>,
        }
        let pairs = [
            (
                "aes-128-gcm",
                Pair {
                    shipped: aes128gcm_new(&short_key).expect("shipped aes-128"),
                    oracle: rustcrypto::Aes128GcmCipher::new(&short_key).expect("oracle aes-128"),
                },
            ),
            (
                "aes-256-gcm",
                Pair {
                    shipped: aes256gcm_new(&key).expect("shipped aes-256"),
                    oracle: rustcrypto::Aes256GcmCipher::new(&key).expect("oracle aes-256"),
                },
            ),
            (
                "chacha20-ietf-poly1305",
                Pair {
                    shipped: chacha20_new(&key).expect("shipped chacha20"),
                    oracle: rustcrypto::ChaCha20Cipher::new(&key).expect("oracle chacha20"),
                },
            ),
        ];

        let mut nonce = [0u8; 12];
        let aad = b"\x3f\xff";
        for (name, pair) in &pairs {
            assert_eq!(
                pair.shipped.key_len(),
                pair.oracle.key_len(),
                "{name} key len"
            );
            assert_eq!(
                pair.shipped.tag_len(),
                pair.oracle.tag_len(),
                "{name} tag len"
            );
            for len in [0usize, 1, 2, 15, 16, 17, 255, 4096, ss::MAX_CHUNK] {
                let plain: Vec<u8> = (0..len).map(|i| (i * 7 + 3) as u8).collect();
                for i in 0..4u64 {
                    nonce[0..8].copy_from_slice(&i.to_le_bytes());

                    let by_shipped = pair
                        .shipped
                        .seal_aad(&nonce, aad, &plain)
                        .unwrap_or_else(|e| panic!("{name} seal at len {len}: {e}"));
                    let by_oracle = pair
                        .oracle
                        .seal_aad(&nonce, aad, &plain)
                        .unwrap_or_else(|e| panic!("{name} oracle seal at len {len}: {e}"));
                    assert_eq!(by_shipped, by_oracle, "{name} ciphertext at len {len}");

                    // Each engine accepts the other's tag.
                    assert_eq!(
                        pair.oracle.open_aad(&nonce, aad, &by_shipped).unwrap(),
                        Some(plain.clone()),
                        "{name} oracle opening the shipped tag at len {len}"
                    );
                    assert_eq!(
                        pair.shipped.open_aad(&nonce, aad, &by_oracle).unwrap(),
                        Some(plain.clone()),
                        "{name} shipped opening the oracle tag at len {len}"
                    );

                    // And a flipped bit is refused rather than returned.
                    let mut tampered = by_shipped.clone();
                    tampered[len / 2] ^= 0x01;
                    assert_eq!(
                        pair.oracle.open_aad(&nonce, aad, &tampered).unwrap(),
                        None,
                        "{name} accepted a tampered record at len {len}"
                    );
                    assert_eq!(
                        pair.shipped.open_aad(&nonce, aad, &tampered).unwrap(),
                        None,
                        "{name} accepted a tampered record at len {len}"
                    );
                }
            }
        }
    }

    /// AEAD throughput of the engine that ships, next to the pure-Rust one it
    /// replaced, on the same machine, record shape and trait calls.
    ///
    /// The point is not the absolute number: it is that a backend choice made on
    /// "it compiles and it is pure Rust" can cost a large factor, and only a
    /// measurement shows which side of that we are on. Both rows go through
    /// `Aead::seal_aad`, so the difference is the engine and nothing else.
    /// Ignored by default.
    #[test]
    #[ignore = "benchmark; run with --release --ignored"]
    fn bench_aead_throughput_against_ring() {
        use std::time::Instant;

        const RECORD: usize = 16 * 1024;
        const REPEATS: usize = 600;
        const AAD: &[u8] = b"\x3f\xff";

        fn rate(bytes: usize, took: std::time::Duration) -> f64 {
            bytes as f64 / took.as_secs_f64() / 1048576.0
        }

        /// Run `REPEATS` records of `RECORD` bytes through one cipher.
        fn timed(cipher: &dyn Aead) -> f64 {
            let record = vec![0x5au8; RECORD];
            let mut nonce = [0u8; 12];
            let t = Instant::now();
            for i in 0..REPEATS {
                nonce[0..8].copy_from_slice(&(i as u64).to_le_bytes());
                let sealed = cipher.seal_aad(&nonce, AAD, &record).expect("seal");
                assert_eq!(sealed.len(), RECORD + cipher.tag_len());
            }
            rate(RECORD * REPEATS, t.elapsed())
        }

        let key = [7u8; 32];
        println!(
            "  shipped    aes-256-gcm  {:8.1} MiB/s",
            timed(&*aes256gcm_new(&key).expect("aes-256-gcm"))
        );
        println!(
            "  rustcrypto aes-256-gcm  {:8.1} MiB/s",
            timed(&*rustcrypto::Aes256GcmCipher::new(&key).expect("aes-256-gcm"))
        );
        println!(
            "  shipped    chacha20     {:8.1} MiB/s",
            timed(&*chacha20_new(&key).expect("chacha20"))
        );
        println!(
            "  rustcrypto chacha20     {:8.1} MiB/s",
            timed(&*rustcrypto::ChaCha20Cipher::new(&key).expect("chacha20"))
        );
    }

    /// AEAD bench in the same 口径 as the reverse-engineering harness that measures
    /// the original engine (`ShadowRocket/analysis/ptcall`, `bash run.sh bench`):
    /// 16 KiB and 1364-byte records, empty AAD, median of `RUNS`, and the same three
    /// columns (ns/record, MiB/s, CPU-s/GiB). Numbers from the two sides are only
    /// comparable if they are produced the same way.
    ///
    /// One口径 detail matters more than the rest: the original dispatcher reaches
    /// `crypto_aead_aes256gcm_encrypt` once per record, and that wrapper runs
    /// `beforenm` (a full AES key schedule) every time. So the `rebuild` rows below
    /// exist: they re-create the cipher per record, which is what the original path
    /// actually pays, and they are a different number from the reusing rows.
    /// Ignored by default.
    #[test]
    #[ignore = "benchmark; run with --release --ignored"]
    fn bench_aead_ptcall_metric() {
        use std::time::Instant;

        const RUNS: usize = 5;

        #[cfg(unix)]
        fn cpu_seconds() -> f64 {
            let mut ru: libc::rusage = unsafe { std::mem::zeroed() };
            unsafe { libc::getrusage(libc::RUSAGE_SELF, &mut ru) };
            ru.ru_utime.tv_sec as f64
                + ru.ru_utime.tv_usec as f64 / 1e6
                + ru.ru_stime.tv_sec as f64
                + ru.ru_stime.tv_usec as f64 / 1e6
        }

        #[cfg(windows)]
        fn cpu_seconds() -> f64 {
            use windows_sys::Win32::Foundation::FILETIME;
            use windows_sys::Win32::System::Threading::{GetCurrentProcess, GetProcessTimes};
            let zero = FILETIME {
                dwLowDateTime: 0,
                dwHighDateTime: 0,
            };
            let (mut created, mut ended, mut kernel, mut user) = (zero, zero, zero, zero);
            let ok = unsafe {
                GetProcessTimes(
                    GetCurrentProcess(),
                    &mut created,
                    &mut ended,
                    &mut kernel,
                    &mut user,
                )
            };
            assert_ne!(
                ok,
                0,
                "GetProcessTimes: {}",
                std::io::Error::last_os_error()
            );
            let ticks = |t: FILETIME| ((t.dwHighDateTime as u64) << 32) | t.dwLowDateTime as u64;
            (ticks(kernel) + ticks(user)) as f64 / 10_000_000.0
        }

        /// -> (median ns/record, median MiB/s, median CPU-s/GiB)
        fn measure(
            record: usize,
            iters: usize,
            rebuild: bool,
            mut make: impl FnMut() -> Box<dyn Aead>,
        ) -> (f64, f64, f64) {
            let buf = vec![0x5au8; record];
            let nonce = [7u8; 12];
            let mut ns = Vec::with_capacity(RUNS);
            let mut cpu = Vec::with_capacity(RUNS);
            for _ in 0..RUNS {
                let mut cipher = make();
                for _ in 0..64 {
                    let _ = cipher.seal_aad(&nonce, &[], &buf).expect("seal");
                }
                let c0 = cpu_seconds();
                let t = Instant::now();
                for _ in 0..iters {
                    if rebuild {
                        cipher = make();
                    }
                    let sealed = cipher.seal_aad(&nonce, &[], &buf).expect("seal");
                    assert_eq!(sealed.len(), record + cipher.tag_len());
                }
                ns.push(t.elapsed().as_secs_f64() / iters as f64 * 1e9);
                cpu.push((cpu_seconds() - c0) / (record * iters) as f64 * 1073741824.0);
            }
            ns.sort_by(|a, b| a.partial_cmp(b).unwrap());
            cpu.sort_by(|a, b| a.partial_cmp(b).unwrap());
            let med_ns = ns[RUNS / 2];
            let mib = record as f64 / (med_ns / 1e9) / 1048576.0;
            (med_ns, mib, cpu[RUNS / 2])
        }

        let key = [7u8; 32];
        for (record, iters) in [(16384usize, 20_000usize), (1364, 200_000)] {
            println!("  record {record} B, empty AAD, median of {RUNS}");
            let rows: [(&str, fn(&[u8]) -> Result<Box<dyn Aead>, String>, bool); 6] = [
                ("shipped    aes-256-gcm reuse", aes256gcm_new, false),
                ("shipped    aes-256-gcm per-record", aes256gcm_new, true),
                (
                    "rustcrypto aes-256-gcm reuse",
                    rustcrypto::Aes256GcmCipher::new,
                    false,
                ),
                (
                    "rustcrypto aes-256-gcm per-record",
                    rustcrypto::Aes256GcmCipher::new,
                    true,
                ),
                ("shipped    chacha20    reuse", chacha20_new, false),
                (
                    "rustcrypto chacha20    reuse",
                    rustcrypto::ChaCha20Cipher::new,
                    false,
                ),
            ];
            for (name, ctor, rebuild) in rows {
                let Ok(cipher) = ctor(&key) else { continue };
                let tag = cipher.tag_len();
                assert_eq!(tag, 16, "{name} must be an AEAD with a 16-byte tag");
                let (ns, mib, cpu) = measure(record, iters, rebuild, || ctor(&key).unwrap());
                println!("    {name:34} {ns:9.0} ns  {mib:8.1} MiB/s  {cpu:6.2} CPU-s/GiB");
            }
        }
    }

    mod s2022 {
        use super::ss2022::*;
        use super::*;
        use md5::Digest as _;

        const AES256: &str = "2022-blake3-aes-256-gcm";
        const AES128: &str = "2022-blake3-aes-128-gcm";
        const CHACHA: &str = "2022-blake3-chacha20-poly1305";

        fn b64(data: &[u8]) -> String {
            const T: &[u8] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
            let mut s = String::new();
            for c in data.chunks(3) {
                let n = ((c[0] as u32) << 16)
                    | ((*c.get(1).unwrap_or(&0) as u32) << 8)
                    | *c.get(2).unwrap_or(&0) as u32;
                let pad = 3 - c.len();
                for i in 0..4 {
                    s.push(if i >= 4 - pad {
                        '='
                    } else {
                        T[(n >> (18 - 6 * i)) as usize & 63] as char
                    });
                }
            }
            s
        }

        #[test]
        fn base_name_covers_the_three_2022_aliases() {
            assert_eq!(base_name(AES128), Some("aes-128-gcm"));
            assert_eq!(base_name(AES256), Some("aes-256-gcm"));
            assert_eq!(base_name(CHACHA), Some("chacha20-ietf-poly1305"));
            assert_eq!(base_name("aes-256-gcm"), None);
            assert!(is_2022(AES256) && !is_2022("chacha20-poly1305"));
        }

        #[test]
        fn parse_password_splits_the_b64_pair() {
            let psk = [0x11u8; 32];
            let upsk = [0x22u8; 32];
            let k = parse_password(&b64(&psk), 32, AES256);
            assert_eq!(k.psk, psk);
            assert!(k.user_psk.is_none() && k.eih_seed.is_none());

            let k = parse_password(&format!("{}:{}", b64(&psk), b64(&upsk)), 32, AES256);
            assert_eq!(k.user_psk.as_deref(), Some(&upsk[..]));

            // `*a1+112 == 35` — chacha drops the user part entirely.
            let k = parse_password(&format!("{}:{}", b64(&psk), b64(&upsk)), 32, CHACHA);
            assert_eq!(k.psk, psk);
            assert!(k.user_psk.is_none());

            // `sodium_base642bin` failures never reject: the region keeps
            // its calloc zeros and the ctor proceeds (`sub_10017B08C`),
            // and a short decode zero-pads to `cipher+24` bytes.
            let k = parse_password(&b64(&[0x77u8; 16]), 32, AES256);
            let mut padded = vec![0x77u8; 16];
            padded.resize(32, 0);
            assert_eq!(k.psk, padded);
            let k = parse_password("%%%", 32, AES256);
            assert_eq!(k.psk, vec![0u8; 32]);
            assert!(k.user_psk.is_none());
            // A short decode zero-pads; a trailing `:` is no user part.
            let k = parse_password(&format!("{}:", b64(&psk)), 32, AES256);
            assert_eq!(k.psk, psk);
            assert!(k.user_psk.is_none());
        }

        #[test]
        fn blackstone_seed_is_md5_of_the_b64_user_key() {
            let psk = [0x11u8; 32];
            let upsk = [0x22u8; 32];
            let pw = format!("{}:{}#BLACKSTONE", b64(&psk), b64(&upsk));
            let k = parse_password(&pw, 32, AES256);
            let expect = md5::Md5::digest(b64(&upsk).as_bytes());
            assert_eq!(k.eih_seed.as_ref().map(|s| &s[..]), Some(&expect[..]));

            // `+117` without a user key leaves `cipher+118` at calloc
            // zero — `sub_10017AC88`'s `md5(pw‖"_onesocks")` arm runs only
            // for NON-2022 methods (`if (v4)` skips the 21/22/36 remap).
            let k = parse_password(&format!("{}#BLACKSTONE", b64(&psk)), 32, AES256);
            assert_eq!(k.user_psk, None);
            assert_eq!(k.eih_seed, Some([0u8; 16]));

            // Method 35 takes the same zero seed — its `+116` arm is dead.
            let k = parse_password(&format!("{}#BLACKSTONE", b64(&psk)), 32, CHACHA);
            assert_eq!(k.eih_seed, Some([0u8; 16]));

            // Mid-string `#BLACKSTONE` is literal — only the last
            // eleven bytes are the marker, and only when the whole
            // password is ≥ twelve bytes (`sub_10017AC88`).
            let bad = format!("{}#BLACKSTONE{}", b64(&psk), b64(&upsk));
            assert_eq!(parse_password(&bad, 32, AES256).psk, vec![0u8; 32]);
            let k = parse_password("#BLACKSTONE", 32, AES256);
            assert_eq!(k.psk, vec![0u8; 32]);
            assert!(k.eih_seed.is_none());
        }

        #[test]
        fn session_subkey_is_blake3_derive_key() {
            let psk = [0xabu8; 32];
            let salt = [0xcdu8; 32];
            let sub = session_subkey(&psk, &salt, 32);
            let mut h = blake3::Hasher::new_derive_key("shadowsocks 2022 session subkey");
            h.update(&psk);
            h.update(&salt);
            let mut expect = [0u8; 32];
            h.finalize_xof().fill(&mut expect);
            assert_eq!(sub, expect);
            // A different context — the identity subkey — must disagree.
            assert_ne!(sub, identity_subkey(&psk, &salt, 32));
        }

        #[test]
        fn ecb_block_matches_aes128_kat() {
            // FIPS-197 AES-128 encrypt example.
            let key = unhex("000102030405060708090a0b0c0d0e0f");
            let pt = unhex("00112233445566778899aabbccddeeff");
            let mut arr = [0u8; 16];
            arr.copy_from_slice(&pt);
            ecb_block(&key, &mut arr, false).unwrap();
            assert_eq!(&arr[..], &unhex("69c4e0d86a7b0430d8cdb78070b4c55a")[..]);
            ecb_block(&key, &mut arr, true).unwrap();
            assert_eq!(&arr[..], &pt[..]);
        }

        #[test]
        fn request_head_layout() {
            let h = request_head(None, 0x1122334455667788, 0x3456);
            assert_eq!(h.len(), 11);
            assert_eq!(h[0], 0);
            assert_eq!(&h[1..9], &0x1122334455667788u64.to_be_bytes());
            assert_eq!(&h[9..11], &0x3456u16.to_be_bytes());
            let h = request_head(Some(&[0x5au8; 16]), 1, 5);
            assert_eq!(h.len(), 27);
            assert_eq!(&h[9..11], &5u16.to_be_bytes());
            assert_eq!(&h[11..], &[0x5au8; 16]);
        }

        #[test]
        fn response_head_reads_the_trailing_u16() {
            // `0C1808` consumes 1‖8‖saltlen‖2 — the len field sits at the
            // tail of the `key_len + 11` plaintext (`sub_100110978`).
            for key_len in [16usize, 32] {
                let mut pt = vec![0u8; key_len + 11];
                pt[0] = 1;
                pt[1..9].copy_from_slice(&1_700_000_000u64.to_be_bytes());
                pt[key_len + 9] = 0x12;
                pt[key_len + 10] = 0x34;
                assert_eq!(response_head(&pt, key_len).unwrap(), 0x1234);
            }
            assert!(response_head(&[0u8; 10], 16).is_err());
        }

        #[test]
        fn udp_aes_datagram_roundtrips_through_the_binary_shape() {
            // Simulate the server half of `sub_100110608` — decrypt the
            // client datagram by hand, then answer in the response shape,
            // and check the client `open` unwraps it.
            let psk = [0x31u8; 32];
            let mut keys = parse_password(&b64(&psk), 32, AES256);
            keys.eih_seed = Some([0x77; 16]);
            let mut cli = UdpSession::new(AES256, &keys, 32, [9u8; 8]).unwrap();
            let wire = cli
                .seal(b"\x03\x0bexample.com\x00\x50hello", 1_700_000_000)
                .unwrap();

            // Server: ECB-decrypt block0 → salt‖counter → subkey → open.
            let mut block0 = [0u8; 16];
            block0.copy_from_slice(&wire[..16]);
            ecb_block(&psk, &mut block0, true).unwrap();
            assert_eq!(&block0[..8], &[9u8; 8]);
            assert_eq!(u64::from_be_bytes(block0[8..].try_into().unwrap()), 0);
            let sub = session_subkey(&psk, &block0[..8], 32);
            let mut srv = Dispatch::by_name("aes-256-gcm", &sub).unwrap();
            srv.set_iv(&block0[4..16]).unwrap();
            let pt = srv.open(&wire[16..]).unwrap().expect("tag");
            assert_eq!(pt[0], 0);
            assert_eq!(&pt[1..9], &1_700_000_000u64.to_be_bytes());
            assert_eq!(&pt[9..11], &[0, 0]);
            assert_eq!(&pt[11..27], &[0x77; 16]); // +117 seed
            assert_eq!(&pt[27..], b"\x03\x0bexample.com\x00\x50hello");

            // Server answer: `[1][time8][echo8][padlen][pad][payload]`.
            let mut resp_pt = vec![1u8];
            resp_pt.extend_from_slice(&1_700_000_001u64.to_be_bytes());
            resp_pt.extend_from_slice(&[0u8; 8]);
            resp_pt.extend_from_slice(&2u16.to_be_bytes());
            resp_pt.extend_from_slice(&[0xaa, 0xbb]);
            resp_pt.extend_from_slice(b"\x03\x0bexample.com\x00\x50world");
            let mut srv2 = Dispatch::by_name("aes-256-gcm", &sub).unwrap();
            srv2.set_iv(&block0[4..16]).unwrap();
            let mut resp = block0.to_vec();
            resp.extend_from_slice(&srv2.seal(&resp_pt).unwrap());
            let mut mask = [0u8; 16];
            mask.copy_from_slice(&resp[..16]);
            ecb_block(&psk, &mut mask, false).unwrap();
            resp[..16].copy_from_slice(&mask);

            let plain = cli.open(&resp, 1_700_000_010).unwrap().expect("open");
            assert_eq!(&plain, b"\x03\x0bexample.com\x00\x50world");
            // The ±31 s window (`v25 >= 0x1F`) drops a stale stamp.
            assert!(cli.open(&resp, 1_700_000_001 + 31).unwrap().is_none());
        }

        #[test]
        fn udp_aes_dual_key_puts_eid_between_block0_and_aead() {
            let psk = [0x31u8; 32];
            let upsk = [0x32u8; 32];
            let keys = parse_password(&format!("{}:{}", b64(&psk), b64(&upsk)), 32, AES256);
            let mut cli = UdpSession::new(AES256, &keys, 32, [9u8; 8]).unwrap();
            let wire = cli.seal(b"payload", 1_700_000_000).unwrap();
            // block0 ‖ eid16 ‖ aead — eid = ecb(psk, hash(upsk) ⊕ block0pt).
            let mut block0 = [0u8; 16];
            block0.copy_from_slice(&wire[..16]);
            ecb_block(&psk, &mut block0, true).unwrap();
            let mut eid = user_hash(&upsk);
            for (b, m) in eid.iter_mut().zip(block0.iter()) {
                *b ^= m;
            }
            ecb_block(&psk, &mut eid, false).unwrap();
            assert_eq!(&wire[16..32], &eid);
            // Subkey is keyed by the user psk under +116.
            let sub = session_subkey(&upsk, &block0[..8], 32);
            let mut srv = Dispatch::by_name("aes-256-gcm", &sub).unwrap();
            srv.set_iv(&block0[4..16]).unwrap();
            let pt = srv.open(&wire[32..]).unwrap().expect("tag");
            assert_eq!(&pt[11..], b"payload");
        }

        #[test]
        fn udp_chacha_prefix_is_keyed_xof_not_ecb() {
            let psk = [0x55u8; 32];
            let keys = parse_password(&b64(&psk), 32, CHACHA);
            let mut cli = UdpSession::new(CHACHA, &keys, 32, [0u8; 8]).unwrap();
            // The ctor draws salt8 from the keyed XOF — deterministic.
            let h = blake3::Hasher::new_keyed(&psk);
            let mut expect_salt = [0u8; 8];
            h.finalize_xof().fill(&mut expect_salt);
            let wire = cli.seal(b"ping", 1_700_000_000).unwrap();
            let mut pad = [0u8; 24];
            let mut r = h.finalize_xof();
            r.set_position(8);
            r.fill(&mut pad);
            assert_eq!(&wire[..24], &pad[..]);
            assert_ne!(&wire[..8], &expect_salt[..]); // pad, not the session salt
                                                      // `sub_1000049B8` = xchacha20-poly1305, nonce = the wire pad;
                                                      // the sealed inner leads with `salt8‖counter_be8`.
            let sub = session_subkey(&psk, &expect_salt, 32);
            let mut d = Dispatch::by_name("xchacha20-ietf-poly1305", &sub).unwrap();
            d.set_iv(&pad).unwrap();
            let pt = d.open(&wire[24..]).unwrap().expect("tag");
            assert_eq!(&pt[..8], &expect_salt);
            assert_eq!(&pt[8..16], &0u64.to_be_bytes());
            assert_eq!(pt[16], 0);
            assert_eq!(&pt[17..25], &1_700_000_000u64.to_be_bytes());
            assert_eq!(&pt[25..27], &[0, 0]);
            assert_eq!(&pt[27..], b"ping");
        }
    }
}
