//! `auth_chain_a`–`f` (`_auth_chain_*` in the corpus): per-record rc4'd data
//! with hmac-chained length fields, a 36-byte auth record, sorted size
//! tables (b/c/d/e/f), and the stateless UDP packet form.
//!
//! Local ctx layout mirrors the 0xF0 block: `recv_id`/`trans_id` start at 1
//! (`v1[3] = 0x100000001`), `send_hash` at +56, `recv_hash` at +72, the
//! per-direction xorshift at +88 (send) / +104 (recv), size tables at
//! +224/+232.

use super::proto::Protocol;
use super::{
    auth_server_param_parse, base64_encode, hmac_md5, rand_bytes, rand_vec, ServerInfo, XorShift,
};

const OVERHEAD: u16 = 4;

/// `Rc4` — the `aca_crypto` stream (EVP NID 5, key_len 16, iv_len 0).
struct Rc4 {
    s: [u8; 256],
    i: u8,
    j: u8,
}

impl Rc4 {
    fn new(key: &[u8]) -> Rc4 {
        let mut s = [0u8; 256];
        for (i, e) in s.iter_mut().enumerate() {
            *e = i as u8;
        }
        let mut j = 0u8;
        for i in 0..256 {
            j = j.wrapping_add(s[i]).wrapping_add(key[i % key.len()]);
            s.swap(i, j as usize);
        }
        Rc4 { s, i: 0, j: 0 }
    }
    fn apply(&mut self, data: &mut [u8]) {
        for b in data.iter_mut() {
            self.i = self.i.wrapping_add(1);
            self.j = self.j.wrapping_add(self.s[self.i as usize]);
            self.s.swap(self.i as usize, self.j as usize);
            *b ^= self.s[self.s[self.i as usize].wrapping_add(self.s[self.j as usize]) as usize];
        }
    }
}

/// `base64(user_key) ‖ base64(seed16)` -> `bytes_to_key(.., 16)` -> RC4.
fn aca_key(user_key: &[u8], seed16: &[u8; 16]) -> Vec<u8> {
    let mut m = base64_encode(user_key).into_bytes();
    m.extend_from_slice(base64_encode(seed16).as_bytes());
    super::cipher::bytes_to_key(&m, 16)
}

/// Sorted u32 size table (`{count, capacity?, entries}` — the binary keeps a
/// count and a malloc'd run; f allocates 64 slots up front).
struct SizeTable {
    cap: usize,
    v: Vec<u32>,
}

/// `auth_chain_size_cmp` ordering — plain ascending.
fn build_table(rng: &mut XorShift, count: usize, cap: usize) -> SizeTable {
    let mut v = Vec::with_capacity(count.max(cap));
    for _ in 0..count {
        v.push(next_entry(rng));
    }
    v.sort_unstable();
    SizeTable { cap, v }
}

/// The shared entry draw: `r = next() % 0x924`, wrapped at 0x7F8 then 0x5A0.
fn next_entry(rng: &mut XorShift) -> u32 {
    let mut r = (rng.next() % 0x924) as u32;
    if r >= 0x7F8 {
        r -= 2040;
    }
    if r >= 0x5A0 {
        r -= 1440;
    }
    r
}

/// `auth_chain_d_check_and_patch_data_size`: while `count < capacity &&
/// last < 1300` append clamped entries; re-sort. c/d/e allocate
/// `4*count+12` (count+3 slots); f allocates 64.
fn check_and_patch(t: &mut SizeTable, rng: &mut XorShift) {
    while t.v.len() < t.cap && *t.v.last().unwrap_or(&0) < 1300 {
        t.v.push(next_entry(rng));
    }
    t.v.sort_unstable();
}

/// Lower-bound index of the first entry `>= pos`.
fn lower_bound(v: &[u32], pos: u32) -> usize {
    v.partition_point(|&e| e < pos)
}

pub struct Chain {
    variant: u8,
    key: Vec<u8>,
    iv: Vec<u8>,
    param: String,
    send_mss: u16,
    uid: u32,
    user_key: Vec<u8>,
    /// `local_client_id` — rand8 per connection, low 4 bytes sent.
    cid: [u8; 8],
    /// `connection_id` — `(rand & 0xFFFFFF)+1`, re-seeded on rollover.
    conn_id: u32,
    trans_id: u32,
    recv_id: u32,
    send_hash: [u8; 16],
    recv_hash: [u8; 16],
    send_rng: XorShift,
    recv_rng: XorShift,
    enc: Option<Rc4>,
    dec: Option<Rc4>,
    t1: Option<SizeTable>,
    t2: Option<SizeTable>,
    /// The builder RNG state after set_server_info — d/e/f keep it alive so
    /// `check_and_patch` continues the same stream.
    build_rng: XorShift,
    recv: Vec<u8>,
    sent_auth: bool,
    /// Client-side `post_decrypt` strips the peer's `tcp_mss` prefix from
    /// the first received record. The binary only ships the client class;
    /// tests clear this to stand up the peer.
    client_side: bool,
}

/// `new_obfs` + `set_server_info` for the chain family.
pub fn new_chain(name: &str, srv: &ServerInfo) -> Result<Box<dyn Protocol>, String> {
    Ok(Box::new(new_chain_obj(name, srv)?))
}

fn new_chain_obj(name: &str, srv: &ServerInfo) -> Result<Chain, String> {
    let variant = name.as_bytes().get(11).copied().unwrap_or(b'a');
    if !(b'a'..=b'f').contains(&variant) {
        return Err(format!("unsupported ssr protocol {name:?}"));
    }
    // `auth_server_param_parse`: `uid:key` or random uid + master key.
    let (uid, user_key) = match auth_server_param_parse(&srv.param) {
        Some((u, k)) => (u, k.as_bytes().to_vec()),
        None => {
            let mut u = [0u8; 4];
            rand_bytes(&mut u);
            (u32::from_le_bytes(u), srv.key.clone())
        }
    };
    let mut c = Chain {
        variant,
        key: srv.key.clone(),
        iv: srv.iv.clone(),
        param: srv.param.clone(),
        send_mss: srv.tcp_mss,
        uid,
        user_key,
        cid: rand_vec(8).try_into().unwrap(),
        conn_id: 0,
        trans_id: 1,
        recv_id: 1,
        send_hash: [0; 16],
        recv_hash: [0; 16],
        send_rng: XorShift::seeded(),
        recv_rng: XorShift::seeded(),
        enc: None,
        dec: None,
        t1: None,
        t2: None,
        build_rng: XorShift::seeded(),
        recv: Vec::new(),
        sent_auth: false,
        client_side: true,
    };
    c.build_tables();
    Ok(c)
}

impl Chain {
    /// `*_set_server_info` table builders — all seed
    /// `shift128plus_init_from_bin(server_info+40, +58)` = the master KEY.
    /// f xors a big-endian `time()/86400` pattern into the seed's first 8
    /// bytes; c does NOT call `check_and_patch` (d/e/f do).
    fn build_tables(&mut self) {
        match self.variant {
            b'b' => {
                let mut rng = XorShift::from_bin(&self.key);
                let n1 = (rng.next() & 7) as usize + 4;
                self.t1 = Some(build_table(&mut rng, n1, n1));
                let n2 = (rng.next() & 0xF) as usize + 8;
                self.t2 = Some(build_table(&mut rng, n2, n2));
                self.build_rng = rng;
            }
            b'c' => {
                // c's builder: `malloc(4*count)` exact, no patch call.
                let mut rng = XorShift::from_bin(&self.key);
                let n = (rng.next() % 0x18) as usize + 12;
                self.t1 = Some(build_table(&mut rng, n, n));
                self.build_rng = rng;
            }
            b'd' | b'e' => {
                let mut rng = XorShift::from_bin(&self.key);
                let n = (rng.next() % 0x18) as usize + 12;
                // `check_and_patch` appends until `last >= 1300` or the count
                // hits 64 (it writes past d's nominal `4*count` malloc in the
                // original — the cap is the `count > 62` break).
                let mut t = build_table(&mut rng, n, 64);
                check_and_patch(&mut t, &mut rng);
                self.t1 = Some(t);
                self.build_rng = rng;
            }
            b'f' => {
                // The `#interval` parse exists but its acceptance condition
                // (`(v-1) < 0x7FFF..E && sign-bit set`) can never hold — the
                // quantum is always `time()/86400`. The NEON shuffle emits
                // q's bytes big-endian into the seed's first 8 bytes.
                let q = now_secs() / 86400;
                let mut key = self.key.clone();
                key.resize(16, 0);
                for i in 0..8 {
                    key[i] ^= (q >> (56 - 8 * i)) as u8;
                }
                let mut rng = XorShift::from_bin(&key);
                let n = (rng.next() % 0x18) as usize + 12;
                // `malloc(0x100)` — 64 entry slots, patch fills toward it.
                let mut t = build_table(&mut rng, n, 64);
                check_and_patch(&mut t, &mut rng);
                self.t1 = Some(t);
                self.build_rng = rng;
            }
            _ => {}
        }
    }

    /// `auth_chain_get_rand_len` — flag 1 (send/`pack_data`) seeds from
    /// `send_hash` and drives `send_rng`; flag 0 (`post_decrypt`) uses
    /// `recv_hash`/`recv_rng`. Each variant orders its early-out and the
    /// `shift128plus_init_from_bin_datalen` reseed differently — a/b/d
    /// return before reseeding, c/e/f reseed first.
    fn get_rand_len(&mut self, datalen: usize, send: bool) -> usize {
        let pos = OVERHEAD as usize + datalen;
        match self.variant {
            b'a' => {
                if datalen > 1440 {
                    return 0;
                }
                self.reseed(datalen, send);
                chain_a_rand(self.rng_of(send), datalen)
            }
            b'b' => {
                if datalen > 1439 {
                    return 0;
                }
                self.reseed(datalen, send);
                self.chain_b_rand(datalen, pos, send)
            }
            b'c' => {
                self.reseed(datalen, send);
                self.chain_c_rand(datalen, pos, send)
            }
            b'd' => {
                let last = self.t1.as_ref().and_then(|t| t.v.last()).copied();
                if pos as u32 >= last.unwrap_or(0) {
                    return 0;
                }
                self.reseed(datalen, send);
                self.chain_d_rand(pos, send)
            }
            b'e' | b'f' => {
                self.reseed(datalen, send);
                self.chain_e_rand(pos)
            }
            _ => 0,
        }
    }

    fn reseed(&mut self, datalen: usize, send: bool) {
        let seed = if send { self.send_hash } else { self.recv_hash };
        *self.rng_of(send) = XorShift::from_bin_datalen(&seed, datalen);
    }

    fn rng_of(&mut self, send: bool) -> &mut XorShift {
        if send {
            &mut self.send_rng
        } else {
            &mut self.recv_rng
        }
    }

    /// b: lower_bound over t1 then t2, each `idx = lo + next() % count`;
    /// falls back to the a buckets.
    fn chain_b_rand(&mut self, datalen: usize, pos: usize, send: bool) -> usize {
        let pos = pos as u32;
        let rng = if send {
            &mut self.send_rng
        } else {
            &mut self.recv_rng
        };
        if let Some(t) = &self.t1 {
            let lo = lower_bound(&t.v, pos);
            let n = t.v.len();
            let idx = lo + (rng.next() % n as u64) as usize;
            if idx < n {
                return (t.v[idx] - pos) as usize;
            }
        }
        if let Some(t) = &self.t2 {
            let lo = lower_bound(&t.v, pos);
            let n = t.v.len();
            let idx = lo + (rng.next() % n as u64) as usize;
            if idx < n {
                return (t.v[idx] - pos) as usize;
            }
            if idx < n + lo - 1 {
                return 0;
            }
        }
        chain_a_rand(rng, datalen)
    }

    /// c: past the last boundary falls back to the a buckets (with the
    /// `>1440` early-out); inside picks `lo + next() % (count - lo)`.
    fn chain_c_rand(&mut self, datalen: usize, pos: usize, send: bool) -> usize {
        let pos = pos as u32;
        let rng = if send {
            &mut self.send_rng
        } else {
            &mut self.recv_rng
        };
        let Some(t) = &self.t1 else { return 0 };
        if pos >= *t.v.last().unwrap_or(&0) {
            if datalen > 1440 {
                return 0;
            }
            return chain_a_rand(rng, datalen);
        }
        let lo = lower_bound(&t.v, pos);
        let span = t.v.len() - lo;
        let idx = lo + (rng.next() % span.max(1) as u64) as usize;
        (t.v[idx] - pos) as usize
    }

    /// d: same pick as c but no bucket fallback (early-out before reseed).
    fn chain_d_rand(&mut self, pos: usize, send: bool) -> usize {
        let pos = pos as u32;
        let rng = if send {
            &mut self.send_rng
        } else {
            &mut self.recv_rng
        };
        let Some(t) = &self.t1 else { return 0 };
        let lo = lower_bound(&t.v, pos);
        let span = t.v.len() - lo;
        let idx = lo + (rng.next() % span.max(1) as u64) as usize;
        (t.v[idx] - pos) as usize
    }

    /// e/f: deterministic lower_bound pick, no rng draw.
    fn chain_e_rand(&mut self, pos: usize) -> usize {
        let pos = pos as u32;
        let Some(t) = &self.t1 else { return 0 };
        if pos >= *t.v.last().unwrap_or(&0) {
            return 0;
        }
        let idx = lower_bound(&t.v, pos);
        (t.v[idx] - pos) as usize
    }

    /// `auth_chain_a_pack_data` — `[len^hash:2LE][rand/data interleaved][hmac2]`.
    fn pack_data(&mut self, data: &[u8], out: &mut Vec<u8>) {
        let rand_len = self.get_rand_len(data.len(), true);
        let at = out.len();
        let xored =
            (data.len() as u16) ^ u16::from_le_bytes([self.send_hash[14], self.send_hash[15]]);
        out.extend_from_slice(&xored.to_le_bytes());
        // Split offset: `v15 = next() % 0x200000011 % rand_len` — the draw
        // happens whenever rand_len >= 1 (data may be empty).
        let split = if rand_len > 0 {
            ((self.send_rng.next() % 0x200000011) % rand_len as u64) as usize
        } else {
            0
        };
        let pads = rand_vec(rand_len);
        out.extend_from_slice(&pads[..split]);
        let mut ct = data.to_vec();
        if let Some(r) = &mut self.enc {
            r.apply(&mut ct);
        }
        out.extend_from_slice(&ct);
        out.extend_from_slice(&pads[split..]);
        // `ss_md5_hmac_with_key(send_hash, rec, len+2, user_key‖trans_id)`.
        let mut mk = self.user_key.clone();
        mk.extend_from_slice(&self.trans_id.to_le_bytes());
        self.trans_id = self.trans_id.wrapping_add(1);
        self.send_hash = hmac_md5(&mk, &out[at..]);
        out.extend_from_slice(&self.send_hash[..2]);
    }

    /// `auth_chain_*_pack_auth_data` — the 36-byte auth record plus the first
    /// `pack_data` frame.
    fn pack_auth(&mut self, data: &[u8], out: &mut Vec<u8>) {
        let conn_id = self.bump_conn();
        // check_head: rand4 + hmac8(iv‖key).
        let _at = out.len();
        let mut check = [0u8; 4];
        rand_bytes(&mut check);
        let mut mac_key = self.iv.clone();
        mac_key.extend_from_slice(&self.key);
        self.send_hash = hmac_md5(&mac_key, &check);
        out.extend_from_slice(&check);
        out.extend_from_slice(&self.send_hash[..8]);
        // auth block: [time][cid][connid][overhead:2][0:2] aes-128-cbc'd.
        let mut blk = [0u8; 16];
        blk[..4].copy_from_slice(&now_secs32().to_le_bytes());
        blk[4..8].copy_from_slice(&self.cid[..4]);
        blk[8..12].copy_from_slice(&conn_id.to_le_bytes());
        blk[12..14].copy_from_slice(&OVERHEAD.to_le_bytes());
        let mut key_src = base64_encode(&self.user_key).into_bytes();
        key_src.extend_from_slice(format!("auth_chain_{}", self.variant as char).as_bytes());
        let aes_key = super::cipher::bytes_to_key(&key_src, 16);
        aes128_cbc(&mut blk, &aes_key);
        let mut auth = Vec::with_capacity(24);
        let uid_x = self.uid ^ u32::from_le_bytes(self.send_hash[8..12].try_into().unwrap());
        auth.extend_from_slice(&uid_x.to_le_bytes());
        auth.extend_from_slice(&blk);
        auth.extend_from_slice(&hmac_md5(&self.user_key, &auth)[..4]);
        debug_assert_eq!(auth.len(), 24);
        self.recv_hash = hmac_md5(&self.user_key, &auth[..20]);
        out.extend_from_slice(&auth[..20]);
        out.extend_from_slice(&self.recv_hash[..4]);
        // `aca_env_init`: rc4 env keyed by b64(uk)‖b64(send_hash); both dirs.
        let key = aca_key(&self.user_key, &self.send_hash);
        self.enc = Some(Rc4::new(&key));
        self.dec = Some(Rc4::new(&key));
        // Embedded first frame.
        self.pack_data(data, out);
    }

    /// Python `auth_data()` semantics: rollover at 0xFF000000 re-seeds the
    /// client id and connection id, then increments.
    fn bump_conn(&mut self) -> u32 {
        if self.conn_id == 0 || self.conn_id > 0xFF00_0000 {
            self.cid = rand_vec(8).try_into().unwrap();
            let mut b = [0u8; 4];
            rand_bytes(&mut b);
            self.conn_id = u32::from_le_bytes(b) & 0xFF_FFFF;
        }
        self.conn_id = self.conn_id.wrapping_add(1);
        self.conn_id
    }
}

fn aes128_cbc(block: &mut [u8; 16], key: &[u8]) {
    use aes::cipher::{BlockCipherEncrypt, KeyInit};
    let c = aes::Aes128::new_from_slice(key).unwrap();
    let mut xored = *block;
    c.encrypt_block((&mut xored).into());
    *block = xored;
}

/// `auth_chain_a_get_rand_len` buckets.
fn chain_a_rand(rng: &mut XorShift, datalen: usize) -> usize {
    let r = rng.next();
    if datalen >= 1301 {
        (r % 31) as usize
    } else if datalen >= 901 {
        (r % 127) as usize
    } else if datalen >= 401 {
        (r % 521) as usize
    } else {
        (r % 1021) as usize
    }
}

use super::now_secs32;

fn now_secs() -> u64 {
    std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .map(|d| d.as_secs())
        .unwrap_or(0)
}

impl Protocol for Chain {
    /// `auth_chain_*_client_pre_encrypt` — first call emits auth +
    /// `pack_data(head[..≤1200])`, subsequent chunk at `mss - overhead`.
    fn pre_encrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        let mut out = Vec::new();
        let mut rest = data;
        if !self.sent_auth {
            // Auth is always the first emit, even for a zero-length first
            // write (`v15 = min(len, 0x4B0)` then pack_auth unconditionally).
            let head = rest.len().min(1200);
            self.pack_auth(&rest[..head], &mut out);
            rest = &rest[head..];
            self.sent_auth = true;
        }
        let unit = self.send_mss.saturating_sub(OVERHEAD) as usize;
        while rest.len() > unit.max(1) {
            self.pack_data(&rest[..unit.max(1)], &mut out);
            rest = &rest[unit.max(1)..];
        }
        if !rest.is_empty() {
            self.pack_data(rest, &mut out);
        }
        Ok(out)
    }

    /// `auth_chain_a_client_post_decrypt`.
    fn post_decrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        self.recv.extend_from_slice(data);
        let mut out = Vec::new();
        loop {
            if self.recv.len() < 5 {
                return Ok(out);
            }
            let wire = u16::from_le_bytes([self.recv[0], self.recv[1]]);
            let hash = u16::from_le_bytes([self.recv_hash[14], self.recv_hash[15]]);
            let datalen = (wire ^ hash) as usize;
            let rand_len = self.get_rand_len(datalen, false);
            let total = datalen + rand_len + 4;
            if total > 4095 {
                self.recv.clear();
                return Err("ssr auth_chain frame over size".into());
            }
            if self.recv.len() < total {
                return Ok(out);
            }
            let mut mk = self.user_key.clone();
            mk.extend_from_slice(&self.recv_id.to_le_bytes());
            let h = hmac_md5(&mk, &self.recv[..datalen + rand_len + 2]);
            if h[..2] != self.recv[total - 2..total] {
                self.recv.clear();
                return Err("ssr auth_chain hmac mismatch".into());
            }
            let off = if rand_len > 0 {
                2 + ((self.recv_rng.next() % 0x200000011) % rand_len as u64) as usize
            } else {
                2
            };
            let mut plain = self.recv[off..off + datalen].to_vec();
            if let Some(r) = &mut self.dec {
                r.apply(&mut plain);
            }
            if self.recv_id == 1 && self.client_side {
                // First record carries the peer's `tcp_mss` (u16 LE prefix).
                if plain.len() >= 2 {
                    self.send_mss = u16::from_le_bytes([plain[0], plain[1]]);
                    plain.drain(..2);
                }
            }
            out.extend_from_slice(&plain);
            self.recv_hash = h;
            self.recv_id = self.recv_id.wrapping_add(1);
            self.recv.drain(..total);
        }
    }

    /// `auth_chain_a_client_udp_pre_encrypt`.
    fn udp_pre_encrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        let mut head = [0u8; 3];
        rand_bytes(&mut head);
        let seed = hmac_md5(&self.key, &head);
        let mut rng = XorShift::from_bin(&seed);
        let rand_len = (rng.next() % 0x7F) as usize;
        let key = aca_key(&self.user_key, &seed);
        let mut r = Rc4::new(&key);
        let mut out = data.to_vec();
        r.apply(&mut out);
        out.extend_from_slice(&rand_vec(rand_len));
        out.extend_from_slice(&head);
        let uid_x = self.uid ^ u32::from_le_bytes(seed[..4].try_into().unwrap());
        out.extend_from_slice(&uid_x.to_le_bytes());
        let h = hmac_md5(&self.user_key, &out);
        out.push(h[0]);
        Ok(out)
    }

    /// `auth_chain_a_client_udp_post_decrypt`.
    fn udp_post_decrypt(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        if data.len() < 9 {
            return Ok(Vec::new());
        }
        let h = hmac_md5(&self.user_key, &data[..data.len() - 1]);
        if h[0] != data[data.len() - 1] {
            return Ok(Vec::new());
        }
        // `hmac(key, buf[-8:-1])` — the server reply's authdata is the full
        // 7-byte tail, not the client format's 3-byte head.
        let seed = hmac_md5(&self.key, &data[data.len() - 8..data.len() - 1]);
        let mut rng = XorShift::from_bin(&seed);
        let rand_len = (rng.next() % 0x7F) as usize;
        let data_len = data.len().wrapping_sub(rand_len + 8);
        if data_len > data.len() || data.len() < rand_len + 8 {
            return Ok(Vec::new());
        }
        let key = aca_key(&self.user_key, &seed);
        let mut r = Rc4::new(&key);
        let mut plain = data[..data_len].to_vec();
        r.apply(&mut plain);
        Ok(plain)
    }

    fn overhead(&self) -> usize {
        OVERHEAD as usize
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::ssr::ServerInfo;

    fn srv() -> ServerInfo {
        ServerInfo {
            host: "example.com".into(),
            port: 8388,
            param: "1000:peerkey".into(),
            obfs_param: String::new(),
            key: b"0123456789abcdef0123456789abcdef".to_vec(),
            iv: b"iv-0123456789abcd".to_vec(),
            tcp_mss: 1452,
            overhead: 0,
        }
    }

    /// Rebuild the peer (server-side) Chain state from a client's first
    /// wire packet, exactly as the binary's server does: verify
    /// `send_hash`/`recv_hash` and seed the aca rc4 from `send_hash`.
    fn server_peer(name: &str, srv: &ServerInfo, wire: &[u8]) -> Chain {
        assert!(wire.len() >= 36, "auth record too short");
        let mut c = new_chain_obj(name, srv).unwrap();
        let user_key = match auth_server_param_parse(&srv.param) {
            Some((_, k)) => k.as_bytes().to_vec(),
            None => srv.key.clone(),
        };
        // check_head: hmac_md5(iv‖key, rand4) == wire[4..12]
        let mut mac = srv.iv.clone();
        mac.extend_from_slice(&srv.key);
        let client_send_hash = hmac_md5(&mac, &wire[..4]);
        assert_eq!(&client_send_hash[..8], &wire[4..12], "check_head hmac");
        // auth block: uid_x‖blk‖hmac4(user_key, uid_x‖blk)
        let auth = &wire[12..36];
        let tag = hmac_md5(&user_key, &auth[..20]);
        assert_eq!(&tag[..4], &auth[20..24], "auth hmac4");
        // decrypt blk to verify uid + time‖cid‖connid‖overhead
        let mut key_src = base64_encode(&user_key).into_bytes();
        key_src.extend_from_slice(format!("auth_chain_{}", c.variant as char).as_bytes());
        let aes_key = crate::ssr::cipher::bytes_to_key(&key_src, 16);
        let mut blk: [u8; 16] = auth[4..20].try_into().unwrap();
        {
            use aes::cipher::{BlockCipherDecrypt, KeyInit};
            let d = aes::Aes128::new_from_slice(&aes_key).unwrap();
            d.decrypt_block((&mut blk).into());
        }
        let uid_x = u32::from_le_bytes(auth[..4].try_into().unwrap());
        let uid = uid_x ^ u32::from_le_bytes(client_send_hash[8..12].try_into().unwrap());
        assert_eq!(uid, 1000, "uid inside auth block");
        assert_eq!(u16::from_le_bytes([blk[12], blk[13]]), OVERHEAD);
        // Server chain state: its send chain == client's recv chain, and
        // vice versa. recv_hash = hmac_md5(user_key, auth[..20]).
        c.send_hash = hmac_md5(&user_key, &auth[..20]);
        c.recv_hash = client_send_hash;
        c.user_key = user_key;
        c.uid = uid;
        c.sent_auth = true;
        c.client_side = false;
        let key = aca_key(&c.user_key, &c.recv_hash);
        c.enc = Some(Rc4::new(&key));
        c.dec = Some(Rc4::new(&key));
        c
    }

    /// Every chain variant: client auth+data → server parse → server
    /// `pack_data` reply → client `post_decrypt` round trip.
    #[test]
    fn tcp_roundtrip_all_variants() {
        for v in 'a'..='f' {
            let name = format!("auth_chain_{v}");
            let s = srv();
            let mut client = new_chain_obj(&name, &s).unwrap();
            let head = b"\x01\x7f\x00\x00\x01\x1f\x90";
            let wire = client.pre_encrypt(head).unwrap();
            let mut server = server_peer(&name, &s, &wire);
            // Server parses the embedded first pack_data frame.
            let mut plain = Vec::new();
            // feed the record tail (skip the 36-byte auth head) via the
            // server's own post_decrypt path
            server.sent_auth = true;
            let rest = &wire[36..];
            plain.extend_from_slice(&server.post_decrypt(rest).unwrap());
            assert_eq!(plain, head, "{name}: server did not decode head");
            // Server replies: first response frame carries tcp_mss prefix.
            let mut reply = Vec::new();
            server.pack_data(
                &[0xB4, 0x05][..]
                    .iter()
                    .chain(b"hello".iter())
                    .copied()
                    .collect::<Vec<u8>>(),
                &mut reply,
            );
            let got = client.post_decrypt(&reply).unwrap();
            assert_eq!(got, b"hello", "{name}: client reply decode");
        }
    }

    /// Byte-at-a-time post_decrypt on a server reply stream.
    #[test]
    fn byte_at_a_time() {
        for v in 'a'..='f' {
            let name = format!("auth_chain_{v}");
            let s = srv();
            let mut client = new_chain_obj(&name, &s).unwrap();
            let wire = client.pre_encrypt(b"hi").unwrap();
            let mut server = server_peer(&name, &s, &wire);
            let _ = server.post_decrypt(&wire[36..]).unwrap();
            let mut reply = Vec::new();
            server.pack_data(&[0xB4, 0x05, b'x', b'y'], &mut reply);
            server.pack_data(b"second-frame", &mut reply);
            let mut plain = Vec::new();
            for b in &reply {
                plain.extend_from_slice(&client.post_decrypt(&[*b]).unwrap_or_default());
            }
            assert_eq!(plain, b"xysecond-frame", "{name}: partial feed broke");
        }
    }

    /// UDP client emit parses through a simulated server decode, and the
    /// server-format reply (7-byte authdata tail) decodes back.
    #[test]
    fn udp_roundtrip() {
        for v in 'a'..='f' {
            let name = format!("auth_chain_{v}");
            let s = srv();
            let mut c = new_chain_obj(&name, &s).unwrap();
            let pkt = c.udp_pre_encrypt(b"addr-and-payload").unwrap();
            // Server-side verify: `[ct][pad][head:3][uid^seed:4][hmac1]`.
            let n = pkt.len();
            let seed = hmac_md5(&s.key, &pkt[n - 8..n - 5]);
            let uid_x = u32::from_le_bytes(pkt[n - 5..n - 1].try_into().unwrap());
            assert_eq!(
                uid_x ^ u32::from_le_bytes(seed[..4].try_into().unwrap()),
                c.uid,
                "{name} uid"
            );
            assert_eq!(
                hmac_md5(&c.user_key, &pkt[..n - 1])[0],
                pkt[n - 1],
                "{name} hmac"
            );
            let mut rng = XorShift::from_bin(&seed);
            let rand_len = (rng.next() % 0x7F) as usize;
            let mut r = Rc4::new(&aca_key(&c.user_key, &seed));
            let mut ct = pkt[..n - 8 - rand_len].to_vec();
            r.apply(&mut ct);
            assert_eq!(ct, b"addr-and-payload", "{name} ct");

            // Server-format reply: `ct ‖ rand ‖ authdata(7) ‖ hmac1`.
            let authdata = rand_vec(7);
            let sd = hmac_md5(&s.key, &authdata);
            let mut rng = XorShift::from_bin(&sd);
            let rlen = (rng.next() % 0x7F) as usize;
            let mut r = Rc4::new(&aca_key(&c.user_key, &sd));
            let mut reply = b"reply-head-pong".to_vec();
            r.apply(&mut reply);
            reply.extend_from_slice(&rand_vec(rlen));
            reply.extend_from_slice(&authdata);
            let h = hmac_md5(&c.user_key, &reply);
            reply.push(h[0]);
            let plain = c.udp_post_decrypt(&reply).unwrap();
            assert_eq!(plain, b"reply-head-pong", "{name} reply");
        }
    }
}
