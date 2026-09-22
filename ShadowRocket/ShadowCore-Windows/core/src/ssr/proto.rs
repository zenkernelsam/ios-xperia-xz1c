//! SSR protocol classes (`new_obfs_class` slots 6/9/10/11): `origin`,
//! `verify_simple`, `auth_simple`, `auth_sha1`, `auth_sha1_v2`,
//! `auth_sha1_v4`, `auth_aes128_md5`, `auth_aes128_sha1`. `auth_chain_*`
//! lives in `auth_chain.rs`. Every transform mirrors the decompiled pack/
//! post-decrypt functions byte for byte.

use super::{
    auth_server_param_parse, check_adler32, check_crc32, crc32, fill_adler32, fill_crc32,
    get_head_size, hmac_md5, hmac_sha1, rand, rand_bytes, ServerInfo,
};
use md5::Digest;

/// `obfs_class` surface the backend drives.
pub trait Protocol: Send {
    /// `client_pre_encrypt` — wraps a plaintext chunk into wire records.
    fn pre_encrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String>;
    /// `client_post_decrypt` — consumes wire bytes, buffers partial records
    /// internally, returns decoded plaintext.
    fn post_decrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String>;
    /// `client_udp_pre_encrypt` — classes without UDP support pass through.
    fn udp_pre_encrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        Ok(data.to_vec())
    }
    fn udp_post_decrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        Ok(data.to_vec())
    }
    /// `get_overhead`.
    fn overhead(&self) -> usize {
        0
    }
}

pub fn new_protocol(name: &str, srv: &ServerInfo) -> Result<Box<dyn Protocol>, String> {
    Ok(match name.to_ascii_lowercase().as_str() {
        "origin" | "plain" => Box::new(Origin),
        // `verify_sha1` has no class in the binary's dispatcher — the
        // protocol layer passes through and `backendHandshake` adds the
        // OTA tag to the head instead.
        "verify_sha1" => Box::new(Origin),
        "verify_simple" => Box::new(VerifySimple::default()),
        "auth_simple" => Box::new(AuthSimple::default()),
        "auth_sha1" => Box::new(AuthSha1::new(srv)),
        "auth_sha1_v2" => Box::new(AuthSha1V2::new(srv)),
        "auth_sha1_v4" => Box::new(AuthSha1V4::new(srv)),
        "auth_aes128_md5" => Box::new(AuthAes128::new(srv, HashKind::Md5)),
        "auth_aes128_sha1" => Box::new(AuthAes128::new(srv, HashKind::Sha1)),
        "auth_chain_a" | "auth_chain_b" | "auth_chain_c" | "auth_chain_d" | "auth_chain_e"
        | "auth_chain_f" => super::auth_chain::new_chain(&name.to_ascii_lowercase(), srv)?,
        other => return Err(format!("unsupported ssr protocol {other:?}")),
    })
}

/// `origin` — identity protocol (`plain` alias in the dispatcher).
struct Origin;
impl Protocol for Origin {
    fn pre_encrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        Ok(data.to_vec())
    }
    fn post_decrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        Ok(data.to_vec())
    }
}

// ---------------------------------------------------------------------------
// shared record helpers
// ---------------------------------------------------------------------------

/// `auth_simple_init_data` / `auth_sha1_init_data`: 8B client id + conn_id
/// (24-bit random). The conn_id increments per auth packet and re-rolls at
/// `0xFF000001`.
struct ClientId {
    cid: u64,
    conn_id: u32,
}

impl Default for ClientId {
    fn default() -> Self {
        let mut b = [0u8; 12];
        rand_bytes(&mut b);
        ClientId {
            cid: u64::from_le_bytes(b[..8].try_into().unwrap()),
            conn_id: u32::from_le_bytes(b[8..].try_into().unwrap()) & 0xFF_FFFF,
        }
    }
}

impl ClientId {
    /// `++conn_id`, regenerating both fields at `0xFF000001`.
    fn bump(&mut self) -> u32 {
        self.conn_id = self.conn_id.wrapping_add(1);
        if self.conn_id >= 0xFF00_0001 {
            *self = ClientId::default();
        }
        self.conn_id
    }
}

/// `verify_simple_pack_data` / `auth_simple_pack_data`:
/// `[len:2BE][padlen:1][pad:padlen-1][data][crc32:4]`, `len = data+padlen+6`.
fn pack_crc(data: &[u8], out: &mut Vec<u8>) {
    let padlen = (rand() & 0xF) as usize + 1;
    let len = data.len() + padlen + 6;
    let at = out.len();
    out.extend_from_slice(&(len as u16).to_be_bytes());
    out.push(padlen as u8);
    let pad_at = out.len();
    out.resize(pad_at + padlen - 1, 0);
    rand_bytes(&mut out[pad_at..]);
    out.extend_from_slice(data);
    out.resize(out.len() + 4, 0);
    fill_crc32(&mut out[at..]);
}

/// `auth_sha1_pack_data`: same frame, `adler32` trailer.
fn pack_adler(data: &[u8], out: &mut Vec<u8>) {
    let padlen = (rand() & 0xF) as usize + 1;
    let len = data.len() + padlen + 6;
    let at = out.len();
    out.extend_from_slice(&(len as u16).to_be_bytes());
    out.push(padlen as u8);
    let pad_at = out.len();
    out.resize(pad_at + padlen - 1, 0);
    rand_bytes(&mut out[pad_at..]);
    out.extend_from_slice(data);
    out.resize(out.len() + 4, 0);
    fill_adler32(&mut out[at..]);
}

/// The inline 2000-byte fast-path chunk the pre-encrypt loops emit
/// (`*v12 = 7; v12[1] = padlen-42; v12[2] = padlen`).
fn pack_big_chunk_crc(chunk: &[u8], out: &mut Vec<u8>) {
    debug_assert_eq!(chunk.len(), 2000);
    let padlen = (rand() & 0xF) as usize + 1;
    let len = padlen + 2006;
    let at = out.len();
    out.extend_from_slice(&(len as u16).to_be_bytes());
    out.push(padlen as u8);
    let pad_at = out.len();
    out.resize(pad_at + padlen - 1, 0);
    rand_bytes(&mut out[pad_at..]);
    out.extend_from_slice(chunk);
    out.resize(out.len() + 4, 0);
    fill_crc32(&mut out[at..]);
}

fn pack_big_chunk_adler(chunk: &[u8], out: &mut Vec<u8>) {
    debug_assert_eq!(chunk.len(), 2000);
    let padlen = (rand() & 0xF) as usize + 1;
    let len = padlen + 2006;
    let at = out.len();
    out.extend_from_slice(&(len as u16).to_be_bytes());
    out.push(padlen as u8);
    let pad_at = out.len();
    out.resize(pad_at + padlen - 1, 0);
    rand_bytes(&mut out[pad_at..]);
    out.extend_from_slice(chunk);
    out.resize(out.len() + 4, 0);
    fill_adler32(&mut out[at..]);
}

/// `*_client_pre_encrypt` chunker: while >2000 remains, emit a big chunk.
fn chunk_encode<F: Fn(&[u8], &mut Vec<u8>)>(mut data: &[u8], pack: F) -> Vec<u8> {
    let mut out = Vec::new();
    while data.len() > 2000 {
        pack(&data[..2000], &mut out);
        data = &data[2000..];
    }
    if !data.is_empty() {
        pack(data, &mut out);
    }
    out
}

/// The verify-family post-decrypt parser. `Mode` picks the frame shape.
#[derive(Clone, Copy, PartialEq)]
enum Frame {
    /// `[len:2BE][padlen][pad:padlen-1][data][crc32]` — verify_simple,
    /// auth_simple data records.
    Crc,
    /// `[len:2BE][padlen][pad:padlen-1][data][adler]` — auth_sha1.
    Adler,
    /// `[len:2BE][padlen|0xFF+2BE][pad][data][adler]` — auth_sha1_v2.
    AdlerExt,
    /// `[len:2BE][crc16][padlen|0xFF+2BE][pad][data][adler]` — v4.
    AdlerExtCrcLen,
}

#[derive(Default)]
struct Framer {
    recv: Vec<u8>,
}

impl Framer {
    /// Shared parse loop: returns decoded bytes or an error mirroring the
    /// binary's `-2` (bad checksum) / `-3` (oversized/short len) exits.
    fn feed(&mut self, data: &[u8], mode: Frame) -> Result<Vec<u8>, String> {
        self.recv.extend_from_slice(data);
        let mut out = Vec::new();
        loop {
            let need_hdr = match mode {
                Frame::AdlerExtCrcLen => 5,
                _ => 3,
            };
            if self.recv.len() < need_hdr {
                return Ok(out);
            }
            let r = &self.recv;
            let len = u16::from_be_bytes([r[0], r[1]]) as usize;
            // `v16 > 0x1F || v17 <= 6` — len_hi bound + minimum frame.
            if r[0] > 0x1F || len <= 6 {
                self.recv.clear();
                return Err("ssr frame length out of range".into());
            }
            match mode {
                Frame::AdlerExtCrcLen => {
                    let want = u16::from_le_bytes([r[2], r[3]]) == (crc32(&r[..2]) & 0xFFFF) as u16;
                    if !want {
                        self.recv.clear();
                        return Err("ssr frame len crc mismatch".into());
                    }
                }
                _ => {}
            }
            if self.recv.len() < len {
                return Ok(out);
            }
            let rec = &self.recv[..len];
            let ok = match mode {
                Frame::Crc => check_crc32(rec),
                _ => check_adler32(rec),
            };
            if !ok {
                self.recv.clear();
                return Err("ssr frame checksum mismatch".into());
            }
            let (pad_off, plen_off) = match mode {
                Frame::AdlerExtCrcLen => (5, 4),
                _ => (3, 2),
            };
            let mut padlen = rec[plen_off] as usize;
            if matches!(mode, Frame::AdlerExt | Frame::AdlerExtCrcLen) && padlen == 0xFF {
                padlen = u16::from_be_bytes([rec[plen_off + 1], rec[plen_off + 2]]) as usize;
            }
            let hdr = match mode {
                Frame::AdlerExtCrcLen => 8,
                _ => 6,
            };
            if len < padlen + hdr {
                self.recv.clear();
                return Err("ssr frame pad out of range".into());
            }
            let data_len = len - padlen - hdr;
            out.extend_from_slice(&rec[pad_off + padlen - 1..pad_off + padlen - 1 + data_len]);
            self.recv.drain(..len);
        }
    }
}

// ---------------------------------------------------------------------------
// verify_simple / auth_simple
// ---------------------------------------------------------------------------

/// `verify_simple`: plain chunker, no auth block.
#[derive(Default)]
struct VerifySimple {
    fr: Framer,
}

impl Protocol for VerifySimple {
    fn pre_encrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        let mut out = Vec::new();
        let mut d = data;
        while d.len() > 2000 {
            pack_big_chunk_crc(&d[..2000], &mut out);
            d = &d[2000..];
        }
        if !d.is_empty() {
            pack_crc(d, &mut out);
        }
        Ok(out)
    }
    fn post_decrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        self.fr.feed(data, Frame::Crc)
    }
    fn overhead(&self) -> usize {
        7
    }
}

/// `auth_simple`: first write wraps the head in an auth record
/// (`pack_auth_data`), later writes are `verify_simple` frames.
#[derive(Default)]
struct AuthSimple {
    id: ClientId,
    sent_auth: bool,
    fr: Framer,
}

impl AuthSimple {
    /// `auth_simple_pack_auth_data`:
    /// `[len:2BE][padlen][pad][time:4LE][cid:4LE][connid:4LE][data][crc4]`,
    /// `len = data+padlen+18`.
    fn pack_auth(&mut self, data: &[u8], out: &mut Vec<u8>) {
        let padlen = (rand() & 0xF) as usize + 1;
        let len = data.len() + padlen + 18;
        let at = out.len();
        out.extend_from_slice(&(len as u16).to_be_bytes());
        out.push(padlen as u8);
        let pad_at = out.len();
        out.resize(pad_at + padlen - 1, 0);
        rand_bytes(&mut out[pad_at..]);
        let conn_id = self.id.bump();
        out.extend_from_slice(
            &(std::time::SystemTime::now()
                .duration_since(std::time::UNIX_EPOCH)
                .map(|d| d.as_secs() as u32)
                .unwrap_or(0))
            .to_le_bytes(),
        );
        out.extend_from_slice(&self.id.cid.to_le_bytes()[..4]);
        out.extend_from_slice(&conn_id.to_le_bytes());
        out.extend_from_slice(data);
        out.resize(out.len() + 4, 0);
        fill_crc32(&mut out[at..]);
    }
}

impl Protocol for AuthSimple {
    fn pre_encrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        let mut out = Vec::new();
        let mut rest = data;
        if !self.sent_auth && !rest.is_empty() {
            let head = get_head_size(rest, 30).min(rest.len());
            self.pack_auth(&rest[..head], &mut out);
            rest = &rest[head..];
            self.sent_auth = true;
        }
        while rest.len() > 2000 {
            pack_big_chunk_crc(&rest[..2000], &mut out);
            rest = &rest[2000..];
        }
        if !rest.is_empty() {
            pack_crc(rest, &mut out);
        }
        Ok(out)
    }
    fn post_decrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        self.fr.feed(data, Frame::Crc)
    }
    fn overhead(&self) -> usize {
        7
    }
}

// ---------------------------------------------------------------------------
// auth_sha1 family
// ---------------------------------------------------------------------------

/// `auth_sha1` local data + server context.
struct AuthSha1 {
    id: ClientId,
    sent_auth: bool,
    key: Vec<u8>,
    iv: Vec<u8>,
    fr: Framer,
}

impl AuthSha1 {
    fn new(srv: &ServerInfo) -> Self {
        AuthSha1 {
            id: ClientId::default(),
            sent_auth: false,
            key: srv.key.clone(),
            iv: srv.iv.clone(),
            fr: Framer::default(),
        }
    }

    /// `ss_sha1_hmac(out10, buf, n, key, keylen, iv, ivlen)` — HMAC-SHA1
    /// over `iv ‖ buf[..n]`, first 10 bytes.
    /// `ss_sha1_hmac` — the hmac KEY is `iv‖key` (the binary concatenates
    /// `server_info+24` then `server_info+40` — send iv then master key),
    /// and the message is `buf` alone; first 10 bytes are kept.
    fn hmac10(&self, buf: &[u8]) -> [u8; 10] {
        let mut k = Vec::with_capacity(self.iv.len() + self.key.len());
        k.extend_from_slice(&self.iv);
        k.extend_from_slice(&self.key);
        hmac_sha1(&k, buf)[..10].try_into().unwrap()
    }

    /// `auth_sha1_pack_auth_data`:
    /// `[crc32(key):4][len:2BE][padlen][pad:padlen-1][time][cid:4][connid][data][hmac10]`.
    fn pack_auth(&mut self, data: &[u8], out: &mut Vec<u8>) {
        let padlen = (rand() & 0x7F) as usize + 1;
        let len = data.len() + padlen + 28;
        let at = out.len();
        out.extend_from_slice(&crc32(&self.key).to_le_bytes());
        out.extend_from_slice(&(len as u16).to_be_bytes());
        out.push(padlen as u8);
        let pad_at = out.len();
        out.resize(pad_at + padlen - 1, 0);
        rand_bytes(&mut out[pad_at..]);
        let conn_id = self.id.bump();
        out.extend_from_slice(
            &(std::time::SystemTime::now()
                .duration_since(std::time::UNIX_EPOCH)
                .map(|d| d.as_secs() as u32)
                .unwrap_or(0))
            .to_le_bytes(),
        );
        out.extend_from_slice(&self.id.cid.to_le_bytes()[..4]);
        out.extend_from_slice(&conn_id.to_le_bytes());
        out.extend_from_slice(data);
        let tag = self.hmac10(&out[at..]);
        out.extend_from_slice(&tag);
    }
}

impl Protocol for AuthSha1 {
    fn pre_encrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        let mut out = Vec::new();
        let mut rest = data;
        if !self.sent_auth && !rest.is_empty() {
            let head = get_head_size(rest, 30).min(rest.len());
            self.pack_auth(&rest[..head], &mut out);
            rest = &rest[head..];
            self.sent_auth = true;
        }
        while rest.len() > 2000 {
            pack_big_chunk_adler(&rest[..2000], &mut out);
            rest = &rest[2000..];
        }
        if !rest.is_empty() {
            pack_adler(rest, &mut out);
        }
        Ok(out)
    }
    fn post_decrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        self.fr.feed(data, Frame::Adler)
    }
    fn overhead(&self) -> usize {
        7
    }
}

/// The v2/v4 pad rule: `data>1300 → 0; ≥401 → &0x7F; else &0x3FF`.
fn pad_bucket(data_len: usize) -> usize {
    if data_len > 1300 {
        0
    } else if data_len >= 401 {
        (rand() & 0x7F) as usize
    } else {
        (rand() & 0x3FF) as usize
    }
}

/// `auth_sha1_v2` — extended padlen + `cid8‖connid` auth block, adler.
struct AuthSha1V2 {
    id: ClientId,
    sent_auth: bool,
    key: Vec<u8>,
    iv: Vec<u8>,
    fr: Framer,
}

impl AuthSha1V2 {
    fn new(srv: &ServerInfo) -> Self {
        AuthSha1V2 {
            id: ClientId::default(),
            sent_auth: false,
            key: srv.key.clone(),
            iv: srv.iv.clone(),
            fr: Framer::default(),
        }
    }

    /// `ss_sha1_hmac` — the hmac KEY is `iv‖key` (the binary concatenates
    /// `server_info+24` then `server_info+40` — send iv then master key),
    /// and the message is `buf` alone; first 10 bytes are kept.
    fn hmac10(&self, buf: &[u8]) -> [u8; 10] {
        let mut k = Vec::with_capacity(self.iv.len() + self.key.len());
        k.extend_from_slice(&self.iv);
        k.extend_from_slice(&self.key);
        hmac_sha1(&k, buf)[..10].try_into().unwrap()
    }

    fn salt(&self) -> u32 {
        let mut m = Vec::with_capacity(12 + self.key.len());
        m.extend_from_slice(b"auth_sha1_v2");
        m.extend_from_slice(&self.key);
        crc32(&m)
    }

    /// `auth_sha1_v2_pack_data`:
    /// `[len:2BE][padlen|0xFF+2BE][pad][data][adler]`, `len = data+pad+7` —
    /// padlen field counts itself plus pads (ext form adds 2).
    fn pack_data(&self, data: &[u8], out: &mut Vec<u8>) {
        let pad = pad_bucket(data.len());
        let field = pad + 1;
        let len = data.len() + field + 6;
        let at = out.len();
        out.extend_from_slice(&(len as u16).to_be_bytes());
        if pad > 0x7E {
            out.push(0xFF);
            out.extend_from_slice(&(field as u16).to_be_bytes());
            let pad_at = out.len();
            out.resize(pad_at + field - 3, 0);
            rand_bytes(&mut out[pad_at..]);
        } else {
            out.push(field as u8);
            let pad_at = out.len();
            out.resize(pad_at + field - 1, 0);
            rand_bytes(&mut out[pad_at..]);
        }
        out.extend_from_slice(data);
        out.resize(out.len() + 4, 0);
        fill_adler32(&mut out[at..]);
    }

    /// `auth_sha1_v2_pack_auth_data`:
    /// `[crc32("auth_sha1_v2"‖key):4][len][padlen|ext][pad][cid:8][connid][data][hmac10]`.
    fn pack_auth(&mut self, data: &[u8], out: &mut Vec<u8>) {
        let pad = pad_bucket(data.len());
        let field = pad + 1;
        let len = data.len() + field + 28;
        let at = out.len();
        out.extend_from_slice(&self.salt().to_le_bytes());
        out.extend_from_slice(&(len as u16).to_be_bytes());
        if pad > 0x7E {
            out.push(0xFF);
            out.extend_from_slice(&(field as u16).to_be_bytes());
            let pad_at = out.len();
            out.resize(pad_at + field - 3, 0);
            rand_bytes(&mut out[pad_at..]);
        } else {
            out.push(field as u8);
            let pad_at = out.len();
            out.resize(pad_at + field - 1, 0);
            rand_bytes(&mut out[pad_at..]);
        }
        let conn_id = self.id.bump();
        out.extend_from_slice(&self.id.cid.to_le_bytes());
        out.extend_from_slice(&conn_id.to_le_bytes());
        out.extend_from_slice(data);
        let tag = self.hmac10(&out[at..]);
        out.extend_from_slice(&tag);
    }
}

impl Protocol for AuthSha1V2 {
    fn pre_encrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        let mut out = Vec::new();
        let mut rest = data;
        if !self.sent_auth && !rest.is_empty() {
            let head = get_head_size(rest, 30).min(rest.len());
            self.pack_auth(&rest[..head], &mut out);
            rest = &rest[head..];
            self.sent_auth = true;
        }
        while rest.len() > 2000 {
            // `[len=2007][padlen=1][data:2000][adler]` fixed chunk.
            let at = out.len();
            out.extend_from_slice(&2007u16.to_be_bytes());
            out.push(1);
            out.extend_from_slice(&rest[..2000]);
            out.resize(out.len() + 4, 0);
            fill_adler32(&mut out[at..]);
            rest = &rest[2000..];
        }
        if !rest.is_empty() {
            self.pack_data(rest, &mut out);
        }
        Ok(out)
    }
    fn post_decrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        self.fr.feed(data, Frame::AdlerExt)
    }
    fn overhead(&self) -> usize {
        7
    }
}

/// `auth_sha1_v4` — crc16-protected len field + time-bearing auth block.
struct AuthSha1V4 {
    id: ClientId,
    sent_auth: bool,
    key: Vec<u8>,
    iv: Vec<u8>,
    fr: Framer,
}

impl AuthSha1V4 {
    fn new(srv: &ServerInfo) -> Self {
        AuthSha1V4 {
            id: ClientId::default(),
            sent_auth: false,
            key: srv.key.clone(),
            iv: srv.iv.clone(),
            fr: Framer::default(),
        }
    }

    /// `ss_sha1_hmac` — the hmac KEY is `iv‖key` (the binary concatenates
    /// `server_info+24` then `server_info+40` — send iv then master key),
    /// and the message is `buf` alone; first 10 bytes are kept.
    fn hmac10(&self, buf: &[u8]) -> [u8; 10] {
        let mut k = Vec::with_capacity(self.iv.len() + self.key.len());
        k.extend_from_slice(&self.iv);
        k.extend_from_slice(&self.key);
        hmac_sha1(&k, buf)[..10].try_into().unwrap()
    }

    /// `auth_sha1_v4_pack_data`:
    /// `[len:2BE][crc16(len):2][padlen|0xFF+2BE][pad][data][adler]`,
    /// `len = data+field+8`.
    fn pack_data(&self, data: &[u8], out: &mut Vec<u8>) {
        let pad = pad_bucket(data.len());
        let field = pad + 1;
        let len = data.len() + field + 8;
        let at = out.len();
        out.extend_from_slice(&(len as u16).to_be_bytes());
        out.extend_from_slice(&((crc32(&out[at..]) & 0xFFFF) as u16).to_le_bytes());
        if pad > 0x7E {
            out.push(0xFF);
            out.extend_from_slice(&(field as u16).to_be_bytes());
            let pad_at = out.len();
            out.resize(pad_at + field - 3, 0);
            rand_bytes(&mut out[pad_at..]);
        } else {
            out.push(field as u8);
            let pad_at = out.len();
            out.resize(pad_at + field - 1, 0);
            rand_bytes(&mut out[pad_at..]);
        }
        out.extend_from_slice(data);
        out.resize(out.len() + 4, 0);
        fill_adler32(&mut out[at..]);
    }

    /// `auth_sha1_v4_pack_auth_data`:
    /// `[len:2][crc32(len‖"auth_sha1_v4"‖key):4][padlen|ext][pad][time][cid:4][connid][data][hmac10]`.
    fn pack_auth(&mut self, data: &[u8], out: &mut Vec<u8>) {
        let pad = pad_bucket(data.len());
        let field = pad + 1;
        let len = data.len() + field + 28;
        let at = out.len();
        out.extend_from_slice(&(len as u16).to_be_bytes());
        let mut salt_src = Vec::with_capacity(14 + self.key.len());
        salt_src.extend_from_slice(&out[at..at + 2]);
        salt_src.extend_from_slice(b"auth_sha1_v4");
        salt_src.extend_from_slice(&self.key);
        out.extend_from_slice(&crc32(&salt_src).to_le_bytes());
        if pad > 0x7E {
            out.push(0xFF);
            out.extend_from_slice(&(field as u16).to_be_bytes());
            let pad_at = out.len();
            out.resize(pad_at + field - 3, 0);
            rand_bytes(&mut out[pad_at..]);
        } else {
            out.push(field as u8);
            let pad_at = out.len();
            out.resize(pad_at + field - 1, 0);
            rand_bytes(&mut out[pad_at..]);
        }
        let conn_id = self.id.bump();
        out.extend_from_slice(
            &(std::time::SystemTime::now()
                .duration_since(std::time::UNIX_EPOCH)
                .map(|d| d.as_secs() as u32)
                .unwrap_or(0))
            .to_le_bytes(),
        );
        out.extend_from_slice(&self.id.cid.to_le_bytes()[..4]);
        out.extend_from_slice(&conn_id.to_le_bytes());
        out.extend_from_slice(data);
        let tag = self.hmac10(&out[at..]);
        out.extend_from_slice(&tag);
    }
}

impl Protocol for AuthSha1V4 {
    fn pre_encrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        let mut out = Vec::new();
        let mut rest = data;
        if !self.sent_auth && !rest.is_empty() {
            let head = get_head_size(rest, 30).min(rest.len());
            self.pack_auth(&rest[..head], &mut out);
            rest = &rest[head..];
            self.sent_auth = true;
        }
        while rest.len() > 2000 {
            // `[len=2009][crc16][padlen=1][data:2000][adler]`.
            let at = out.len();
            out.extend_from_slice(&2009u16.to_be_bytes());
            out.extend_from_slice(&((crc32(&out[at..]) & 0xFFFF) as u16).to_le_bytes());
            out.push(1);
            out.extend_from_slice(&rest[..2000]);
            out.resize(out.len() + 4, 0);
            fill_adler32(&mut out[at..]);
            rest = &rest[2000..];
        }
        if !rest.is_empty() {
            self.pack_data(rest, &mut out);
        }
        Ok(out)
    }
    fn post_decrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        self.fr.feed(data, Frame::AdlerExtCrcLen)
    }
    fn overhead(&self) -> usize {
        9
    }
}

// ---------------------------------------------------------------------------
// auth_aes128_md5 / auth_aes128_sha1
// ---------------------------------------------------------------------------

#[derive(Clone, Copy, PartialEq)]
enum HashKind {
    Md5,
    Sha1,
}

impl HashKind {
    fn hmac(&self, key: &[u8], data: &[u8]) -> Vec<u8> {
        match self {
            HashKind::Md5 => hmac_md5(key, data).to_vec(),
            HashKind::Sha1 => hmac_sha1(key, data).to_vec(),
        }
    }
}

/// `auth_aes128_*` local: uid + user_key resolution + per-record uid counter.
struct AuthAes128 {
    kind: HashKind,
    id: ClientId,
    sent_auth: bool,
    key: Vec<u8>,
    iv: Vec<u8>,
    uid: u32,
    user_key: Vec<u8>,
    /// `trans_id`/`recv_id` — the uid counters embedded in record hmac keys
    /// (`v1[3] = 0x100000001`: both start at 1).
    trans_id: u32,
    recv_id: u32,
    last_data_len: usize,
    fr: Framer,
}

impl AuthAes128 {
    fn new(srv: &ServerInfo, kind: HashKind) -> Self {
        // `uid:key` param resolution — aes128 hashes the raw key part with
        // the proto hash (`(a3+64)` = ss_*_hash_func); falls back to a
        // random uid + the master key.
        let (uid, user_key) = match auth_server_param_parse(&srv.param) {
            Some((uid, k)) => {
                let digest: Vec<u8> = match kind {
                    HashKind::Md5 => md5::Md5::digest(k.as_bytes()).to_vec(),
                    HashKind::Sha1 => sha1::Sha1::digest(k.as_bytes()).to_vec(),
                };
                (uid, digest)
            }
            None => {
                let mut u = [0u8; 4];
                rand_bytes(&mut u);
                (u32::from_le_bytes(u), srv.key.clone())
            }
        };
        AuthAes128 {
            kind,
            id: ClientId::default(),
            sent_auth: false,
            key: srv.key.clone(),
            iv: srv.iv.clone(),
            uid,
            user_key,
            trans_id: 1,
            recv_id: 1,
            last_data_len: 0,
            fr: Framer::default(),
        }
    }

    /// `get_rand_len(data_len, last_data_len, buf_cap)`.
    fn rand_len(&self, data_len: usize) -> usize {
        const BUF_CAP: usize = 2048;
        if data_len > 1300 || self.last_data_len > 1300 || BUF_CAP <= data_len {
            0
        } else if data_len >= 1101 {
            (rand() & 0x7F) as usize
        } else if data_len >= 901 {
            (rand() & 0xFF) as usize
        } else if data_len >= 401 {
            (rand() & 0x1FF) as usize
        } else {
            (rand() & 0x3FF) as usize
        }
    }

    /// `auth_aes128_*_pack_data`: `[len:2LE][hmac2(len)][padlen|0xFF+2LE][pad][data][hmac4]`
    /// — both hmacs keyed by `user_key‖trans_id` (`v14 = key‖uid_ctr`).
    fn pack_data(&mut self, data: &[u8], out: &mut Vec<u8>) {
        let rand_len = self.rand_len(data.len());
        let field = rand_len + 1;
        let len = data.len() + field + 8;
        let mut key = self.user_key.clone();
        key.extend_from_slice(&self.trans_id.to_le_bytes());
        self.trans_id = self.trans_id.wrapping_add(1);
        let at = out.len();
        out.extend_from_slice(&(len as u16).to_le_bytes());
        out.extend_from_slice(&self.kind.hmac(&key, &out[at..])[..2]);
        if rand_len >= 0x7F {
            out.push(0xFF);
            out.extend_from_slice(&(field as u16).to_le_bytes());
            let pad_at = out.len();
            out.resize(pad_at + field - 3, 0);
            rand_bytes(&mut out[pad_at..]);
        } else {
            out.push(field as u8);
            let pad_at = out.len();
            out.resize(pad_at + field - 1, 0);
            rand_bytes(&mut out[pad_at..]);
        }
        out.extend_from_slice(data);
        out.resize(out.len() + 4, 0);
        let h = self.kind.hmac(&key, &out[at..at + len - 4]);
        out[at + len - 4..].copy_from_slice(&h[..4]);
        self.last_data_len = data.len();
    }

    /// `auth_aes128_*_pack_auth_data` — the 31-byte header + pads + data +
    /// trailing hmac4 record.
    fn pack_auth(&mut self, data: &[u8], out: &mut Vec<u8>) {
        let padlen = if data.len() > 400 {
            (rand() & 0x1FF) as usize
        } else {
            (rand() & 0x3FF) as usize
        };
        let total = padlen + data.len() + 35;
        // `v17 = iv‖key` — auth hmacs key material (server_info+24‖+40).
        let mut keyiv = self.iv.clone();
        keyiv.extend_from_slice(&self.key);

        // v56 block: [time:4][cid:4][connid:4][total+4:2][rand_lo][pad_hi]
        let mut blk = [0u8; 16];
        blk[..4].copy_from_slice(
            &(std::time::SystemTime::now()
                .duration_since(std::time::UNIX_EPOCH)
                .map(|d| d.as_secs() as u32)
                .unwrap_or(0))
            .to_le_bytes(),
        );
        blk[4..8].copy_from_slice(&self.id.cid.to_le_bytes()[..4]);
        blk[8..12].copy_from_slice(&self.id.bump().to_le_bytes());
        blk[12..14].copy_from_slice(&(total as u16).to_le_bytes());
        blk[14] = padlen as u8;
        blk[15] = (padlen >> 8) as u8;

        // aes key = bytes_to_key(b64(user_key) ‖ proto-name, 16); cbc the blk.
        let mut m = super::base64_encode(&self.user_key).into_bytes();
        m.extend_from_slice(match self.kind {
            HashKind::Md5 => b"auth_aes128_md5".as_slice(),
            HashKind::Sha1 => b"auth_aes128_sha1".as_slice(),
        });
        let aes_key = super::cipher::bytes_to_key(&m, 16);
        let mut enc = blk;
        aes128_cbc_encrypt(&mut enc, &aes_key);

        // auth block = [uid:4][enc16][hmac4(key=keyiv over the 20B)]
        let mut auth = Vec::with_capacity(24);
        auth.extend_from_slice(&self.uid.to_le_bytes());
        auth.extend_from_slice(&enc);
        auth.extend_from_slice(&self.kind.hmac(&keyiv, &auth)[..4]);

        // wire: [rand:1][hmac6(keyiv, a6[..1])][auth:24][pad][data][hmac4(user_key)]
        let at = out.len();
        out.push(0);
        rand_bytes(&mut out[at..at + 1]);
        let h = self.kind.hmac(&keyiv, &out[at..]);
        out.extend_from_slice(&h[..6]);
        out.extend_from_slice(&auth);
        let pad_at = out.len();
        out.resize(pad_at + padlen, 0);
        rand_bytes(&mut out[pad_at..]);
        out.extend_from_slice(data);
        let h = self.kind.hmac(&self.user_key, &out[at..]);
        out.extend_from_slice(&h[..4]);
    }
}

/// `ss_aes_128_cbc` — single-block AES-128-CBC with a zero IV.
fn aes128_cbc_encrypt(block: &mut [u8; 16], key: &[u8]) {
    use aes::cipher::{BlockCipherEncrypt, KeyInit};
    let c = aes::Aes128::new_from_slice(key).unwrap();
    let mut xored = *block;
    c.encrypt_block((&mut xored).into());
    *block = xored;
}

impl Protocol for AuthAes128 {
    fn pre_encrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        let mut out = Vec::new();
        let mut rest = data;
        if !self.sent_auth && !rest.is_empty() {
            // `v15 = a3 >= 0x4B0 ? 1200 : a3` — the auth record carries up to
            // 1200 bytes of the head+payload, not just the addr head.
            let head = rest.len().min(1200);
            self.pack_auth(&rest[..head], &mut out);
            rest = &rest[head..];
            self.sent_auth = true;
        }
        while rest.len() > 2000 {
            self.pack_data(&rest[..2000], &mut out);
            rest = &rest[2000..];
        }
        if !rest.is_empty() {
            self.pack_data(rest, &mut out);
        }
        Ok(out)
    }

    /// `auth_aes128_*_client_post_decrypt`: `[len:2LE][hmac2][padlen][pad][data][hmac4]`,
    /// hmac key = `iv‖recv_id` (recv counter ++ per record).
    fn post_decrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        self.fr.recv.extend_from_slice(data);
        let mut out = Vec::new();
        loop {
            if self.fr.recv.len() < 5 {
                return Ok(out);
            }
            let r = &self.fr.recv;
            let len = u16::from_le_bytes([r[0], r[1]]) as usize;
            let mut key = self.user_key.clone();
            key.extend_from_slice(&self.recv_id.to_le_bytes());
            if self.kind.hmac(&key, &r[..2])[..2] != r[2..4] {
                self.fr.recv.clear();
                return Err("ssr aes128 len hmac mismatch".into());
            }
            if r[1] > 0x1F || len <= 7 {
                self.fr.recv.clear();
                return Err("ssr aes128 frame length out of range".into());
            }
            if self.fr.recv.len() < len {
                return Ok(out);
            }
            if self.kind.hmac(&key, &r[..len - 4])[..4] != r[len - 4..len] {
                self.fr.recv.clear();
                return Err("ssr aes128 record hmac mismatch".into());
            }
            let mut padlen = r[4] as usize;
            if padlen == 0xFF {
                padlen = u16::from_le_bytes([r[5], r[6]]) as usize;
            }
            if len < padlen + 8 {
                self.fr.recv.clear();
                return Err("ssr aes128 pad out of range".into());
            }
            let data_len = len - padlen - 8;
            out.extend_from_slice(&r[4 + padlen..4 + padlen + data_len]);
            self.recv_id = self.recv_id.wrapping_add(1);
            self.last_data_len = data_len;
            self.fr.recv.drain(..len);
        }
    }

    /// `auth_aes128_*_client_udp_pre_encrypt`:
    /// `[data][uid:4LE][hmac4(user_key, data‖uid)]`.
    fn udp_pre_encrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        let mut out = data.to_vec();
        out.extend_from_slice(&self.uid.to_le_bytes());
        let h = self.kind.hmac(&self.user_key, &out);
        out.extend_from_slice(&h[..4]);
        Ok(out)
    }

    /// `auth_aes128_*_client_udp_post_decrypt`:
    /// `[data][hmac4(server key, data)]` — verify key is `server_info+40`
    /// (the master key buffer, not the iv).
    fn udp_post_decrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        if data.len() < 5 {
            return Ok(Vec::new());
        }
        let n = data.len() - 4;
        let h = self.kind.hmac(&self.key, &data[..n]);
        if h[..4] == data[n..] {
            Ok(data[..n].to_vec())
        } else {
            Ok(Vec::new())
        }
    }

    fn overhead(&self) -> usize {
        9
    }
}

/// `chunk_encode` re-export for `auth_chain`.
pub(crate) fn chunk_with<F: Fn(&[u8], &mut Vec<u8>)>(data: &[u8], pack: F) -> Vec<u8> {
    chunk_encode(data, pack)
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::ssr::{ServerInfo, XorShift};

    fn srv() -> ServerInfo {
        ServerInfo {
            host: "example.com".into(),
            port: 8388,
            param: "1000:c3VicyBrZXk".into(),
            obfs_param: String::new(),
            key: b"0123456789abcdef0123456789abcdef".to_vec(),
            iv: b"iv-0123456789abcd".to_vec(),
            tcp_mss: 1452,
            overhead: 0,
        }
    }

    const PROTOS: &[&str] = &[
        "origin",
        "plain",
        "verify_simple",
        "auth_simple",
        "auth_sha1",
        "auth_sha1_v2",
        "auth_sha1_v4",
        "auth_aes128_md5",
        "auth_aes128_sha1",
    ];

    /// Server→client frames for `name`, built with the same pack helpers
    /// the binary's server side uses (`post_decrypt` never sees an auth
    /// record — only the client's first packet carries one).
    fn server_frames(name: &str, srv: &ServerInfo, payload: &[u8]) -> Vec<u8> {
        let mut out = Vec::new();
        match name {
            "origin" | "plain" => out.extend_from_slice(payload),
            "verify_simple" | "auth_simple" => {
                out = chunk_encode(payload, pack_crc);
            }
            "auth_sha1" => out = chunk_encode(payload, pack_adler),
            "auth_sha1_v2" => {
                let s = AuthSha1V2::new(srv);
                let mut d = payload;
                while d.len() > 2000 {
                    s.pack_data(&d[..2000], &mut out);
                    d = &d[2000..];
                }
                if !d.is_empty() {
                    s.pack_data(d, &mut out);
                }
            }
            "auth_sha1_v4" => {
                let s = AuthSha1V4::new(srv);
                let mut d = payload;
                while d.len() > 2000 {
                    s.pack_data(&d[..2000], &mut out);
                    d = &d[2000..];
                }
                if !d.is_empty() {
                    s.pack_data(d, &mut out);
                }
            }
            "auth_aes128_md5" => {
                let mut s = AuthAes128::new(srv, HashKind::Md5);
                let mut d = payload;
                while d.len() > 2000 {
                    s.pack_data(&d[..2000], &mut out);
                    d = &d[2000..];
                }
                if !d.is_empty() {
                    s.pack_data(d, &mut out);
                }
            }
            "auth_aes128_sha1" => {
                let mut s = AuthAes128::new(srv, HashKind::Sha1);
                let mut d = payload;
                while d.len() > 2000 {
                    s.pack_data(&d[..2000], &mut out);
                    d = &d[2000..];
                }
                if !d.is_empty() {
                    s.pack_data(d, &mut out);
                }
            }
            _ => panic!("no server-frame model for {name}"),
        }
        out
    }

    /// Client→server: `pre_encrypt` keeps the data sections verbatim inside
    /// auth/data records (encryption lives in the cipher layer), so the
    /// payload must appear contiguous in the wire output.
    #[test]
    fn client_wire_carries_payload() {
        for name in PROTOS {
            let mut enc = new_protocol(name, &srv()).unwrap();
            let head = enc.pre_encrypt(b"\x01\x7f\x00\x00\x01\x1f\x90").unwrap();
            let body = enc
                .pre_encrypt(b"hello protocol layer, chunked twice for good measure")
                .unwrap();
            let mut wire = head;
            wire.extend_from_slice(&body);
            assert!(
                wire.windows(7)
                    .any(|w| w == b"\x01\x7f\x00\x00\x01\x1f\x90"),
                "{name}: addr head not verbatim in wire"
            );
            assert!(
                wire.windows(7).any(|w| w == b"hello p"),
                "{name}: payload not verbatim in wire"
            );
        }
    }

    /// Server→client: frames generated by the pack helpers must decode back
    /// to the exact payload through `post_decrypt`.
    #[test]
    fn server_frames_decode() {
        for name in PROTOS {
            let s = srv();
            let payload = b"server reply stream, split over several records for coverage........";
            let wire = server_frames(name, &s, payload);
            let mut dec = new_protocol(name, &s).unwrap();
            let mut plain = dec.post_decrypt(&wire).unwrap();
            plain.extend_from_slice(&dec.post_decrypt(&[]).unwrap());
            assert_eq!(plain, payload, "{name}");
        }
    }

    /// Feed `post_decrypt` one byte at a time — the reassembler must hold
    /// state across arbitrary cuts.
    #[test]
    fn byte_at_a_time() {
        for name in PROTOS {
            let s = srv();
            let wire = server_frames(name, &s, b"abcdefghijkl");
            let mut dec = new_protocol(name, &s).unwrap();
            let mut plain = Vec::new();
            for b in &wire {
                plain.extend_from_slice(&dec.post_decrypt(&[*b]).unwrap_or_default());
            }
            assert_eq!(plain, b"abcdefghijkl", "{name}: partial feed broke");
        }
    }

    /// The auth_sha1 client auth record: `[crc32(key):4][len:2BE][padlen]
    /// [pad:padlen-1][time][cid:4][connid][data][hmac10(iv‖key, record[..len-10])]`
    /// — `len` is the *total* record size including the crc32 salt.
    #[test]
    fn auth_sha1_auth_record_shape() {
        let s = srv();
        let mut enc = AuthSha1::new(&s);
        let mut out = Vec::new();
        enc.pack_auth(b"ADDR", &mut out);
        assert_eq!(&out[..4], &crc32(&s.key).to_le_bytes());
        let len = u16::from_be_bytes([out[4], out[5]]) as usize;
        assert_eq!(out.len(), len);
        let padlen = out[6] as usize;
        let data_at = 7 + padlen - 1 + 12;
        let data_len = len - padlen - 28;
        assert_eq!(&out[data_at..data_at + data_len], b"ADDR");
        let tag = enc.hmac10(&out[..len - 10]);
        assert_eq!(&out[len - 10..], &tag);
    }

    /// auth_aes128 udp: client signs `data‖uid` with `user_key`; the client
    /// verifies server packets signed with the master key.
    #[test]
    fn udp_roundtrip() {
        let s = srv();
        for name in ["auth_aes128_md5", "auth_aes128_sha1"] {
            let kind = if name.ends_with("md5") {
                HashKind::Md5
            } else {
                HashKind::Sha1
            };
            let mut enc = new_protocol(name, &s).unwrap();
            let mut dec = new_protocol(name, &s).unwrap();
            let pkt = enc.udp_pre_encrypt(b"   Ppayload").unwrap();
            // client packet = data‖uid‖hmac4(user_key, data‖uid)
            let n = pkt.len();
            let user_key: Vec<u8> = match kind {
                HashKind::Md5 => md5::Md5::digest(b"c3VicyBrZXk").to_vec(),
                HashKind::Sha1 => sha1::Sha1::digest(b"c3VicyBrZXk").to_vec(),
            };
            assert_eq!(
                &pkt[n - 4..],
                &kind.hmac(&user_key, &pkt[..n - 4])[..4],
                "{name}: client udp hmac"
            );
            // server packet = data‖hmac4(master_key, data)
            let mut srv_pkt = b"server-udp".to_vec();
            let h = kind.hmac(&s.key, &srv_pkt);
            srv_pkt.extend_from_slice(&h[..4]);
            assert_eq!(
                dec.udp_post_decrypt(&srv_pkt).unwrap(),
                b"server-udp",
                "{name}"
            );
        }
    }

    /// `from_bin_datalen`: the binary packs `datalen` LE into the seed's
    /// first two bytes and runs exactly 4 mixing rounds.
    #[test]
    fn datalen_seed() {
        let bin = [1u8, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16];
        let mut a = XorShift::from_bin_datalen(&bin, 1440);
        let mut b = XorShift::from_bin_datalen(&bin, 1440);
        let mut c = XorShift::from_bin_datalen(&bin, 1441);
        assert_eq!(a.next(), b.next());
        assert_ne!(a.next(), c.next());
    }
}
