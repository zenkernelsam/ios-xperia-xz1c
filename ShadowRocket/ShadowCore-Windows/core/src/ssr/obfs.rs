//! SSR obfs classes (`new_obfs_class` slots 7/8): `plain`/`origin`,
//! `http_simple`, `http_post`, `tls1.2_ticket_auth`,
//! `tls1.2_ticket_fastauth`. `origin`/`plain` returns no obfs object in the
//! binary — represented here as [`Obfs::Plain`], an identity transform.

use super::{get_head_size, hmac_sha1, now_secs32, rand, rand_bytes, rand_vec, ServerInfo};

/// `obfs_class` encode/decode surface (slots 7/8). `decode` additionally
/// reports `*a5 = 1` — the "sendback" the backend turns into an
/// `encode(&[])` call (tls1.2's second flight).
pub trait Obfs: Send {
    fn encode(&mut self, data: &[u8]) -> Result<Vec<u8>, String>;
    /// Returns `(decoded, sendback)`.
    fn decode(&mut self, data: &[u8]) -> Result<(Vec<u8>, bool), String>;
    fn overhead(&self) -> usize {
        0
    }
}

pub fn new_obfs(name: &str, srv: &ServerInfo) -> Result<Box<dyn Obfs>, String> {
    Ok(match name.to_ascii_lowercase().as_str() {
        "origin" | "plain" => Box::new(Plain),
        "http_simple" => Box::new(Http::new(srv, false)),
        "http_post" => Box::new(Http::new(srv, true)),
        "tls1.2_ticket_auth" => Box::new(Tls12::new(srv)),
        "tls1.2_ticket_fastauth" => Box::new(Tls12::new(srv)),
        other => return Err(format!("unsupported ssr obfs {other:?}")),
    })
}

struct Plain;
impl Obfs for Plain {
    fn encode(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        Ok(data.to_vec())
    }
    fn decode(&mut self, data: &[u8]) -> Result<(Vec<u8>, bool), String> {
        Ok((data.to_vec(), false))
    }
}

// ---------------------------------------------------------------------------
// http_simple / http_post
// ---------------------------------------------------------------------------

/// The UA table at `off_100734838` — `dword_100800FF0` picks one entry once
/// per process (`xorshift() % 0xC` on the first `new_obfs`).
const UA_TABLE: &[&str] = &[
    "Mozilla/5.0 (Windows NT 6.3; WOW64; rv:40.0) Gecko/20100101 Firefox/40.0",
    "Mozilla/5.0 (Windows NT 6.3; WOW64; rv:40.0) Gecko/20100101 Firefox/44.0",
    "Mozilla/5.0 (Windows NT 6.1) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/41.0.2228.0 Safari/537.36",
    "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/535.11 (KHTML, like Gecko) Ubuntu/11.10 Chromium/27.0.1453.93 Chrome/27.0.1453.93 Safari/537.36",
    "Mozilla/5.0 (X11; Ubuntu; Linux x86_64; rv:35.0) Gecko/20100101 Firefox/35.0",
    "Mozilla/5.0 (compatible; WOW64; MSIE 10.0; Windows NT 6.2)",
    "Mozilla/5.0 (Windows; U; Windows NT 6.1; en-US) AppleWebKit/533.20.25 (KHTML, like Gecko) Version/5.0.4 Safari/533.20.27",
    "Mozilla/4.0 (compatible; MSIE 7.0; Windows NT 6.3; Trident/7.0; .NET4.0E; .NET4.0C)",
    "Mozilla/5.0 (Windows NT 6.3; Trident/7.0; rv:11.0) like Gecko",
    "Mozilla/5.0 (Linux; Android 4.4; Nexus 5 Build/BuildID) AppleWebKit/537.36 (KHTML, like Gecko) Version/4.0 Chrome/30.0.0.0 Mobile Safari/537.36",
    "Mozilla/5.0 (iPad; CPU OS 5_0 like Mac OS X) AppleWebKit/534.46 (KHTML, like Gecko) Version/5.1 Mobile/9A334 Safari/7534.48.3",
    "Mozilla/5.0 (iPhone; CPU iPhone OS 5_0 like Mac OS X) AppleWebKit/534.46 (KHTML, like Gecko) Version/5.1 Mobile/9A334 Safari/7534.48.3",
];

fn ua_pick() -> &'static str {
    use std::sync::OnceLock;
    static IDX: OnceLock<usize> = OnceLock::new();
    UA_TABLE[*IDX.get_or_init(|| (rand() % 12) as usize)]
}

/// `http_simple_encode_head` — `%xx` lowercase percent-encoding.
fn encode_head(data: &[u8]) -> String {
    let mut s = String::with_capacity(data.len() * 3);
    for b in data {
        s.push('%');
        s.push_str(&format!("{b:02x}"));
    }
    s
}

/// The `param`/`host` `name[,name…]#headers` split. `headers` honours the
/// `\n`→CRLF, `\\`→`\`, `\c`→`\c` escapes of the C loop.
fn parse_obfs_param(param: &str) -> (Vec<String>, Option<String>) {
    let (names, tail) = match param.find('#') {
        Some(p) => (&param[..p], Some(&param[p + 1..])),
        None => (param, None),
    };
    let names: Vec<String> = names
        .split(',')
        .map(|s| s.to_string())
        .filter(|s| !s.is_empty())
        .collect();
    let headers = tail.map(|t| {
        let mut out = Vec::with_capacity(t.len());
        let b = t.as_bytes();
        let mut i = 0;
        let mut esc = false;
        while i < b.len() {
            let c = b[i];
            if esc {
                if c == b'n' {
                    out.extend_from_slice(b"\r\n");
                } else {
                    out.push(b'\\');
                    if c != b'\\' {
                        out.push(c);
                    }
                }
                esc = false;
            } else if c == b'\\' {
                esc = true;
            } else if c == b'\n' {
                out.extend_from_slice(b"\r\n");
            } else {
                out.push(c);
            }
            i += 1;
        }
        String::from_utf8_lossy(&out).into_owned()
    });
    (names, headers)
}

/// `http_simple_*` / `http_post_*` — one GET/POST disguise on the first
/// write, then passthrough; decode strips a `\r\n\r\n` response once.
struct Http {
    post: bool,
    host_list: Vec<String>,
    custom: Option<String>,
    port: u16,
    sent: bool,
    stripped: bool,
    /// Accumulator for a `\r\n\r\n` header split across reads — the
    /// binary's dispatcher buffers before calling the class decode.
    recv: Vec<u8>,
}

impl Http {
    fn new(srv: &ServerInfo, post: bool) -> Http {
        let param = if !srv.obfs_param.is_empty() {
            srv.obfs_param.clone()
        } else {
            srv.host.clone()
        };
        let (mut names, custom) = parse_obfs_param(&param);
        if names.is_empty() {
            names.push(srv.host.clone());
        }
        Http {
            post,
            host_list: names,
            custom,
            port: srv.port,
            sent: false,
            stripped: false,
            recv: Vec::new(),
        }
    }
}

impl Obfs for Http {
    fn encode(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        if self.sent {
            return Ok(data.to_vec());
        }
        // `v11 = (xorshift & 0x3F) + head_size`, clamped to the buffer.
        let datalen = ((rand() & 0x3F) as usize + get_head_size(data, 30)).min(data.len());
        let head = encode_head(&data[..datalen]);
        // `Host:` picks `names[rand % count]`; `:port` elided on 80.
        let host = &self.host_list[(rand() % self.host_list.len() as u64) as usize];
        let host_str = if self.port == 80 {
            host.clone()
        } else {
            format!("{}:{}", host, self.port)
        };
        let method = if self.post { "POST" } else { "GET" };
        let req = if let Some(custom) = &self.custom {
            format!("{method} /{head} HTTP/1.1\r\nHost: {host_str}\r\n{custom}\r\n\r\n")
        } else if self.post {
            // `boundary()` — 32 chars from `[A-Za-z0-9]`.
            let bnd: String = rand_vec(32)
                .iter()
                .map(|b| {
                    let idx = (*b % 62) as usize;
                    b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789"[idx] as char
                })
                .collect();
            format!(
                "POST /{head} HTTP/1.1\r\nHost: {host_str}\r\nUser-Agent: {}\r\nAccept: text/html,application/xhtml+xml,application/xml;q=0.9,*/*;q=0.8\r\nAccept-Language: en-US,en;q=0.8\r\nAccept-Encoding: gzip, deflate\r\nContent-Type: multipart/form-data; boundary={bnd}\r\nDNT: 1\r\nConnection: keep-alive\r\n\r\n",
                ua_pick()
            )
        } else {
            format!(
                "GET /{head} HTTP/1.1\r\nHost: {host_str}\r\nUser-Agent: {}\r\nAccept: text/html,application/xhtml+xml,application/xml;q=0.9,*/*;q=0.8\r\nAccept-Language: en-US,en;q=0.8\r\nAccept-Encoding: gzip, deflate\r\nDNT: 1\r\nConnection: keep-alive\r\n\r\n",
                ua_pick()
            )
        };
        let mut out = req.into_bytes();
        out.extend_from_slice(&data[datalen..]);
        self.sent = true;
        Ok(out)
    }

    /// `http_simple_client_decode` — once, `memmove` past the first
    /// `\r\n\r\n` in the *accumulated* buffer; a split header waits inside.
    fn decode(&mut self, data: &[u8]) -> Result<(Vec<u8>, bool), String> {
        if self.stripped {
            return Ok((data.to_vec(), false));
        }
        self.recv.extend_from_slice(data);
        if let Some(p) = find_subslice(&self.recv, b"\r\n\r\n") {
            self.stripped = true;
            let out = self.recv[p + 4..].to_vec();
            self.recv.clear();
            Ok((out, false))
        } else {
            Ok((Vec::new(), false))
        }
    }
}

fn find_subslice(hay: &[u8], needle: &[u8]) -> Option<usize> {
    hay.windows(needle.len()).position(|w| w == needle)
}

// ---------------------------------------------------------------------------
// tls1.2_ticket_auth / tls1.2_ticket_fastauth
// ---------------------------------------------------------------------------

/// The cipher-suite + compression block (`xmmword_10066FE13‖FE23`):
/// `00 1c` + 14 suites + `01 00`.
const SUITES: [u8; 32] = [
    0x00, 0x1c, 0xc0, 0x2b, 0xc0, 0x2f, 0xcc, 0xa9, 0xcc, 0xa8, 0xcc, 0x14, 0xcc, 0x13, 0xc0, 0x0a,
    0xc0, 0x14, 0xc0, 0x09, 0xc0, 0x13, 0x00, 0x9c, 0x00, 0x35, 0x00, 0x2f, 0x00, 0x0a, 0x01, 0x00,
];

/// The 59-byte extension tail (`xmmword_10066FE34` + 43B): sig_algorithms,
/// status_request, SCT, ChannelID, ec_point_formats, supported_groups —
/// PacketTunnel emits the constants verbatim.
const EXT_TAIL: [u8; 59] = [
    0x00, 0x0d, 0x00, 0x16, 0x00, 0x14, 0x06, 0x01, 0x06, 0x03, 0x05, 0x01, 0x05, 0x03, 0x04, 0x01,
    0x04, 0x03, 0x03, 0x01, 0x03, 0x03, 0x02, 0x01, 0x02, 0x03, 0x00, 0x05, 0x00, 0x05, 0x01, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x12, 0x00, 0x00, 0x75, 0x50, 0x00, 0x00, 0x00, 0x0b, 0x00, 0x02, 0x01,
    0x00, 0x00, 0x0a, 0x00, 0x06, 0x00, 0x04, 0x00, 0x17, 0x00, 0x18,
];

/// Fragment `data` into `17 03 03` app-data records: a ≤1023-byte input is
/// one record; larger inputs split at `rand&0xFFF + 100` while the remainder
/// stays above 2048.
fn record_fragment(data: &[u8], out: &mut Vec<u8>) {
    if data.len() <= 0x3FF {
        out.extend_from_slice(&[0x17, 0x03, 0x03]);
        out.extend_from_slice(&(data.len() as u16).to_be_bytes());
        out.extend_from_slice(data);
        return;
    }
    let mut off = 0usize;
    while data.len() - off > 2048 {
        let chunk = (((rand() & 0xFFF) + 100) as usize).min(data.len() - off);
        out.extend_from_slice(&[0x17, 0x03, 0x03]);
        out.extend_from_slice(&(chunk as u16).to_be_bytes());
        out.extend_from_slice(&data[off..off + chunk]);
        off += chunk;
    }
    // `if ((int)v21 < 1) goto LABEL_30` — an empty remainder emits nothing.
    let rest = data.len() - off;
    if rest > 0 {
        out.extend_from_slice(&[0x17, 0x03, 0x03]);
        out.extend_from_slice(&(rest as u16).to_be_bytes());
        out.extend_from_slice(&data[off..]);
    }
}

/// `tls12_ticket_auth_*` — the 32B ticket (`init_data` rand32), ClientHello
/// disguise with the ticket-auth random, CCS+Finished second flight, then
/// `17 03 03` records. `fastauth` shares every slot; its only difference in
/// the binary is the ctx `{+24:0, +28:1}` flag, which no consumer reads —
/// wire-identical here.
struct Tls12 {
    key: Vec<u8>,
    ticket: [u8; 32],
    sni_list: Vec<String>,
    /// pending `17 03 03` records awaiting the second flight (ctx+0/+16).
    pending: Vec<u8>,
    /// recv accumulation (ctx+8/+20).
    recv: Vec<u8>,
    /// ctx+24: 0 = pre-hello, 1 = hello sent, 8 = record phase.
    phase: u8,
}

impl Tls12 {
    fn new(srv: &ServerInfo) -> Tls12 {
        let mut ticket = [0u8; 32];
        rand_bytes(&mut ticket);
        let param = if !srv.obfs_param.is_empty() {
            srv.obfs_param.clone()
        } else {
            srv.host.clone()
        };
        let (mut names, _) = parse_obfs_param(&param);
        if names.is_empty() {
            names.push(srv.host.clone());
        }
        Tls12 {
            key: srv.key.clone(),
            ticket,
            sni_list: names,
            pending: Vec::new(),
            recv: Vec::new(),
            phase: 0,
        }
    }

    /// `ss_sha1_hmac_with_key` — hmac key material is `key‖ticket`.
    fn auth_hmac(&self, msg: &[u8]) -> [u8; 10] {
        let mut k = Vec::with_capacity(self.key.len() + 32);
        k.extend_from_slice(&self.key);
        k.extend_from_slice(&self.ticket);
        hmac_sha1(&k, msg)[..10].try_into().unwrap()
    }

    /// `tls12_ticket_pack_auth_data` — `[time:4BE][rand:18][hmac10]`.
    fn pack_auth(&self) -> [u8; 32] {
        let mut out = [0u8; 32];
        out[..4].copy_from_slice(&now_secs32().to_be_bytes());
        rand_bytes(&mut out[4..22]);
        let tag = self.auth_hmac(&out[..22]);
        out[22..].copy_from_slice(&tag);
        out
    }

    /// The first flight — the full ClientHello disguise.
    fn client_hello(&mut self) -> Vec<u8> {
        // SNI host: `names[rand % count]`, rejected when it ends in a digit.
        let host = &self.sni_list[(rand() % self.sni_list.len() as u64) as usize];
        let sni = if host.as_bytes().last().is_some_and(|c| c.is_ascii_digit()) {
            &[][..]
        } else {
            host.as_bytes()
        };
        let sni_len = sni.len();
        // `v60 = 2*(rand % 0xA4) + 64` — the session_ticket padding length.
        let pad_len = 2 * (rand() % 0xA4) as usize + 64;
        // __src block: reneg_info + SNI + ems + session_ticket + tail.
        let mut ext = Vec::with_capacity(sni_len + pad_len + 81);
        ext.extend_from_slice(&[0xFF, 0x01, 0x00, 0x01, 0x00]);
        ext.extend_from_slice(&[0x00, 0x00]);
        ext.extend_from_slice(&((sni_len + 5) as u16).to_be_bytes());
        ext.extend_from_slice(&((sni_len + 3) as u16).to_be_bytes());
        ext.push(0x00);
        ext.extend_from_slice(&(sni_len as u16).to_be_bytes());
        ext.extend_from_slice(sni);
        ext.extend_from_slice(&[0x00, 0x17, 0x00, 0x00]);
        ext.extend_from_slice(&[0x00, 0x23]);
        ext.extend_from_slice(&(pad_len as u16).to_be_bytes());
        ext.extend_from_slice(&rand_vec(pad_len));
        ext.extend_from_slice(&EXT_TAIL);
        debug_assert_eq!(ext.len(), sni_len + pad_len + 81);
        let v61 = sni_len + pad_len + 22; // ext minus the 59B tail
        let auth = self.pack_auth();
        let mut hello = Vec::with_capacity(v61 + 169);
        hello.extend_from_slice(&[0x16, 0x03, 0x01]);
        hello.extend_from_slice(&((v61 + 164) as u16).to_be_bytes());
        hello.push(0x01);
        hello.extend_from_slice(&((v61 + 160) as u32).to_be_bytes()[1..]);
        hello.extend_from_slice(&[0x03, 0x03]);
        hello.extend_from_slice(&auth);
        hello.push(32);
        hello.extend_from_slice(&self.ticket);
        hello.extend_from_slice(&SUITES);
        hello.extend_from_slice(&(ext.len() as u16).to_be_bytes());
        hello.extend_from_slice(&ext);
        debug_assert_eq!(hello.len(), v61 + 169);
        self.phase = 1;
        hello
    }

    /// The second flight — `[14 03 03 00 01 01]` CCS + a 32B "finished"
    /// record (22 rand + hmac10 over the preceding 33 bytes), then the
    /// pending `17 03 03` records.
    fn second_flight(&mut self) -> Vec<u8> {
        let mut out = Vec::with_capacity(self.pending.len() + 43);
        out.extend_from_slice(&[0x14, 0x03, 0x03, 0x00, 0x01, 0x01]);
        out.extend_from_slice(&[0x16, 0x03, 0x03, 0x00, 0x20]);
        let mut rand22 = [0u8; 22];
        rand_bytes(&mut rand22);
        out.extend_from_slice(&rand22);
        out.extend_from_slice(&self.auth_hmac(&out[..33]));
        out.append(&mut self.pending);
        self.phase = 8;
        out
    }
}

impl Obfs for Tls12 {
    /// `tls12_ticket_auth_client_encode`.
    fn encode(&mut self, data: &[u8]) -> Result<Vec<u8>, String> {
        if self.phase == 8 {
            let mut out = Vec::with_capacity(data.len() + data.len() / 100 * 5 + 32);
            record_fragment(data, &mut out);
            return Ok(out);
        }
        if !data.is_empty() {
            // phase 0/1: data rides `17 03 03` records inside the pending
            // buffer until the second flight flushes them.
            record_fragment(data, &mut self.pending);
        }
        match self.phase {
            0 => Ok(self.client_hello()),
            _ if data.is_empty() => Ok(self.second_flight()),
            _ => Ok(Vec::new()),
        }
    }

    /// `tls12_ticket_auth_client_decode`.
    fn decode(&mut self, data: &[u8]) -> Result<(Vec<u8>, bool), String> {
        if self.phase != 8 {
            self.recv.extend_from_slice(data);
            if self.recv.len() < 43 {
                return Ok((Vec::new(), false));
            }
            let expect = self.auth_hmac(&self.recv[11..33]);
            if self.recv[33..43] != expect {
                return Err("ssr tls1.2 ticket auth hmac mismatch".into());
            }
            self.recv.clear();
            // `*a5 = 1` — the backend answers with `client_encode(0)`.
            return Ok((Vec::new(), true));
        }
        self.recv.extend_from_slice(data);
        let mut out = Vec::new();
        loop {
            if self.recv.len() < 6 {
                return Ok((out, false));
            }
            if self.recv[0] != 0x17 {
                return Err("ssr tls1.2 bad record type".into());
            }
            let n = u16::from_be_bytes([self.recv[3], self.recv[4]]) as usize;
            if self.recv.len() < n + 5 {
                return Ok((out, false));
            }
            out.extend_from_slice(&self.recv[5..5 + n]);
            self.recv.drain(..5 + n);
        }
    }

    fn overhead(&self) -> usize {
        5
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::ssr::ServerInfo;

    fn srv(obfs_param: &str) -> ServerInfo {
        ServerInfo {
            host: "cdn.example.com".into(),
            port: 443,
            param: String::new(),
            obfs_param: obfs_param.into(),
            key: b"0123456789abcdef0123456789abcdef".to_vec(),
            iv: b"iv-0123456789abcd".to_vec(),
            tcp_mss: 1452,
            overhead: 0,
        }
    }

    /// `plain`/`origin` obfs passes bytes through untouched both ways.
    #[test]
    fn plain_passthrough() {
        for name in ["plain", "origin"] {
            let mut o = new_obfs(name, &srv("")).unwrap();
            assert_eq!(o.encode(b"abc").unwrap(), b"abc");
            let (d, back) = o.decode(b"xyz").unwrap();
            assert_eq!(d, b"xyz");
            assert!(!back);
        }
    }

    /// http_simple first encode = `GET /%xx.. HTTP/1.1` + `Host:`; a
    /// CRLF-CRLF reply gets stripped once, tail passes.
    #[test]
    fn http_simple_wrap() {
        let mut o = new_obfs("http_simple", &srv("")).unwrap();
        let input = b"\x01\x02ADDRRESTOFDATA";
        let wire = o.encode(input).unwrap();
        let txt = String::from_utf8_lossy(&wire);
        assert!(txt.starts_with("GET /"), "{txt}");
        assert!(txt.contains("HTTP/1.1\r\n"), "{txt}");
        assert!(txt.contains("Host: cdn.example.com:443\r\n"), "{txt}");
        assert!(txt.contains("User-Agent: "), "{txt}");
        // Invariant: %-decoded URI head + post-header tail == input.
        let hdr_end = txt.find("\r\n\r\n").unwrap() + 4;
        let tail = &wire[hdr_end..];
        let path_end = txt[5..].find(' ').unwrap() + 5;
        let mut head = Vec::new();
        let mut it = txt[5..path_end].bytes().peekable();
        while let Some(b) = it.next() {
            if b == b'%' {
                let h = (it.next().unwrap() as char).to_digit(16).unwrap();
                let l = (it.next().unwrap() as char).to_digit(16).unwrap();
                head.push((h * 16 + l) as u8);
            } else {
                head.push(b);
            }
        }
        let mut want = head;
        want.extend_from_slice(tail);
        assert_eq!(want, input, "head+tail must reconstruct input");
        // Second encode is pass-through.
        assert_eq!(o.encode(b"more").unwrap(), b"more");
        // Decode: first reply chunk is swallowed until CRLF-CRLF.
        let (d, back) = o.decode(b"HTTP/1.1 200 OK\r\nServer: x").unwrap();
        assert!(d.is_empty() && !back);
        let (d, back) = o.decode(b"\r\n\r\nPAYLOAD").unwrap();
        assert_eq!(d, b"PAYLOAD");
        assert!(!back);
        let (d, _) = o.decode(b"next").unwrap();
        assert_eq!(d, b"next");
    }

    /// http_post wraps in a multipart POST.
    #[test]
    fn http_post_wrap() {
        let mut o = new_obfs("http_post", &srv("")).unwrap();
        let wire = o.encode(b"DATA").unwrap();
        let txt = String::from_utf8_lossy(&wire);
        assert!(txt.starts_with("POST /"), "{txt}");
        assert!(txt.contains("multipart/form-data; boundary="), "{txt}");
        assert!(txt.contains("\r\n\r\n"), "{txt}");
    }

    /// `obfs_param` `host1,host2#Custom: hdr` splits names + custom tail.
    #[test]
    fn http_param_parsing() {
        let mut o = new_obfs("http_simple", &srv("a.com,b.com#X-Test: v\\nY: 2")).unwrap();
        let wire = o.encode(b"Z").unwrap();
        let txt = String::from_utf8_lossy(&wire);
        let host_line = txt.lines().find(|l| l.starts_with("Host:")).unwrap();
        assert!(
            host_line == "Host: a.com:443" || host_line == "Host: b.com:443",
            "{host_line}"
        );
        assert!(txt.contains("X-Test: v\r\nY: 2\r\n"), "{txt}");
    }

    /// tls1.2_ticket_auth emits a well-formed ClientHello record: `16 03 01`,
    /// session_id = the ticket; payload data rides `17 03 03` records in
    /// the second flight.
    #[test]
    fn tls12_clienthello_shape() {
        let mut o = new_obfs("tls1.2_ticket_auth", &srv("")).unwrap();
        let wire = o.encode(b"PAYLOADDATA").unwrap();
        assert_eq!(&wire[..3], &[0x16, 0x03, 0x01]);
        let rec_len = u16::from_be_bytes([wire[3], wire[4]]) as usize;
        assert_eq!(rec_len + 5, wire.len(), "record len covers the whole hello");
        assert_eq!(wire[5], 0x01); // handshake type: ClientHello
        assert_eq!(&wire[9..11], &[0x03, 0x03]);
        // The second flight carries CCS + fake Finished + pending data records.
        let w2 = o.encode(&[]).unwrap();
        assert!(w2.starts_with(&[0x14, 0x03, 0x03, 0x00, 0x01, 0x01]));
        assert!(w2.windows(5).any(|w| w == [0x17, 0x03, 0x03, 0x00, 0x0B]));
        assert!(w2.ends_with(b"PAYLOADDATA"));
        // Phase 8: further writes are bare `17 03 03` records.
        let w3 = o.encode(b"x").unwrap();
        assert_eq!(&w3[..3], &[0x17, 0x03, 0x03]);
    }

    /// tls1.2 decode: the server's auth reply (43B hmac-verified) trips the
    /// sendback; after the second flight, `17 03 03` records yield plaintext.
    #[test]
    fn tls12_decode() {
        let s = srv("");
        let mut o = new_obfs("tls1.2_ticket_auth", &s).unwrap();
        let hello = o.encode(b"hi").unwrap();
        // session_id = the 32B ticket at hello[44..76].
        let ticket = hello[44..76].to_vec();
        // Build the server's 43B auth reply: hmac10(key‖ticket, msg[11..33])
        let mut flight = vec![0xAAu8; 43];
        flight[33..43].fill(0);
        let mut k = s.key.clone();
        k.extend_from_slice(&ticket);
        let tag = crate::ssr::hmac_sha1(&k, &flight[11..33]);
        flight[33..43].copy_from_slice(&tag[..10]);
        let (d, back) = o.decode(&flight).unwrap();
        assert!(d.is_empty());
        assert!(back, "handshake reply must request the sendback");
        let second = o.encode(&[]).unwrap();
        assert!(second.starts_with(&[0x14, 0x03, 0x03, 0x00, 0x01, 0x01]));
        // App-data records now decode to plaintext.
        let mut app = vec![0x17, 0x03, 0x03, 0x00, 0x0B];
        app.extend_from_slice(b"ciphertext!");
        let (d, _) = o.decode(&app).unwrap();
        assert_eq!(d, b"ciphertext!");
        // And a partial record buffers.
        let (d, _) = o.decode(&[0x17, 0x03, 0x03, 0x00, 0x05, b'a']).unwrap();
        assert!(d.is_empty());
        let (d, _) = o.decode(b"bcde").unwrap();
        assert_eq!(d, b"abcde");
    }
}
