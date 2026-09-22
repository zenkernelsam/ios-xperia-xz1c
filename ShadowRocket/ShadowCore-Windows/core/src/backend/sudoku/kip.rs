//! KIP control messages — `wa_sudoku_write_kip_message` /
//! `wa_sudoku_read_kip_message` / `wa_sudoku_build_client_hello_payload` /
//! `wa_sudoku_parse_server_hello_payload` / `wa_sudoku_client_build_intent`.
//!
//! Frame: `"kip" ‖ type:u8 ‖ BE16(len) ‖ payload`. Types: 0x01 ClientHello,
//! 0x02 ServerHello, 0x10 OpenTCP, 0x11 StartMux, 0x12 StartUoT,
//! 0x13 StartRev, 0x14 KeepAlive.
//!
//! ClientHello payload: `BE64(unix_ts) ‖ user_hash8 ‖ nonce16 ‖ pub32 ‖
//! BE32(feats) ‖ [BE32(table_hint)]` — the hint tail appears only when the
//! settings wrapper marked multiple custom tables (`settings+53`).

use std::time::{SystemTime, UNIX_EPOCH};

pub(crate) const KIP_CLIENT_HELLO: u8 = 0x01;
pub(crate) const KIP_SERVER_HELLO: u8 = 0x02;
pub(crate) const KIP_OPEN_TCP: u8 = 0x10;
pub(crate) const KIP_START_MUX: u8 = 0x11;
pub(crate) const KIP_START_UOT: u8 = 0x12;
#[allow(dead_code)]
pub(crate) const KIP_START_REV: u8 = 0x13;
pub(crate) const KIP_KEEPALIVE: u8 = 0x14;

/// `dword_10055F800` advisory feature bits.
pub(crate) const FEAT_OPEN_TCP: u32 = 1 << 0;
pub(crate) const FEAT_MUX: u32 = 1 << 1;
pub(crate) const FEAT_UOT: u32 = 1 << 2;
#[allow(dead_code)]
pub(crate) const FEAT_REVERSE: u32 = 1 << 3;
pub(crate) const FEAT_KEEPALIVE: u32 = 1 << 4;
/// `client_new` default when the caller passes no feature word (23 = 0x17).
pub(crate) const FEAT_DEFAULT: u32 = FEAT_OPEN_TCP | FEAT_MUX | FEAT_UOT | FEAT_KEEPALIVE;

pub(crate) const KIP_MAX_PAYLOAD: usize = 64 * 1024;

/// `wa_sudoku_write_kip_message`.
pub(crate) fn write_message(typ: u8, payload: &[u8], out: &mut Vec<u8>) -> Result<(), ()> {
    if payload.len() > KIP_MAX_PAYLOAD {
        return Err(());
    }
    out.extend_from_slice(b"kip");
    out.push(typ);
    out.extend_from_slice(&(payload.len() as u16).to_be_bytes());
    out.extend_from_slice(payload);
    Ok(())
}

/// `wa_sudoku_read_kip_message` — streaming parse over a plaintext buffer.
/// `Ok(None)` = incomplete (caller keeps the buffer); `Err` = malformed.
/// On success returns (type, payload, consumed).
pub(crate) fn read_message(buf: &[u8]) -> Result<Option<(u8, &[u8], usize)>, ()> {
    if buf.len() < 6 {
        return Ok(None);
    }
    if &buf[..3] != b"kip" {
        return Err(());
    }
    let typ = buf[3];
    let n = u16::from_be_bytes([buf[4], buf[5]]) as usize;
    if buf.len() < 6 + n {
        return Ok(None);
    }
    Ok(Some((typ, &buf[6..6 + n], 6 + n)))
}

/// `wa_sudoku_build_client_hello_payload` — 68 B (+4 hint tail when set).
pub(crate) fn client_hello(
    user_hash: &[u8; 8],
    nonce: &[u8; 16],
    pub_key: &[u8; 32],
    features: u32,
    table_hint: Option<u32>,
) -> Vec<u8> {
    let ts = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .map(|d| d.as_secs())
        .unwrap_or(0);
    let mut b = Vec::with_capacity(72);
    b.extend_from_slice(&ts.to_be_bytes());
    b.extend_from_slice(user_hash);
    b.extend_from_slice(nonce);
    b.extend_from_slice(pub_key);
    b.extend_from_slice(&features.to_be_bytes());
    if let Some(h) = table_hint {
        b.extend_from_slice(&h.to_be_bytes());
    }
    b
}

/// `wa_sudoku_parse_server_hello_payload` — exactly 52 bytes:
/// nonce-echo16 ‖ server-pub32 ‖ BE32(selected feats).
pub(crate) fn parse_server_hello(p: &[u8]) -> Option<([u8; 16], [u8; 32], u32)> {
    if p.len() != 52 {
        return None;
    }
    let mut nonce = [0u8; 16];
    let mut pubk = [0u8; 32];
    nonce.copy_from_slice(&p[..16]);
    pubk.copy_from_slice(&p[16..48]);
    let feats = u32::from_be_bytes(p[48..52].try_into().unwrap());
    Some((nonce, pubk, feats))
}

/// `wa_sudoku_client_build_intent` — `(type, payload)` validated against the
/// negotiated feature mask. 0x10 OpenTCP requires a payload (the encoded
/// target); 0x11/0x12/0x14 take none. KeepAlive may repeat; anything else is
/// once-only (the caller tracks the sent flag).
pub(crate) fn intent_allowed(
    typ: u8,
    payload_len: usize,
    server_feats: u32,
    intent_sent: bool,
) -> bool {
    if typ != KIP_KEEPALIVE && intent_sent {
        return false;
    }
    let bit = match typ {
        KIP_OPEN_TCP => {
            if payload_len == 0 {
                return false;
            }
            FEAT_OPEN_TCP
        }
        KIP_START_MUX => {
            if payload_len != 0 {
                return false;
            }
            FEAT_MUX
        }
        KIP_START_UOT => {
            if payload_len != 0 {
                return false;
            }
            FEAT_UOT
        }
        KIP_KEEPALIVE => {
            if payload_len != 0 {
                return false;
            }
            FEAT_KEEPALIVE
        }
        _ => return false,
    };
    server_feats & bit != 0
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn message_roundtrip() {
        let mut w = Vec::new();
        write_message(KIP_OPEN_TCP, b"\x01\x02\x03", &mut w).unwrap();
        assert_eq!(&w[..6], b"kip\x10\x00\x03");
        let (t, p, n) = read_message(&w).unwrap().unwrap();
        assert_eq!((t, p, n), (KIP_OPEN_TCP, &b"\x01\x02\x03"[..], 9));
    }

    #[test]
    fn message_streaming_and_bad_magic() {
        let mut w = Vec::new();
        write_message(0x14, b"xy", &mut w).unwrap();
        assert_eq!(read_message(&w[..5]).unwrap(), None); // incomplete
        let mut bad = w.clone();
        bad[0] = b'K';
        assert!(read_message(&bad).is_err());
    }

    #[test]
    fn client_hello_shape() {
        let h = client_hello(&[1; 8], &[2; 16], &[3; 32], 0x17, None);
        assert_eq!(h.len(), 68);
        assert_eq!(&h[8..16], &[1; 8]);
        assert_eq!(&h[16..32], &[2; 16]);
        assert_eq!(&h[32..64], &[3; 32]);
        assert_eq!(u32::from_be_bytes(h[64..68].try_into().unwrap()), 0x17);
        let h2 = client_hello(&[1; 8], &[2; 16], &[3; 32], 0x17, Some(0xdeadbeef));
        assert_eq!(h2.len(), 72);
        assert_eq!(
            u32::from_be_bytes(h2[68..72].try_into().unwrap()),
            0xdeadbeef
        );
    }

    #[test]
    fn server_hello_parse() {
        let mut p = Vec::new();
        p.extend_from_slice(&[7u8; 16]);
        p.extend_from_slice(&[8u8; 32]);
        p.extend_from_slice(&0x15u32.to_be_bytes());
        let (echo, pubk, feats) = parse_server_hello(&p).unwrap();
        assert_eq!(echo, [7u8; 16]);
        assert_eq!(pubk, [8u8; 32]);
        assert_eq!(feats, 0x15);
        assert!(parse_server_hello(&p[..51]).is_none());
        p.push(0); // exactly 52 or nothing
        assert!(parse_server_hello(&p).is_none());
    }

    #[test]
    fn intent_gating() {
        let feats = FEAT_DEFAULT;
        // OpenTCP needs a payload; mux/uot/keepalive reject payloads.
        assert!(intent_allowed(KIP_OPEN_TCP, 5, feats, false));
        assert!(!intent_allowed(KIP_OPEN_TCP, 0, feats, false));
        assert!(intent_allowed(KIP_START_MUX, 0, feats, false));
        assert!(!intent_allowed(KIP_START_MUX, 1, feats, false));
        assert!(intent_allowed(KIP_START_UOT, 0, feats, false));
        assert!(intent_allowed(KIP_KEEPALIVE, 0, feats, false));
        // Non-keepalive is once-only; keepalive may repeat.
        assert!(!intent_allowed(KIP_OPEN_TCP, 5, feats, true));
        assert!(intent_allowed(KIP_KEEPALIVE, 0, feats, true));
        // Feature mask gates everything.
        assert!(!intent_allowed(KIP_START_MUX, 0, feats & !FEAT_MUX, false));
        assert!(!intent_allowed(KIP_START_UOT, 0, feats & !FEAT_UOT, false));
        assert!(!intent_allowed(0x99, 0, feats, false));
    }
}
