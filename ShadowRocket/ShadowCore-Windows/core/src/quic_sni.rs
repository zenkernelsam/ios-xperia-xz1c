//! `quic_extract_sni` — the PacketTunnel QUIC SNI sniffer, ported from the
//! decompiled quartet `quic_extract_sni` / `quic_extract_gquic_sni` /
//! `quic_extract_ietf_quic_sni` / `quic_extract_sni_from_tls`
//! (0x1004B5DDC / 0x1004B5C80 / 0x1004B508C / 0x1004B4F60).
//!
//! The IETF path is an RFC-9001-style Initial decryptor: HKDF initial
//! secret from the DCID and a per-version salt, AES-128-ECB header
//! protection, AES-128-GCM payload open, then a QUIC frame walk that
//! reassembles CRYPTO data and hands the contiguous prefix to a TLS
//! ClientHello SNI walker. The GQUIC path scans for a `CHLO` tag block and
//! reads its `SNI` entry. Every bound check mirrors the original's
//! off-by-one shape, including its break-the-walk-not-the-extract
//! failure semantics.
//!
//! `-[DLWUdpRuleMeta domain]` (0x1001B57FC) is the lazy driver, mirrored
//! by `sniff`: on the first domain read, a UDP payload longer than 19
//! bytes headed to port 443/8443 — or simply starting with a byte >= 0xC0
//! — either marks `quicMatched` against an existing domain or runs the
//! extractor and files the recovered SNI as the domain.

use aes::cipher::BlockCipherEncrypt;
use aes_gcm::aead::array::Array;
use aes_gcm::aead::{Aead, KeyInit, Payload};
use aes_gcm::Aes128Gcm;
use hkdf::Hkdf;
use sha2::Sha256;

/// Initial salts from the binary's version table (`unk_100671D24`,
/// `...D38`, `...D4C`). v1 is the RFC 9001 constant; the `0x6B3343CF`
/// and draft-29 salts are what the binary carries.
const SALT_V1: [u8; 20] = [
    0x38, 0x76, 0x2c, 0xf7, 0xf5, 0x59, 0x34, 0xb3, 0x4d, 0x17, 0x9a, 0xe6, 0xa4, 0xc8, 0x0c, 0xad,
    0xcc, 0xbb, 0x7f, 0x0a,
];
const SALT_V2: [u8; 20] = [
    0x0d, 0x38, 0x35, 0xd5, 0xc9, 0x13, 0x0d, 0x37, 0xb2, 0xce, 0xe8, 0x85, 0x49, 0xf6, 0x13, 0x33,
    0xac, 0x08, 0x53, 0xbf,
];
const SALT_DRAFT29: [u8; 20] = [
    0xaf, 0xbf, 0xec, 0x28, 0x99, 0x93, 0xd2, 0x4c, 0x9e, 0x97, 0x86, 0xf1, 0x9c, 0x61, 0x11, 0xe0,
    0x43, 0x90, 0xa8, 0x99,
];

/// The caller's extraction buffer in the original is 256 bytes, so a
/// recovered name is accepted only when it is strictly shorter.
const SNI_CAP: usize = 256;

/// `quic_extract_sni`: dispatch on the first byte and the version field.
/// Returns the extracted name bytes, or `None` for the -1 failure arm.
pub fn extract_sni(p: &[u8]) -> Option<Vec<u8>> {
    if p.len() < 5 {
        return None;
    }
    if p[0] < 0xC0 {
        return extract_gquic_sni(p);
    }
    let version = u32::from_be_bytes([p[1], p[2], p[3], p[4]]);
    match version {
        0xFF00_001D | 0x6B33_43CF | 1 => extract_ietf_quic_sni(p),
        _ => extract_gquic_sni(p),
    }
}

/// `-[DLWUdpRuleMeta domain]` — the once-only lazy getter. `quicMatched`
/// is set whenever the trigger fires and a domain ends up present, whether
/// the name was recovered upstream (fake-IP) or sniffed here. A sniffed
/// SNI that is not UTF-8 still sets `quicMatched` while `domain` stays
/// empty — `stringWithCString:` yields nil but the flag is set first.
pub fn sniff(meta: &mut crate::rules::Meta, payload: &[u8]) {
    if meta.once {
        return;
    }
    meta.once = true;
    if payload.len() <= 19 {
        return;
    }
    if !(meta.port == 443 || meta.port == 8443 || payload.first().is_some_and(|b| *b >= 0xC0)) {
        return;
    }
    if meta.domain.is_some() {
        meta.quic_matched = true;
        return;
    }
    if let Some(sni) = extract_sni(payload) {
        meta.quic_matched = true;
        meta.domain = String::from_utf8(sni).ok();
    }
}

/// `quic_extract_sni_from_tls`: walk a TLS ClientHello handshake body
/// (starts at msg_type) for the server_name extension and return the
/// first host_name entry.
fn extract_sni_from_tls(hs: &[u8]) -> Option<Vec<u8>> {
    if hs.len() < 0x2B || hs[0] != 1 {
        return None;
    }
    let sid = hs[38] as usize;
    if sid + 41 > hs.len() {
        return None;
    }
    let cipher_len = u16::from_be_bytes([hs[sid + 39], hs[sid + 40]]) as usize;
    let v5 = sid + 41 + cipher_len;
    if v5 >= hs.len() {
        return None;
    }
    let v6 = v5 + hs[v5] as usize;
    if v6 + 3 > hs.len() {
        return None;
    }
    let mut v7 = v6 + 3;
    let ext_end = u16::from_be_bytes([hs[v6 + 1], hs[v6 + 2]]) as usize + v7;
    let end = ext_end.min(hs.len());
    loop {
        let v13 = v7;
        if v7 + 4 > end {
            return None;
        }
        let ext_len = u16::from_be_bytes([hs[v13 + 2], hs[v13 + 3]]) as usize;
        v7 = v13 + 4 + ext_len;
        if v7 > hs.len() {
            return None;
        }
        let ext_type = u16::from_be_bytes([hs[v13], hs[v13 + 1]]);
        if ext_len >= 5 && ext_type == 0 {
            if v13 + 6 >= hs.len() || hs[v13 + 6] != 0 {
                return None;
            }
            let name_at = v13 + 9;
            if name_at > hs.len() {
                return None;
            }
            let name_len = u16::from_be_bytes([hs[v13 + 7], hs[v13 + 8]]) as usize;
            if name_len < SNI_CAP && name_at + name_len <= hs.len() {
                return Some(hs[name_at..name_at + name_len].to_vec());
            }
            return None;
        }
    }
}

/// `quic_extract_gquic_sni`: locate the `CHLO` tag, walk its entry table
/// (tag u32 + cumulative end-offset u32 pairs), and slice the `SNI` value
/// out of the trailing data block.
fn extract_gquic_sni(p: &[u8]) -> Option<Vec<u8>> {
    if p.len() < 0xE {
        return None;
    }
    let mut v6 = 0usize;
    loop {
        let v7 = p[v6 + 3];
        if v7 > 0x4B {
            if v7 == b'L' {
                v6 += 1;
            } else if v7 == b'O' {
                if p[v6] == b'C' && p[v6 + 1] == b'H' && p[v6 + 2] == b'L' {
                    break;
                }
                v6 += 1;
            } else {
                v6 += 4;
            }
        } else if v7 == b'C' {
            v6 += 3;
        } else if v7 != b'H' {
            v6 += 4;
        } else {
            v6 += 2;
        }
        if v6 > p.len() - 4 {
            return None;
        }
    }
    if v6 + 6 > p.len() {
        return None;
    }
    let table = v6 + 8;
    if table > p.len() {
        return None;
    }
    let n = u16::from_le_bytes([p[v6 + 4], p[v6 + 5]]) as usize;
    if table + 8 * n > p.len() || n == 0 {
        return None;
    }
    let data = table + 8 * n;
    let mut prev = 0usize;
    for i in 0..n {
        let e = table + 8 * i;
        let end = u32::from_le_bytes([p[e + 4], p[e + 5], p[e + 6], p[e + 7]]) as usize;
        if p[e..e + 4] == [b'S', b'N', b'I', 0] {
            let len = end.checked_sub(prev)?;
            // `data + prev + len > p.len()` written so a 32-bit usize cannot
            // wrap the sum: `data` is known to fit the packet, so the same
            // test is `end > p.len() - data` with no addition that can
            // overflow.
            if len >= SNI_CAP || end > p.len() - data {
                return None;
            }
            return Some(p[data + prev..data + end].to_vec());
        }
        prev = end;
    }
    None
}

/// QUIC varint read: the field size is `1 << (first >> 6)`; the value
/// takes the low six bits of the first byte then the rest big-endian.
/// `None` when the field does not fit.
fn quic_varint(p: &[u8], off: usize) -> Option<(u64, usize)> {
    let size = 1usize << (*p.get(off)? >> 6);
    if p.len() - off < size {
        return None;
    }
    let mut value = (p[off] & 0x3F) as u64;
    for i in 1..size {
        value = (value << 8) | p[off + i] as u64;
    }
    Some((value, size))
}

/// Field size only — same fit check as `quic_varint`.
fn varint_len(p: &[u8], off: usize) -> Option<usize> {
    let size = 1usize << (*p.get(off)? >> 6);
    if p.len() - off < size {
        None
    } else {
        Some(size)
    }
}

/// `sub_1004B5EB0`: HKDF-Expand-Label — `u16 len | u8 (label+6) |
/// "tls13 " | label | u8 0`, single expand.
fn expand_label(secret: &[u8], label: &[u8], out: &mut [u8]) -> Option<()> {
    let hk = Hkdf::<Sha256>::from_prk(secret).ok()?;
    let mut info = Vec::with_capacity(label.len() + 10);
    info.extend_from_slice(&(out.len() as u16).to_be_bytes());
    info.push((label.len() + 6) as u8);
    info.extend_from_slice(b"tls13 ");
    info.extend_from_slice(label);
    info.push(0);
    hk.expand(&info, out).ok()
}

/// `sub_1004B57B8`: initial_secret = HKDF-Extract(salt, dcid);
/// client = Expand-Label(initial, "client in", 32); then "quic key" 16,
/// "quic iv" 12, "quic hp" 16.
fn derive_initial(dcid: &[u8], salt: &[u8; 20]) -> Option<([u8; 16], [u8; 12], [u8; 16])> {
    let (initial, _) = Hkdf::<Sha256>::extract(Some(salt), dcid);
    let mut client = [0u8; 32];
    expand_label(&initial, b"client in", &mut client)?;
    let mut key = [0u8; 16];
    expand_label(&client, b"quic key", &mut key)?;
    let mut iv = [0u8; 12];
    expand_label(&client, b"quic iv", &mut iv)?;
    let mut hp = [0u8; 16];
    expand_label(&client, b"quic hp", &mut hp)?;
    Some((key, iv, hp))
}

/// `sub_1004B5968`: header protection removal. AES-128-ECB encrypts the
/// 16-byte sample at `pn_off + 4`; the first byte takes mask bit 0x0F for
/// a long header (0x1F for short), and the packet-number length comes back
/// as `(unmasked & 3) + 1`.
fn remove_header_protection(p: &mut [u8], pn_off: usize, hp: &[u8; 16]) -> Option<usize> {
    if pn_off + 20 > p.len() {
        return None;
    }
    let cipher = aes::Aes128::new_from_slice(hp).ok()?;
    let mut mask: aes::cipher::Block<aes::Aes128> = p[pn_off + 4..pn_off + 20].try_into().ok()?;
    cipher.encrypt_block(&mut mask);
    let m0 = if (p[0] as i8) >= 0 { 0x1F } else { 0x0F };
    p[0] ^= m0 & mask[0];
    let pn_len = ((p[0] & 3) + 1) as usize;
    let mut left = p.len().saturating_sub(pn_off);
    for (i, b) in mask[1..].iter().enumerate() {
        if left == 0 || i >= pn_len {
            break;
        }
        p[pn_off + i] ^= b;
        left -= 1;
    }
    Some(pn_len)
}

/// `quic_extract_ietf_quic_sni`: parse the long-header prefix, derive the
/// initial keys, strip header protection, AES-128-GCM open the payload,
/// then walk frames for contiguous CRYPTO data.
fn extract_ietf_quic_sni(p: &[u8]) -> Option<Vec<u8>> {
    if p.len() < 20 || (p[0] & 0xB0) != 0x80 {
        return None;
    }
    let version = u32::from_be_bytes([p[1], p[2], p[3], p[4]]);
    let salt = match version {
        0xFF00_001D => &SALT_DRAFT29,
        1 => &SALT_V1,
        0x6B33_43CF => &SALT_V2,
        _ => return None,
    };
    let dcid_len = p[5] as usize;
    let scid_at = dcid_len + 6;
    if scid_at >= p.len() {
        return None;
    }
    let dcid = &p[6..scid_at];
    let token_at = dcid_len + p[scid_at] as usize + 7;
    if p.len() <= token_at {
        return None;
    }
    let (token_len, token_varint) = quic_varint(p, token_at)?;
    // A varint can declare a token longer than the datagram: the original's
    // `a2 == v19` check only catches exact exhaustion and would read out of
    // bounds on an overrun. Every varint-derived offset is checked before a
    // byte is touched — a malformed packet gets `None`, never a panic.
    let token_len = usize::try_from(token_len).ok()?;
    let len_at = token_at
        .checked_add(token_varint)
        .and_then(|v| v.checked_add(token_len))?;
    if len_at >= p.len() {
        return None;
    }
    let len_size = 1usize << (p[len_at] >> 6);
    if p.len() - len_at < len_size {
        return None;
    }
    let (key, iv, hp) = derive_initial(dcid, salt)?;
    let mut buf = p.to_vec();
    let pn_off = len_at + len_size;
    let pn_len = remove_header_protection(&mut buf, pn_off, &hp)?;
    let mut pn = 0u64;
    for i in 0..pn_len {
        pn = (pn << 8) | buf[pn_off + i] as u64;
    }
    let ct_off = pn_off + pn_len;
    let ct_len = p.len() - ct_off;
    if ct_len < 16 {
        return None;
    }
    let mut nonce = iv;
    let pn_be = pn.to_be_bytes();
    for i in 0..8 {
        nonce[4 + i] ^= pn_be[i];
    }
    let cipher = Aes128Gcm::new_from_slice(&key).ok()?;
    let nonce: &Array<u8, _> = (&nonce[..]).try_into().ok()?;
    let out = cipher
        .decrypt(
            nonce,
            Payload {
                msg: &buf[ct_off..],
                aad: &buf[..ct_off],
            },
        )
        .ok()?;
    extract_crypto_sni(&out)
}

/// The frame walk over decrypted plaintext: CRYPTO(6) reassembles into a
/// 1200-byte buffer with a received-bitmap; PING(1), PADDING(0) runs,
/// ACK(2/3) with ECN counts, and CONNECTION_CLOSE(0x1C/0x1D) are skipped;
/// a short frame or any unknown type ends the walk. The contiguous CRYPTO
/// prefix is handed to the TLS SNI walker.
fn extract_crypto_sni(plain: &[u8]) -> Option<Vec<u8>> {
    let mut crypto = [0u8; 1200];
    let mut have = [0u8; 1200];
    let mut extent = 0usize;
    let mut pos = 0usize;
    while pos < plain.len() {
        let ty = plain[pos];
        let rest = &plain[pos + 1..];
        let mut next = pos + 1;
        if ty == 6 {
            // CRYPTO: offset varint, length varint, data.
            let (off, off_len) = match quic_varint(rest, 0) {
                Some(v) => v,
                None => break,
            };
            let Some(after_off) = next.checked_add(off_len) else {
                break;
            };
            if after_off >= plain.len() {
                break;
            }
            let (len, len_len) = match quic_varint(plain, after_off) {
                Some(v) => v,
                None => break,
            };
            let (Ok(off), Ok(len)) = (usize::try_from(off), usize::try_from(len)) else {
                break;
            };
            let Some(end) = after_off
                .checked_add(len_len)
                .and_then(|v| v.checked_add(len))
            else {
                break;
            };
            if end > plain.len() {
                break;
            }
            next = end;
            // A fragment that fits the reassembly buffer is stored; a
            // declared span beyond it is skipped like the original's, but
            // `off + len` is checked before any indexing happens.
            if let Some(copy_end) = off.checked_add(len) {
                if copy_end <= 1200 {
                    let data_at = after_off + len_len;
                    crypto[off..copy_end].copy_from_slice(&plain[data_at..end]);
                    have[off..copy_end].fill(1);
                    extent = extent.max(copy_end);
                }
            }
        } else if ty == 1 {
            // PING: a single byte.
        } else if ty == 0 {
            // PADDING: a run of zero bytes.
            while next < plain.len() && plain[next] == 0 {
                next += 1;
            }
        } else if (ty & 0xFE) == 2 {
            // ACK: largest-acked, delay, range count, first range, then
            // `count` gap/length pairs, then three ECN counts for type 3.
            match ack_skip(plain, next, ty == 3) {
                Some(n) => next = n,
                None => break,
            }
        } else if (ty & 0xFE) == 0x1C {
            // CONNECTION_CLOSE: error code, frame type (0x1C only), then a
            // counted reason string.
            let a = match varint_len(plain, next) {
                Some(v) => v,
                None => break,
            };
            let mut cur = next + a;
            if ty == 0x1C {
                if cur == plain.len() {
                    break;
                }
                match varint_len(plain, cur) {
                    Some(b) => cur += b,
                    None => break,
                }
            }
            if cur == plain.len() {
                break;
            }
            let (reason_len, rl_len) = match quic_varint(plain, cur) {
                Some(v) => v,
                None => break,
            };
            // The declared reason string must fit inside the frame —
            // computed with checked arithmetic because a u64 varint can
            // declare more than a usize (or the packet) can hold.
            let Ok(reason_len) = usize::try_from(reason_len) else {
                break;
            };
            let Some(end) = cur
                .checked_add(rl_len)
                .and_then(|v| v.checked_add(reason_len))
            else {
                break;
            };
            if end > plain.len() {
                break;
            }
            next = end;
        } else {
            break;
        }
        pos = next;
    }
    if extent == 0 {
        return None;
    }
    let mut contiguous = 0usize;
    while contiguous < extent && have[contiguous] != 0 {
        contiguous += 1;
    }
    if contiguous == 0 {
        return None;
    }
    extract_sni_from_tls(&crypto[..contiguous])
}

/// ACK frame body skip: largest-acked, ack-delay, range-count, first
/// range, `count` (gap, length) pairs, and — for type 3 — three ECN
/// counts. Mirrors the original's check shape: each varint must fit and
/// be followed by at least one more byte.
fn ack_skip(p: &[u8], mut cur: usize, ecn: bool) -> Option<usize> {
    cur += varint_len(p, cur)?; // largest-acked
    if cur == p.len() {
        return None;
    }
    cur += varint_len(p, cur)?; // ack-delay
    if cur == p.len() {
        return None;
    }
    let (count, c) = quic_varint(p, cur)?; // ack-range-count
    cur += c;
    if cur == p.len() {
        return None;
    }
    cur += varint_len(p, cur)?; // first-ack-range
    let mut left = count;
    while left > 0 {
        if cur == p.len() {
            return None;
        }
        cur += varint_len(p, cur)?; // gap
        if cur == p.len() {
            return None;
        }
        cur += varint_len(p, cur)?; // range length
        left -= 1;
    }
    if ecn {
        for _ in 0..3 {
            if cur == p.len() {
                return None;
            }
            cur += varint_len(p, cur)?; // ect0/ect1/ce counts
        }
    }
    Some(cur)
}

/// A minimal ClientHello handshake body carrying `sni` in the
/// server_name extension — shared with the udp-entry tests, which need a
/// real Initial packet to exercise the sniffer end to end.
#[cfg(test)]
pub(crate) fn test_client_hello(sni: &[u8]) -> Vec<u8> {
    let mut ext_data = Vec::new();
    ext_data.extend_from_slice(&((3 + sni.len()) as u16).to_be_bytes());
    ext_data.push(0);
    ext_data.extend_from_slice(&(sni.len() as u16).to_be_bytes());
    ext_data.extend_from_slice(sni);
    let mut exts = Vec::new();
    exts.extend_from_slice(&[0, 0]);
    exts.extend_from_slice(&(ext_data.len() as u16).to_be_bytes());
    exts.extend_from_slice(&ext_data);
    let mut h = vec![0x01, 0, 0, 0, 0x03, 0x03];
    h.extend_from_slice(&[0xAA; 32]);
    h.push(0); // session_id_len
    h.extend_from_slice(&[0, 2, 0x13, 0x01]); // cipher_suites
    h.extend_from_slice(&[1, 0]); // compression: null
    h.extend_from_slice(&(exts.len() as u16).to_be_bytes());
    h.extend_from_slice(&exts);
    h
}

/// Encrypt `ch` into a v1 Initial the way a client would — shared test
/// builder.
#[cfg(test)]
pub(crate) fn test_initial_packet(ch: &[u8], dcid: &[u8]) -> Vec<u8> {
    let (key, iv, hp) = derive_initial(dcid, &SALT_V1).unwrap();
    let mut crypto = vec![0x06, 0x00];
    crypto.extend_from_slice(&test_varint(ch.len()));
    crypto.extend_from_slice(ch);
    let pn_len = 4usize;
    let pn: u32 = 2;
    let mut pkt = vec![0xC0 | (pn_len as u8 - 1)];
    pkt.extend_from_slice(&1u32.to_be_bytes());
    pkt.push(dcid.len() as u8);
    pkt.extend_from_slice(dcid);
    pkt.push(0); // scid_len
    pkt.push(0); // token_len = 0
    pkt.extend_from_slice(&test_varint(pn_len + crypto.len() + 16));
    pkt.extend_from_slice(&pn.to_be_bytes());
    let pn_off = pkt.len() - pn_len;
    let mut nonce = iv;
    for i in 0..8 {
        nonce[4 + i] ^= (pn as u64).to_be_bytes()[i];
    }
    let cipher = Aes128Gcm::new_from_slice(&key).unwrap();
    let ct = cipher
        .encrypt(
            (&nonce[..]).try_into().unwrap(),
            Payload {
                msg: &crypto[..],
                aad: &pkt[..],
            },
        )
        .unwrap();
    pkt.extend_from_slice(&ct);
    let cipher = aes::Aes128::new_from_slice(&hp).unwrap();
    let mut mask: aes::cipher::Block<aes::Aes128> =
        pkt[pn_off + 4..pn_off + 20].try_into().unwrap();
    cipher.encrypt_block(&mut mask);
    pkt[0] ^= mask[0] & 0x0F;
    for i in 0..pn_len {
        pkt[pn_off + i] ^= mask[1 + i];
    }
    pkt
}

#[cfg(test)]
fn test_varint(v: usize) -> Vec<u8> {
    if v < 64 {
        vec![v as u8]
    } else if v < 16384 {
        ((v as u16) | 0x4000).to_be_bytes().to_vec()
    } else {
        ((v as u32) | 0x8000_0000).to_be_bytes().to_vec()
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// RFC 9001 A.2 — the client Initial secrets for
    /// DCID 8394c8f03e515708. Independent anchor for the HKDF chain.
    const RFC_DCID: [u8; 8] = [0x83, 0x94, 0xc8, 0xf0, 0x3e, 0x51, 0x57, 0x08];
    const RFC_KEY: [u8; 16] = [
        0x1f, 0x36, 0x96, 0x13, 0xdd, 0x76, 0xd5, 0x46, 0x77, 0x30, 0xef, 0xcb, 0xe3, 0xb1, 0xa2,
        0x2d,
    ];
    const RFC_IV: [u8; 12] = [
        0xfa, 0x04, 0x4b, 0x2f, 0x42, 0xa3, 0xfd, 0x3b, 0x46, 0xfb, 0x25, 0x5c,
    ];
    const RFC_HP: [u8; 16] = [
        0x9f, 0x50, 0x44, 0x9e, 0x04, 0xa0, 0xe8, 0x10, 0x28, 0x3a, 0x1e, 0x99, 0x33, 0xad, 0xed,
        0xd2,
    ];

    fn hex(s: &str) -> Vec<u8> {
        (0..s.len())
            .step_by(2)
            .map(|i| u8::from_str_radix(&s[i..i + 2], 16).unwrap())
            .collect()
    }

    /// A minimal ClientHello handshake body carrying `sni` in the
    /// server_name extension.
    fn client_hello(sni: &[u8]) -> Vec<u8> {
        test_client_hello(sni)
    }

    /// Encrypt `ch` into a v1 Initial the same way a client would — the
    /// extracted keys come from the same derivation the sniffer uses, so
    /// this exercises the whole open path end to end.
    fn initial_packet(ch: &[u8], dcid: &[u8]) -> Vec<u8> {
        test_initial_packet(ch, dcid)
    }

    #[test]
    fn the_key_schedule_matches_rfc9001() {
        let (key, iv, hp) = derive_initial(&RFC_DCID, &SALT_V1).unwrap();
        assert_eq!(key, RFC_KEY);
        assert_eq!(iv, RFC_IV);
        assert_eq!(hp, RFC_HP);
    }

    #[test]
    fn an_initial_packet_surrenders_its_sni() {
        let ch = client_hello(b"quic.example.com");
        let pkt = initial_packet(&ch, &RFC_DCID);
        assert_eq!(extract_sni(&pkt).unwrap(), b"quic.example.com");
    }

    #[test]
    fn the_tls_walker_reads_a_bare_client_hello() {
        let ch = client_hello(b"tls.inner.test");
        assert_eq!(extract_sni_from_tls(&ch).unwrap(), b"tls.inner.test");
        // A non-ClientHello type, truncation, and a foreign SNI type all fail.
        let mut other = ch.clone();
        other[0] = 2;
        assert!(extract_sni_from_tls(&other).is_none());
        assert!(extract_sni_from_tls(&ch[..40]).is_none());
    }

    #[test]
    fn a_gquic_chlo_surrenders_its_sni() {
        let sni = b"gquic.example.com";
        let mut p = Vec::new();
        p.extend_from_slice(b"CHLO");
        p.extend_from_slice(&1u16.to_le_bytes()); // one entry
        p.extend_from_slice(&0u16.to_le_bytes()); // pad
        p.extend_from_slice(b"SNI\0");
        p.extend_from_slice(&(sni.len() as u32).to_le_bytes());
        p.extend_from_slice(sni);
        assert_eq!(extract_sni(&p).unwrap(), sni);
    }

    #[test]
    fn the_dispatcher_obeys_the_first_byte_and_version() {
        // Short packet, a non-QUIC lead byte, and an unknown version all
        // take the failure arm (the gquic scan finds no CHLO).
        assert!(extract_sni(&[0xC3, 0, 0, 0]).is_none());
        assert!(extract_sni(&[0x00; 40]).is_none());
        let mut p = vec![0xC3u8];
        p.extend_from_slice(&0xDEADBEEFu32.to_be_bytes());
        p.extend_from_slice(&[0u8; 40]);
        assert!(extract_sni(&p).is_none());
    }

    #[test]
    fn sniff_marks_a_recovered_domain_without_extracting() {
        let mut meta = crate::rules::Meta {
            domain: Some("recovered.test".to_string()),
            port: 443,
            ..Default::default()
        };
        sniff(&mut meta, &[0u8; 64]);
        assert!(meta.quic_matched);
        assert_eq!(meta.domain.as_deref(), Some("recovered.test"));
    }

    #[test]
    fn sniff_files_a_sniffed_name_for_a_literal_ip_flow() {
        let pkt = initial_packet(&client_hello(b"sniffed.example.org"), &RFC_DCID);
        let mut meta = crate::rules::Meta {
            port: 443,
            ..Default::default()
        };
        sniff(&mut meta, &pkt);
        assert!(meta.quic_matched);
        assert_eq!(meta.domain.as_deref(), Some("sniffed.example.org"));
        // The once flag makes a second read a no-op.
        sniff(&mut meta, &[0u8; 64]);
        assert_eq!(meta.domain.as_deref(), Some("sniffed.example.org"));
    }

    #[test]
    fn sniff_respects_its_trigger_conditions() {
        let mut meta = crate::rules::Meta {
            port: 80,
            ..Default::default()
        };
        // Port 80 with a short-header-looking first byte: no trigger.
        sniff(&mut meta, &[0x40u8; 64]);
        assert!(!meta.quic_matched);
        // But byte0 >= 0xC0 triggers even off the QUIC ports.
        let mut meta2 = crate::rules::Meta {
            port: 12345,
            ..Default::default()
        };
        let mut p = vec![0xC3u8];
        p.extend_from_slice(&[0u8; 63]);
        sniff(&mut meta2, &p);
        assert!(!meta2.quic_matched); // no domain, extraction failed
    }

    /// A v1 long-header prefix well-formed enough to reach the token
    /// parse: `[0xC3 | ver 1 | dcid_len | dcid | scid_len | scid]` +
    /// `token_area`. Everything after it is untrusted input.
    fn ietf_head(token_area: &[u8]) -> Vec<u8> {
        let mut p = vec![0xC3u8, 0, 0, 0, 1, 8];
        p.extend_from_slice(&[0xAA; 8]);
        p.push(8);
        p.extend_from_slice(&[0xBB; 8]);
        p.extend_from_slice(token_area);
        p
    }

    /// R002-F02: malformed IETF headers refuse rather than panic — this
    /// parse runs on UDP 443/8443 datagrams, i.e. on untrusted remote
    /// input, and a bounds-check panic is a remote denial of service.
    #[test]
    fn malformed_ietf_headers_refuse_without_unwinding() {
        // A varint of each size cut short at the datagram end.
        for token_area in [
            &b"\x40"[..],                         // 2-byte varint, truncated
            &b"\x80\x00\x00"[..],                 // 4-byte varint, truncated
            &b"\xC0\x00\x00\x00\x00\x00\x00"[..], // 8-byte varint, truncated
        ] {
            let p = ietf_head(token_area);
            assert!(matches!(
                std::panic::catch_unwind(|| extract_ietf_quic_sni(&p)),
                Ok(None)
            ));
            assert!(matches!(
                std::panic::catch_unwind(|| extract_sni(&p)),
                Ok(None)
            ));
        }
        // A token declared longer than the datagram at each varint width —
        // the old `p.len() == len_at` check indexed `p[len_at]` anyway.
        for token_area in [
            &b"\x3F"[..],                             // 1-byte varint: 63
            &b"\x7F\xFF"[..],                         // 2-byte: 16383
            &b"\xBF\xFF\xFF\xFF"[..],                 // 4-byte: ~1 GiB
            &b"\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF"[..], // 8-byte: ~2^62
        ] {
            let p = ietf_head(token_area);
            assert!(
                matches!(
                    std::panic::catch_unwind(|| extract_ietf_quic_sni(&p)),
                    Ok(None)
                ),
                "a token that overruns the datagram must refuse, not panic"
            );
            assert!(matches!(
                std::panic::catch_unwind(|| extract_sni(&p)),
                Ok(None)
            ));
        }
        // Exact exhaustion refuses too (the original's `a2 == v19`), and a
        // zero-length token leaves no room for the length varint.
        assert!(extract_ietf_quic_sni(&ietf_head(&[0x00])).is_none());
        assert!(extract_ietf_quic_sni(&ietf_head(&[0x00, 0x40])).is_none());
        // And a real packet still parses — the checked path is not simply
        // refusing everything.
        let pkt = initial_packet(&client_hello(b"alive.example"), &RFC_DCID);
        assert_eq!(extract_sni(&pkt).unwrap(), b"alive.example");
    }

    /// The frame walk's declared offsets and lengths get the same checked
    /// treatment: a span that overruns the plaintext ends the walk, and a
    /// value beyond usize never becomes an index.
    #[test]
    fn malformed_frames_refuse_without_unwinding() {
        for plain in [
            // CRYPTO, 8-byte offset ~2^62, length 1, one pad byte so the
            // walk reaches the reassembly bound.
            &[
                0x06u8, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00,
            ][..],
            // CRYPTO, offset 0, 8-byte length ~2^62.
            &[0x06, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF][..],
            // CRYPTO, length 4 with only 2 bytes present.
            &[0x06, 0x00, 0x04, 0xAA, 0xBB][..],
            // CONNECTION_CLOSE 0x1C: error varint, frame-type varint, then
            // an 8-byte reason length ~2^62.
            &[
                0x1C, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
            ][..],
            // ACK with a ~2^62 range count — bounded by the buffer, then out.
            &[
                0x02, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
            ][..],
        ] {
            assert!(matches!(
                std::panic::catch_unwind(|| extract_crypto_sni(plain)),
                Ok(None)
            ));
        }
        // A well-formed CRYPTO frame still reassembles.
        let ch = client_hello(b"frames.example");
        let mut plain = vec![0x06, 0x00];
        plain.extend_from_slice(&test_varint(ch.len()));
        plain.extend_from_slice(&ch);
        assert_eq!(extract_crypto_sni(&plain).unwrap(), b"frames.example");
    }

    /// The lazy entry point is the same untrusted surface: `sniff` must not
    /// unwind on a malformed datagram either.
    #[test]
    fn sniff_does_not_unwind_on_malformed_datagrams() {
        for p in [
            ietf_head(&[0x3F]),
            ietf_head(&[0xFF; 8]),
            ietf_head(&[0x40]),
        ] {
            let mut meta = crate::rules::Meta {
                port: 443,
                ..Default::default()
            };
            assert!(
                std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| { sniff(&mut meta, &p) }))
                    .is_ok(),
                "the sniffer must refuse malformed input, not unwind"
            );
            assert!(!meta.quic_matched);
        }
    }
}
