//! A20: GFW.Press — `DLWGFWPressBackend` byte-for-byte.
//!
//! The node is an encrypted HTTP-CONNECT tunnel. `backendConnectWithHost:`
//! builds one `wa_crypto_settings_s` (`sub_1001B1400` via `sub_1000EAD48`):
//!
//! ```text
//! key  = base64_decode(hex(md5(password)))     // 24 bytes -> AES-192
//! ciph = EVP_aes_192_cfb  (NID 0x1a9, block 1, key 24, iv 16)
//! ```
//!
//! The encryptor draws its 16-byte IV once at init (`sub_1001B1540`
//! arc4random_buf) and re-`EVP_CipherInit`s key+IV on every region
//! (`sub_1001B164C`), so each packet resets the CFB keystream. The
//! decryptor's IV is loaded off the wire per packet.
//!
//! Wire (`sub_1001B177C`):
//!
//! ```text
//! buf  = alloc(len):  cap = len + 46 + (len > 0x7ff ? 0 : rand<256)
//!        data[0..46) reserved, payload appended at offset 46
//! emit:  CFB(buf[46..len])                       // body
//!        snprintf(buf+16, "%08d,%05d", len-30, cap-len)
//!        CFB(buf[16..30])                        // 14-byte header
//!        buf[0..16] = buf[30..46] = enc.iv       // IV written twice
//!        buf[len..cap] = random                  // noise
//! ```
//!
//! Handshake (`backendHandshake`): packet state is created first
//! (`var0 = 0`), then the `CONNECT host:port` request is emitted as the
//! first packet — `host` is bracketed when it contains ':' and the
//! allocation asks `alloc(2*hostport.length + 60)`. `isConnect` gates the
//! whole thing; a client dial always sets it.
//!
//! First data write (`doHTTPHandshake`): scans the payload for the end of
//! the first whitespace run and splices `http://host[:port]` in there
//! (port elided on 80) — `GET /x` becomes `GET http://h/x` — then swaps in
//! a fresh packet object with `var0 = 1`.
//!
//! Read (`backendReadData:state:` → `parseBuffer:`): flags dispatch —
//! 0/1/8 header, 2/5 IV, 3/6 body, 4/7 noise, 10 drain. Bodies append to
//! `waitingData` only while `packet.var0 == 1`. After each parse pass the
//! latch `packet && !var0 && !var1 && !var2` flips `var0` and swallows the
//! call's output (state 4) — so the CONNECT response is consumed only if
//! the whole first packet lands inside the first read call; a fragmented
//! first read latches early and the response text is delivered as stream
//! data. Parse errors are state 2, but the latch takes precedence.
//!
//! No datagrams and no self-TLS: `GFW.Press` is absent from
//! `supportsSelfTLS`'s type list and carries no UDP vtable slots.

use std::collections::VecDeque;
use std::io::{self, Read, Write};
use std::sync::{Arc, Mutex};

use crate::backend::{Backend, Server};
use crate::io_util::Stream;
use crate::ssr::{base64_decode, rand_bytes};
use md5::{Digest, Md5};

/// `sub_1001B1400` + `sub_1002A28D0`: md5(password) rendered hex, then
/// base64-decoded in 4-byte groups — 32 hex chars -> 24 key bytes.
fn derive_key(password: &str) -> [u8; 24] {
    let digest = Md5::digest(password.as_bytes());
    let hex: String = digest.iter().map(|b| format!("{b:02x}")).collect();
    let raw = base64_decode(&hex).expect("hex string is always valid base64");
    let mut key = [0u8; 24];
    key.copy_from_slice(&raw[..24]);
    key
}

/// One-shot AES-192-CFB region crypt. The binary re-`EVP_CipherInit`s on
/// every call (`sub_1001B164C`/`sub_1001B16B8`), so each packet region
/// starts the keystream over — a fresh `Buf*` per call, not a stream.
fn cfb(key: &[u8; 24], iv: &[u8; 16], buf: &mut [u8], encrypt: bool) {
    use cipher04::KeyIvInit;
    if encrypt {
        cfb_mode::BufEncryptor::<aes04::Aes192>::new_from_slices(key, iv)
            .expect("aes-192 cfb")
            .encrypt(buf);
    } else {
        cfb_mode::BufDecryptor::<aes04::Aes192>::new_from_slices(key, iv)
            .expect("aes-192 cfb")
            .decrypt(buf);
    }
}

/// `sub_1001B173C`: `n + 46 + (n > 0x7ff ? 0 : arc4random_uniform(0x100))`.
fn alloc_cap(n: usize) -> usize {
    let noise = if n > 0x7ff {
        0
    } else {
        let mut b = [0u8; 1];
        rand_bytes(&mut b);
        b[0] as usize
    };
    n + 46 + noise
}

/// `arc4random_uniform` without modulo bias — not what the binary does for
/// the noise length (it uses uniform(0x100) on a byte), but the noise fill
/// is `arc4random_buf`, i.e. `getrandom`.
fn emit(key: &[u8; 24], iv: &[u8; 16], cap: usize, len: usize, buf: &mut Vec<u8>) {
    debug_assert!(buf.len() == cap && len >= 46 && len <= cap);
    cfb(key, iv, &mut buf[46..len], true);
    let hdr = format!("{:08},{:05}", len - 30, cap - len);
    buf[16..30].copy_from_slice(hdr.as_bytes());
    cfb(key, iv, &mut buf[16..30], true);
    buf[0..16].copy_from_slice(iv);
    buf[30..46].copy_from_slice(iv);
    rand_bytes(&mut buf[len..cap]);
}

/// sscanf's `"%08d,%05d"`: field width includes whitespace and sign.
fn scan_int(s: &[u8], pos: &mut usize, width: usize) -> Option<i64> {
    let end = (*pos + width).min(s.len());
    let mut i = *pos;
    let start = i;
    while i < end
        && (s[i] == b' '
            || s[i] == b'\t'
            || s[i] == b'\n'
            || s[i] == 0x0b
            || s[i] == 0x0c
            || s[i] == b'\r')
    {
        i += 1;
    }
    let mut sign = 1i64;
    if i < end && (s[i] == b'-' || s[i] == b'+') {
        if s[i] == b'-' {
            sign = -1;
        }
        i += 1;
    }
    let d0 = i;
    let mut v = 0i64;
    while i < end && s[i].is_ascii_digit() {
        v = v * 10 + (s[i] - b'0') as i64;
        i += 1;
    }
    if i == d0 {
        return None;
    }
    *pos = i.min(end);
    let _ = start;
    Some(sign * v)
}

/// `sscanf(hdr, "%08d,%05d", &var1, &var2) == 2`. The header is exactly the
/// 14 decrypted bytes; a NUL terminates it like a C string.
fn scan_header(hdr: &[u8]) -> Option<(i64, i64)> {
    let nul = hdr.iter().position(|&b| b == 0).unwrap_or(hdr.len());
    let s = &hdr[..nul];
    let mut pos = 0usize;
    let a = scan_int(s, &mut pos, 8)?;
    if pos >= s.len() || s[pos] != b',' {
        return None;
    }
    pos += 1;
    let b = scan_int(s, &mut pos, 5)?;
    Some((a, b))
}

/// `wa_gfw_press_packet_s`: `var0` is the write-side latch, `var1` the
/// body bytes left (starts at field1 = 16+body, the IV is subtracted at
/// state 5/6), `var2` the noise bytes left, `var3` the stashed fragment.
struct Packet {
    var0: bool,
    var1: i64,
    var2: i64,
    stash: Vec<u8>,
}

struct Shared {
    packet: Option<Packet>,
}

/// Parse states — `flags` in the binary; 0/1/8 share the header handler,
/// 2/5 the IV handler, 3/6 the body handler, 4/7 the noise handler.
#[derive(Clone, Copy, PartialEq)]
enum St {
    Header,
    Iv,
    Body,
    Noise,
}

/// Write half — `backendWriteData:` plus the CONNECT `backendHandshake`.
struct GfwWrite {
    tcp: Box<dyn Stream>,
    key: [u8; 24],
    iv: [u8; 16],
    /// `doHTTPHandshake` target — the request line's `http://host[:port]`.
    host: String,
    port: u16,
    /// true until the first `backendWriteData` swaps the packet object.
    first: bool,
    shared: Arc<Mutex<Shared>>,
}

impl GfwWrite {
    /// `sub_1001B177C`: payload in, wire packet out.
    fn emit_packet(&self, payload: &[u8]) -> Vec<u8> {
        let cap = alloc_cap(payload.len());
        let len = 46 + payload.len();
        let mut buf = vec![0u8; cap];
        buf[46..len].copy_from_slice(payload);
        emit(&self.key, &self.iv, cap, len, &mut buf);
        buf
    }

    /// `doHTTPHandshake`: `http://%s` or `http://%s:%hu` spliced at the end
    /// of the payload's first whitespace run.
    fn wrap_http(&mut self, payload: &[u8]) -> Vec<u8> {
        let url = if self.port == 80 {
            format!("http://{}", self.host)
        } else {
            format!("http://{}:{}", self.host, self.port)
        };
        let cap = alloc_cap(payload.len());
        let len = 46 + payload.len();
        let mut buf = vec![0u8; cap];
        buf[46..len].copy_from_slice(payload);
        // Blank = space or tab (the __runetype blank class). The scan can
        // run past `len` into the zeroed noise region, exactly like the
        // calloc'd buffer in the binary.
        let blank = |b: u8| b == b' ' || b == b'\t';
        let mut i = 46;
        while i < cap && !blank(buf[i]) {
            i += 1;
        }
        while i < cap && blank(buf[i]) {
            i += 1;
        }
        buf.splice(i..i, url.as_bytes().iter().copied());
        let len = len + url.len();
        let cap = buf.len();
        emit(&self.key, &self.iv, cap, len, &mut buf);
        buf
    }

    fn write_payload(&mut self, payload: &[u8]) -> io::Result<()> {
        let wire = if self.first {
            self.first = false;
            // `doHTTPHandshake` unconditionally installs a fresh packet
            // object with var0 = 1, discarding any mid-parse state.
            *self.shared.lock().unwrap() = Shared {
                packet: Some(Packet {
                    var0: true,
                    var1: 0,
                    var2: 0,
                    stash: Vec::new(),
                }),
            };
            self.wrap_http(payload)
        } else {
            self.emit_packet(payload)
        };
        self.tcp.write_all(&wire)
    }
}

/// Read half — `backendReadData:state:`'s parser.
struct GfwRead {
    tcp: Box<dyn Stream>,
    key: [u8; 24],
    /// decryptor's IV field — reloaded from the wire twice per packet.
    dec_iv: [u8; 16],
    st: St,
    /// `waitingData` — bodies appended while `packet.var0 == 1`.
    waiting: VecDeque<u8>,
    shared: Arc<Mutex<Shared>>,
}

impl GfwRead {
    /// One `backendReadData` call: fold `input` through the state machine.
    /// Returns Err for the state-2 parse failure; the var0 latch and the
    /// waitingData flush mirror the binary exactly.
    fn feed(&mut self, input: &[u8]) -> io::Result<()> {
        let mut sh = self.shared.lock().unwrap();
        let mut buf: Vec<u8> = Vec::new();
        if let Some(pkt) = sh.packet.as_mut() {
            if !pkt.stash.is_empty() {
                // `sub_1000C1988` prepends the stash before the new bytes.
                buf = std::mem::take(&mut pkt.stash);
            }
        }
        buf.extend_from_slice(input);
        let mut pos = 0usize;
        let mut err = false;
        while pos < buf.len() {
            let rem = &buf[pos..];
            match self.st {
                St::Header => {
                    // parseHeaderBuffer — flags 1.
                    let Some(_) = sh.packet.as_ref() else {
                        err = true;
                        break;
                    };
                    if rem.len() <= 0x1d {
                        sh.packet.as_mut().unwrap().stash.extend_from_slice(rem);
                        pos = buf.len();
                        break;
                    }
                    self.dec_iv.copy_from_slice(&rem[..16]);
                    let mut hdr = [0u8; 14];
                    hdr.copy_from_slice(&rem[16..30]);
                    cfb(&self.key, &self.dec_iv, &mut hdr, false);
                    match scan_header(&hdr) {
                        Some((f1, f2)) if f1 != 0 => {
                            let pkt = sh.packet.as_mut().unwrap();
                            pkt.var1 = f1;
                            pkt.var2 = f2;
                        }
                        _ => {
                            err = true;
                            break;
                        }
                    }
                    pos += 30;
                    self.st = St::Iv;
                }
                St::Iv => {
                    // parseIVBuffer — flags 5.
                    if sh.packet.is_none() || rem.len() < 16 {
                        if let Some(pkt) = sh.packet.as_mut() {
                            pkt.stash.extend_from_slice(rem);
                        }
                        pos = buf.len();
                        break;
                    }
                    self.dec_iv.copy_from_slice(&rem[..16]);
                    pos += 16;
                    sh.packet.as_mut().unwrap().var1 -= 16;
                    self.st = St::Body;
                }
                St::Body => {
                    // parseBodyBuffer — flags 3, then 4 when var1 drains.
                    if sh.packet.is_none() || rem.is_empty() {
                        if let Some(pkt) = sh.packet.as_mut() {
                            pkt.stash.extend_from_slice(rem);
                        }
                        pos = buf.len();
                        break;
                    }
                    let var1 = sh.packet.as_ref().unwrap().var1;
                    // Binary compares u64 avail >= u64 var1: negative var1
                    // sign-extends huge, so a malformed length swallows
                    // the rest of the stream as body.
                    let take = if var1 < 0 {
                        rem.len()
                    } else {
                        rem.len().min(var1 as usize)
                    };
                    let mut chunk = rem[..take].to_vec();
                    cfb(&self.key, &self.dec_iv, &mut chunk, false);
                    if sh.packet.as_ref().unwrap().var0 {
                        self.waiting.extend(chunk.iter().copied());
                    }
                    pos += take;
                    sh.packet.as_mut().unwrap().var1 -= take as i64;
                    if sh.packet.as_ref().unwrap().var1 == 0 {
                        self.st = St::Noise;
                    }
                }
                St::Noise => {
                    // parseNoiseBuffer — flags 4/7.
                    let var2 = sh.packet.as_ref().map(|p| p.var2).unwrap_or(0);
                    if var2 != 0 {
                        let take = (rem.len() as i64).min(var2.max(0)) as usize;
                        pos += take;
                        let pkt = sh.packet.as_mut().unwrap();
                        pkt.var2 -= take as i64;
                        if pkt.var2 != 0 {
                            // state 7 — noise continues on the next read.
                            pos = buf.len();
                            break;
                        }
                    }
                    self.st = St::Header;
                }
            }
        }
        // Any bytes past `pos` on a clean exit would be an unparseable
        // tail — the machine only stops early on stash (pos := len) or on
        // the error break, where leftovers are expected.
        debug_assert!(err || pos == buf.len());
        // The var0 latch precedes the error check in `backendReadData`.
        if let Some(pkt) = sh.packet.as_mut() {
            if !pkt.var0 && pkt.var1 == 0 && pkt.var2 == 0 {
                pkt.var0 = true;
                self.waiting.clear();
                return Ok(());
            }
        }
        if err {
            return Err(io::Error::new(
                io::ErrorKind::InvalidData,
                "gfw.press invalid packet",
            ));
        }
        Ok(())
    }
}

/// The dialled stream: `dup` splits it into the two halves like the other
/// backends — the socket clones, the packet state stays one object.
pub struct GfwStream {
    w: Arc<Mutex<GfwWrite>>,
    r: Arc<Mutex<GfwRead>>,
    io: Box<dyn Stream>,
}

impl Stream for GfwStream {
    // Framing preserves the underlying transport's scheduling constraint.
    fn shareable_across_threads(&self) -> bool {
        self.io.shareable_across_threads()
    }

    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(GfwStream {
            w: self.w.clone(),
            r: self.r.clone(),
            io: self.io.dup()?,
        }))
    }
    fn shutdown_write(&self) -> io::Result<()> {
        self.io.shutdown_write()
    }
    fn kill(&self) -> io::Result<()> {
        self.io.kill()
    }
    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.io.set_nonblocking(on)
    }
    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        self.io.poll_events(readable, writable)
    }

    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> io::Result<()> {
        self.io.poll_stream_set(out, readable, writable)
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.io.poll_socket()
    }
}

impl Read for GfwStream {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        let mut r = self.r.lock().unwrap();
        loop {
            let n = r.waiting.len().min(out.len());
            if n != 0 {
                for b in out[..n].iter_mut() {
                    *b = r.waiting.pop_front().unwrap();
                }
                return Ok(n);
            }
            let mut buf = [0u8; 32 * 1024];
            let n = r.tcp.read(&mut buf)?;
            if n == 0 {
                return Ok(0);
            }
            r.feed(&buf[..n])?;
        }
    }
}

impl Write for GfwStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        self.w.lock().unwrap().write_payload(buf)?;
        Ok(buf.len())
    }
    fn flush(&mut self) -> io::Result<()> {
        self.io.flush()
    }
}

/// `GFW.Press` backend — `server.type = "GFW.Press"`.
pub struct GfwPress {
    srv: Server,
    key: [u8; 24],
    /// The `DLWHTTP2Session` group — `obfs=h2|grpc` (configured or
    /// `canSwitchToHTTP2`-promoted) members ride a pooled member stream.
    h2_pool: super::H2Pool,
}

pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    // `canSwitchToHTTP2` — the generic socket hook promotes an
    // `h2`-flagged, backend-TLS-armed, non-ws node to `obfs=h2`; the
    // packet stream then rides a pooled `DLWHTTP2Session` member stream.
    let promoted = srv.promote_http2();
    let srv = promoted.as_ref().unwrap_or(srv);
    if srv.host.is_empty() || srv.port == 0 {
        return Err("gfw.press server needs host and port".into());
    }
    Ok(Box::new(GfwPress {
        srv: srv.clone(),
        key: derive_key(&srv.password),
        h2_pool: super::H2Pool::new(srv),
    }))
}

impl Backend for GfwPress {
    fn name(&self) -> &str {
        "gfw.press"
    }

    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        // `supportsHTTP2` — the socket IS the pooled `DLWHTTP2Session`.
        if self.srv.supports_http2() {
            let sess = self.h2_pool.conn(&self.srv)?;
            return self.dial_inner(Box::new(sess.open()?), target);
        }
        let tcp = crate::chain_proxy::connect_server(&self.srv)?;
        self.dial_inner(self.srv.shadow_tls_over(tcp)?, target)
    }

    /// The chain leg — the emitted CONNECT packet and packet stream ride
    /// the forward hop's pipe unchanged (gfw.press has no TLS stage). A
    /// promoted/`h2` exit re-parents the pipe into a pooled member stream.
    fn dial_over(&self, transport: Box<dyn Stream>, target: &str) -> io::Result<Box<dyn Stream>> {
        if self.srv.supports_http2() {
            let sess = self.h2_pool.attach(transport, &self.srv)?;
            return self.dial_inner(Box::new(sess.open()?), target);
        }
        self.dial_inner(transport, target)
    }
}

impl GfwPress {
    fn dial_inner(&self, tcp: Box<dyn Stream>, target: &str) -> io::Result<Box<dyn Stream>> {
        let (host, port_s) = target.rsplit_once(':').ok_or_else(|| {
            io::Error::new(io::ErrorKind::InvalidInput, format!("bad target {target}"))
        })?;
        let host = host
            .strip_prefix('[')
            .and_then(|h| h.strip_suffix(']'))
            .unwrap_or(host)
            .to_string();
        let port: u16 = port_s.parse().map_err(|_| {
            io::Error::new(io::ErrorKind::InvalidInput, format!("bad port {port_s}"))
        })?;
        let mut enc_iv = [0u8; 16];
        rand_bytes(&mut enc_iv);
        // `backendHandshake`: packet created (var0 = 0), flags cleared,
        // then the CONNECT line as the first emitted packet. The buffer
        // allocation asks `alloc(2 * hostport.length + 60)` where length
        // is NSString.length — UTF-16 code units.
        let hostport = if host.contains(':') {
            format!("[{host}]:{port}")
        } else {
            format!("{host}:{port}")
        };
        let connect = format!(
            "CONNECT {hostport} HTTP/1.1\r\nHost: {hostport}\r\nProxy-Connection: Keep-Alive\r\n\r\n"
        );
        let cap = alloc_cap(2 * hostport.encode_utf16().count() + 60);
        // `snprintf(ptr, cap-46, ...)` truncates the CONNECT line if the
        // UTF-16 length guess undersized the UTF-8 output.
        let clen = connect.len().min(cap - 47);
        let len = 46 + clen;
        let mut buf = vec![0u8; cap];
        buf[46..len].copy_from_slice(&connect.as_bytes()[..clen]);
        emit(&self.key, &enc_iv, cap, len, &mut buf);
        let shared = Arc::new(Mutex::new(Shared {
            packet: Some(Packet {
                var0: false,
                var1: 0,
                var2: 0,
                stash: Vec::new(),
            }),
        }));
        let mut stream = GfwStream {
            w: Arc::new(Mutex::new(GfwWrite {
                tcp: tcp.dup()?,
                key: self.key,
                iv: enc_iv,
                host,
                port,
                first: true,
                shared: shared.clone(),
            })),
            r: Arc::new(Mutex::new(GfwRead {
                tcp: tcp.dup()?,
                key: self.key,
                dec_iv: [0u8; 16],
                st: St::Header,
                waiting: VecDeque::new(),
                shared,
            })),
            io: tcp,
        };
        stream.io.write_all(&buf)?;
        Ok(Box::new(stream))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::io_util::TcpStreamBox;
    use std::io::ErrorKind;
    use std::net::TcpStream;

    fn key() -> [u8; 24] {
        derive_key("test-password")
    }

    /// A server-side packet: the symmetric construction with an arbitrary
    /// IV — `[iv][CFB hdr][iv][CFB body][noise]`.
    fn server_packet(key: &[u8; 24], iv: &[u8; 16], body: &[u8], noise: usize) -> Vec<u8> {
        let mut buf = vec![0u8; 46 + body.len() + noise];
        let len = 46 + body.len();
        buf[46..len].copy_from_slice(body);
        emit(key, iv, buf.len(), len, &mut buf);
        buf
    }

    /// A connected loopback pair — `feed` never touches the socket, but the
    /// struct needs a real `TcpStream` value.
    fn sockpair() -> (TcpStream, TcpStream) {
        let l = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let a = TcpStream::connect(l.local_addr().unwrap()).unwrap();
        let (b, _) = l.accept().unwrap();
        (a, b)
    }

    fn reader(key: [u8; 24]) -> GfwRead {
        let (a, _b) = sockpair();
        GfwRead {
            tcp: Box::new(TcpStreamBox::new(a)),
            key,
            dec_iv: [0u8; 16],
            st: St::Header,
            waiting: VecDeque::new(),
            shared: Arc::new(Mutex::new(Shared {
                packet: Some(Packet {
                    var0: false,
                    var1: 0,
                    var2: 0,
                    stash: Vec::new(),
                }),
            })),
        }
    }

    #[test]
    fn key_derivation_is_b64_hex_md5() {
        // md5("test") = 098f6bcd4621d373cade4e832627b4f6; the hex string
        // base64-decodes to 24 bytes — AES-192 key material.
        let k = derive_key("test");
        let expect = base64_decode("098f6bcd4621d373cade4e832627b4f6").unwrap();
        assert_eq!(&k[..], &expect[..24]);
        assert_eq!(k.len(), 24);
    }

    #[test]
    fn emitted_packet_layout_decrypts() {
        let k = key();
        let iv = [7u8; 16];
        let (a, _b) = sockpair();
        let w = GfwWrite {
            tcp: Box::new(TcpStreamBox::new(a)),
            key: k,
            iv,
            host: "example.com".into(),
            port: 443,
            first: false,
            shared: Arc::new(Mutex::new(Shared { packet: None })),
        };
        let wire = w.emit_packet(b"hello");
        // [iv16][hdr14][iv16][body5][noise]
        assert!(wire.len() >= 46 + 5);
        assert_eq!(&wire[..16], &iv);
        assert_eq!(&wire[30..46], &iv);
        let mut hdr = [0u8; 14];
        hdr.copy_from_slice(&wire[16..30]);
        cfb(&k, &iv, &mut hdr, false);
        let (f1, f2) = scan_header(&hdr).unwrap();
        assert_eq!(f1, 21); // 16 + 5
        assert_eq!(f2 as usize, wire.len() - 51);
        let mut body = wire[46..51].to_vec();
        cfb(&k, &iv, &mut body, false);
        assert_eq!(&body, b"hello");
    }

    #[test]
    fn http_wrap_inserts_absolute_uri() {
        let k = key();
        let iv = [3u8; 16];
        let (a, _b) = sockpair();
        let mut w = GfwWrite {
            tcp: Box::new(TcpStreamBox::new(a)),
            key: k,
            iv,
            host: "example.com".into(),
            port: 8080,
            first: false,
            shared: Arc::new(Mutex::new(Shared { packet: None })),
        };
        let wire = w.wrap_http(b"GET /idx HTTP/1.1\r\n\r\n");
        // decrypt body region: len = 46 + payload + url
        let url_len = "http://example.com:8080".len();
        let payload_len = b"GET /idx HTTP/1.1\r\n\r\n".len();
        let mut body = wire[46..46 + payload_len + url_len].to_vec();
        cfb(&k, &iv, &mut body, false);
        assert!(body.starts_with(b"GET http://example.com:8080/idx HTTP/1.1"));
    }

    #[test]
    fn http_wrap_elides_port_80() {
        let k = key();
        let (a, _b) = sockpair();
        let mut w = GfwWrite {
            tcp: Box::new(TcpStreamBox::new(a)),
            key: k,
            iv: [9u8; 16],
            host: "h".into(),
            port: 80,
            first: false,
            shared: Arc::new(Mutex::new(Shared { packet: None })),
        };
        let wire = w.wrap_http(b"GET /x Y");
        let body_len = b"GET /x Y".len() + "http://h".len();
        let mut body = wire[46..46 + body_len].to_vec();
        cfb(&k, &[9u8; 16], &mut body, false);
        assert!(body.starts_with(b"GET http://h/x"));
    }

    #[test]
    fn reader_delivers_body_after_first_packet() {
        let k = key();
        let mut r = reader(k);
        // First feed: a complete response packet — var0 latch swallows it.
        let p1 = server_packet(&k, &[1u8; 16], b"HTTP/1.1 200\r\n\r\n", 10);
        r.feed(&p1).unwrap();
        assert!(r.waiting.is_empty());
        // Second packet's body is delivered.
        let p2 = server_packet(&k, &[2u8; 16], b"hello world", 0);
        r.feed(&p2).unwrap();
        assert_eq!(&r.waiting.make_contiguous()[..], b"hello world");
    }

    #[test]
    fn reader_fragmented_header_stashes() {
        let k = key();
        let mut r = reader(k);
        let p = server_packet(&k, &[5u8; 16], b"AB", 3);
        // First feed <30 bytes: stashes AND latches var0 (all counters 0).
        r.feed(&p[..10]).unwrap();
        assert!(r.shared.lock().unwrap().packet.as_ref().unwrap().var0);
        // Rest of packet: body delivered because var0 is already 1.
        r.feed(&p[10..]).unwrap();
        assert_eq!(&r.waiting.make_contiguous()[..], b"AB");
    }

    #[test]
    fn reader_fragmented_body_decrypts_each_chunk_fresh() {
        let k = key();
        let mut r = reader(k);
        r.shared.lock().unwrap().packet.as_mut().unwrap().var0 = true;
        let p = server_packet(&k, &[8u8; 16], b"abcdef", 0);
        let split = 46 + 3; // header+iv+3 of the 6-byte body
        r.feed(&p[..split]).unwrap();
        r.feed(&p[split..]).unwrap();
        // Each chunk re-inits CFB at the packet IV — fragment 2 decrypts
        // against keystream position 0 (the binary's own quirk), so the
        // delivered text is NOT "abcdef".
        let mut expect = b"abc".to_vec();
        let mut second = p[split..split + 3].to_vec();
        cfb(&k, &[8u8; 16], &mut second, false);
        expect.extend_from_slice(&second);
        assert_eq!(&r.waiting.make_contiguous()[..], &expect[..]);
        assert_ne!(&r.waiting.make_contiguous()[..], b"abcdef");
    }

    #[test]
    fn reader_rejects_garbage_header() {
        let k = key();
        let mut r = reader(k);
        r.shared.lock().unwrap().packet.as_mut().unwrap().var0 = true;
        let mut junk = vec![0xAAu8; 64];
        rand_bytes(&mut junk[46..]);
        let e = r.feed(&junk).unwrap_err();
        assert_eq!(e.kind(), ErrorKind::InvalidData);
    }

    #[test]
    fn reader_noise_field_zero_skips_state() {
        let k = key();
        let mut r = reader(k);
        r.shared.lock().unwrap().packet.as_mut().unwrap().var0 = true;
        let p1 = server_packet(&k, &[1u8; 16], b"x", 0);
        let p2 = server_packet(&k, &[2u8; 16], b"y", 0);
        let mut wire = p1.clone();
        wire.extend_from_slice(&p2);
        r.feed(&wire).unwrap();
        assert_eq!(&r.waiting.make_contiguous()[..], b"xy");
    }

    #[test]
    fn reader_noise_spans_reads() {
        let k = key();
        let mut r = reader(k);
        r.shared.lock().unwrap().packet.as_mut().unwrap().var0 = true;
        let p = server_packet(&k, &[1u8; 16], b"z", 20);
        // cut inside the noise tail
        let cut = p.len() - 5;
        r.feed(&p[..cut]).unwrap();
        assert_eq!(&r.waiting.make_contiguous()[..], b"z");
        r.feed(&p[cut..]).unwrap();
        // nothing new, parser back at header state
        assert_eq!(r.waiting.len(), 1);
    }

    #[test]
    fn field1_zero_is_rejected() {
        let k = key();
        let mut r = reader(k);
        r.shared.lock().unwrap().packet.as_mut().unwrap().var0 = true;
        // Craft a packet whose decrypted header scans to field1 == 0.
        let mut buf = vec![0u8; 60];
        let hdr = format!("{:08},{:05}", 0, 0);
        buf[16..30].copy_from_slice(hdr.as_bytes());
        cfb(&k, &[4u8; 16], &mut buf[16..30], true);
        buf[..16].copy_from_slice(&[4u8; 16]);
        buf[30..46].copy_from_slice(&[4u8; 16]);
        assert!(r.feed(&buf).is_err());
    }

    /// Read one server-side packet — the blocking `ReadFull` shape an
    /// independent gfw.press server uses (the wire contract is symmetric).
    fn server_read(s: &mut TcpStream, k: &[u8; 24]) -> io::Result<Vec<u8>> {
        use std::io::Read;
        let mut head = [0u8; 30];
        s.read_exact(&mut head)?;
        let mut iv1 = [0u8; 16];
        iv1.copy_from_slice(&head[..16]);
        let mut hdr = [0u8; 14];
        hdr.copy_from_slice(&head[16..]);
        cfb(k, &iv1, &mut hdr, false);
        let (f1, f2) = scan_header(&hdr).ok_or_else(|| io::Error::other("bad header"))?;
        let mut iv2 = [0u8; 16];
        s.read_exact(&mut iv2)?;
        let mut body = vec![0u8; (f1 - 16).max(0) as usize];
        s.read_exact(&mut body)?;
        cfb(k, &iv2, &mut body, false);
        let mut noise = vec![0u8; f2.max(0) as usize];
        s.read_exact(&mut noise)?;
        Ok(body)
    }

    #[test]
    fn dial_sends_connect_then_relays_packets() {
        let k = key();
        let l = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let port = l.local_addr().unwrap().port();
        let (done_tx, done_rx) = std::sync::mpsc::channel();
        std::thread::spawn(move || {
            let (mut s, _) = l.accept().unwrap();
            // First packet: the CONNECT request.
            let req = server_read(&mut s, &k).expect("connect packet");
            assert!(
                req.starts_with(b"CONNECT example.com:443 HTTP/1.1\r\nHost: example.com:443\r\n")
            );
            // Empty-body response packet — consumed by the client's latch.
            let siv = [9u8; 16];
            let resp = server_packet(&k, &siv, b"", 0);
            s.write_all(&resp).unwrap();
            // Echo: every subsequent packet body bounces back as a packet.
            while let Ok(body) = server_read(&mut s, &k) {
                if body.is_empty() {
                    break;
                }
                let p = server_packet(&k, &siv, &body, 0);
                if s.write_all(&p).is_err() {
                    break;
                }
            }
            done_tx.send(()).unwrap();
        });
        let mut srv = Server {
            kind: "GFW.Press".into(),
            host: "127.0.0.1".into(),
            port,
            password: "test-password".into(),
            ..Default::default()
        };
        srv.method.clear();
        let backend = new(&srv).expect("backend");
        let mut conn = backend.dial("example.com:443").expect("dial");
        // First write gets the http://host splice; the peer echoes the
        // rewritten request line back as packet bodies.
        conn.write_all(b"GET /idx HTTP/1.1\r\n\r\n").unwrap();
        conn.set_nonblocking(true).unwrap();
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(5 as u64);
        let mut got = Vec::new();
        let mut buf = [0u8; 512];
        while std::time::Instant::now() < deadline {
            match conn.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => got.extend_from_slice(&buf[..n]),
                Err(e) if e.kind() == ErrorKind::WouldBlock => {
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                Err(e) => panic!("read: {e}"),
            }
            if got.windows(4).any(|w| w == b"/idx") {
                break;
            }
        }
        let text = String::from_utf8_lossy(&got);
        assert!(
            text.contains("GET http://example.com:443/idx HTTP/1.1"),
            "echoed payload: {text:?}"
        );
        drop(conn);
        done_rx
            .recv_timeout(crate::testscale::dur_secs(5 as u64))
            .expect("server done");
    }

    /// Live leg — `interop.sh` spawns the Go `-gfwpress` peer.
    #[test]
    #[ignore]
    fn gfwpress_tcp_round_trips_through_a_peer() {
        let addr = std::env::var("SHADOWCORE_GFWPRESS_INTEROP")
            .expect("set SHADOWCORE_GFWPRESS_INTEROP=host:port (scripts/interop.sh does)");
        let (host, port) = addr.split_once(':').expect("host:port");
        let srv = Server {
            kind: "GFW.Press".into(),
            host: host.into(),
            port: port.parse().expect("port"),
            password: std::env::var("SHADOWCORE_GFWPRESS_PASS")
                .unwrap_or_else(|_| "gfw-press".into()),
            ..Default::default()
        };
        let backend = new(&srv).expect("backend");
        // The peer CONNECTs to the target and relays; the script points it
        // at the Go `-origin` HTTP server, whose marker proves the framed
        // path carried the (http://-rewritten) request end to end.
        let target =
            std::env::var("SHADOWCORE_GFWPRESS_TARGET").unwrap_or_else(|_| "127.0.0.1:1".into());
        let mut conn = backend.dial(&target).expect("dial");
        conn.write_all(b"GET / HTTP/1.1\r\nHost: x\r\n\r\n")
            .expect("write");
        conn.set_nonblocking(true).expect("nonblocking");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        let mut got = Vec::new();
        let mut buf = [0u8; 1024];
        while std::time::Instant::now() < deadline {
            match conn.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => got.extend_from_slice(&buf[..n]),
                Err(e) if e.kind() == ErrorKind::WouldBlock => {
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                Err(e) => panic!("read: {e}"),
            }
            if got.windows(19).any(|w| w == b"SHADOWCORE-ORIGIN-OK") {
                break;
            }
        }
        let text = String::from_utf8_lossy(&got);
        assert!(
            text.contains("SHADOWCORE-ORIGIN-OK"),
            "response through framed tunnel: {text:?}"
        );
    }
}
