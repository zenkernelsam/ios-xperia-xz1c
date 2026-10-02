//! Sudoku mux framing and UoT datagram codecs, cloned from
//! `wa_sudoku_mux_write_frame`/`wa_sudoku_mux_write_data`/`wa_sudoku_mux_read_frame`
//! and `wa_sudoku_write_uot_datagram`/`wa_sudoku_read_uot_datagram`.
//!
//! Mux frame: `type:u8 | BE32(stream_id) | BE32(len) | payload`, len ≤ 0x40000.
//! Types: 1=open (payload = SOCKS5-style target), 2=data, 3=close, 4=reset.
//! UoT datagram: `BE16(addr_len) | BE16(payload_len) | addr | payload`.

/// Largest payload one mux frame may carry (0x40000).
pub const MAX_FRAME_PAYLOAD: usize = 0x40000;
/// `wa_sudoku_mux_write_data` splits at 128 KiB per frame.
pub const DATA_CHUNK: usize = 0x20000;

pub const FTYPE_OPEN: u8 = 1;
pub const FTYPE_DATA: u8 = 2;
pub const FTYPE_CLOSE: u8 = 3;
pub const FTYPE_RESET: u8 = 4;

/// `wa_sudoku_mux_write_frame`: one frame, or `None` when the payload exceeds
/// the 0x40000 ceiling or the type is outside 1..=4.
pub fn write_frame(ftype: u8, sid: u32, payload: &[u8]) -> Option<Vec<u8>> {
    if !(FTYPE_OPEN..=FTYPE_RESET).contains(&ftype) || payload.len() > MAX_FRAME_PAYLOAD {
        return None;
    }
    let mut out = Vec::with_capacity(9 + payload.len());
    out.push(ftype);
    out.extend_from_slice(&sid.to_be_bytes());
    out.extend_from_slice(&(payload.len() as u32).to_be_bytes());
    out.extend_from_slice(payload);
    Some(out)
}

/// `wa_sudoku_mux_write_data`: payload split into `DATA_CHUNK`-sized data
/// frames; an empty payload still emits one frame.
pub fn write_data(sid: u32, payload: &[u8]) -> Option<Vec<u8>> {
    if payload.is_empty() {
        return write_frame(FTYPE_DATA, sid, &[]);
    }
    let mut out = Vec::new();
    for chunk in payload.chunks(DATA_CHUNK) {
        out.extend_from_slice(&write_frame(FTYPE_DATA, sid, chunk)?);
    }
    Some(out)
}

/// `wa_sudoku_mux_read_frame` result. `consumed` counts the header plus
/// payload so a caller can stream-parse a buffer of concatenated frames.
pub struct Frame<'a> {
    pub ftype: u8,
    pub sid: u32,
    pub payload: &'a [u8],
    pub consumed: usize,
}

/// `wa_sudoku_mux_read_frame`: `Ok(Some)` on a complete frame, `Ok(None)`
/// when fewer than 9 bytes remain or the payload is truncated, and `Err`
/// the moment the header is undecodable — a `ftype` outside 1..=4 or a
/// length over `MAX_FRAME_PAYLOAD` is the binary's `-1` arm, which
/// `parseMuxBytes` turns into `closeWithReason:@"invalid sudoku mux
/// frame"` without waiting for the announced payload.
pub fn read_frame(buf: &[u8]) -> Result<Option<Frame<'_>>, ()> {
    if buf.len() < 9 {
        return Ok(None);
    }
    let ftype = buf[0];
    let len = u32::from_be_bytes(buf[5..9].try_into().unwrap()) as usize;
    if !(FTYPE_OPEN..=FTYPE_RESET).contains(&ftype) || len > MAX_FRAME_PAYLOAD {
        return Err(());
    }
    if buf.len() < 9 + len {
        return Ok(None);
    }
    Ok(Some(Frame {
        ftype,
        sid: u32::from_be_bytes(buf[1..5].try_into().unwrap()),
        payload: &buf[9..9 + len],
        consumed: 9 + len,
    }))
}

/// `wa_sudoku_write_uot_datagram`: `BE16(addr_len)|BE16(plen)|addr|payload`.
/// Refuses when either field would overflow u16.
pub fn write_uot(addr: &[u8], payload: &[u8]) -> Option<Vec<u8>> {
    if addr.len() > u16::MAX as usize || payload.len() > u16::MAX as usize {
        return None;
    }
    let mut out = Vec::with_capacity(4 + addr.len() + payload.len());
    out.extend_from_slice(&(addr.len() as u16).to_be_bytes());
    out.extend_from_slice(&(payload.len() as u16).to_be_bytes());
    out.extend_from_slice(addr);
    out.extend_from_slice(payload);
    Some(out)
}

/// `wa_sudoku_read_address` — the inner address of a UoT datagram uses the
/// STANDARD SOCKS alphabet (v4=1, dom=3, v6=4), not the mapped one. Tri-
/// state: `Ok(Some(n))` consumed n bytes, `Ok(None)` needs more input, and
/// `Err` rejects an unknown atyp or a zero domain length outright.
fn read_address(buf: &[u8]) -> Result<Option<usize>, ()> {
    let (&atyp, rest) = buf.split_first().ok_or(())?;
    let need = match atyp {
        1 => 1 + 4 + 2,
        4 => 1 + 16 + 2,
        3 => {
            let dlen = *rest.first().ok_or(())? as usize;
            if dlen == 0 {
                return Err(());
            }
            2 + dlen + 2
        }
        _ => return Err(()),
    };
    if buf.len() < need {
        return Ok(None);
    }
    Ok(Some(need))
}

/// `wa_sudoku_read_uot_datagram`: `Ok(Some)` = one datagram (addr ptr,
/// payload ptr, total consumed); `Ok(None)` = truncated; `Err` = the `-1`
/// arm — `alen == 0`, or the inner address is not a complete std-alphabet
/// address consuming exactly `alen`. `parseUoTBytes` turns `Err` into a
/// session kill (`return 0` → `closeWithReason:`), it does not resync.
pub fn read_uot(buf: &[u8]) -> Result<Option<(&[u8], &[u8], usize)>, ()> {
    if buf.len() < 4 {
        return Ok(None);
    }
    let alen = u16::from_be_bytes(buf[0..2].try_into().unwrap()) as usize;
    let plen = u16::from_be_bytes(buf[2..4].try_into().unwrap()) as usize;
    if alen == 0 {
        return Err(());
    }
    if buf.len() < 4 + alen + plen {
        return Ok(None);
    }
    if read_address(&buf[4..4 + alen])? != Some(alen) {
        return Err(());
    }
    Ok(Some((
        &buf[4..4 + alen],
        &buf[4 + alen..4 + alen + plen],
        4 + alen + plen,
    )))
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn frame_roundtrip() {
        let wire = write_frame(FTYPE_DATA, 0x11223344, b"abc").unwrap();
        assert_eq!(
            wire,
            [2u8, 0x11, 0x22, 0x33, 0x44, 0, 0, 0, 3, b'a', b'b', b'c']
        );
        let f = read_frame(&wire).unwrap().unwrap();
        assert_eq!(f.ftype, 2);
        assert_eq!(f.sid, 0x11223344);
        assert_eq!(f.payload, b"abc");
        assert_eq!(f.consumed, 12);
    }

    #[test]
    fn frame_size_gates() {
        assert!(write_frame(2, 1, &vec![0u8; MAX_FRAME_PAYLOAD]).is_some());
        assert!(write_frame(2, 1, &vec![0u8; MAX_FRAME_PAYLOAD + 1]).is_none());
        assert!(write_frame(0, 1, b"").is_none());
        assert!(write_frame(5, 1, b"").is_none());
        assert!(read_frame(&[0; 8]).unwrap().is_none());
        assert!(read_frame(&write_frame(3, 9, b"xx").unwrap()[..10])
            .unwrap()
            .is_none());
    }

    /// `parseMuxBytes` fails the session on `read_frame`'s -1 arm — a bad
    /// `ftype` or a length over 0x40000 kills at the 9-byte header without
    /// waiting for the announced payload.
    #[test]
    fn read_frame_rejects_bad_headers_immediately() {
        // Bad type byte errors on the header alone.
        let mut bad_type = write_frame(FTYPE_DATA, 1, b"x").unwrap();
        bad_type[0] = 0;
        assert!(read_frame(&bad_type[..9]).is_err());
        bad_type[0] = 5;
        assert!(read_frame(&bad_type).is_err());
        // A declared length over the ceiling errors without the payload.
        let mut over = write_frame(FTYPE_DATA, 1, b"x").unwrap();
        over[5..9].copy_from_slice(&(MAX_FRAME_PAYLOAD as u32 + 1).to_be_bytes());
        assert!(read_frame(&over[..9]).is_err());
        // Boundary: the ceiling itself still parses (payload waits).
        let mut at_max = write_frame(FTYPE_DATA, 1, b"x").unwrap();
        at_max[5..9].copy_from_slice(&(MAX_FRAME_PAYLOAD as u32).to_be_bytes());
        assert!(read_frame(&at_max[..9]).unwrap().is_none());
    }

    #[test]
    fn data_chunks_and_empty() {
        let empty = write_data(7, &[]).unwrap();
        assert_eq!(empty.len(), 9);
        let big = vec![7u8; DATA_CHUNK + 5];
        let wire = write_data(7, &big).unwrap();
        let f1 = read_frame(&wire).unwrap().unwrap();
        let f2 = read_frame(&wire[f1.consumed..]).unwrap().unwrap();
        assert_eq!(f1.payload.len(), DATA_CHUNK);
        assert_eq!(f2.payload.len(), 5);
    }

    #[test]
    fn uot_roundtrip() {
        let wire = write_uot(b"\x03\x04host\x00\x50", b"ping").unwrap();
        assert_eq!(&wire[..4], &[0, 8, 0, 4]);
        let (a, p, n) = read_uot(&wire).unwrap().unwrap();
        assert_eq!(
            (a, p, n),
            (
                b"\x03\x04host\x00\x50".as_ref(),
                b"ping".as_ref(),
                wire.len()
            )
        );
        assert!(read_uot(&wire[..5]).unwrap().is_none());
        assert!(write_uot(&vec![0u8; 0x10000], b"").is_none());
    }

    /// `wa_sudoku_read_uot_datagram`'s -1 arm: `alen == 0`, a non-std atyp,
    /// a zero-length domain, or an address that does not exactly fill its
    /// `alen` span all reject the datagram — `parseUoTBytes` fails the
    /// session rather than resyncing.
    #[test]
    fn uot_datagram_rejects_malformed_addresses() {
        // Layout: [BE16 alen][BE16 plen][addr][payload].
        // alen == 0.
        assert!(read_uot(&[0, 0, 0, 4, b'p', b'i', b'n', b'g']).is_err());
        // Mapped-atyp (0/1/2) addresses are not the UoT wire alphabet.
        let mapped = [&[0u8, 7, 0, 4][..], &[0u8, 8, 8, 8, 8, 0, 53][..], b"ping"].concat();
        assert!(read_uot(&mapped).is_err());
        // Zero domain length.
        let dom0 = [&[0u8, 4, 0, 4][..], &[3u8, 0, 0, 53][..], b"ping"].concat();
        assert!(read_uot(&dom0).is_err());
        // Address that under-fills alen (7-byte v4 + one stray byte).
        let stray = [
            &[0u8, 8, 0, 4][..],
            &[1u8, 8, 8, 8, 8, 0, 53, 0xAA][..],
            b"ping",
        ]
        .concat();
        assert!(read_uot(&stray).is_err());
        // Truncated datagram still waits.
        let short = [&[0u8, 7, 0, 4][..], &[1u8, 8, 8][..]].concat();
        assert!(read_uot(&short).unwrap().is_none());
    }
}
