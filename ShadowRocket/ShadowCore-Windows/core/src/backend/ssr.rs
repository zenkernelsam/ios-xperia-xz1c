//! `DLWSSRBackend`/`DLWSSRRelay` — ShadowsocksR over TCP and native UDP.
//!
//! The TCP pipeline is `encryptBuffer:`/`backendReadData:state:` byte for
//! byte:
//!
//! ```text
//! write:  payload -> proto.client_pre_encrypt -> ss cipher -> obfs.client_encode -> wire
//! read:   wire -> obfs.client_decode -> ss cipher -> proto.client_post_decrypt -> payload
//! ```
//!
//! `backendHandshake` emits the head once (the `flags & 2` latch): the
//! target `wa_address_s`, plus the `verify_sha1` OTA tag
//! (`hmac-sha1(iv‖key, addr)[..10]`) for that one protocol, plus any
//! proxy-pending payload — all through the same encryptBuffer. A decode that
//! raises the sendback flag produces an immediate `client_encode(&[])` write
//! (tls1.2_ticket_auth's second flight).
//!
//! UDP is `DLWSSRRelay`: native datagrams to the server, each
//! `[atyp|addr|port][payload]` passed through `proto.client_udp_pre_encrypt`
//! and the crypto object's UDP mode (`a1+25` — fresh random iv/salt per
//! packet, `iv‖ct` / `salt‖record`). The obfs class never sees UDP.
//! Protocols without UDP slots pass the address block straight to the
//! cipher, matching the `v15` null-check in `encryptData:host:port:`.

use std::io::{self, Read, Write};
#[cfg(test)]
use std::net::UdpSocket;
use std::sync::{Arc, Mutex};

use crate::backend::{Backend, Datagrams, Server};
use crate::io_util::Stream;
use crate::socks::{decode_addr, encode_addr, encode_addr_parts};
use crate::ssr::{cipher, hmac_sha1, obfs, proto, ServerInfo};

/// The `ShadowsocksR` backend — one node config.
pub struct Ssr {
    srv: Server,
    /// `plugin=kcptun`'s `DLWMuxSessionGroup` — see `ss::Shadowsocks`.
    kcp_sessions: Mutex<Vec<Arc<super::kcptun::Session>>>,
    /// `plugin=cloak`'s group — pooled `DLWCloakSession`s.
    cloak_sessions: Mutex<Vec<Arc<crate::cloak::Session>>>,
    /// `plugin=gost`'s group — pooled `DLWGostSession`s.
    gost_sessions: Mutex<Vec<Arc<crate::gostmux::Session>>>,
    /// The `DLWHTTP2Session` group — `obfs=h2|grpc` (configured or
    /// `canSwitchToHTTP2`-promoted) members ride a pooled member stream.
    h2_pool: super::H2Pool,
}

/// `g_tcp_mss` — the constant the relay init writes into `server_info`.
const TCP_MSS: u16 = 1452;

pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    // `canSwitchToHTTP2` — the generic socket hook promotes an
    // `h2`-flagged, backend-TLS-armed, non-ws node to `obfs=h2`; the
    // pipeline then rides a pooled `DLWHTTP2Session` member stream.
    let promoted = srv.promote_http2();
    let srv = promoted.as_ref().unwrap_or(srv);
    if srv.host.is_empty() || srv.port == 0 {
        return Err("ssr server needs host and port".into());
    }
    cipher::method_id(&srv.method).ok_or_else(|| format!("unknown ssr method {:?}", srv.method))?;
    Ok(Box::new(Ssr {
        srv: srv.clone(),
        kcp_sessions: Mutex::new(Vec::new()),
        cloak_sessions: Mutex::new(Vec::new()),
        gost_sessions: Mutex::new(Vec::new()),
        h2_pool: super::H2Pool::new(srv),
    }))
}

/// `server_info` as `backendHandshake`/`SSRRelay` fills it: host, params,
/// master key, send iv, mss 1452; `overhead` stays 0 because nothing in the
/// proto/obfs layer consumes the summed field before set_server_info.
fn server_info(srv: &Server, iv: &[u8]) -> ServerInfo {
    let id = cipher::method_id(&srv.method).expect("validated in new");
    ServerInfo {
        host: srv.host.clone(),
        port: srv.port,
        param: srv.proto_param.clone(),
        obfs_param: srv.obfs_param.clone(),
        key: cipher::bytes_to_key(
            crate::cipher::ss::classic_password(&srv.password).as_bytes(),
            cipher::key_len(id),
        ),
        iv: iv.to_vec(),
        tcp_mss: TCP_MSS,
        overhead: 0,
    }
}

fn invalid(msg: String) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, msg)
}

impl Backend for Ssr {
    fn name(&self) -> &str {
        "shadowsocksr"
    }

    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        // `supportsHTTP2` — `sessionClass` ranks it first: the socket IS
        // the pooled `DLWHTTP2Session`; the head+pipeline rides a member.
        if self.srv.supports_http2() {
            let sess = self.h2_pool.conn(&self.srv)?;
            let stream = sess.open()?;
            return self.dial_inner(Box::new(stream), target);
        }
        // `plugin=kcptun` — socket type 2: SSR's obfs/proto pipeline rides a
        // smux stream on a pooled `DLWKcpSession` (`MuxSessionKind::Kcp`).
        if self.srv.plugin == "kcptun" && self.srv.supports_mux() {
            let sess = self.kcp_session()?;
            let stream = super::kcptun::open(&sess)?;
            return self.dial_inner(Box::new(stream), target);
        }
        // `plugin=cloak` — socket type 2: the SSR pipeline rides a member
        // stream on a pooled `DLWCloakSession`.
        if self.srv.plugin == "cloak" && self.srv.supports_mux() {
            let sess = self.cloak_session()?;
            let stream = sess.open()?;
            return self.dial_inner(Box::new(stream), target);
        }
        // `plugin=gost` — socket type 2: the SSR pipeline rides a member
        // stream on a pooled `DLWGostSession`.
        if self.srv.plugin == "gost" && self.srv.supports_mux() {
            let sess = self.gost_session()?;
            let stream = sess.open()?;
            return self.dial_inner(Box::new(stream), target);
        }
        let tcp = crate::chain_proxy::connect_server(&self.srv)?;
        self.dial_inner(self.srv.shadow_tls_over(tcp)?, target)
    }

    /// The chain leg — SSR has no TLS stage of its own (its `obfs` are
    /// stream-level disguises), so the same head+pipeline rides the
    /// forward hop's pipe. A promoted/`h2` exit re-parents the pipe into
    /// a pooled `DLWHTTP2Session` member (`-[DLWChainSocket switchToHTTP2]`).
    fn dial_over(&self, transport: Box<dyn Stream>, target: &str) -> io::Result<Box<dyn Stream>> {
        if self.srv.supports_http2() {
            let sess = self.h2_pool.attach(transport, &self.srv)?;
            let stream = sess.open()?;
            return self.dial_inner(Box::new(stream), target);
        }
        self.dial_inner(transport, target)
    }

    fn udp_capable(&self) -> bool {
        // DLWSSRRelay exists for every proto — classes without UDP slots
        // pass the address block to the cipher untransformed.
        true
    }

    fn udp_over_transport(&self) -> bool {
        true
    }

    /// `DLWTcpRelaySocket`'s SSR arm — the UoT request rides the forward
    /// hop's pipe as an ordinary stream (head target =
    /// `sp.*.udp-over-tcp.arpa`), then per-datagram UoT frames on it.
    fn dial_udp_over(
        &self,
        transport: Box<dyn Stream>,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic_matched: bool,
        _hop: Option<&dyn Backend>,
    ) -> io::Result<Box<dyn Datagrams>> {
        let v2 = self.srv.uot == 2;
        let target = if v2 {
            "sp.v2.udp-over-tcp.arpa:0"
        } else {
            "sp.udp-over-tcp.arpa:0"
        };
        let s = self.dial_over(transport, target)?;
        s.set_nonblocking(true)?;
        super::ss::uot_channel(s, super::ss::uot_addr(host, port).map_err(invalid)?, v2)
    }

    fn dial_udp(
        &self,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic_matched: bool,
    ) -> io::Result<Box<dyn Datagrams>> {
        // `socketWithServer:`'s `Shadowsocks*` prefix covers SSR — `uot`
        // picks `DLWTcpRelaySocket` (UoT frames on the SSR stream stack);
        // `uot == 0` picks `DLWUdpRelaySocket` + `DLWSSRRelay`.
        if self.srv.uot != 0 {
            let v2 = self.srv.uot == 2;
            let target = if v2 {
                "sp.v2.udp-over-tcp.arpa:0"
            } else {
                "sp.udp-over-tcp.arpa:0"
            };
            let s = self.dial(target)?;
            s.set_nonblocking(true)?;
            return super::ss::uot_channel(
                s,
                super::ss::uot_addr(host, port).map_err(invalid)?,
                v2,
            );
        }
        // `DLWUdpRelaySocket` + `DLWSSRRelay` — the native UDP datagram path.
        let layer =
            udp_layer(&self.srv).ok_or_else(|| invalid("ssr udp relay init failed".into()))?;
        Ok(Box::new(super::RelayUdp::new(
            vec![layer],
            (host.to_string(), port),
            Vec::new(),
            &self.srv,
        )?))
    }
}

impl Ssr {
    /// `sessionWithServer:` for the kcptun pool — reuse the first live,
    /// non-full `DLWKcpSession` or open a fresh UDP session at host:port.
    fn kcp_session(&self) -> io::Result<Arc<super::kcptun::Session>> {
        let mut pool = self.kcp_sessions.lock().unwrap();
        super::vmess::kcp_conn(&self.srv, &mut pool)
    }

    /// `sessionWithServer:` for the cloak pool — pooled `DLWCloakSession`s.
    fn cloak_session(&self) -> io::Result<Arc<crate::cloak::Session>> {
        let mut pool = self.cloak_sessions.lock().unwrap();
        super::vmess::cloak_conn(&self.srv, &mut pool)
    }

    /// `sessionWithServer:` for the gost pool — pooled `DLWGostSession`s.
    fn gost_session(&self) -> io::Result<Arc<crate::gostmux::Session>> {
        let mut pool = self.gost_sessions.lock().unwrap();
        super::vmess::gost_conn(&self.srv, &mut pool)
    }

    fn dial_inner(&self, io: Box<dyn Stream>, target: &str) -> io::Result<Box<dyn Stream>> {
        let pw = crate::cipher::ss::classic_password(&self.srv.password);
        let mut enc = cipher::Encryptor::new(&self.srv.method, pw.as_bytes()).map_err(invalid)?;
        let dec = cipher::Decryptor::new(&self.srv.method, pw.as_bytes()).map_err(invalid)?;
        let info = server_info(&self.srv, enc.iv());
        let mut proto = proto::new_protocol(&self.srv.proto, &info).map_err(invalid)?;
        let mut obfs = obfs::new_obfs(&self.srv.obfs, &info).map_err(invalid)?;

        // `backendHandshake`: head = addr [+ verify_sha1 OTA tag] through
        // encryptBuffer. Pending proxy data (bytes the client wrote before
        // connect finished) would append here; our Stream contract delivers
        // them as ordinary writes — a distinct pre_encrypt call, which the
        // wire format tolerates the same way the original tolerates an empty
        // pending buffer.
        let mut head = encode_addr(target).map_err(invalid)?;
        if self.srv.proto.eq_ignore_ascii_case("verify_sha1") {
            // `sub_10017BA68`: `atyp |= 0x10` marks the OTA tag FIRST, then
            // the `hmac-sha1(iv‖key, head)` covers the marked atyp.
            head[0] |= 0x10;
            let mut hmkey = Vec::with_capacity(enc.iv().len() + info.key.len());
            hmkey.extend_from_slice(enc.iv());
            hmkey.extend_from_slice(&info.key);
            let tag = hmac_sha1(&hmkey, &head);
            head.extend_from_slice(&tag[..10]);
        }
        let mut wire = proto.pre_encrypt(&head).map_err(invalid)?;
        wire = enc.encrypt(&wire).map_err(invalid)?;
        wire = obfs.encode(&wire).map_err(invalid)?;
        let mut io = io;
        io.write_all(&wire)?;

        let shared = Arc::new(Mutex::new(SsrShared { proto, obfs }));
        Ok(Box::new(SsrStream {
            io: Arc::new(Mutex::new(io)),
            w: Arc::new(Mutex::new(SsrWrite {
                shared: shared.clone(),
                enc,
                out: Vec::new(),
                out_off: 0,
            })),
            r: Arc::new(Mutex::new(SsrRead {
                shared,
                dec,
                wire: Vec::new(),
                plain: Vec::new(),
                off: 0,
            })),
        }))
    }
}

/// The per-connection proto+obfs objects — ONE pair, like the binary's
/// single `obfs_class`/`protocol` instances: `pre_encrypt` establishes
/// auth-chain/rc4/hash state that `post_decrypt` needs, and `client_encode`
/// stashes the tls1.2 ticket `client_decode` verifies. Splitting them into
/// two objects loses that handshake state.
struct SsrShared {
    proto: Box<dyn proto::Protocol>,
    obfs: Box<dyn obfs::Obfs>,
}

/// One direction's cipher plus the pending-wire queue — the pieces
/// `encryptBuffer:` and `backendReadData:` keep on the backend.
struct SsrWrite {
    shared: Arc<Mutex<SsrShared>>,
    enc: cipher::Encryptor,
    out: Vec<u8>,
    out_off: usize,
}

struct SsrRead {
    shared: Arc<Mutex<SsrShared>>,
    dec: cipher::Decryptor,
    /// Undecoded wire tail — obfs/proto buffer partial frames internally,
    /// this only holds bytes a `read` fetched past what the caller took.
    wire: Vec<u8>,
    plain: Vec<u8>,
    off: usize,
}

/// `encryptBuffer:` — proto → cipher → obfs onto the wire queue.
fn encrypt_buf(w: &mut SsrWrite, data: &[u8]) -> io::Result<()> {
    if data.is_empty() {
        return Ok(());
    }
    let wire = w
        .shared
        .lock()
        .unwrap()
        .proto
        .pre_encrypt(data)
        .map_err(|e| invalid(format!("ssr client pre encrypt error => {e}")))?;
    if wire.is_empty() {
        return Ok(());
    }
    let wire = w
        .enc
        .encrypt(&wire)
        .map_err(|e| invalid(format!("ssr client encrypt error => {e}")))?;
    if wire.is_empty() {
        return Ok(());
    }
    let wire = w
        .shared
        .lock()
        .unwrap()
        .obfs
        .encode(&wire)
        .map_err(|e| invalid(format!("ssr client encode error => {e}")))?;
    w.out.extend_from_slice(&wire);
    Ok(())
}

/// `sendDataToRemoteWithData:`'s drain — keep the tail on WouldBlock.
fn write_pending<W: Write + ?Sized>(
    tcp: &mut W,
    out: &mut Vec<u8>,
    off: &mut usize,
) -> io::Result<()> {
    while *off < out.len() {
        match tcp.write(&out[*off..]) {
            Ok(0) => return Err(io::Error::new(io::ErrorKind::WriteZero, "peer closed")),
            Ok(n) => *off += n,
            Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => return Ok(()),
            Err(e) => return Err(e),
        }
    }
    out.clear();
    *off = 0;
    Ok(())
}

/// `backendReadData:` — obfs.decode (with the sendback `encode(&[])`),
/// cipher.decrypt, proto.post_decrypt. `Ok(false)` = fatal flag 0x1000;
/// `Ok(true)` = plaintext appended to `plain`.
fn decrypt_buf<W: Write + ?Sized>(
    r: &mut SsrRead,
    w: &mut SsrWrite,
    tcp: &mut W,
) -> io::Result<bool> {
    if r.wire.is_empty() {
        return Ok(true);
    }
    let mut sh = r.shared.lock().unwrap();
    let (decoded, sendback) = sh
        .obfs
        .decode(&r.wire)
        .map_err(|e| invalid(format!("ssr client decode error => {e}")))?;
    r.wire.clear();
    if sendback {
        // `client_encode(&[])` second flight — queued onto the write side
        // exactly like the delegate's `writeProxyWithData:startWriting:0`.
        let extra = sh
            .obfs
            .encode(&[])
            .map_err(|e| invalid(format!("ssr client encode error => {e}")))?;
        drop(sh);
        w.out.extend_from_slice(&extra);
        write_pending(tcp, &mut w.out, &mut w.out_off)?;
        sh = r.shared.lock().unwrap();
    }
    if decoded.is_empty() {
        return Ok(true);
    }
    let plain = r
        .dec
        .decrypt(&decoded)
        .map_err(|e| invalid(format!("ssr client decrypt error => {e}")))?;
    if plain.is_empty() {
        return Ok(true);
    }
    let plain = sh
        .proto
        .post_decrypt(&plain)
        .map_err(|e| invalid(format!("ssr client post decrypt error => {e}")))?;
    drop(sh);
    r.plain.extend_from_slice(&plain);
    Ok(true)
}

pub struct SsrStream {
    io: Arc<Mutex<Box<dyn Stream>>>,
    w: Arc<Mutex<SsrWrite>>,
    r: Arc<Mutex<SsrRead>>,
}

impl Read for SsrStream {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        if out.is_empty() {
            return Ok(0);
        }
        // Decrypt under the read lock; the sendback write borrows the write
        // lock for the same short section.
        let mut r = self.r.lock().expect("ssr read side");
        loop {
            if r.off < r.plain.len() {
                let n = out.len().min(r.plain.len() - r.off);
                out[..n].copy_from_slice(&r.plain[r.off..r.off + n]);
                r.off += n;
                if r.off == r.plain.len() {
                    r.plain.clear();
                    r.off = 0;
                }
                return Ok(n);
            }
            if r.wire.is_empty() {
                let mut io = self.io.lock().expect("ssr transport");
                match io.read(out) {
                    Ok(0) => return Ok(0),
                    Ok(n) => {
                        r.wire.extend_from_slice(&out[..n]);
                    }
                    Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                        return Err(io::ErrorKind::WouldBlock.into())
                    }
                    Err(e) => return Err(e),
                }
            }
            // Fill may exceed one packet — decode what we have, keep reading
            // only when everything consumed produced no plaintext.
            {
                let mut w = self.w.lock().expect("ssr write side");
                let mut io = self.io.lock().expect("ssr transport");
                decrypt_buf(&mut r, &mut w, &mut **io)?;
            }
        }
    }
}

impl Write for SsrStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        let mut guard = self.w.lock().expect("ssr write side");
        let w: &mut SsrWrite = &mut guard;
        let mut io = self.io.lock().expect("ssr transport");
        if !w.out.is_empty() {
            write_pending(&mut **io, &mut w.out, &mut w.out_off)?;
            if !w.out.is_empty() {
                return Ok(0);
            }
        }
        encrypt_buf(w, buf)?;
        write_pending(&mut **io, &mut w.out, &mut w.out_off)?;
        Ok(buf.len())
    }

    fn flush(&mut self) -> io::Result<()> {
        let mut guard = self.w.lock().expect("ssr write side");
        let w: &mut SsrWrite = &mut guard;
        let mut io = self.io.lock().expect("ssr transport");
        write_pending(&mut **io, &mut w.out, &mut w.out_off)?;
        io.flush()
    }
}

impl Stream for SsrStream {
    // Framing preserves the underlying transport's scheduling constraint.
    fn shareable_across_threads(&self) -> bool {
        self.io
            .lock()
            .expect("ssr transport")
            .shareable_across_threads()
    }

    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        let inner = self.io.lock().expect("ssr transport").dup()?;
        Ok(Box::new(SsrStream {
            io: Arc::new(Mutex::new(inner)),
            w: Arc::clone(&self.w),
            r: Arc::clone(&self.r),
        }))
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.io.lock().expect("ssr transport").set_nonblocking(on)
    }

    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        let queued = self.w.lock().map(|w| !w.out.is_empty()).unwrap_or(false);
        self.io
            .lock()
            .expect("ssr transport")
            .poll_events(readable, writable || queued)
    }

    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> io::Result<()> {
        let queued = self.w.lock().map(|w| !w.out.is_empty()).unwrap_or(false);
        self.io
            .lock()
            .expect("ssr transport")
            .poll_stream_set(out, readable, writable || queued)
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.io.lock().expect("ssr transport").poll_socket()
    }

    fn wants_write(&self) -> bool {
        let queued = match self.w.lock() {
            Ok(w) => !w.out.is_empty(),
            Err(_) => false,
        };
        queued || self.io.lock().expect("ssr transport").wants_write()
    }

    fn shutdown_write(&self) -> io::Result<()> {
        let mut guard = self.w.lock().expect("ssr write side");
        let w: &mut SsrWrite = &mut guard;
        let mut io = self.io.lock().expect("ssr transport");
        write_pending(&mut **io, &mut w.out, &mut w.out_off)?;
        if !w.out.is_empty() {
            return Err(io::ErrorKind::WouldBlock.into());
        }
        io.shutdown_write()
    }

    fn kill(&self) -> io::Result<()> {
        self.io.lock().expect("ssr transport").kill()
    }
}

/// `DLWSSRRelay` — `DLWSSRelay` plus the SSR protocol's per-datagram hooks:
/// `udp_pre_encrypt` runs on the `atyp‖addr‖port‖payload` plaintext before
/// the per-packet cipher, `udp_post_decrypt` after it opens.
pub(crate) struct SsrUdpLayer {
    proto: Box<dyn proto::Protocol>,
    enc: cipher::Encryptor,
    dec: cipher::Decryptor,
}

/// `+[DLWRelay relayWithServer:]`'s ShadowsocksR arm.
pub(crate) fn udp_layer(srv: &Server) -> Option<Box<dyn super::UdpRelay>> {
    let pw = crate::cipher::ss::classic_password(&srv.password);
    let enc = cipher::Encryptor::new(&srv.method, pw.as_bytes()).ok()?;
    let dec = cipher::Decryptor::new(&srv.method, pw.as_bytes()).ok()?;
    let info = server_info(srv, enc.iv());
    let proto = proto::new_protocol(&srv.proto, &info).ok()?;
    Some(Box::new(SsrUdpLayer { proto, enc, dec }))
}

impl super::UdpRelay for SsrUdpLayer {
    fn encrypt(&mut self, data: &[u8], host: &str, port: u16) -> io::Result<Vec<u8>> {
        let mut pkt = encode_addr_parts(host, port).map_err(invalid)?;
        pkt.extend_from_slice(data);
        let pkt = self.proto.udp_pre_encrypt(&pkt).map_err(invalid)?;
        self.enc.encrypt_udp(&pkt).map_err(invalid)
    }

    fn decrypt(&mut self, data: &[u8]) -> Option<Vec<u8>> {
        let plain = self.dec.decrypt_udp(data).ok()?;
        let plain = self.proto.udp_post_decrypt(&plain).ok()?;
        // `readAddressWithBuffer:` — the reply head names the source; the
        // payload is what the socket hands on.
        let (_, _, _, used) = decode_addr(&plain)?;
        Some(plain[used..].to_vec())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::{Read, Write};
    use std::net::TcpListener;
    use std::thread;

    fn srv(host: &str, port: u16) -> Server {
        let mut s = Server::default();
        s.kind = "ShadowsocksR".into();
        s.host = host.into();
        s.port = port;
        s.password = "test-password".into();
        s.method = "aes-128-cfb".into();
        s.proto = "origin".into();
        s.obfs = "plain".into();
        s
    }

    /// The registry maps `ShadowsocksR`/`DLWSSRBackend` onto `ssr::new`.
    #[test]
    fn registry_builds() {
        let b = new(&srv("127.0.0.1", 1)).unwrap();
        assert_eq!(b.name(), "shadowsocksr");
        assert!(b.udp_capable());
    }

    /// Fake SSR server: inverts the pipeline for `origin`/`verify_simple`
    /// + `plain`/`http_simple`. Reads the head, then echoes replies as
    /// server-direction frames (same chunk format for these protos).
    fn spawn_tcp_server(
        method: &'static str,
        proto: &'static str,
        obfs: &'static str,
        reply: &'static [u8],
    ) -> (u16, thread::JoinHandle<()>) {
        let lis = TcpListener::bind(("127.0.0.1", 0)).unwrap();
        let port = lis.local_addr().unwrap().port();
        let reply = reply.to_vec();
        let h = thread::spawn(move || {
            let (mut sock, _) = lis.accept().unwrap();
            sock.set_read_timeout(Some(crate::testscale::dur_secs(10 as u64)))
                .ok();
            let mut dec = cipher::Decryptor::new(method, b"test-password").unwrap();
            let info = server_info(&srv("127.0.0.1", port), &[]);
            let mut proto_dec = proto::new_protocol(proto, &info).unwrap();
            let mut got_http = obfs != "http_simple" && obfs != "http_post";
            let mut acc = Vec::new();
            let mut plain = Vec::new();
            // Read until the head parses and payload follows it. For
            // http_simple the addr head rides the %-encoded GET path.
            let mut buf = [0u8; 4096];
            let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
            // `atyp | 0x10` marks `verify_sha1`'s OTA: a 10-byte hmac tail
            // follows the address, and decode_addr sees the masked type.
            let head_ready = |p: &[u8]| {
                let mut v = p.to_vec();
                let ota = v.first().is_some_and(|a| a & 0x10 != 0);
                if ota {
                    v[0] &= !0x10;
                }
                decode_addr(&v).is_some_and(|(_, _, _, u)| v.len() > u + if ota { 10 } else { 0 })
            };
            loop {
                if head_ready(&plain) {
                    break;
                }
                if std::time::Instant::now() > deadline {
                    break;
                }
                let n = sock.read(&mut buf).unwrap();
                if n == 0 {
                    break;
                }
                let mut chunk = &buf[..n];
                let mut uri_cipher = Vec::new();
                if !got_http {
                    acc.extend_from_slice(chunk);
                    if let Some(p) = acc.windows(4).position(|w| w == b"\r\n\r\n") {
                        got_http = true;
                        // %-decode the request path — the URI head is
                        // ciphertext and must ride the same decrypt pipe.
                        let line_end = acc.windows(2).position(|w| w == b"\r\n").unwrap_or(0);
                        let line = String::from_utf8_lossy(&acc[..line_end]);
                        if let Some(path) = line.split_whitespace().nth(1) {
                            let pb = path.as_bytes();
                            let mut i = 1; // skip '/'
                            while i < pb.len() {
                                if pb[i] == b'%' && i + 2 < pb.len() {
                                    if let Ok(v) = u8::from_str_radix(
                                        std::str::from_utf8(&pb[i + 1..i + 3]).unwrap_or(""),
                                        16,
                                    ) {
                                        uri_cipher.push(v);
                                        i += 3;
                                        continue;
                                    }
                                }
                                uri_cipher.push(pb[i]);
                                i += 1;
                            }
                        }
                        chunk = &acc[p + 4..];
                    } else {
                        continue;
                    }
                }
                if !uri_cipher.is_empty() {
                    let d = dec.decrypt(&uri_cipher).unwrap();
                    plain.extend_from_slice(&proto_dec.post_decrypt(&d).unwrap());
                }
                let dec_out = dec.decrypt(chunk).unwrap();
                let post = proto_dec.post_decrypt(&dec_out).unwrap();
                plain.extend_from_slice(&post);
            }
            let ota = plain.first().is_some_and(|a| a & 0x10 != 0);
            if ota {
                plain[0] &= !0x10;
            }
            let (_, _, _, used) = decode_addr(&plain).expect("client head");
            let _payload = &plain[used + if ota { 10 } else { 0 }..];
            // Reply through the server-direction pipeline.
            let mut out = Vec::new();
            if !got_http && obfs != "plain" {
                // shouldn't happen for these tests
            }
            if obfs == "http_simple" || obfs == "http_post" {
                out.extend_from_slice(b"HTTP/1.1 200 OK\r\nContent-Length: 0\r\n\r\n");
            }
            let mut p2 = proto::new_protocol(proto, &info).unwrap();
            let body = p2.pre_encrypt(&reply).unwrap();
            let mut enc = cipher::Encryptor::new(method, b"test-password").unwrap();
            out.extend_from_slice(&enc.encrypt(&body).unwrap());
            sock.write_all(&out).unwrap();
        });
        (port, h)
    }

    /// Full client pipeline over a real socket: dial emits the head through
    /// proto→cipher→obfs; read inverts obfs→cipher→proto.
    #[test]
    fn tcp_loopback_origin() {
        let (port, h) = spawn_tcp_server("aes-128-cfb", "origin", "plain", b"pong");
        let b = new(&srv("127.0.0.1", port)).unwrap();
        let mut s = b.dial("127.0.0.1:80").unwrap();
        s.write_all(b"ping").unwrap();
        let mut buf = [0u8; 64];
        let n = s.read(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"pong");
        h.join().unwrap();
    }

    /// Same over verify_simple + http_simple: frames and the HTTP disguise.
    #[test]
    fn tcp_loopback_framed_http() {
        let (port, h) =
            spawn_tcp_server("aes-128-cfb", "verify_simple", "http_simple", b"reply-body");
        let mut sv = srv("127.0.0.1", port);
        sv.proto = "verify_simple".into();
        sv.obfs = "http_simple".into();
        let b = new(&sv).unwrap();
        let mut s = b.dial("127.0.0.1:80").unwrap();
        s.write_all(b"ping").unwrap();
        let mut buf = [0u8; 128];
        let n = s.read(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"reply-body");
        h.join().unwrap();
    }

    /// `verify_sha1` dials and writes the OTA head — the fake server only
    /// checks it connected and got bytes (auth protos need a full server).
    #[test]
    fn tcp_verify_sha1_dials() {
        let (port, h) = spawn_tcp_server("aes-128-cfb", "origin", "plain", b"ok");
        let mut sv = srv("127.0.0.1", port);
        sv.proto = "verify_sha1".into();
        let b = new(&sv).unwrap();
        let mut s = b.dial("127.0.0.1:80").unwrap();
        s.write_all(b"x").unwrap();
        let mut buf = [0u8; 16];
        let n = s.read(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"ok");
        h.join().unwrap();
    }

    /// UDP: the server echoes `head‖payload` back; recv strips the head.
    #[test]
    fn udp_loopback() {
        let sock = UdpSocket::bind(("127.0.0.1", 0)).unwrap();
        let port = sock.local_addr().unwrap().port();
        let h = thread::spawn(move || {
            let mut pkt = [0u8; 2048];
            let (n, peer) = sock.recv_from(&mut pkt).unwrap();
            let mut dec = cipher::Decryptor::new("aes-128-cfb", b"test-password").unwrap();
            let plain = dec.decrypt_udp(&pkt[..n]).unwrap();
            let (_, _, _, used) = decode_addr(&plain).expect("udp head");
            assert_eq!(&plain[used..], b"ping-udp");
            // Reply: same head ‖ payload, fresh iv.
            let mut enc = cipher::Encryptor::new("aes-128-cfb", b"test-password").unwrap();
            let mut out = plain[..used].to_vec();
            out.extend_from_slice(b"pong-udp");
            let wire = enc.encrypt_udp(&out).unwrap();
            sock.send_to(&wire, peer).unwrap();
        });
        let mut sv = srv("127.0.0.1", port);
        sv.proto = "origin".into();
        let b = new(&sv).unwrap();
        let mut dg = b.dial_udp("127.0.0.1", 8080, 1, false).unwrap();
        dg.send(b"ping-udp").unwrap();
        let mut buf = [0u8; 256];
        // `DLWUdpRelaySocket` is non-blocking — a reply that has not landed
        // yet is a WouldBlock, not an error.
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        let n = loop {
            match dg.recv(&mut buf) {
                Ok(n) => break n,
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(std::time::Instant::now() < deadline, "no reply");
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                Err(e) => panic!("recv: {e}"),
            }
        };
        assert_eq!(&buf[..n], b"pong-udp");
        h.join().unwrap();
    }

    /// `uot=1` — `socketWithServer:`'s `Shadowsocks*` arm puts SSR on
    /// `DLWTcpRelaySocket`: the stream's handshake targets
    /// `sp.udp-over-tcp.arpa`, then v1 frames carry each datagram.
    #[test]
    fn uot_udp_rides_the_ssr_stream() {
        let lst = TcpListener::bind(("127.0.0.1", 0)).unwrap();
        let port = lst.local_addr().unwrap().port();
        let h = thread::spawn(move || {
            let (mut peer, _) = lst.accept().unwrap();
            let mut dec = cipher::Decryptor::new("aes-128-cfb", b"test-password").unwrap();
            // Collect decrypted plaintext until handshake head + one full
            // v1 frame arrive: `addr(sp.udp-over-tcp.arpa)` then
            // `[tag|addr|port][len:2BE][payload]`.
            let mut plain = Vec::new();
            let mut wire = [0u8; 2048];
            let want_head = {
                let mut a = vec![3u8, 20];
                a.extend_from_slice(b"sp.udp-over-tcp.arpa");
                a.extend_from_slice(&0u16.to_be_bytes());
                a
            };
            while plain.len() < want_head.len() + 9 {
                let n = peer.read(&mut wire).unwrap();
                plain.extend_from_slice(&dec.decrypt(&wire[..n]).unwrap());
            }
            assert_eq!(&plain[..want_head.len()], &want_head[..], "uot head target");
            let rest = &plain[want_head.len()..];
            // v1 datagram: `[0][1.2.3.4][0,53]` then `len ‖ payload`.
            assert_eq!(&rest[..7], &[0, 1, 2, 3, 4, 0, 53]);
            let dl = u16::from_be_bytes([rest[7], rest[8]]) as usize;
            assert_eq!(&rest[9..9 + dl], b"ping-uot");
            // Reply: `tagged-source ‖ len:2BE ‖ payload` through the cipher.
            let mut frame = vec![0u8, 1, 2, 3, 4, 0, 53];
            frame.extend_from_slice(&(4u16).to_be_bytes());
            frame.extend_from_slice(b"pong");
            let mut enc = cipher::Encryptor::new("aes-128-cfb", b"test-password").unwrap();
            peer.write_all(&enc.encrypt(&frame).unwrap()).unwrap();
        });
        let mut sv = srv("127.0.0.1", port);
        sv.uot = 1;
        let b = new(&sv).unwrap();
        let mut dg = b.dial_udp("1.2.3.4", 53, 1, false).unwrap();
        dg.send(b"ping-uot").unwrap();
        let mut buf = [0u8; 256];
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        let n = loop {
            match dg.recv(&mut buf) {
                Ok(n) => break n,
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(std::time::Instant::now() < deadline, "no reply");
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                Err(e) => panic!("recv: {e}"),
            }
        };
        assert_eq!(&buf[..n], b"pong");
        h.join().unwrap();
    }

    /// The live leg: `SHADOWCORE_SSR_INTEROP` names the python ssr peer,
    /// `SHADOWCORE_SSR_TARGET` the origin it should reach, and
    /// `SHADOWCORE_SSR_{METHOD,PROTO,OBFS,PASSWORD,PROTOPARAM,OBFSPARAM}`
    /// the matrix cell. The peer relays to the origin; the marker proves
    /// the whole proto→cipher→obfs stack round-tripped a foreign decoder.
    #[test]
    #[ignore = "needs an ssr peer: run scripts/interop.sh"]
    fn ssr_tcp_reaches_the_origin_through_a_peer() {
        let addr = std::env::var("SHADOWCORE_SSR_INTEROP")
            .expect("set SHADOWCORE_SSR_INTEROP=host:port (scripts/interop.sh does)");
        let target =
            std::env::var("SHADOWCORE_SSR_TARGET").expect("set the origin address it should reach");
        let (host, port) = addr.split_once(':').expect("host:port");

        let mut s = srv(host, port.parse().expect("port"));
        s.password = std::env::var("SHADOWCORE_SSR_PASSWORD")
            .unwrap_or_else(|_| "shadowcore-interop".into());
        s.method = std::env::var("SHADOWCORE_SSR_METHOD").unwrap_or_else(|_| "aes-128-cfb".into());
        s.proto = std::env::var("SHADOWCORE_SSR_PROTO").unwrap_or_else(|_| "origin".into());
        s.obfs = std::env::var("SHADOWCORE_SSR_OBFS").unwrap_or_else(|_| "plain".into());
        s.proto_param = std::env::var("SHADOWCORE_SSR_PROTOPARAM").unwrap_or_default();
        s.obfs_param = std::env::var("SHADOWCORE_SSR_OBFSPARAM").unwrap_or_default();

        let backend = new(&s).expect("backend");
        let mut conn = backend.dial(&target).expect("dial");
        conn.write_all(b"GET / HTTP/1.1\r\nHost: origin.test\r\nConnection: close\r\n\r\n")
            .expect("write");
        conn.flush().expect("flush");

        conn.set_nonblocking(true).expect("nonblocking");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(15 as u64);
        let mut got = Vec::with_capacity(64);
        let mut buf = [0u8; 2048];
        loop {
            match conn.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    got.extend_from_slice(&buf[..n]);
                    if got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK") {
                        break;
                    }
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "ssr: peer stalled; the origin marker never arrived"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                Err(e) => panic!("ssr: read through the peer: {e}"),
            }
        }
        assert!(
            got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK"),
            "missing marker in {got:?}"
        );
        s.password.clear();
    }

    /// Throughput probe: 8 MiB ramp through the full proto→cipher→obfs
    /// pipeline against the independent python peer, byte-verified.
    #[test]
    #[ignore = "needs an ssr peer: run scripts/interop.sh"]
    fn ssr_tcp_perf_through_a_peer() {
        let addr = std::env::var("SHADOWCORE_SSR_INTEROP")
            .expect("set SHADOWCORE_SSR_INTEROP=host:port (scripts/interop.sh does)");
        let target =
            std::env::var("SHADOWCORE_SSR_TARGET").expect("set the origin address it should reach");
        let (host, port) = addr.split_once(':').expect("host:port");

        let mut s = srv(host, port.parse().expect("port"));
        s.password = std::env::var("SHADOWCORE_SSR_PASSWORD")
            .unwrap_or_else(|_| "shadowcore-interop".into());
        s.method = std::env::var("SHADOWCORE_SSR_METHOD").unwrap_or_else(|_| "aes-128-cfb".into());
        s.proto = std::env::var("SHADOWCORE_SSR_PROTO").unwrap_or_else(|_| "origin".into());
        s.obfs = std::env::var("SHADOWCORE_SSR_OBFS").unwrap_or_else(|_| "plain".into());
        s.proto_param = std::env::var("SHADOWCORE_SSR_PROTOPARAM").unwrap_or_default();
        s.obfs_param = std::env::var("SHADOWCORE_SSR_OBFSPARAM").unwrap_or_default();

        let backend = new(&s).expect("backend");
        let t0 = std::time::Instant::now();
        let mut conn = backend.dial(&target).expect("dial");
        let dial_ms = t0.elapsed().as_secs_f64() * 1000.0;
        conn.write_all(
            b"GET /big?n=8388608 HTTP/1.1\r\nHost: ssr.test\r\nConnection: close\r\n\r\n",
        )
        .expect("write");
        conn.flush().expect("flush");

        conn.set_nonblocking(true).expect("nonblocking");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(120 as u64);
        let mut got = Vec::with_capacity(8 << 20);
        let mut ttfb = None;
        let mut buf = [0u8; 65536];
        loop {
            match conn.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    if ttfb.is_none() {
                        ttfb = Some(t0.elapsed());
                    }
                    got.extend_from_slice(&buf[..n]);
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "ssr perf: peer stalled; the ramp never finished"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(2));
                }
                Err(e) => panic!("ssr perf read: {e}"),
            }
        }
        let secs = t0.elapsed().as_secs_f64();
        let body_at = got
            .windows(4)
            .position(|w| w == b"\r\n\r\n")
            .map(|i| i + 4)
            .unwrap_or(0);
        let body = &got[body_at..];
        let ok = body.iter().enumerate().all(|(i, b)| *b == (i % 251) as u8);
        eprintln!(
            "ssr perf [{}/{}]: {} bytes body in {:.2}s = {:.2} MB/s, dial={:.1}ms, ttfb={:?}, ramp_ok={}",
            s.proto,
            s.obfs,
            body.len(),
            secs,
            body.len() as f64 / secs / 1e6,
            dial_ms,
            ttfb,
            ok
        );
        assert_eq!(body.len(), 8 << 20, "short body: {} bytes", body.len());
        assert!(ok, "ramp content mismatch");
        s.password.clear();
    }

    /// The live datagram leg: `SHADOWCORE_INTEROP_UDP_TARGET` names the UDP
    /// echo; the peer's udprelay proves `udp_pre_encrypt → cipher →
    /// udp_post_decrypt` both directions (native SSR UDP — no obfs).
    #[test]
    #[ignore = "needs an ssr peer: run scripts/interop.sh"]
    fn ssr_udp_carries_a_datagram_both_ways_through_a_peer() {
        let addr = std::env::var("SHADOWCORE_SSR_INTEROP")
            .expect("set SHADOWCORE_SSR_INTEROP=host:port (scripts/interop.sh does)");
        let target =
            std::env::var("SHADOWCORE_INTEROP_UDP_TARGET").expect("set the udp echo address");
        let (host, port) = addr.split_once(':').expect("host:port");
        let (thost, tport) = target.split_once(':').expect("host:port");

        let mut s = srv(host, port.parse().expect("port"));
        s.password = std::env::var("SHADOWCORE_SSR_PASSWORD")
            .unwrap_or_else(|_| "shadowcore-interop".into());
        s.method = std::env::var("SHADOWCORE_SSR_METHOD").unwrap_or_else(|_| "aes-128-cfb".into());
        s.proto = std::env::var("SHADOWCORE_SSR_PROTO").unwrap_or_else(|_| "origin".into());
        s.obfs = std::env::var("SHADOWCORE_SSR_OBFS").unwrap_or_else(|_| "plain".into());
        s.proto_param = std::env::var("SHADOWCORE_SSR_PROTOPARAM").unwrap_or_default();

        let backend = new(&s).expect("backend");
        assert!(backend.udp_capable(), "the backend advertises UDP");
        let mut chan = backend
            .dial_udp(thost, tport.parse().expect("port"), 1, false)
            .expect("dial_udp");

        const MSG: &[u8] = b"SHADOWCORE-SSR-UDP";
        chan.send(MSG).expect("send the datagram");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(15 as u64);
        let mut buf = [0u8; 2048];
        loop {
            match chan.recv(&mut buf) {
                Ok(n) => {
                    assert_eq!(&buf[..n], MSG, "the echo returns the same datagram");
                    break;
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "ssr udp: peer stalled; the echo never arrived within the deadline"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                Err(e) => panic!("ssr udp: read through the peer: {e}"),
            }
        }
        s.password.clear();
    }
}
