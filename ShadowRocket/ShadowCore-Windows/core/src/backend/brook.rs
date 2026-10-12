//! Brook backend — `DLWBrookBackend` cloned from the PacketTunnel binary.
//!
//! Wire contract (from `backendHandshake`, `sub_10010FBF0`, `sub_100110228`,
//! `sub_100110978`):
//!
//! - The crypto layer is the shared `wa_shadowsocks3_crypto_s` chunk machine
//!   in its mode-8 configuration: a 12-byte salt leads the stream, the
//!   subkey is `HKDF-SHA256(ikm=password, salt=salt, info="brook")` truncated
//!   to the AES-256-GCM key length, and every record is
//!   `seal(len:2BE) || seal(payload)` with a little-endian counter nonce.
//! - Plaintext chunks cap at 2014 bytes (`settings[104] == 8` branch).
//! - The first record is the request head:
//!   `[time:4BE][atyp][addr][port:2BE]` — the timestamp is `t + (t & 1)`
//!   (forced even) for TCP and `t | 1` (forced odd) for the datagram
//!   association, which is how the peer tells the two apart.
//! - `backendReadData` returns record payloads directly; a decryption
//!   failure is a stream error, not a resync attempt.
//! - `backendWriteFinal` writes an empty payload, which seals into the
//!   zero-length record the record layer reads as EOF — the same marker
//!   `SsStream::shutdown_write` emits.
//!
//! `obfs` (`ws`/`websocket`/`wss`) runs through the shared
//! `DLWBackend httpRequstWrap` layer — a separate package — so a configured
//! obfs is refused here rather than silently sent plain.

use super::ss::{Params, RecordStream, SsStream, Subkey};
use super::{obfs, Backend, Datagrams, Server};
use crate::io_util::Stream;
use crate::socks::{encode_addr, encode_addr_parts};
use crate::tls;
use std::io::{self, Read, Write};
use std::sync::Arc;
use std::time::{SystemTime, UNIX_EPOCH};

/// Plaintext one Brook record carries — `settings[104] == 8` in the author's
/// sealer picks 2014 instead of Shadowsocks' `0x3FFF`.
const CHUNK: usize = 2014;

/// Salt bytes leading each direction — Brook's mode-8 salt length.
const SALT_LEN: usize = 12;

/// AES-256-GCM is Brook's only cipher (`sub_1001A4B20` hardcodes it).
const KEY_LEN: usize = 32;
const METHOD: &str = "aes-256-gcm";

/// Seconds since the epoch, the handshake timestamp's source.
fn now() -> u32 {
    SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .map(|d| d.as_secs() as u32)
        .unwrap_or(0)
}

/// The request head the first record carries. `datagram` selects the
/// timestamp's parity: even marks a TCP stream, odd a datagram association —
/// the author's `CSEL W8, W9, W8, NE` on `isDatagram`.
fn head(stamp: u32, addr: &[u8], datagram: bool) -> Vec<u8> {
    let stamp = if datagram {
        stamp | 1
    } else {
        stamp.wrapping_add(stamp & 1)
    };
    let mut out = Vec::with_capacity(4 + addr.len());
    out.extend_from_slice(&stamp.to_be_bytes());
    out.extend_from_slice(addr);
    out
}

struct Brook {
    srv: Server,
    /// The `DLWHTTP2Session` group — `obfs=h2|grpc` (configured or
    /// `canSwitchToHTTP2`-promoted) members ride a pooled member stream.
    h2_pool: super::H2Pool,
}

/// Registry entry: build from a node description.
pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    // `canSwitchToHTTP2` — the generic socket hook promotes an
    // `h2`-flagged, backend-TLS-armed, non-ws node to `obfs=h2`; the
    // record layer then rides a pooled `DLWHTTP2Session` member stream.
    let promoted = srv.promote_http2();
    let srv = promoted.as_ref().unwrap_or(srv);
    if srv.host.is_empty() || srv.port == 0 {
        return Err("Brook needs a host and a port".into());
    }
    if srv.password.is_empty() {
        return Err("Brook needs a password".into());
    }
    // `ws`/`websocket` set flags 4 (HTTP-request obfs) and `wss` additionally
    // sets flag 2 (backend TLS) in `backendConnectWithHost` — the shared
    // `httpRequstWrap`/`httpResponseParse` layer. `h2`/`grpc` set no flag —
    // `supportsHTTP2` routes the socket to `DLWHTTP2Session` upstream of
    // this table. Other obfs names never set the flags in the original,
    // which then runs a plain stream; we refuse rather than silently
    // downgrade a configured obfs.
    match srv.obfs.as_str() {
        "" | "ws" | "websocket" | "wss" | "h2" | "grpc" => {}
        other => {
            return Err(format!(
                "Brook obfs {other:?} is not a recognised obfs mode \
                 (ws/websocket/wss/h2/grpc)"
            ));
        }
    }
    Ok(Box::new(Brook {
        srv: srv.clone(),
        h2_pool: super::H2Pool::new(srv),
    }))
}

impl Brook {
    fn params(&self) -> Params {
        Params {
            // Brook keys the HKDF with the raw password bytes —
            // `settings[32..]` fed as ikm, no EVP_BytesToKey.
            master: self.srv.password.clone().into_bytes(),
            method: METHOD.into(),
            key_len: KEY_LEN,
            salt_len: SALT_LEN,
            cap: CHUNK,
            // Brook's decryptor (`sub_100110978`) bounds buffers by the
            // declared length, not the write cap: any authenticated u16
            // record is accepted.
            read_cap: u16::MAX as usize,
            subkey: Subkey::Brook,
            s2022: None,
            len_width: 2,
            prefix: None,
        }
    }

    /// `backendHandshake`'s obfs prologue on a still-bare transport: write
    /// the HTTP upgrade request (`httpRequstWrap(0)` — the request goes
    /// straight to the socket), then parse the response until it completes.
    /// Returns the bytes that arrived past the response headers — they
    /// already belong to the encrypted stream.
    fn obfs_handshake(
        io: &mut (impl Read + Write + ?Sized),
        srv: &Server,
        tls: bool,
    ) -> io::Result<Vec<u8>> {
        io.write_all(&obfs::request_wrap(srv, tls, false, None))?;
        io.flush()?;
        let mut buf = Vec::with_capacity(1024);
        let mut tmp = [0u8; 8192];
        loop {
            match obfs::response_parse(&buf, false) {
                obfs::Response::Done { consumed } => {
                    buf.drain(..consumed);
                    return Ok(buf);
                }
                obfs::Response::Reject => {
                    return Err(invalid("brook obfs: http response rejected".into()));
                }
                obfs::Response::Need => {}
            }
            // llhttp accepts arbitrarily long header sets; a sane bound keeps
            // a hostile peer from growing this buffer without end.
            if buf.len() >= 65536 {
                return Err(invalid("brook obfs: response headers too long".into()));
            }
            match io.read(&mut tmp) {
                Ok(0) => {
                    return Err(invalid(
                        "brook obfs: connection closed inside the http handshake".into(),
                    ));
                }
                Ok(n) => buf.extend_from_slice(&tmp[..n]),
                Err(e) => return Err(e),
            }
        }
    }

    /// The record-layer stream for one transport choice: TCP for plain and
    /// `ws`, pinned TLS for `wss` (`flags&2` → `backendTlsSettings`).
    fn carrier(&self) -> io::Result<Carrier> {
        // `plugin=shadow-tls` — the mimic handshake wraps the node socket
        // under Brook's own stage (`supportsPluginForward`), so the record
        // layer lands on `Carrier::Tls` whatever the obfs arm.
        let stls = self.srv.shadow_tls_cfg();
        // `supportsHTTP2` — the socket IS the pooled `DLWHTTP2Session`:
        // the session owns the TCP+TLS connect (`backendTlsSettings`
        // runs inside it) and the record layer rides a member stream.
        // No `httpRequstWrap` — the h2 socket carries no obfs flag. The
        // predicate (not the obfs string) also covers `plugin
        // mode=http2|grpc`, where `obfs` stays empty.
        if self.srv.supports_http2() {
            let sess = self.h2_pool.conn(&self.srv)?;
            return Ok(Carrier::Tls(RecordStream::over(
                Box::new(sess.open()?),
                self.params(),
            )?));
        }
        match self.srv.obfs.as_str() {
            "" => {
                if let Some(cfg) = stls {
                    let tcp = crate::chain_proxy::connect_server(&self.srv)?;
                    let io = crate::shadowtls::connect(tcp, &cfg)?;
                    return Ok(Carrier::Tls(RecordStream::over(
                        Box::new(io),
                        self.params(),
                    )?));
                }
                Ok(Carrier::Plain(SsStream::open_with(
                    &self.srv,
                    self.params(),
                )?))
            }
            "ws" | "websocket" => {
                let tcp = crate::chain_proxy::connect_server(&self.srv)?;
                if let Some(cfg) = stls {
                    let mut io = crate::shadowtls::connect(tcp, &cfg)?;
                    let tail = Brook::obfs_handshake(&mut io, &self.srv, false)?;
                    let mut stream = RecordStream::over(Box::new(io), self.params())?;
                    if !tail.is_empty() {
                        stream.seed_read(&tail);
                    }
                    return Ok(Carrier::Tls(stream));
                }
                let mut tcp = tcp;
                let tail = Brook::obfs_handshake(&mut tcp, &self.srv, false)?;
                let mut stream = SsStream::with_tcp(tcp, self.params())?;
                if !tail.is_empty() {
                    stream.seed_read(&tail);
                }
                Ok(Carrier::Plain(stream))
            }
            // `wss`: flags 2|4 — backend TLS under the same request wrap.
            _ => {
                let tcp = crate::chain_proxy::connect_server(&self.srv)?;
                let sni = if self.srv.sni.is_empty() {
                    self.srv.host.clone()
                } else {
                    self.srv.sni.clone()
                };
                let roots = Arc::new(tls::public_roots());
                let mut t = tls::connect_over_resolved(
                    self.srv.shadow_tls_over(tcp)?,
                    &sni,
                    &self.srv.host,
                    roots,
                    &self.srv.alpns(),
                    self.srv.allow_insecure,
                    &self.srv.fragment_cfg(),
                    self.srv.pin_sha256(),
                    self.srv.client_auth(),
                )?;
                let tail = Brook::obfs_handshake(&mut t, &self.srv, true)?;
                let mut stream = RecordStream::over(Box::new(t), self.params())?;
                if !tail.is_empty() {
                    stream.seed_read(&tail);
                }
                Ok(Carrier::Tls(stream))
            }
        }
    }

    /// The chained carrier — the forward hop's pipe is `Stream`-typed, so
    /// every arm lands on `RecordStream`. A `wss` exit arrives with TLS
    /// already spoken by the wrap; only its request wrap and the record
    /// layer remain. A promoted/`h2` exit re-parents the pipe into a
    /// pooled `DLWHTTP2Session` member — no request wrap, the obfs layer
    /// never runs.
    fn carrier_over(&self, over: Box<dyn Stream>) -> io::Result<RecordStream> {
        let mut io = over;
        // `supportsHTTP2` — `-[DLWChainSocket switchToHTTP2]` re-parents
        // the forward pipe into a fresh `DLWHTTP2Session`; predicate, not
        // obfs string, so `plugin mode=http2|grpc` legs attach too.
        if self.srv.supports_http2() {
            let sess = self.h2_pool.attach(io, &self.srv)?;
            return RecordStream::over(Box::new(sess.open()?), self.params());
        }
        let tail = match self.srv.obfs.as_str() {
            "" => Vec::new(),
            "ws" | "websocket" => Brook::obfs_handshake(&mut *io, &self.srv, false)?,
            _ => Brook::obfs_handshake(&mut *io, &self.srv, true)?,
        };
        let mut stream = RecordStream::over(io, self.params())?;
        if !tail.is_empty() {
            stream.seed_read(&tail);
        }
        Ok(stream)
    }

    /// The datagram association carrier — odd-timestamp head, then each
    /// record is one datagram (`DLWTcpRelaySocket`'s Brook arm).
    fn udp_carrier(&self, mut carrier: Carrier, head: &[u8]) -> io::Result<Box<dyn Datagrams>> {
        match &mut carrier {
            Carrier::Plain(s) => {
                s.write_all(head)?;
                s.flush()?;
                s.set_nonblocking(true)?;
            }
            Carrier::Tls(s) => {
                s.write_all(head)?;
                s.flush()?;
                s.set_nonblocking(true)?;
            }
        }
        Ok(Box::new(BrookUdp { carrier }))
    }

    /// The chained carrier — same arm on the forward hop's pipe.
    fn udp_carrier_over(
        &self,
        transport: Box<dyn Stream>,
        head: &[u8],
    ) -> io::Result<Box<dyn Datagrams>> {
        let mut s = self.carrier_over(transport)?;
        s.write_all(head)?;
        s.flush()?;
        s.set_nonblocking(true)?;
        Ok(Box::new(BrookUdp {
            carrier: Carrier::Tls(s),
        }))
    }
}

impl Backend for Brook {
    fn name(&self) -> &str {
        "Brook"
    }

    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        let head = head(now(), &encode_addr(target).map_err(invalid)?, false);
        let mut carrier = self.carrier()?;
        // The request head is the first record's plaintext; the salt leads it
        // on the wire because the sealer emits its salt before the first
        // record.
        match &mut carrier {
            Carrier::Plain(s) => {
                s.write_all(&head)?;
                s.flush()?;
            }
            Carrier::Tls(s) => {
                s.write_all(&head)?;
                s.flush()?;
            }
        }
        Ok(carrier.into_stream())
    }

    /// The chain leg — the record-layer head rides the forward hop's pipe.
    fn dial_over(&self, transport: Box<dyn Stream>, target: &str) -> io::Result<Box<dyn Stream>> {
        let head = head(now(), &encode_addr(target).map_err(invalid)?, false);
        let mut s = self.carrier_over(transport)?;
        s.write_all(&head)?;
        s.flush()?;
        Ok(Box::new(s))
    }

    fn udp_capable(&self) -> bool {
        true
    }

    fn udp_over_transport(&self) -> bool {
        true
    }

    fn dial_udp_over(
        &self,
        transport: Box<dyn Stream>,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic_matched: bool,
        _hop: Option<&dyn Backend>,
    ) -> io::Result<Box<dyn Datagrams>> {
        let head = head(
            now(),
            &encode_addr_parts(host, port).map_err(invalid)?,
            true,
        );
        self.udp_carrier_over(transport, &head)
    }

    fn dial_udp(
        &self,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic_matched: bool,
    ) -> io::Result<Box<dyn Datagrams>> {
        // `socketWithServer:` — `obfs` starting with `ws` takes
        // `DLWTcpRelaySocket` (the association rides the chunked stream);
        // any other obfs takes `DLWUdpRelaySocket` + the Brook-arm
        // `DLWSSRelay` — native UDP datagrams.
        if !self.srv.obfs.starts_with("ws") {
            let layer = udp_layer(&self.srv)
                .ok_or_else(|| invalid("brook udp relay init failed".into()))?;
            return Ok(Box::new(super::RelayUdp::new(
                vec![layer],
                (host.to_string(), port),
                Vec::new(),
                &self.srv,
            )?));
        }
        let head = head(
            now(),
            &encode_addr_parts(host, port).map_err(invalid)?,
            true,
        );
        let carrier = self.carrier()?;
        self.udp_carrier(carrier, &head)
    }
}

fn invalid(e: String) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, e)
}

/// `+[DLWRelay relayWithServer:]`'s Brook arm — the binary maps Brook to
/// `DLWSSRelay`, whose `server.settings` selection (`sub_1001A4B20`:
/// `+104==8`, `+100==2`) lands the per-datagram cipher on the EVP path:
/// `salt‖AES-256-GCM(key=HKDF-SHA256(ikm=password, salt=salt,
/// info="brook")[..32], nonce=salt, stamp‖addr‖payload)‖tag`. The sealed
/// plaintext is `DLWSSRelay encryptData:`'s `var7==8` arm — a 4-byte
/// little-endian odd-forced `time(0)` stamp (the same parity mark as the
/// stream head) ahead of the address. Self-contained per packet — the
/// `sub_10010FBF0` `v6==8` derivation and the `sub_10017B63C` seal, minus
/// the chunked stream's length records.
pub(crate) struct BrookUdpLayer {
    password: Vec<u8>,
}

/// `relayWithServer:` — one `BrookUdpLayer` per hop, Brook's own cipher.
/// `ws*` obfs has no native relay (`supportsOverUdp`); the dispatch demotes
/// it to `dial_udp_over` before reaching here — mirrored for defense.
pub(crate) fn udp_layer(srv: &Server) -> Option<Box<dyn super::UdpRelay>> {
    if srv.obfs.starts_with("ws") {
        return None;
    }
    Some(Box::new(BrookUdpLayer {
        password: srv.password.clone().into_bytes(),
    }))
}

impl super::UdpRelay for BrookUdpLayer {
    fn encrypt(&mut self, data: &[u8], host: &str, port: u16) -> io::Result<Vec<u8>> {
        let mut salt = [0u8; SALT_LEN];
        crate::ssr::rand_bytes(&mut salt);
        let key = crate::cipher::ss::subkey_sha256(&self.password, &salt, b"brook", KEY_LEN)
            .map_err(invalid)?;
        let (_, _, ctor) = crate::cipher::row_by_name(METHOD)
            .ok_or_else(|| invalid(format!("unknown cipher {METHOD}")))?;
        let aead = ctor(&key).map_err(invalid)?;
        // `encryptData:` `var7==8` — `[time:4LE |1][atyp|addr|port][payload]`.
        let mut pt = encode_addr_parts(host, port).map_err(invalid)?;
        pt.extend_from_slice(data);
        pt.splice(..0, (now() | 1).to_le_bytes());
        let ct = aead.seal(&salt, &pt).map_err(invalid)?;
        let mut out = Vec::with_capacity(SALT_LEN + ct.len());
        out.extend_from_slice(&salt);
        out.extend_from_slice(&ct);
        Ok(out)
    }

    fn decrypt(&mut self, data: &[u8]) -> Option<Vec<u8>> {
        if data.len() <= SALT_LEN {
            return None;
        }
        let (salt, ct) = data.split_at(SALT_LEN);
        let key = crate::cipher::ss::subkey_sha256(&self.password, salt, b"brook", KEY_LEN).ok()?;
        let (_, _, ctor) = crate::cipher::row_by_name(METHOD)?;
        let aead = ctor(&key).ok()?;
        let plain = aead.open(salt, ct).ok()??;
        // Replies carry no stamp — `decryptData:` hands the whole
        // plaintext to `readAddressWithBuffer:`, which reads the address
        // at offset 0 (upstream `PacketClient` does the same).
        let (_, _, _, used) = crate::socks::decode_addr(&plain)?;
        Some(plain[used..].to_vec())
    }
}

/// The record-layer stream, whatever its carrier — `SsStream` over bare TCP
/// or `RecordStream` over TLS. The two types share `Params`, the sealer, and
/// every method the backend touches.
enum Carrier {
    Plain(SsStream),
    Tls(RecordStream),
}

impl Carrier {
    fn into_stream(self) -> Box<dyn Stream> {
        match self {
            Carrier::Plain(s) => Box::new(s),
            Carrier::Tls(s) => Box::new(s),
        }
    }
}

/// One destination's Brook datagram channel over the associated stream:
/// `send` seals one datagram into records atomically, `recv` reads exactly
/// one record back.
struct BrookUdp {
    carrier: Carrier,
}

impl Datagrams for BrookUdp {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        match &mut self.carrier {
            Carrier::Plain(s) => s.send_datagram(data),
            Carrier::Tls(s) => s.send_datagram(data),
        }
    }

    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        match &mut self.carrier {
            Carrier::Plain(s) => s.next_record(buf),
            Carrier::Tls(s) => s.next_record(buf),
        }
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        match &self.carrier {
            Carrier::Plain(s) => s.poll_socket(),
            Carrier::Tls(s) => s.poll_socket(),
        }
    }

    fn wants_write(&self) -> bool {
        match &self.carrier {
            Carrier::Plain(s) => s.wants_write(),
            Carrier::Tls(s) => s.wants_write(),
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::Read;
    use std::net::TcpListener;
    use std::thread;

    fn node(host: &str, port: u16) -> Server {
        Server {
            kind: "Brook".into(),
            host: host.into(),
            port,
            password: "shadowcore-brook-psk".into(),
            ..Default::default()
        }
    }

    /// The head's timestamp carries the stream/datagram marker in its low
    /// bit: `t + (t&1)` is always even for TCP, `t | 1` always odd for UDP —
    /// `backendHandshake`'s `CSEL` between `time|1` and `time+(time&1)`.
    #[test]
    fn head_stamp_parity_marks_tcp_even_and_udp_odd() {
        for t in [0u32, 1, 2, 3, 0xFFFF_FFFE, 0xFFFF_FFFF] {
            let tcp = head(t, &[0x01], false);
            let udp = head(t, &[0x01], true);
            assert_eq!(tcp[..4], (t.wrapping_add(t & 1)).to_be_bytes());
            assert_eq!(udp[..4], (t | 1).to_be_bytes());
            assert_eq!(u32::from_be_bytes(tcp[..4].try_into().unwrap()) & 1, 0);
            assert_eq!(u32::from_be_bytes(udp[..4].try_into().unwrap()) & 1, 1);
            // The address block rides after the 4-byte stamp.
            assert_eq!(&tcp[4..], &[0x01]);
        }
    }

    /// `DLWSSRelay encryptData:`'s `var7==8` arm — the sealed plaintext leads
    /// with a 4-byte little-endian odd-forced `time(0)` ahead of the
    /// standard SOCKS address, and the opener skips it before
    /// `readAddressWithBuffer:`.
    #[test]
    fn udp_layer_stamps_odd_time_before_the_address() {
        let mut layer = udp_layer(&node("127.0.0.1", 1099)).unwrap();
        assert!(
            udp_layer(&{
                let mut ws = node("127.0.0.1", 1099);
                ws.obfs = "ws".into();
                ws
            })
            .is_none(),
            "ws obfs has no native relay"
        );
        let wire =
            crate::backend::UdpRelay::encrypt(layer.as_mut(), b"ping", "1.2.3.4", 53).unwrap();
        let (salt, ct) = wire.split_at(SALT_LEN);
        let key =
            crate::cipher::ss::subkey_sha256(b"shadowcore-brook-psk", salt, b"brook", KEY_LEN)
                .unwrap();
        let (_, _, ctor) = crate::cipher::row_by_name(METHOD).unwrap();
        let plain = ctor(&key).unwrap().open(salt, ct).unwrap().unwrap();
        let stamp = u32::from_le_bytes(plain[..4].try_into().unwrap());
        assert_eq!(stamp & 1, 1, "datagram stamp must be odd");
        assert!((now() | 1).abs_diff(stamp) <= 2, "stamp is now()|1");
        assert_eq!(
            &plain[4..11],
            &[1, 1, 2, 3, 4, 0, 53],
            "standard SOCKS v4 address"
        );
        assert_eq!(&plain[11..], b"ping");

        // The reply is `salt‖seal(addr‖payload)` with no stamp —
        // `decryptData:` reads the address at offset 0 (upstream
        // `PacketClient.Exchange` parses `RB[12:]` the same way), so a
        // stamped reply must not round-trip through `encrypt`'s shape.
        let mut reply_pt = encode_addr_parts("1.2.3.4", 53).unwrap();
        reply_pt.extend_from_slice(b"pong");
        let reply_ct = ctor(&key).unwrap().seal(salt, &reply_pt).unwrap();
        let mut reply = salt.to_vec();
        reply.extend_from_slice(&reply_ct);
        assert_eq!(
            crate::backend::UdpRelay::decrypt(layer.as_mut(), &reply).unwrap(),
            b"pong"
        );
        assert!(
            crate::backend::UdpRelay::decrypt(layer.as_mut(), &wire).is_none(),
            "a stamped plaintext must fail reply parsing"
        );
    }

    /// The registry accepts a well-formed node and refuses the obfs modes that
    /// belong to the shared HTTP-wrap layer rather than silently dropping them.
    #[test]
    fn the_registry_builds_it_and_refuses_obfs() {
        let b = new(&node("127.0.0.1", 1099)).expect("build");
        assert_eq!(b.name(), "Brook");
        assert!(b.udp_capable());

        assert!(new(&node("", 1099)).is_err());
        assert!(new(&node("127.0.0.1", 0)).is_err());
        let mut no_pass = node("127.0.0.1", 1099);
        no_pass.password = String::new();
        assert!(new(&no_pass).is_err());

        // The three real obfs modes build; `wss` verifies against public
        // roots — `cert` is client-auth material, not a trust gate.
        for obfs in ["ws", "websocket", "wss"] {
            let mut s = node("127.0.0.1", 1099);
            s.obfs = obfs.into();
            assert!(new(&s).is_ok(), "{obfs} must build");
        }

        // Anything else is not a Brook obfs name at all.
        let mut bad = node("127.0.0.1", 1099);
        bad.obfs = "httpupgrade".into();
        assert!(new(&bad)
            .err()
            .expect("unknown obfs refused")
            .contains("obfs"));
    }

    /// Brook's subkey is HKDF-SHA256 with info "brook" — a different recipe
    /// than Shadowsocks' SHA1 "ss-subkey", so the two must disagree on the
    /// same inputs.
    #[test]
    fn brook_subkey_is_sha256_hkdf_with_brook_label() {
        let salt = [7u8; SALT_LEN];
        let key =
            crate::cipher::ss::subkey_sha256(b"password", &salt, b"brook", 32).expect("subkey");
        assert_eq!(key.len(), 32);
        let ss_key = crate::cipher::ss::subkey(b"password", &salt, 32).expect("ss subkey");
        assert_ne!(key, ss_key);
        // Deterministic and salt-sensitive.
        let again =
            crate::cipher::ss::subkey_sha256(b"password", &salt, b"brook", 32).expect("subkey");
        assert_eq!(key, again);
        let other = crate::cipher::ss::subkey_sha256(b"password", &[8u8; SALT_LEN], b"brook", 32)
            .expect("subkey");
        assert_ne!(key, other);
    }

    /// Records split at Brook's 2014-byte cap rather than Shadowsocks'
    /// 0x3FFF — the cap the author's mode-8 branch hardcodes.
    #[test]
    fn written_records_chunk_at_2014() {
        let sealer = crate::cipher::ss::Sealer::with_cap(
            crate::cipher::Dispatch::by_name(METHOD, &[0x11; 32]).unwrap(),
            vec![0u8; SALT_LEN],
            CHUNK,
        );
        assert_eq!(sealer.cap(), CHUNK);
        // One record's wire shape: 2-byte length plus tag each side.
        assert_eq!(sealer.record_len(2014), 2 + 16 + 2014 + 16);
        // 2015 exceeds the cap.
        let mut sealer = sealer;
        assert!(sealer.seal_record(&vec![0u8; 2015]).is_err());
        assert!(sealer.seal_record(&vec![0u8; 2014]).is_ok());
    }

    /// A live loopback round-trip: salt12 leads the wire, the head is the
    /// first record, and replies decrypt through the peer-salt subkey.
    #[test]
    fn live_stream_round_trips_head_and_payload() {
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = listener.local_addr().unwrap().port();
        let password = b"loopback-brook-password".to_vec();
        let client_password = password.clone();

        let server = thread::spawn(move || {
            let (mut peer, _) = listener.accept().unwrap();
            // Read the 12-byte salt, derive the subkey, open one record.
            let mut salt = [0u8; SALT_LEN];
            std::io::Read::read_exact(&mut peer, &mut salt).unwrap();
            let key =
                crate::cipher::ss::subkey_sha256(&password, &salt, b"brook", KEY_LEN).unwrap();
            let mut opener = crate::cipher::ss::Opener::new(
                crate::cipher::Dispatch::by_name(METHOD, &key).unwrap(),
            );
            // Length record then payload record.
            let len_len = opener.length_record_len();
            let mut len_rec = vec![0u8; len_len];
            std::io::Read::read_exact(&mut peer, &mut len_rec).unwrap();
            let n = match opener.payload_len(&len_rec).unwrap() {
                crate::cipher::ss::Record::Payload(n) => n,
                _ => panic!("expected payload"),
            };
            let mut rec = vec![0u8; opener.payload_record_len(n)];
            std::io::Read::read_exact(&mut peer, &mut rec).unwrap();
            let plain = opener.payload(&rec).unwrap();
            // Head: 4B even stamp + atyp + addr + port.
            assert_eq!(plain[4], 1, "IPv4 atyp");
            assert_eq!(u32::from_be_bytes(plain[..4].try_into().unwrap()) & 1, 0);
            assert_eq!(&plain[5..9], &[127, 0, 0, 1]);
            assert_eq!(u16::from_be_bytes([plain[9], plain[10]]), 80);
            // Reply with a salt + one payload record of our own.
            let mut rsalt = [0u8; SALT_LEN];
            getrandom::fill(&mut rsalt).unwrap();
            let rkey =
                crate::cipher::ss::subkey_sha256(&password, &rsalt, b"brook", KEY_LEN).unwrap();
            let mut sealer = crate::cipher::ss::Sealer::with_cap(
                crate::cipher::Dispatch::by_name(METHOD, &rkey).unwrap(),
                rsalt.to_vec(),
                CHUNK,
            );
            let mut out = rsalt.to_vec();
            out.extend_from_slice(&sealer.seal_record(b"brook-reply").unwrap());
            peer.write_all(&out).unwrap();
        });

        let mut stream = SsStream::with_tcp(
            std::net::TcpStream::connect(("127.0.0.1", port)).unwrap(),
            Params {
                master: client_password,
                method: METHOD.into(),
                key_len: KEY_LEN,
                salt_len: SALT_LEN,
                cap: CHUNK,
                read_cap: u16::MAX as usize,
                subkey: Subkey::Brook,
                s2022: None,
                len_width: 2,
                prefix: None,
            },
        )
        .unwrap();
        stream
            .write_all(&head(now(), &encode_addr("127.0.0.1:80").unwrap(), false))
            .unwrap();
        stream.flush().unwrap();
        let mut buf = [0u8; 64];
        let n = std::io::Read::read(&mut stream, &mut buf).unwrap();
        assert_eq!(&buf[..n], b"brook-reply");
        server.join().unwrap();
    }

    /// A minimal `ws` server: capture the HTTP request through `\r\n\r\n`,
    /// then answer. The request bytes and the socket go to `verify`.
    fn ws_server(
        listener: TcpListener,
        response: Vec<u8>,
        verify: impl FnOnce(&[u8], &mut std::net::TcpStream) + Send + 'static,
    ) -> thread::JoinHandle<()> {
        thread::spawn(move || {
            let (mut peer, _) = listener.accept().unwrap();
            peer.set_read_timeout(Some(crate::testscale::dur_secs(2)))
                .unwrap();
            let mut req = Vec::new();
            let mut tmp = [0u8; 1024];
            while !req.windows(4).any(|w| w == b"\r\n\r\n") {
                let n = peer.read(&mut tmp).unwrap();
                assert!(n > 0, "peer closed before completing the request");
                req.extend_from_slice(&tmp[..n]);
                assert!(req.len() < 65536, "request grew without end");
            }
            // Whatever arrived past the header terminator is the first
            // encrypted bytes — the client does not pipeline, so this is
            // normally empty, but the split must be exact either way.
            let boundary = req.windows(4).position(|w| w == b"\r\n\r\n").unwrap() + 4;
            let head_extra = req.split_off(boundary);
            assert!(head_extra.is_empty(), "client must not pipeline");
            peer.write_all(&response).unwrap();
            verify(&req, &mut peer);
            // A client sends its encrypted Brook opener after the upgrade.
            // Dropping an unread Winsock receive queue resets the connection
            // and can discard our response. Finish the send side, then drain
            // until the test client closes, as a graceful peer would.
            let _ = peer.shutdown(std::net::Shutdown::Write);
            while let Ok(n) = peer.read(&mut tmp) {
                if n == 0 {
                    break;
                }
            }
        })
    }

    /// The `ws` mode: request wrap out, incremental response parse in, and —
    /// the subtle part — the encrypted record that rides in the SAME read as
    /// the response tail must reach the decryptor (`seed_read`).
    #[test]
    fn ws_handshake_seeds_the_response_tail() {
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = listener.local_addr().unwrap().port();
        let password = b"ws-brook-password".to_vec();

        // salt12 + one sealed record, appended straight to the 101 response
        // so the client's first read carries both.
        let mut rsalt = [0u8; SALT_LEN];
        getrandom::fill(&mut rsalt).unwrap();
        let rkey = crate::cipher::ss::subkey_sha256(&password, &rsalt, b"brook", KEY_LEN).unwrap();
        let mut sealer = crate::cipher::ss::Sealer::with_cap(
            crate::cipher::Dispatch::by_name(METHOD, &rkey).unwrap(),
            rsalt.to_vec(),
            CHUNK,
        );
        let mut response = b"HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n\r\n".to_vec();
        response.extend_from_slice(&rsalt);
        response.extend_from_slice(&sealer.seal_record(b"ws-reply").unwrap());

        let server = ws_server(listener, response, move |req, _peer| {
            let req = String::from_utf8_lossy(req);
            assert!(req.starts_with("GET / HTTP/1.1\r\n"), "{req}");
            // `skip-http-host-port` defaults true — no port on the Host line.
            assert!(req.contains("Host: 127.0.0.1\r\n"), "{req}");
            assert!(req.contains("Upgrade: websocket\r\n"), "{req}");
            assert!(req.contains("Connection: Upgrade\r\n"), "{req}");
            assert!(req.contains("Sec-WebSocket-Key: "), "{req}");
            assert!(req.contains("Sec-WebSocket-Version: 13\r\n"), "{req}");
            assert!(req.contains("User-Agent: curl/7."), "{req}");
        });

        let mut s = node("127.0.0.1", port);
        s.obfs = "ws".into();
        s.password = String::from_utf8(password).unwrap();
        let backend = new(&s).expect("backend");
        let mut stream = backend.dial("127.0.0.1:80").expect("ws dial");
        // The reply record rode the same TCP segment as the 101 response —
        // only seed_read keeps it.
        let mut buf = [0u8; 64];
        let n = stream.read(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"ws-reply");
        drop(stream);
        server.join().unwrap();
    }

    /// A fragmented 101 response must still complete the handshake — the
    /// parser waits (`Need`) until the terminator arrives.
    #[test]
    fn ws_handshake_survives_a_fragmented_response() {
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = listener.local_addr().unwrap().port();

        let server = ws_server(listener, Vec::new(), |req, peer| {
            assert!(req.starts_with(b"GET / HTTP/1.1\r\n"));
            for chunk in [
                &b"HTTP/1.1 101"[..],
                b" Switching Protocols\r\nUpgrade:",
                b" websocket\r\n\r\n",
            ] {
                peer.write_all(chunk).unwrap();
                thread::sleep(std::time::Duration::from_millis(15));
            }
            // salt + record after the response completes.
            let password = b"ws-brook-password".to_vec();
            let mut rsalt = [0xAB; SALT_LEN];
            let _ = getrandom::fill(&mut rsalt);
            let rkey =
                crate::cipher::ss::subkey_sha256(&password, &rsalt, b"brook", KEY_LEN).unwrap();
            let mut sealer = crate::cipher::ss::Sealer::with_cap(
                crate::cipher::Dispatch::by_name(METHOD, &rkey).unwrap(),
                rsalt.to_vec(),
                CHUNK,
            );
            let mut out = rsalt.to_vec();
            out.extend_from_slice(&sealer.seal_record(b"slow-reply").unwrap());
            peer.write_all(&out).unwrap();
        });

        let mut s = node("127.0.0.1", port);
        s.obfs = "ws".into();
        s.password = "ws-brook-password".into();
        let backend = new(&s).expect("backend");
        let mut stream = backend.dial("127.0.0.1:80").expect("ws dial");
        let mut buf = [0u8; 64];
        let n = stream.read(&mut buf).unwrap();
        assert_eq!(&buf[..n], b"slow-reply");
        drop(stream);
        server.join().unwrap();
    }

    /// Any status outside {101, 200} fails the dial — the llhttp callback's
    /// `on_status` branch for a non-VMess backend.
    #[test]
    fn ws_rejects_a_non_upgrade_status() {
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = listener.local_addr().unwrap().port();

        let server = ws_server(
            listener,
            b"HTTP/1.1 403 Forbidden\r\nContent-Length: 0\r\n\r\n".to_vec(),
            |_req, _peer| {},
        );

        let mut s = node("127.0.0.1", port);
        s.obfs = "ws".into();
        let backend = new(&s).expect("backend");
        let e = backend.dial("127.0.0.1:80").err().expect("403 must fail");
        assert!(e.to_string().contains("rejected"), "{e}");
        server.join().unwrap();
    }

    /// The request carries the configured path, peer host, and headers dict —
    /// `httpRequstWrap`'s server-driven fields.
    #[test]
    fn ws_request_carries_path_peer_and_headers() {
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = listener.local_addr().unwrap().port();

        let server = ws_server(
            listener,
            b"HTTP/1.1 200 OK\r\nContent-Length: 0\r\n\r\n".to_vec(),
            move |req, _peer| {
                let req = String::from_utf8_lossy(req);
                assert!(req.starts_with("GET /chat HTTP/1.1\r\n"), "{req}");
                // `skip-http-host-port` defaults true — no port on the Host line.
                assert!(req.contains("Host: cdn.test\r\n"), "{req}");
                assert!(req.contains("X-Mark: 9\r\n"), "{req}");
                assert!(req.contains("User-Agent: mine\r\n"), "{req}");
                assert!(!req.contains("curl/7"), "{req}");
            },
        );

        let mut s = node("127.0.0.1", port);
        s.obfs = "ws".into();
        s.path = "chat".into();
        s.peer = "cdn.test".into();
        s.obfs_param = r#"{"headers":{"X-Mark":"9","User-Agent":"mine"}}"#.into();
        let backend = new(&s).expect("backend");
        // 200 is also an accepted status; the dial succeeds and the stream
        // simply has no reply records (peer sends none).
        let _stream = backend.dial("127.0.0.1:80").expect("ws dial");
        drop(_stream);
        server.join().unwrap();
    }

    /// Interop legs against the Go peer (independent implementation).
    /// Spawned by `scripts/interop.sh`; ignored by default.
    fn env_addr(var: &str) -> (String, u16) {
        let v = std::env::var(var).unwrap_or_else(|_| panic!("{var} not set"));
        let (h, p) = v
            .rsplit_once(':')
            .unwrap_or_else(|| panic!("{var}: bad host:port"));
        (
            h.into(),
            p.parse().unwrap_or_else(|_| panic!("{var}: bad port")),
        )
    }

    fn tcp_round_trip(srv: Server, label: &str) {
        let (thost, tport) = env_addr("SHADOWCORE_ORIGIN");
        let backend = new(&srv).expect("backend");
        let mut s = backend.dial(&format!("{thost}:{tport}")).expect("dial");
        s.write_all(b"GET / HTTP/1.0\r\nHost: x\r\n\r\n")
            .expect("request");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        let mut got = Vec::new();
        let mut buf = [0u8; 4096];
        loop {
            match s.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    got.extend_from_slice(&buf[..n]);
                    if got
                        .windows(b"SHADOWCORE-ORIGIN-OK".len())
                        .any(|w| w == b"SHADOWCORE-ORIGIN-OK")
                    {
                        return;
                    }
                }
                Err(e) => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "brook {label}: stalled waiting for the origin: {e}"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
            }
        }
        panic!("brook {label}: origin never answered: {got:?}");
    }

    /// Brook TCP against the independent Go node: head + sealed records in,
    /// the origin's reply back through its own salt/subkey.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn brook_tcp_round_trips_through_the_go_node() {
        let (host, port) = env_addr("SHADOWCORE_BROOK");
        tcp_round_trip(
            Server {
                kind: "Brook".into(),
                host,
                port,
                password: "shadowcore-brook-psk".into(),
                ..Default::default()
            },
            "tcp",
        );
    }

    /// `obfs=ws`: the HTTP upgrade prefix in front of the identical record
    /// stream — the Go node answers 101 and carries on.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn brook_ws_tcp_round_trips_through_the_go_node() {
        let (host, port) = env_addr("SHADOWCORE_BROOK_WS");
        tcp_round_trip(
            Server {
                kind: "Brook".into(),
                host,
                port,
                password: "shadowcore-brook-psk".into(),
                obfs: "ws".into(),
                ..Default::default()
            },
            "ws",
        );
    }

    /// `obfs=wss`: the same exchange under pinned-certificate TLS — the Go
    /// node mints `brook.test` and writes its DER where the env points.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn brook_wss_tcp_round_trips_through_the_go_node() {
        let (host, port) = env_addr("SHADOWCORE_BROOK_WSS");
        tcp_round_trip(
            Server {
                kind: "Brook".into(),
                host,
                port,
                password: "shadowcore-brook-psk".into(),
                obfs: "wss".into(),
                sni: "brook.test".into(),
                hpkp: std::env::var("SHADOWCORE_BROOK_WSS_CERT")
                    .map(|p| crate::tls::pin_hex_of_file(&p).expect("pin"))
                    .unwrap_or_default(),
                ..Default::default()
            },
            "wss",
        );
    }

    /// Brook datagram association against the Go node: odd-stamp head, then
    /// records to the associated UDP echo and back.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn brook_udp_echoes_through_the_go_node() {
        let (host, port) = env_addr("SHADOWCORE_BROOK");
        let (eh, ep) = env_addr("SHADOWCORE_UDP_ECHO");
        let backend = new(&Server {
            kind: "Brook".into(),
            host,
            port,
            password: "shadowcore-brook-psk".into(),
            ..Default::default()
        })
        .expect("backend");
        let mut d = backend.dial_udp(&eh, ep, 0, false).expect("dial_udp");
        d.send(b"brook-udp-probe").expect("send");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        loop {
            let mut buf = [0u8; 256];
            match d.recv(&mut buf) {
                Ok(n) => {
                    assert_eq!(&buf[..n], b"brook-udp-probe");
                    return;
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "brook udp: stalled waiting for the echo"
                    );
                    std::thread::sleep(std::time::Duration::from_millis(5));
                }
                Err(e) => panic!("brook udp: {e}"),
            }
        }
    }
}
