//! U1: the Shadowsocks AEAD backend (§2.7's registry entry, §2.8's hot path).
//!
//! `dial` opens the node, derives the per-connection subkey from a fresh salt,
//! and writes the address header as the first record. From then on the stream
//! seals and opens records transparently, so the relay and the client see a
//! plain byte stream - the same shape as the author's `DLWSSBackend`, where
//! `backendWriteData:` encrypts and `backendReadData:state:` decrypts and hides
//! the framing from everything above.
//!
//! The stream works on a non-blocking socket, because the poll loop drives many
//! flows on one thread. That has two consequences the code makes explicit: a
//! record is only decoded once all of its bytes are in hand, so a short read
//! cannot desynchronise the frame, and ciphertext that does not fit the send
//! buffer is queued rather than lost or re-sealed.

use super::{Backend, Datagrams, Server};
use crate::cipher::{self, ss, Dispatch};
use crate::io_util::{Stream, TcpStreamBox};
use crate::socks::{encode_addr, encode_addr_parts};
use crate::tls;
use std::io::{self, Read, Write};
#[cfg(test)]
use std::net::Shutdown;
use std::net::TcpStream;
use std::sync::{Arc, Mutex};
use std::time::{SystemTime, UNIX_EPOCH};

/// Wire space for a common 64 KiB plaintext batch. AEAD framing adds length
/// records/tags, salt and (for SIP022) the first response header. A small
/// 512-byte margin includes those even with a zero-length first response.
/// A plain 64 KiB budget cuts the fourth large record and makes its small
/// remainder require another recv and buffer compaction.
const READ_CHUNK: usize = 64 * 1024 + 512;

#[cfg(test)]
thread_local! {
    static COMPACTED_BYTES: std::cell::Cell<usize> = const { std::cell::Cell::new(0) };
}

/// Which HKDF recipe derives the per-connection subkey — the label/hash
/// pairs `sub_10010FBF0` picks between on its settings mode byte.
#[derive(Clone, Copy)]
pub(crate) enum Subkey {
    /// HKDF-SHA1, info `ss-subkey` — Shadowsocks and everything that borrows
    /// its record layer.
    Ss,
    /// HKDF-SHA256, info `brook` — Brook's mode-8 branch.
    Brook,
    /// BLAKE3 `derive_key("shadowsocks 2022 session subkey")` — `+115`'s
    /// arm; the key is `Params.master` unless `Params.s2022` carries a
    /// user psk (`+116`).
    Ss2022,
    /// HKDF-SHA1, info `ps-subkey` — `sub_10017B458`'s `+114` hex-key
    /// arm: the ikm is a direction slot of the kx session block (`v6+104`
    /// write, `v6+72` read), not the password material.
    Ps { enc: [u8; 32], dec: [u8; 32] },
}

/// Key-derivation and framing knobs the two directions of one stream share.
/// Plain SS fills these with defaults; Brook widens the salt/subkey/cap
/// parameters without touching the machinery.
pub(crate) struct Params {
    /// Key input to the HKDF — EVP_BytesToKey(password) for SS, the raw
    /// password for Brook, the base64-decoded psk for 2022.
    pub master: Vec<u8>,
    pub method: String,
    /// Cipher key length — also the subkey length.
    pub key_len: usize,
    /// Wire salt length — the key length for SS, 12 bytes for Brook.
    pub salt_len: usize,
    /// Largest plaintext one written record carries — `MAX_CHUNK` for SS,
    /// 2014 for Brook.
    pub cap: usize,
    /// Largest declared payload the read side accepts — the chunk bound
    /// for SS (`sub_100110978` bounds by the writer's chunk size), any
    /// authenticated u16 length for Brook.
    pub read_cap: usize,
    pub subkey: Subkey,
    /// `sub_10017AC88`'s `+115` key state — `Some` for the three
    /// `2022-blake3-*` methods: user psk (`+116`) and EIH seed (`+117`).
    /// The lazy first write and the read-side response header hang off it.
    pub s2022: Option<Arc<cipher::ss2022::Keys>>,
    /// Length-field width — 2 for every method except `+114`, whose
    /// records carry `be32(len & 0x3FFF)` (`sub_100110228`/`sub_100110978`).
    pub len_width: usize,
    /// `+114`'s 32-byte first-send prefix — the `v6+8` slot of
    /// `sub_10017B458`'s session block: the X25519 ephemeral public key,
    /// sent before the salt.
    pub prefix: Option<[u8; 32]>,
}

impl Params {
    /// Derive a direction's subkey from its wire salt. `dec` picks the
    /// `+114` session block's read slot; every other recipe is symmetric.
    fn subkey(&self, salt: &[u8], dec: bool) -> Result<Vec<u8>, String> {
        match self.subkey {
            Subkey::Ss => ss::subkey(&self.master, salt, self.key_len),
            Subkey::Brook => ss::subkey_sha256(&self.master, salt, b"brook", self.key_len),
            Subkey::Ss2022 => Ok(cipher::ss2022::session_subkey(
                self.s2022
                    .as_ref()
                    .and_then(|k| k.user_psk.as_deref())
                    .unwrap_or(&self.master),
                salt,
                self.key_len,
            )),
            Subkey::Ps { enc, dec: rx } => {
                // `sub_10010FBF0`'s `+114` arm salts the HKDF with `v5[3]`
                // (key_len) bytes of the session salt buffer — the wire
                // salt zero-padded when `dword_10055F540` is shorter.
                let ikm = if dec { rx } else { enc };
                let mut wide = salt.to_vec();
                wide.resize(self.key_len, 0);
                ss::subkey_label(&wide, &ikm, b"ps-subkey", self.key_len)
            }
        }
    }
}

/// `settings.padding` (`handshakeBuffer:`'s `crypto+var9+3` arm): when on,
/// the handshake plaintext carries `[len16 ‖ arc4random_uniform(0x384)`
/// random bytes]` right after the address — before any pending proxy data
/// and before the OTA tail. Applies to the TCP request line and the UoT
/// handshake alike; `DLWSSRelay` per-datagram writes never pad.
fn handshake_padding(srv: &Server, head: &mut Vec<u8>) {
    let s2022 = cipher::ss2022::is_2022(&srv.method);
    if !srv.padding && !s2022 {
        return;
    }
    // `arc4random_uniform(0x384)` draws uniformly — rejection-sample the
    // u16 tail (65536 = 72*900 + 736) so the distribution stays flat.
    let mut n = loop {
        let mut b = [0u8; 2];
        crate::ssr::rand_bytes(&mut b);
        let v = u16::from_be_bytes(b);
        if v < 64800 {
            break (v % 0x384) as usize;
        }
    };
    // SIP022 requires payload or padding in the first variable header. This
    // eager dial contains only the destination, so a 2022 open needs at least
    // one padding byte even when the random draw is zero. Keep the original
    // handshakeBuffer bound; later data records carry no padding here.
    if s2022 {
        n = n.max(1);
    }
    head.extend_from_slice(&(n as u16).to_be_bytes());
    let start = head.len();
    head.resize(start + n, 0);
    crate::ssr::rand_bytes(&mut head[start..]);
}

/// `sub_100110228`'s first write (`v6 == 0`). Classic methods emit the
/// bare salt; a `+115` session then writes `+116`'s EID, the sealed
/// `[0‖time‖len16‖+117:seed]` head and the first payload as ONE record —
/// the head's len16 tells the peer its size, so no length record
/// precedes it. Returns the plaintext bytes consumed by that record
/// (zero for classic methods, where the caller frames it itself).
fn emit_first(w: &mut WriteSide, pt: &[u8]) -> io::Result<usize> {
    if let Some(prefix) = w.prefix {
        // `sub_100110228`'s `+114` first write prepends `v6+8` — the
        // X25519 ephemeral public key — before the salt.
        w.out.extend_from_slice(&prefix);
    }
    let salt = w.sealer.salt().to_vec();
    w.out.extend_from_slice(&salt);
    w.salt_sent = true;
    let Some(keys) = w.s2022.clone() else {
        return Ok(0);
    };
    let n = pt.len().min(u16::MAX as usize);
    w.out.extend_from_slice(
        &cipher::ss2022::first_write(&mut w.sealer, &keys, &pt[..n], unix_secs())
            .map_err(invalid)?,
    );
    Ok(n)
}

/// The write direction: a sealer, whether its salt has gone out, and the
/// ciphertext that has not reached the socket yet.
struct WriteSide {
    sealer: ss::Sealer,
    salt_sent: bool,
    /// `sub_100110228`'s `+115` key state: the first write goes out as
    /// `salt ‖ +116's EID ‖ seal(0‖time‖len16‖+117:seed) ‖ seal(pt)` —
    /// the head's len16 *is* the first payload's length, so the preamble
    /// cannot be precomputed and the keys ride until `salt_sent`.
    s2022: Option<Arc<cipher::ss2022::Keys>>,
    /// `+114`'s `v6+8` — the 32 bytes written before the salt (`None`
    /// everywhere else).
    prefix: Option<[u8; 32]>,
    out: Vec<u8>,
    out_off: usize,
    /// Set once the zero-length eof record has been sealed into `out`, so a
    /// retried `shutdown_write` does not queue a second end marker.
    eof_sent: bool,
}

/// The read direction. The opener cannot be built until the peer's salt
/// arrives, so the derivation parameters are kept until then - each direction
/// is keyed by its own salt.
struct ReadSide {
    params: Params,
    opener: Option<ss::Opener>,
    /// Bytes read but not yet consumed as a whole record.
    wire: Vec<u8>,
    wire_off: usize,
    /// Set once a length record is decoded, so a payload split across reads is
    /// reassembled instead of a second length record being expected.
    awaiting: Option<usize>,
    /// `sub_100110978`'s `+115` arm: the first record after the peer salt
    /// is a `key_len + 11`-plaintext response header whose `pt[25..27]`
    /// carries the first chunk's length.
    s2022_head: bool,
    /// `sub_100110978`'s `a1[0xAA]` — `+114`'s raw padding bytes to drop
    /// between the length record and the payload record.
    skip: usize,
    /// Decrypted bytes not yet handed to the caller.
    plain: Vec<u8>,
    off: usize,
    /// Byte-stream EOF is sticky even when its record followed data in the
    /// same batch. `next_unit` keeps FIN separate for Snell's member protocol.
    read_eof: bool,
    /// A read that already produced bytes reports a later error next time.
    pending_error: Option<io::Error>,
}

/// A Shadowsocks AEAD connection. `dup` shares the state because a relay uses
/// each half in one direction only, so the locks are uncontended.
pub struct SsStream {
    tcp: TcpStreamBox,
    w: Arc<Mutex<WriteSide>>,
    r: Arc<Mutex<ReadSide>>,
}

impl SsStream {
    /// Open the node socket and key both directions, without writing the
    /// request head — Snell v1–3 reuses this stream with its own handshake as
    /// the first plaintext, so the head is the caller's job.
    pub(crate) fn open(
        srv: &Server,
        master: Vec<u8>,
        method: String,
        key_len: usize,
    ) -> io::Result<SsStream> {
        SsStream::open_with(
            srv,
            Params {
                master,
                method: method.clone(),
                key_len,
                salt_len: cipher::salt_len_for(&method).unwrap_or(key_len),
                cap: ss::MAX_CHUNK,
                read_cap: ss::MAX_CHUNK,
                subkey: Subkey::Ss,
                s2022: None,
                len_width: 2,
                prefix: None,
            },
        )
    }

    /// Same stream with explicit derivation/framing parameters — Brook's
    /// 12-byte salt, HKDF-SHA256 subkey and 2014-byte chunks come through
    /// here.
    pub(crate) fn open_with(srv: &Server, params: Params) -> io::Result<SsStream> {
        // Dial/handshake expose the blocking contract. Once connected, the
        // transport stays internally nonblocking so whole-flow cancellation
        // can wake it; the relay can then request raw WouldBlock results.
        let tcp = crate::chain_proxy::connect_server(srv)?;
        SsStream::with_tcp(tcp, params)
    }

    /// The construction shared by `open_with` and callers that already hold
    /// the socket — an obfs layer that must speak its handshake on the bare
    /// socket before the record layer takes over (Brook `ws`).
    /// Exposes blocking reads by default; request raw WouldBlock results via
    /// `Stream::set_nonblocking` on the returned stream.
    pub(crate) fn with_tcp(tcp: TcpStream, params: Params) -> io::Result<SsStream> {
        // A fresh salt per connection; the key is derived from it.
        let mut salt = vec![0u8; params.salt_len];
        getrandom::fill(&mut salt).map_err(|e| io::Error::other(e.to_string()))?;
        let subkey = params.subkey(&salt, false).map_err(invalid)?;
        let sealer = ss::Sealer::with_len_width(
            Dispatch::by_name(&params.method, &subkey).map_err(invalid)?,
            salt,
            params.cap,
            params.len_width,
        );
        let s2022_head = params.s2022.is_some();
        let s2022 = params.s2022.clone();
        let prefix = params.prefix;

        Ok(SsStream {
            tcp: TcpStreamBox::new(tcp),
            w: Arc::new(Mutex::new(WriteSide {
                sealer,
                salt_sent: false,
                s2022,
                prefix,
                out: Vec::new(),
                out_off: 0,
                eof_sent: false,
            })),
            r: Arc::new(Mutex::new(ReadSide {
                params,
                opener: None,
                wire: Vec::new(),
                wire_off: 0,
                awaiting: None,
                s2022_head,
                skip: 0,
                plain: Vec::new(),
                off: 0,
                read_eof: false,
                pending_error: None,
            })),
        })
    }

    /// Push already-received bytes into the read side's wire buffer — the
    /// tail an obfs layer's HTTP response left in the same packet as the
    /// first encrypted record, which the decryptor still owns.
    pub(crate) fn seed_read(&mut self, bytes: &[u8]) {
        let mut r = self.r.lock().expect("read side");
        r.wire.extend_from_slice(bytes);
    }

    /// Queue one datagram's worth of records — Brook's UDP-over-TCP send.
    ///
    /// The plaintext is consumed atomically: ciphertext that cannot drain yet
    /// stays queued for `wants_write` to flush, exactly as `backendWriteData`
    /// leaves output buffered for the delegate. A datagram larger than the
    /// chunk cap splits across records — the author's sealer does the same.
    pub(crate) fn send_datagram(&mut self, mut data: &[u8]) -> io::Result<()> {
        let mut guard = self.w.lock().expect("write side");
        let w: &mut WriteSide = &mut guard;
        write_pending(&mut self.tcp, &mut w.out, &mut w.out_off)?;
        if !w.salt_sent {
            let consumed = emit_first(w, data)?;
            data = &data[consumed..];
        }
        if data.is_empty() {
            // A `+115` stream emits nothing for an empty write — the
            // binary's `while v20 < v13` chunk loop never runs; a bare
            // length-0 record would be its `a1+172` end marker.
            if w.s2022.is_none() {
                w.sealer
                    .seal_record_into(&[], &mut w.out)
                    .map_err(invalid)?;
            }
        } else {
            for chunk in data.chunks(w.sealer.cap()) {
                w.sealer
                    .seal_record_into(chunk, &mut w.out)
                    .map_err(invalid)?;
            }
        }
        write_pending(&mut self.tcp, &mut w.out, &mut w.out_off)
    }

    /// Read exactly one record's plaintext — the datagram-facing entry point.
    /// Brook rides UDP over the same chunked stream, so a `recv` must hand
    /// back whole records rather than an arbitrary byte window.
    ///
    /// Returns `Ok(0)` on a clean record-layer EOF. A record larger than `out`
    /// is an error: a datagram that does not fit cannot be half-delivered.
    pub(crate) fn next_record(&mut self, out: &mut [u8]) -> io::Result<usize> {
        let mut r = self.r.lock().expect("read side");
        loop {
            match try_decode(&mut r).map_err(invalid)? {
                Some(true) => {
                    let n = r.plain.len() - r.off;
                    if n > out.len() {
                        r.awaiting = None;
                        return Err(invalid(format!(
                            "record of {n} bytes does not fit the {}-byte datagram buffer",
                            out.len()
                        )));
                    }
                    out[..n].copy_from_slice(&r.plain[r.off..]);
                    r.off = r.plain.len();
                    return Ok(n);
                }
                Some(false) => return Ok(0),
                None => {}
            }
            match fill_tcp(&mut r, &self.tcp, true) {
                Ok(0) => {
                    if r.wire.len() == r.wire_off && r.awaiting.is_none() {
                        return Ok(0);
                    }
                    return Err(invalid("stream ended inside a record".into()));
                }
                Ok(_) => {}
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    return Err(io::ErrorKind::WouldBlock.into());
                }
                Err(e) => return Err(e),
            }
        }
    }
}

struct Shadowsocks {
    srv: Server,
    master: Vec<u8>,
    method: String,
    key_len: usize,
    /// `sub_10017AC88`'s `+115` key state for the `2022-blake3-*` methods —
    /// the base64-decoded key pair and the `#BLACKSTONE` EIH seed. `master`
    /// holds the psk itself then, not `EVP_BytesToKey` material.
    s2022: Option<Arc<cipher::ss2022::Keys>>,
    /// `sub_10017AC88`'s `+114` arm: a 64-hex password on a key_len-32
    /// method is the server's X25519 static public key — each connection
    /// kx's against it in `params()` (`sub_10017B458` runs per connect).
    hex_pk: Option<[u8; 32]>,
    /// `plugin=kcptun`'s `DLWMuxSessionGroup` — pooled `DLWKcpSession`s the
    /// `sessionForConnection:` pick reuses (`isFull` = >7 live streams).
    kcp_sessions: Mutex<Vec<Arc<super::kcptun::Session>>>,
    /// `plugin=cloak`'s group — pooled `DLWCloakSession`s.
    cloak_sessions: Mutex<Vec<Arc<crate::cloak::Session>>>,
    /// `plugin=gost`'s group — pooled `DLWGostSession`s.
    gost_sessions: Mutex<Vec<Arc<crate::gostmux::Session>>>,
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
    let method = if srv.method.is_empty() {
        "aes-256-gcm".to_string()
    } else {
        srv.method.clone()
    };
    let key_len = cipher::key_len_for(&method)
        .ok_or_else(|| format!("unsupported Shadowsocks method {method:?}"))?;
    if srv.host.is_empty() || srv.port == 0 {
        return Err("Shadowsocks needs a host and a port".into());
    }
    // `backendConnectWithHost`'s obfs table: http|cdn → 4, httpupgrade →
    // 4|0x200, h1 → 4|0x40 (the 0x40 bit is set but never tested — h1 is
    // the http disguise verbatim), tls → 8, websocket|ws → 0x20,
    // wss → 0x80|0x20, ssl → 0x80. `h2`/`grpc` set no backend flag — the
    // binary's socket classifier routes them to `DLWHTTP2Session` before
    // the obfs layer ever sees the name.
    match srv.obfs.as_str() {
        "" | "http" | "cdn" | "h1" | "httpupgrade" | "tls" | "websocket" | "ws" | "wss" | "ssl"
        | "h2" | "grpc" => {}
        other => {
            return Err(format!(
                "{other}: not one of the obfs transports Shadowsocks speaks \
                 (http, cdn, h1, httpupgrade, tls, websocket, ws, wss, ssl, h2 and grpc are)"
            ))
        }
    }
    // `sub_10017AC88`'s ctor split: the `2022-blake3-*` names parse
    // `b64(psk)[:b64(userPsk)](#BLACKSTONE)?` (`sub_10017B08C`) and key the
    // record layer with BLAKE3 subkeys; every other method keeps
    // `EVP_BytesToKey(password)`.
    // `sub_10017B08C` is infallible — undecodable keys stay zeroed.
    let s2022 = cipher::ss2022::is_2022(&method).then(|| {
        Arc::new(cipher::ss2022::parse_password(
            &srv.password,
            key_len,
            &method,
        ))
    });
    // `sub_10017AC88`'s `+114` arm (checked inside every non-`+115` method
    // family): the post-`#BLACKSTONE` password is tried as 64-char hex
    // first — a key_len-32 match is the server's X25519 public key, not
    // KDF input.
    let hex_pk = if s2022.is_none() {
        ss::hex_key(ss::classic_password(&srv.password).as_bytes(), key_len)
    } else {
        None
    };
    let master = match &s2022 {
        Some(keys) => keys.psk.clone(),
        None => match hex_pk {
            Some(pk) => pk.to_vec(),
            None => ss::evp_bytes_to_key(ss::classic_password(&srv.password).as_bytes(), key_len),
        },
    };
    // PacketTunnel validates TLS against public roots; `cert` is client-auth, not a gate.
    Ok(Box::new(Shadowsocks {
        srv: srv.clone(),
        master,
        method,
        key_len,
        s2022,
        hex_pk,
        kcp_sessions: Mutex::new(Vec::new()),
        cloak_sessions: Mutex::new(Vec::new()),
        gost_sessions: Mutex::new(Vec::new()),
        h2_pool: crate::backend::H2Pool::new(srv),
    }))
}

/// `sub_10017AC88`'s ctor lifted off the `Shadowsocks` node: any caller with
/// a method/password pair gets the same key/framing parameters — the
/// `2022-blake3-*` password split, the `+114` hex-key arm (with its fresh
/// `HexKeys::tcp` kx per call) and the `EVP_BytesToKey` default. Trojan's
/// `proto=shadowsocks` overlay (`settings->var0`) builds its record layer
/// through this too.
pub(crate) fn params_for(method: &str, password: &str) -> Result<Params, String> {
    let key_len = cipher::key_len_for(method)
        .ok_or_else(|| format!("unsupported Shadowsocks method {method:?}"))?;
    let s2022 = cipher::ss2022::is_2022(method)
        .then(|| Arc::new(cipher::ss2022::parse_password(password, key_len, method)));
    let hex_pk = if s2022.is_none() {
        ss::hex_key(ss::classic_password(password).as_bytes(), key_len)
    } else {
        None
    };
    let master = match &s2022 {
        Some(keys) => keys.psk.clone(),
        None => match hex_pk {
            Some(pk) => pk.to_vec(),
            None => ss::evp_bytes_to_key(ss::classic_password(password).as_bytes(), key_len),
        },
    };
    let hex = hex_pk.map(|pk| ss::HexKeys::tcp(&pk));
    Ok(Params {
        master,
        method: method.to_string(),
        key_len,
        salt_len: cipher::salt_len_for(method).unwrap_or(key_len),
        cap: ss::MAX_CHUNK,
        read_cap: if s2022.is_some() {
            u16::MAX as usize
        } else {
            ss::MAX_CHUNK
        },
        subkey: match (&s2022, &hex) {
            (Some(_), _) => Subkey::Ss2022,
            (None, Some(h)) => Subkey::Ps {
                enc: h.enc,
                dec: h.dec,
            },
            (None, None) => Subkey::Ss,
        },
        s2022,
        len_width: if hex.is_some() { 4 } else { 2 },
        prefix: hex.map(|h| h.prefix),
    })
}

fn invalid(e: String) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, e)
}

/// The `time(0)` the 2022 request header and UDP stamp carry — whole seconds.
fn unix_secs() -> u64 {
    SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .map(|d| d.as_secs())
        .unwrap_or(0)
}

impl Shadowsocks {
    /// The key/framing parameters every direction of this node shares.
    /// `+114` runs its `sub_10017B458` kx here — every call is a fresh
    /// ephemeral pair, one per connection.
    fn params(&self) -> Params {
        let hex = self.hex_pk.map(|pk| ss::HexKeys::tcp(&pk));
        Params {
            master: self.master.clone(),
            method: self.method.clone(),
            key_len: self.key_len,
            salt_len: cipher::salt_len_for(&self.method).unwrap_or(self.key_len),
            cap: ss::MAX_CHUNK,
            read_cap: if self.s2022.is_some() {
                u16::MAX as usize
            } else {
                ss::MAX_CHUNK
            },
            subkey: match (&self.s2022, &hex) {
                (Some(_), _) => Subkey::Ss2022,
                (None, Some(h)) => Subkey::Ps {
                    enc: h.enc,
                    dec: h.dec,
                },
                (None, None) => Subkey::Ss,
            },
            s2022: self.s2022.clone(),
            len_width: if hex.is_some() { 4 } else { 2 },
            prefix: hex.map(|h| h.prefix),
        }
    }

    /// `sessionWithServer:` for the kcptun pool — reuse the first live,
    /// non-full `DLWKcpSession` or open a fresh UDP session at host:port.
    fn kcp_session(&self) -> io::Result<Arc<super::kcptun::Session>> {
        let mut pool = self.kcp_sessions.lock().unwrap();
        super::vmess::kcp_conn(&self.srv, &mut pool)
    }

    /// `sessionWithServer:` for the cloak pool — same pick-or-open contract
    /// against pooled `DLWCloakSession`s.
    fn cloak_session(&self) -> io::Result<Arc<crate::cloak::Session>> {
        let mut pool = self.cloak_sessions.lock().unwrap();
        super::vmess::cloak_conn(&self.srv, &mut pool)
    }

    /// `sessionWithServer:` for the gost pool — pooled `DLWGostSession`s;
    /// `Cfg::for_server` resolves the `route=` arms from `pluginParam`.
    fn gost_session(&self) -> io::Result<Arc<crate::gostmux::Session>> {
        let mut pool = self.gost_sessions.lock().unwrap();
        super::vmess::gost_conn(&self.srv, &mut pool)
    }

    /// The transport+obfs chain `backendConnectWithHost` builds — the
    /// flags table as a stream stack. TLS modes use the pinned roots the
    /// rest of the backends keep. `tls_ready` is the chain leg's flag: the
    /// forward link's TLS wrap already secured the pipe, so the `ssl`/`wss`
    /// arms apply only their non-TLS half.
    /// `sp.*.udp-over-tcp.arpa` request head, per-datagram address, and the
    /// `uot == 0` — `DLWUdpRelaySocket` + `DLWSSRelay`: a raw UDP socket to
    /// `finalHost:finalPort` and per-packet `crypto+25` sealing.
    fn dial_udp_native(&self, host: &str, port: u16) -> io::Result<Box<dyn Datagrams>> {
        // `DLWUdpRelaySocket` — a single `DLWSSRelay` layer on a connected
        // UDP socket to `server.last` (which is `srv` itself, unchained).
        let layer =
            udp_layer(&self.srv).ok_or_else(|| invalid("ss udp relay init failed".to_string()))?;
        Ok(Box::new(super::RelayUdp::new(
            vec![layer],
            (host.to_string(), port),
            Vec::new(),
            &self.srv,
        )?))
    }

    /// `uot == 2` version flag for `dial_udp`/`dial_udp_over`.
    fn uot_parts(&self, host: &str, port: u16) -> io::Result<(Vec<u8>, Vec<u8>, bool)> {
        let v2 = self.srv.uot == 2;
        let head = encode_addr_parts(
            if v2 {
                "sp.v2.udp-over-tcp.arpa"
            } else {
                "sp.udp-over-tcp.arpa"
            },
            0,
        )
        .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        let addr = if v2 {
            encode_addr_parts(host, port)
        } else {
            uot_addr(host, port)
        }
        .map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        let mut head = head;
        handshake_padding(&self.srv, &mut head);
        Ok((head, addr, v2))
    }

    fn open_obfs_over(&self, io: Box<dyn Stream>, tls_ready: bool) -> io::Result<Box<dyn Stream>> {
        let srv = &self.srv;
        let tls_io = |io: Box<dyn Stream>, alpn: &[Vec<u8>]| -> io::Result<Box<dyn Stream>> {
            if tls_ready {
                return Ok(io);
            }
            let sni = if srv.sni.is_empty() {
                srv.host.clone()
            } else {
                srv.sni.clone()
            };
            let roots = Arc::new(tls::public_roots());
            Ok(Box::new(tls::connect_over_resolved(
                io,
                &sni,
                &srv.host,
                roots,
                alpn,
                srv.allow_insecure,
                &srv.fragment_cfg(),
                srv.pin_sha256(),
                srv.client_auth(),
            )?))
        };
        // `supportsHTTP2` — the socket IS the pooled `DLWHTTP2Session`:
        // `attach` arms the leg's TLS itself when the backend's
        // `backendTlsSettings` gate fires (`Server::chain_leg_tls`), so a
        // wrap-fed pipe (`tls_ready`) and a plain forward pipe both land
        // correctly. `grpc` is the same session with the grpc wire
        // dialect. The predicate gates it — `plugin mode=http2|grpc`
        // leaves `obfs` empty.
        if srv.supports_http2() {
            let sess = self.h2_pool.attach(io, srv)?;
            return Ok(Box::new(sess.open()?));
        }
        match srv.obfs.as_str() {
            "" => Ok(io),
            // flag 4: first ciphertext rides as the GET body, then raw —
            // `backendWriteData` has no http branch.
            "http" | "cdn" | "h1" => {
                Ok(Box::new(super::obfs::HttpWrap::new(io, srv, false, false)))
            }
            // flag 4|0x200: the bare upgrade request first, the handshake
            // buffer only after the response parses (flag 1) — the shared
            // blocking handshake.
            "httpupgrade" => {
                let (io, tail) = super::obfs::handshake(io, srv, false, false)?;
                Ok(Box::new(super::obfs::SeedStream::new(tail, io)))
            }
            // flag 8: the wa_obfs_s TLS disguise — `randomHost` becomes
            // the server_name in the fake ClientHello.
            "tls" => Ok(Box::new(super::obfs::TlsObfs::new(
                io,
                super::obfs::random_host(srv),
            ))),
            // flag 0x20: real RFC6455 client frames over TCP.
            "websocket" | "ws" => {
                let cfg = super::ws::Cfg::for_server(srv, false);
                Ok(Box::new(super::ws::WsStream::over(io, &cfg, None)?))
            }
            // flag 0x80|0x20: the same frames inside a TLS session.
            "wss" => {
                let io = tls_io(io, &srv.alpns())?;
                let cfg = super::ws::Cfg::for_server(srv, true);
                Ok(Box::new(super::ws::WsStream::over(io, &cfg, None)?))
            }
            // flag 0x80: a plain TLS session, no obfs framing. `quic` as a
            // chained exit lands here too — the wrap supplies the TLS pipe
            // a datagram transport cannot ride inside.
            "ssl" | "quic" => tls_io(io, &srv.alpns()),
            other => Err(io::Error::new(
                io::ErrorKind::InvalidInput,
                format!("{other}: not one of the obfs transports Shadowsocks speaks"),
            )),
        }
    }

    fn open_obfs(&self) -> io::Result<Box<dyn Stream>> {
        let srv = &self.srv;
        // `supportsHTTP2` — `addHTTP2SessionWithSocket:` owns the TCP+TLS
        // connect itself; the record layer rides a pooled member stream.
        // The predicate covers `plugin mode=http2|grpc` too (obfs empty).
        if srv.supports_http2() {
            let sess = self.h2_pool.conn(srv)?;
            return Ok(Box::new(sess.open()?));
        }
        let tcp = crate::chain_proxy::connect_server(srv)?;
        // `plugin=shadow-tls` wraps the socket under the obfs disguise.
        self.open_obfs_over(srv.shadow_tls_over(tcp)?, false)
    }
}

impl Backend for Shadowsocks {
    fn name(&self) -> &str {
        "Shadowsocks"
    }

    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        // `supportsHTTP2` — `sessionClass` ranks it above every plugin-mux
        // arm: the socket IS the `DLWHTTP2Session`, the record layer rides
        // a pooled member.
        if self.srv.supports_http2() {
            let mut header =
                encode_addr(target).map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
            handshake_padding(&self.srv, &mut header);
            let sess = self.h2_pool.conn(&self.srv)?;
            let mut stream = RecordStream::over(Box::new(sess.open()?), self.params())?;
            stream.write_all(&header)?;
            stream.flush()?;
            return Ok(Box::new(stream));
        }
        // `plugin=kcptun` — socket type 2: the SS record layer rides a smux
        // stream on a pooled `DLWKcpSession` (`MuxSessionKind::Kcp`).
        if self.srv.plugin == "kcptun" && self.srv.supports_mux() {
            let sess = self.kcp_session()?;
            let stream = super::kcptun::open(&sess)?;
            return self.dial_over(Box::new(stream), target);
        }
        // `plugin=cloak` — socket type 2: the SS record layer rides a member
        // stream on a pooled `DLWCloakSession` (`MuxSessionKind::Cloak`).
        if self.srv.plugin == "cloak" && self.srv.supports_mux() {
            let sess = self.cloak_session()?;
            let stream = sess.open()?;
            return self.dial_over(Box::new(stream), target);
        }
        // `plugin=gost` — socket type 2: the SS record layer rides a member
        // stream on a pooled `DLWGostSession` (`MuxSessionKind::Gost`).
        if self.srv.plugin == "gost" && self.srv.supports_mux() {
            let sess = self.gost_session()?;
            let stream = sess.open()?;
            return self.dial_over(Box::new(stream), target);
        }
        let mut header =
            encode_addr(target).map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        handshake_padding(&self.srv, &mut header);
        if self.srv.obfs.is_empty() {
            if let Some(cfg) = self.srv.shadow_tls_cfg() {
                // `plugin=shadow-tls` — the mimic handshake wraps the node
                // socket before the record layer speaks (`supportsPluginForward`).
                let tcp = crate::chain_proxy::connect_server(&self.srv)?;
                let io = crate::shadowtls::connect(tcp, &cfg)?;
                let mut stream = RecordStream::over(Box::new(io), self.params())?;
                stream.write_all(&header)?;
                stream.flush()?;
                return Ok(Box::new(stream));
            }
            let mut stream = SsStream::open_with(&self.srv, self.params())?;
            // The address header rides in the first record, which is how SS
            // carries the request line.
            stream.write_all(&header)?;
            stream.flush()?;
            return Ok(Box::new(stream));
        }
        // An obfs transport needs a `Stream`-typed carrier: the same record
        // layer over the disguise — `RecordStream` is `SsStream`'s sides
        // unchanged, only the socket differs.
        let io = self.open_obfs()?;
        let mut stream = RecordStream::over(io, self.params())?;
        stream.write_all(&header)?;
        stream.flush()?;
        Ok(Box::new(stream))
    }

    /// The chain leg — the forward hop's pipe already reaches this node and,
    /// for a `needsTLSWrapBackend` exit (`ssl`/`wss`/`quic`/`tls=`), carries
    /// the TLS session too. What remains is the record layer and any
    /// non-TLS obfs arm.
    fn dial_over(&self, transport: Box<dyn Stream>, target: &str) -> io::Result<Box<dyn Stream>> {
        let mut header =
            encode_addr(target).map_err(|e| io::Error::new(io::ErrorKind::InvalidInput, e))?;
        handshake_padding(&self.srv, &mut header);
        // `supportsHTTP2` is a predicate, not an obfs string — a
        // `plugin mode=http2|grpc` node keeps `obfs` empty yet still
        // re-parents the pipe (`-[DLWChainSocket switchToHTTP2]`).
        let io = if self.srv.supports_http2() || !self.srv.obfs.is_empty() {
            self.open_obfs_over(transport, self.srv.needs_tls_wrap())?
        } else {
            transport
        };
        let mut stream = RecordStream::over(io, self.params())?;
        stream.write_all(&header)?;
        stream.flush()?;
        Ok(Box::new(stream))
    }

    fn udp_capable(&self) -> bool {
        true
    }

    /// A UoT member running on a transport the chain already opened — the
    /// ws-chain's forward leg, e.g. `plugin=gost route=ws` datagrams still
    /// speak WS frames on the way out.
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
        let (head, addr, v2) = self.uot_parts(host, port)?;
        let io = if self.srv.supports_http2() || !self.srv.obfs.is_empty() {
            self.open_obfs_over(transport, self.srv.needs_tls_wrap())?
        } else {
            transport
        };
        let mut st = RecordStream::over(io, self.params())?;
        st.write_all(&head)?;
        st.flush()?;
        let s: Box<dyn Stream> = Box::new(st);
        s.set_nonblocking(true)?;
        uot_channel(s, addr, v2)
    }

    fn dial_udp(
        &self,
        host: &str,
        port: u16,
        _atyp: u8,
        _quic_matched: bool,
    ) -> io::Result<Box<dyn Datagrams>> {
        // `+[DLWRelaySocket socketWithServer:]` — `uot` (or a chain forcing
        // `hasUdpOverTcp`, handled by `Chain::dial_udp`'s transport arm)
        // selects `DLWTcpRelaySocket`: the UoT frame on the same stream the
        // TCP path dials. `uot == 0` selects `DLWUdpRelaySocket` — native
        // ss-udp through `DLWSSRelay encryptData:host:port:`.
        if self.srv.uot == 0 {
            return self.dial_udp_native(host, port);
        }
        let (head, addr, v2) = self.uot_parts(host, port)?;
        let s: Box<dyn Stream> = if self.srv.supports_http2() {
            // `sessionClass` ranks `supportsHTTP2` first — the UoT stream
            // rides a pooled `DLWHTTP2Session` member.
            let sess = self.h2_pool.conn(&self.srv)?;
            let mut st = RecordStream::over(Box::new(sess.open()?), self.params())?;
            st.write_all(&head)?;
            st.flush()?;
            Box::new(st)
        } else if self.srv.plugin == "cloak" && self.srv.supports_mux() {
            // `plugin=cloak` — UoT rides a `DLWCloakSession` member stream,
            // the `isDatagram` arm of `writePayload:streamId:number:`.
            let sess = self.cloak_session()?;
            let stream = sess.open()?;
            let io = if self.srv.obfs.is_empty() {
                Box::new(stream)
            } else {
                self.open_obfs_over(Box::new(stream), self.srv.needs_tls_wrap())?
            };
            let mut st = RecordStream::over(io, self.params())?;
            st.write_all(&head)?;
            st.flush()?;
            Box::new(st)
        } else if self.srv.plugin == "gost" && self.srv.supports_mux() {
            // `plugin=gost` — UoT rides a `DLWGostSession` member; the gost
            // frame layer drops `isDatagram`, so packets share the dialect.
            let sess = self.gost_session()?;
            let stream = sess.open()?;
            let io = if self.srv.obfs.is_empty() {
                Box::new(stream) as Box<dyn Stream>
            } else {
                self.open_obfs_over(Box::new(stream), self.srv.needs_tls_wrap())?
            };
            let mut st = RecordStream::over(io, self.params())?;
            st.write_all(&head)?;
            st.flush()?;
            Box::new(st)
        } else if self.srv.obfs.is_empty() {
            if let Some(cfg) = self.srv.shadow_tls_cfg() {
                // `plugin=shadow-tls` — UoT rides the same wrapped socket
                // as the TCP path.
                let tcp = crate::chain_proxy::connect_server(&self.srv)?;
                let io = crate::shadowtls::connect(tcp, &cfg)?;
                let mut st = RecordStream::over(Box::new(io), self.params())?;
                st.write_all(&head)?;
                st.flush()?;
                Box::new(st)
            } else {
                let mut st = SsStream::open_with(&self.srv, self.params())?;
                st.write_all(&head)?;
                st.flush()?;
                Box::new(st)
            }
        } else {
            let mut st = RecordStream::over(self.open_obfs()?, self.params())?;
            st.write_all(&head)?;
            st.flush()?;
            Box::new(st)
        };
        s.set_nonblocking(true)?;
        uot_channel(s, addr, v2)
    }
}

/// `DLWSSRelay` — the per-datagram relay layer `relayWithServer:` builds
/// for a Shadowsocks node (`DLWUdpRelaySocket`'s `relay`, and every
/// `DLWChainRelay` member under a chained flow). `encryptData:host:port:`
/// seals `std_addr ‖ payload` (`sub_1000C1C14`), `decryptData:` opens and
/// strips `readAddressWithBuffer:`.
pub(crate) struct SsUdpLayer {
    enc: crate::ssr::cipher::Encryptor,
    dec: crate::ssr::cipher::Decryptor,
}

/// `+[DLWRelay relayWithServer:]`'s Shadowsocks arm.
pub(crate) fn udp_layer(srv: &Server) -> Option<Box<dyn super::UdpRelay>> {
    if cipher::ss2022::is_2022(&srv.method) {
        let key_len = cipher::key_len_for(&srv.method)?;
        let keys = cipher::ss2022::parse_password(&srv.password, key_len, &srv.method);
        let mut salt8 = [0u8; 8];
        getrandom::fill(&mut salt8).ok()?;
        let sess = cipher::ss2022::UdpSession::new(&srv.method, &keys, key_len, salt8).ok()?;
        return Some(Box::new(Ss2022UdpLayer { sess }));
    }
    let pw = ss::classic_password(&srv.password);
    // `sub_10017B458`'s UDP arm (`session+25`): `+114`'s ikm is
    // `EVP_BytesToKey(md5, lc-hex-text)` for both directions and the first
    // datagram carries the zeroed `v6+8` slot before its salt.
    let key_len = cipher::key_len_for(&srv.method)?;
    if let Some(pk) = ss::hex_key(pw.as_bytes(), key_len) {
        let salt_len = cipher::salt_len_for(&srv.method).unwrap_or(key_len);
        return Some(Box::new(SsHexUdpLayer {
            method: srv.method.clone(),
            key_len,
            salt_len,
            ikm: ss::HexKeys::udp(&pk).enc,
            first: true,
        }));
    }
    let enc = crate::ssr::cipher::Encryptor::new(&srv.method, pw.as_bytes()).ok()?;
    let dec = crate::ssr::cipher::Decryptor::new(&srv.method, pw.as_bytes()).ok()?;
    Some(Box::new(SsUdpLayer { enc, dec }))
}

/// `+114` UDP — `sub_10010FE5C`'s scratch arm: the first datagram is
/// `[v6+8 zeros 32][salt][sealed]`, every later one `[salt][sealed]` with
/// a fresh `arc4random` salt; both directions key `ps-subkey` on the same
/// `EVP_BytesToKey` ikm.
struct SsHexUdpLayer {
    method: String,
    key_len: usize,
    salt_len: usize,
    ikm: [u8; 32],
    first: bool,
}

impl SsHexUdpLayer {
    /// `sub_10010FBF0` +114: HKDF `ikm=v6+(dir)` salted with `v5[3]`
    /// (key_len) bytes — the wire salt zero-padded to 32.
    fn subkey(&self, salt: &[u8]) -> Result<Vec<u8>, String> {
        let mut wide = salt.to_vec();
        wide.resize(self.key_len, 0);
        ss::subkey_label(&wide, &self.ikm, b"ps-subkey", self.key_len)
    }
}

impl super::UdpRelay for SsHexUdpLayer {
    fn encrypt(&mut self, data: &[u8], host: &str, port: u16) -> io::Result<Vec<u8>> {
        let mut pkt = encode_addr_parts(host, port).map_err(invalid)?;
        pkt.extend_from_slice(data);
        let mut salt = vec![0u8; self.salt_len];
        crate::ssr::rand_bytes(&mut salt);
        let key = self.subkey(&salt).map_err(invalid)?;
        let mut dispatch = Dispatch::by_name(&self.method, &key).map_err(invalid)?;
        let mut out = Vec::with_capacity(32 + salt.len() + pkt.len() + 16);
        if self.first {
            out.extend_from_slice(&[0u8; 32]);
            self.first = false;
        }
        out.extend_from_slice(&salt);
        out.extend_from_slice(&dispatch.seal(&pkt).map_err(invalid)?);
        Ok(out)
    }

    /// The response has no scratch prefix — plain `[salt][sealed]`
    /// (`sub_1001108A8` reads `a1+27` bytes then derives).
    fn decrypt(&mut self, data: &[u8]) -> Option<Vec<u8>> {
        if data.len() <= self.salt_len {
            return None;
        }
        let key = self.subkey(&data[..self.salt_len]).ok()?;
        let mut dispatch = Dispatch::by_name(&self.method, &key).ok()?;
        let plain = dispatch.open(&data[self.salt_len..]).ok()??;
        let hl = addr_block_len(&plain)?;
        (plain.len() >= hl).then(|| plain[hl..].to_vec())
    }
}

/// `crypto+25` for the `+115` methods — `sub_10010F918`'s ECB-masked,
/// counter-stamped datagrams instead of the classic `salt‖sealed` shape.
struct Ss2022UdpLayer {
    sess: cipher::ss2022::UdpSession,
}

impl super::UdpRelay for Ss2022UdpLayer {
    fn encrypt(&mut self, data: &[u8], host: &str, port: u16) -> io::Result<Vec<u8>> {
        let mut pkt = encode_addr_parts(host, port).map_err(invalid)?;
        pkt.extend_from_slice(data);
        self.sess.seal(&pkt, unix_secs()).map_err(invalid)
    }

    fn decrypt(&mut self, data: &[u8]) -> Option<Vec<u8>> {
        let plain = self.sess.open(data, unix_secs()).ok()??;
        let hl = addr_block_len(&plain)?;
        (plain.len() >= hl).then(|| plain[hl..].to_vec())
    }
}

/// `-[DLWRelay readAddressWithBuffer:host:port:]` — the wire size of a
/// decrypted packet's leading standard-SOCKS address: `1‖v4‖port`,
/// `3‖len‖domain‖port`, `4‖v6‖port`. The v1-UoT tags (`uot_addr`'s 0/1/2)
/// are a different alphabet and never reach this decoder.
fn addr_block_len(plain: &[u8]) -> Option<usize> {
    match *plain.first()? {
        1 => Some(7),
        3 => Some(2 + *plain.get(1)? as usize + 2),
        4 => Some(19),
        _ => None,
    }
}

impl super::UdpRelay for SsUdpLayer {
    /// `encryptData:host:port:` — `salt‖sealed(addr‖payload)` or `iv‖ct`.
    fn encrypt(&mut self, data: &[u8], host: &str, port: u16) -> io::Result<Vec<u8>> {
        let mut pkt = encode_addr_parts(host, port).map_err(invalid)?;
        pkt.extend_from_slice(data);
        self.enc.encrypt_udp(&pkt).map_err(invalid)
    }

    /// `decryptData:host:port:` — open, then `readAddressWithBuffer:`;
    /// a short or unknown head is the binary's nil return (the socket
    /// drops the datagram).
    fn decrypt(&mut self, data: &[u8]) -> Option<Vec<u8>> {
        let plain = self.dec.decrypt_udp(data).ok()?;
        let hl = addr_block_len(&plain)?;
        (plain.len() >= hl).then(|| plain[hl..].to_vec())
    }
}

/// The `sp.*.udp-over-tcp.arpa` request head, the per-datagram address, and
/// the v1/v2 flag — shared by `dial_udp` and `dial_udp_over` (and by SSR's
/// UoT arm: `socketWithServer:`'s `Shadowsocks*` prefix covers both types).
pub(crate) fn uot_channel(
    s: Box<dyn Stream>,
    addr: Vec<u8>,
    v2: bool,
) -> io::Result<Box<dyn Datagrams>> {
    Ok(Box::new(SsUoT {
        s,
        v2,
        addr,
        request_sent: false,
        out: Vec::new(),
        out_off: 0,
        state: if v2 { 0 } else { 3 },
        first_state: if v2 { 0 } else { 3 },
        chunk_len: 0,
        chunk_off: 0,
        addr_skip: 0,
        chunk: Vec::new(),
        packets: std::collections::VecDeque::new(),
    }))
}

/// `sub_1000C1CF4`: the per-datagram address in the v1 UoT frame —
/// `[tag 0=v4 | 1=v6 | 2=dom][addr | domlen+dom][port:2 BE]`. The
/// `wa_address_s.var2` numbering (1/4/dom) is remapped, not copied.
pub(crate) fn uot_addr(host: &str, port: u16) -> Result<Vec<u8>, String> {
    let mut a = Vec::new();
    match host.parse::<std::net::IpAddr>() {
        Ok(std::net::IpAddr::V4(ip)) => {
            a.push(0u8);
            a.extend_from_slice(&ip.octets());
        }
        Ok(std::net::IpAddr::V6(ip)) => {
            a.push(1u8);
            a.extend_from_slice(&ip.octets());
        }
        Err(_) => {
            if host.len() > 255 {
                return Err(format!("udp destination {host:?} is too long"));
            }
            a.push(2u8);
            a.push(host.len() as u8);
            a.extend_from_slice(host.as_bytes());
        }
    }
    a.extend_from_slice(&port.to_be_bytes());
    Ok(a)
}

#[cfg(test)]
mod datagram_progress_tests;

/// The `DLWUoTBackend` datagram channel: UoT frames on the stream the TCP
/// path built. Writes are `[addr][len:2][payload]` on v1 — the address
/// rides every packet — and `[01][std-addr][len:2][payload]` once then
/// `[len:2][payload]` on v2 (`isUoTRequest` latches). Reads run the
/// `DLWUoTPacketParser` byte machine: v1 first strips the tagged reply
/// address (states 3/4/5), both then take `len:2 + payload` (states 0/1/2).
struct SsUoT {
    s: Box<dyn Stream>,
    v2: bool,
    addr: Vec<u8>,
    /// `isUoTRequest` — set once the v2 address has been emitted.
    request_sent: bool,
    out: Vec<u8>,
    out_off: usize,
    state: u8,
    first_state: u8,
    chunk_len: u32,
    chunk_off: usize,
    addr_skip: usize,
    chunk: Vec<u8>,
    packets: std::collections::VecDeque<Vec<u8>>,
}

impl SsUoT {
    /// `parseWithBytes:length:` — feed stream bytes through the packet
    /// state machine; completed payloads queue for `recv`.
    fn feed(&mut self, data: &[u8]) -> io::Result<()> {
        let mut i = 0;
        while i < data.len() {
            let b = data[i];
            match self.state {
                0 => {
                    self.chunk_off = 0;
                    self.chunk_len = (b as u32) << 8;
                    self.state = 1;
                    i += 1;
                }
                1 => {
                    self.chunk_len |= b as u32;
                    self.chunk = Vec::with_capacity(self.chunk_len as usize);
                    self.state = 2;
                    i += 1;
                }
                2 => {
                    let take = (self.chunk_len as usize - self.chunk_off).min(data.len() - i);
                    self.chunk.extend_from_slice(&data[i..i + take]);
                    self.chunk_off += take;
                    i += take;
                    if self.chunk_off == self.chunk_len as usize {
                        self.packets.push_back(std::mem::take(&mut self.chunk));
                        self.state = self.first_state;
                    }
                }
                // v1 reply address: `0`→IPv4 (4+2), `1`→IPv6 (16+2),
                // `2`→domain (length byte next). Any other tag byte is
                // consumed one at a time — the original's resync scan.
                3 => {
                    match b {
                        0 => {
                            self.addr_skip = 6;
                            self.state = 5;
                        }
                        1 => {
                            self.addr_skip = 18;
                            self.state = 5;
                        }
                        2 => self.state = 4,
                        _ => {}
                    }
                    i += 1;
                }
                4 => {
                    self.addr_skip = b as usize + 2;
                    self.state = 5;
                    i += 1;
                }
                5 => {
                    let take = self.addr_skip.min(data.len() - i);
                    self.addr_skip -= take;
                    i += take;
                    if self.addr_skip == 0 {
                        self.state = 0;
                    }
                }
                _ => return Err(invalid("ss uot: parser state".into())),
            }
        }
        Ok(())
    }
}

impl Datagrams for SsUoT {
    fn send(&mut self, data: &[u8]) -> io::Result<()> {
        // The frame is appended whole before draining — a partial flush
        // leaves the tail queued, never a torn packet.
        if self.v2 {
            if !self.request_sent {
                self.request_sent = true;
                self.out.push(0x01);
                self.out.extend_from_slice(&self.addr);
            }
        } else {
            self.out.extend_from_slice(&self.addr);
        }
        self.out
            .extend_from_slice(&(data.len() as u16).to_be_bytes());
        self.out.extend_from_slice(data);
        write_pending(&mut *self.s, &mut self.out, &mut self.out_off)
    }

    fn recv(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        loop {
            if let Some(pkt) = self.packets.pop_front() {
                if pkt.len() > buf.len() {
                    return Err(invalid("udp reply larger than the caller's buffer".into()));
                }
                buf[..pkt.len()].copy_from_slice(&pkt);
                return Ok(pkt.len());
            }
            // A datagram already accepted by send() must finish when the
            // carrier becomes writable, even if no subsequent send occurs.
            write_pending(&mut *self.s, &mut self.out, &mut self.out_off)?;
            match self.s.flush() {
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {}
                result => result?,
            }
            let mut tmp = [0u8; 16384];
            match self.s.read(&mut tmp) {
                Ok(0) => {
                    return Err(io::Error::new(
                        io::ErrorKind::UnexpectedEof,
                        "ss uot channel closed",
                    ))
                }
                Ok(n) => self.feed(&tmp[..n])?,
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    return Err(io::ErrorKind::WouldBlock.into())
                }
                Err(e) => return Err(e),
            }
        }
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.s.poll_socket()
    }

    fn wants_write(&self) -> bool {
        !self.out.is_empty() || self.s.wants_write()
    }
}

/// Drop consumed bytes once nothing ahead of the cursor is needed.
fn compact(r: &mut ReadSide) {
    if r.wire_off == 0 {
        return;
    }
    if r.wire_off == r.wire.len() {
        r.wire.clear();
    } else {
        #[cfg(test)]
        COMPACTED_BYTES.with(|count| count.set(count.get() + r.wire.len() - r.wire_off));
        r.wire.drain(..r.wire_off);
    }
    r.wire_off = 0;
}

/// Pull one chunk from the transport into `wire`. Returns bytes read, 0 at
/// EOF. Fallback for arbitrary `Read` carriers (e.g. Brook wss); native TCP
/// receives straight into the wire buffer through `fill_tcp`.
fn fill<Rd: Read + ?Sized>(r: &mut ReadSide, tcp: &mut Rd) -> io::Result<usize> {
    fill_using(r, |buf| tcp.read(buf))
}

fn fill_using(
    r: &mut ReadSide,
    mut read: impl FnMut(&mut [u8]) -> io::Result<usize>,
) -> io::Result<usize> {
    // Only compact when no half-decoded record is in flight, or the compact
    // would move bytes still needed.
    if r.awaiting.is_none() {
        compact(r);
    }
    let mut buf = [0u8; READ_CHUNK];
    let n = read(&mut buf)?;
    r.wire.extend_from_slice(&buf[..n]);
    Ok(n)
}

/// Native TCP can initialize `wire` directly. Avoid clearing a 64 KiB stack
/// buffer even for WouldBlock/short refills, and avoid copying it into `wire`.
fn fill_tcp(r: &mut ReadSide, tcp: &TcpStreamBox, may_wait: bool) -> io::Result<usize> {
    // Everything before wire_off has been consumed. An awaited payload is
    // represented by its length, not a pointer into that consumed prefix.
    compact(r);
    #[cfg(windows)]
    if r.wire.capacity() == 0 && !tcp.wait_for_input(may_wait)? {
        // Match the reference's readiness-before-growth ordering. An idle
        // first read, timeout or empty EOF needs no 64 KiB payload allocation.
        // Once allocated, steady-state receives still go straight into wire.
        return Ok(0);
    }
    let start = r.wire.len();
    // Reuse the existing allocation and its initialized partial record. A
    // small record never forces an extra full chunk on top of that prefix.
    r.wire.reserve(READ_CHUNK.saturating_sub(start).max(1));
    let spare = r.wire.spare_capacity_mut();
    let limit = spare.len().min(READ_CHUNK);
    let n = tcp.read_uninit(&mut spare[..limit], may_wait)?;
    assert!(n <= limit, "recv exceeded its provided buffer");
    // SAFETY: recv_tcp_uninit initializes exactly its returned prefix, bounded
    // by `limit`; start+limit is within this Vec's capacity. On error the Vec's
    // initialized length is unchanged. No uninitialized byte is made visible.
    unsafe { r.wire.set_len(start + n) };
    Ok(n)
}

/// Decode one record from `wire` if a whole one is there.
///
/// `Ok(Some(true))` decoded a payload into `plain`, `Ok(Some(false))` is a
/// clean end of stream, `Ok(None)` needs more bytes.
fn try_decode(r: &mut ReadSide) -> Result<Option<bool>, String> {
    if r.opener.is_none() {
        if r.wire.len() - r.wire_off < r.params.salt_len {
            return Ok(None);
        }
        let salt = r.wire[r.wire_off..r.wire_off + r.params.salt_len].to_vec();
        r.wire_off += r.params.salt_len;
        let subkey = r.params.subkey(&salt, true)?;
        // The declared-length bound is the family's read cap: SS refuses a
        // peer record larger than a chunk, while Brook's decryptor
        // (`sub_100110978`) accepts any authenticated length.
        let read_cap = r.params.read_cap;
        r.opener = Some(ss::Opener::with_len_width(
            Dispatch::by_name(&r.params.method, &subkey)?,
            read_cap,
            r.params.len_width,
        ));
    }
    let opener = r.opener.as_mut().expect("opener just built");

    if r.s2022_head {
        // `sub_100110978`'s `+115` arm: one non-length-framed record of
        // `key_len + 11` plaintext carries the response header; its
        // trailing u16 is the first chunk's declared length.
        let span = r.params.key_len + 11 + opener.length_record_len() - 2;
        if r.wire.len() - r.wire_off < span {
            compact(r);
            return Ok(None);
        }
        let mut head_rec = vec![0u8; span];
        head_rec.copy_from_slice(&r.wire[r.wire_off..r.wire_off + span]);
        r.wire_off += span;
        let pt = opener
            .open_raw(&head_rec)?
            .ok_or_else(|| "2022 response header failed authentication".to_string())?;
        let n = cipher::ss2022::response_head(&pt, r.params.key_len)? as usize;
        r.s2022_head = false;
        if n > r.params.read_cap {
            return Err(format!(
                "record of {n} bytes exceeds the {}-byte chunk limit",
                r.params.read_cap
            ));
        }
        // A zero first length falls through to the next framed record in
        // this same batch (`sub_100110978` skips `while (a1+168)`). It is
        // neither FIN nor a request for another transport read.
        if n != 0 {
            r.awaiting = Some(n);
        }
    }

    let n = match r.awaiting {
        Some(n) => n,
        None => {
            let len_len = opener.length_record_len();
            if r.wire.len() - r.wire_off < len_len {
                compact(r);
                return Ok(None);
            }
            // The opener authenticates the small length field on its stack.
            let start = r.wire_off;
            r.wire_off += len_len;
            let n = match opener.payload_len(&r.wire[start..start + len_len])? {
                ss::Record::Eof => 0,
                ss::Record::Payload(n) => n,
            };
            // A zero-length record still has an authenticated payload tag
            // (`sub_100110978`, a1+172 arm). Consume it before reporting FIN
            // so Snell's next member starts on the next record and nonce.
            r.awaiting = Some(n);
            r.skip = opener.take_skip();
            n
        }
    };

    if r.skip != 0 {
        let take = r.skip.min(r.wire.len() - r.wire_off);
        r.wire_off += take;
        r.skip -= take;
        if r.skip != 0 {
            compact(r);
            return Ok(None);
        }
    }

    let pay_len = opener.payload_record_len(n);
    if r.wire.len() - r.wire_off < pay_len {
        compact(r);
        return Ok(None);
    }
    // Move the record into the buffer that will hold its plaintext and decrypt
    // it there: one copy into reused capacity, and no per-record allocation.
    r.plain.clear();
    r.plain
        .extend_from_slice(&r.wire[r.wire_off..r.wire_off + pay_len]);
    r.wire_off += pay_len;
    match opener.payload_in_place(&mut r.plain)? {
        true => {}
        false => return Err("payload record failed authentication".into()),
    }
    r.off = 0;
    r.awaiting = None;
    // Keep the unread tail in place while decoding this batch. Compacting
    // after every record repeatedly moves the same remaining ciphertext;
    // the incomplete-record/refill path reclaims the prefix when needed.
    Ok(Some(n != 0))
}

/// `DLWSSBackend backendReadData:state:` (0x1001bd08c) transforms the
/// received batch and returns it. Batch records already received, but do
/// not wait for a future packet after producing bytes: a keep-alive peer
/// may need those bytes before it can send anything else.
fn read_plain(
    r: &mut ReadSide,
    out: &mut [u8],
    mut refill: impl FnMut(&mut ReadSide, bool) -> io::Result<usize>,
) -> io::Result<usize> {
    if out.is_empty() {
        return Ok(0);
    }
    if let Some(error) = r.pending_error.take() {
        return Err(error);
    }
    if r.read_eof {
        return Ok(0);
    }
    let mut copied = 0;
    loop {
        // This is a byte stream: crossing a record boundary fills the
        // caller's window and avoids stranding a tiny trailing record in
        // its own read/write. Datagram consumers use next_record/next_unit.
        let n = (out.len() - copied).min(r.plain.len() - r.off);
        out[copied..copied + n].copy_from_slice(&r.plain[r.off..r.off + n]);
        r.off += n;
        copied += n;
        if copied == out.len() {
            return Ok(copied);
        }
        match try_decode(r) {
            Ok(Some(true)) => continue,
            Ok(Some(false)) => {
                r.read_eof = true;
                return Ok(copied);
            }
            Ok(None) => {}
            Err(error) => return finish_read_error(r, copied, invalid(error), true),
        }
        // A refill after producing bytes must never block. Native TCP can
        // include bytes already queued in the kernel in the same batch.
        match refill(r, copied == 0) {
            Ok(0) => {
                if r.wire.len() == r.wire_off && r.awaiting.is_none() {
                    r.read_eof = true;
                    return Ok(copied);
                }
                return finish_read_error(
                    r,
                    copied,
                    invalid("stream ended inside a record".into()),
                    true,
                );
            }
            Ok(_) => {}
            Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                return if copied > 0 { Ok(copied) } else { Err(e) };
            }
            Err(e) if e.kind() == io::ErrorKind::Interrupted => continue,
            Err(e) => {
                let terminal = e.kind() != io::ErrorKind::TimedOut;
                return finish_read_error(r, copied, e, terminal);
            }
        }
    }
}

fn finish_read_error(
    r: &mut ReadSide,
    copied: usize,
    error: io::Error,
    terminal: bool,
) -> io::Result<usize> {
    if terminal {
        // Failed decryption may leave scratch bytes in `plain`. Retrying
        // after an error must never expose that unauthenticated buffer.
        r.plain.clear();
        r.off = 0;
        r.read_eof = true;
    }
    if copied == 0 {
        Err(error)
    } else {
        r.pending_error = Some(error);
        Ok(copied)
    }
}

impl Read for SsStream {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        if out.is_empty() {
            return Ok(0);
        }
        let mut r = self.r.lock().expect("read side");
        read_plain(&mut r, out, |r, may_block| {
            fill_tcp(r, &self.tcp, may_block)
        })
    }
}

/// Push queued ciphertext. A partial write keeps the tail rather than losing a
/// record that only half fits. Generic over `Write` so `&TcpStream` - which
/// implements `Write` - can be used from `&self` methods without cloning the
/// socket.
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

impl Write for SsStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        let mut guard = self.w.lock().expect("write side");
        // Through a direct reference so the sealer and the queue can be
        // borrowed at the same time.
        let w: &mut WriteSide = &mut guard;
        // Anything still queued goes first. If it cannot, the caller keeps its
        // plaintext (the F5 layer retains it) and the order is preserved.
        if !w.out.is_empty() {
            write_pending(&mut self.tcp, &mut w.out, &mut w.out_off)?;
            if !w.out.is_empty() {
                return Ok(0);
            }
        }
        let mut off = 0usize;
        if !w.salt_sent {
            off = emit_first(w, buf)?;
        }
        // `backendWriteData:` (0x1001bce04) reserves output for the whole
        // input, then `sub_100110228` splits it at 0x3fff. Preserve that
        // batching and hand the resulting ciphertext to the socket once.
        while off < buf.len() {
            let n = (buf.len() - off).min(w.sealer.cap());
            w.sealer
                .seal_record_into(&buf[off..off + n], &mut w.out)
                .map_err(invalid)?;
            off += n;
        }
        write_pending(&mut self.tcp, &mut w.out, &mut w.out_off)?;
        // The plaintext is ours now: the ciphertext is queued or already gone.
        Ok(off)
    }

    fn flush(&mut self) -> io::Result<()> {
        let mut guard = self.w.lock().expect("write side");
        let w: &mut WriteSide = &mut guard;
        write_pending(&mut self.tcp, &mut w.out, &mut w.out_off)
    }
}

impl Stream for SsStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(SsStream {
            tcp: self.tcp.try_clone()?,
            w: Arc::clone(&self.w),
            r: Arc::clone(&self.r),
        }))
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.tcp.set_nonblocking(on)
    }

    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        let queued = self.w.lock().map(|w| !w.out.is_empty()).unwrap_or(false);
        self.tcp.poll_events(readable, writable || queued)
    }

    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> io::Result<()> {
        let queued = self.w.lock().map(|w| !w.out.is_empty()).unwrap_or(false);
        self.tcp.poll_stream_set(out, readable, writable || queued)
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        // The framing is ours; the descriptor is the node's socket, and that is
        // what a poll loop has to watch.
        self.tcp.poll_socket()
    }

    fn wants_write(&self) -> bool {
        // A record that only half fitted the send buffer is queued here, so the
        // poll loop must keep asking for writability until it drains.
        match self.w.lock() {
            Ok(w) => !w.out.is_empty(),
            Err(_) => false,
        }
    }

    fn shutdown_write(&self) -> io::Result<()> {
        // Tell the peer this is a clean end rather than a cut: a zero-length
        // record, then the FIN. Only if the salt went out, or the peer would
        // read a record before the key that decrypts it. The record is queued
        // once; a retried call drains rather than re-sealing.
        let mut guard = self
            .w
            .lock()
            .map_err(|_| io::Error::other("ss write side poisoned"))?;
        let w: &mut WriteSide = &mut guard;
        if w.salt_sent && !w.eof_sent {
            let eof = w.sealer.seal_eof().map_err(invalid)?;
            w.out.extend_from_slice(&eof);
            w.eof_sent = true;
        }
        write_pending(&mut &self.tcp, &mut w.out, &mut w.out_off)?;
        if !w.out.is_empty() {
            // Ciphertext (possibly the eof record itself) is still queued.
            // The FIN must not pass it: report WouldBlock so the poll loop
            // retries once writability drains the queue.
            return Err(io::ErrorKind::WouldBlock.into());
        }
        // The socket stays in the event loop's non-blocking mode; shutdown is
        // a pure control operation and works in either mode.
        self.tcp.shutdown_write()
    }

    fn kill(&self) -> io::Result<()> {
        // Flow death, not a half-close: drop both directions on the wire so
        // the sibling pump parked in a read on the duplicated half wakes.
        self.tcp.kill()
    }

    fn set_read_timeout(&self, d: Option<std::time::Duration>) -> io::Result<()> {
        self.tcp.set_read_timeout(d)
    }
}

/// The same record layer over an arbitrary `Stream` transport — a TLS session
/// for backends whose obfs wraps the stream inside TLS (Brook `wss`), where
/// `SsStream`'s bare `TcpStream` cannot reach. The sides, queue, and decoder
/// are `SsStream`'s unchanged; only the carrier differs.
pub(crate) struct RecordStream {
    /// The transport is mutex-guarded: `Stream`'s `&self` methods (dup,
    /// shutdown, nonblocking) reach it through the lock, the same way
    /// `SsStream`'s directions share one `TcpStream` handle.
    io: Arc<Mutex<Box<dyn Stream>>>,
    w: Arc<Mutex<WriteSide>>,
    r: Arc<Mutex<ReadSide>>,
}

impl RecordStream {
    /// Key both directions of an already-connected transport. The fresh salt
    /// is generated here, exactly as `SsStream::open_with` does after its
    /// connect.
    pub(crate) fn over(io: Box<dyn Stream>, params: Params) -> io::Result<RecordStream> {
        let mut salt = vec![0u8; params.salt_len];
        getrandom::fill(&mut salt).map_err(|e| io::Error::other(e.to_string()))?;
        let subkey = params.subkey(&salt, false).map_err(invalid)?;
        let sealer = ss::Sealer::with_len_width(
            Dispatch::by_name(&params.method, &subkey).map_err(invalid)?,
            salt,
            params.cap,
            params.len_width,
        );
        let s2022_head = params.s2022.is_some();
        let s2022 = params.s2022.clone();
        let prefix = params.prefix;
        Ok(RecordStream {
            io: Arc::new(Mutex::new(io)),
            w: Arc::new(Mutex::new(WriteSide {
                sealer,
                salt_sent: false,
                s2022,
                prefix,
                out: Vec::new(),
                out_off: 0,
                eof_sent: false,
            })),
            r: Arc::new(Mutex::new(ReadSide {
                params,
                opener: None,
                wire: Vec::new(),
                wire_off: 0,
                awaiting: None,
                s2022_head,
                skip: 0,
                plain: Vec::new(),
                off: 0,
                read_eof: false,
                pending_error: None,
            })),
        })
    }

    /// Push already-received bytes into the read side — see `SsStream::seed_read`.
    pub(crate) fn seed_read(&mut self, bytes: &[u8]) {
        let mut r = self.r.lock().expect("read side");
        r.wire.extend_from_slice(bytes);
    }

    /// `SsStream::send_datagram` on this transport.
    pub(crate) fn send_datagram(&mut self, mut data: &[u8]) -> io::Result<()> {
        let mut guard = self.w.lock().expect("write side");
        let w: &mut WriteSide = &mut guard;
        let mut io = self.io.lock().expect("transport");
        write_pending(&mut **io, &mut w.out, &mut w.out_off)?;
        if !w.salt_sent {
            let consumed = emit_first(w, data)?;
            data = &data[consumed..];
        }
        if data.is_empty() {
            if w.s2022.is_none() {
                w.sealer
                    .seal_record_into(&[], &mut w.out)
                    .map_err(invalid)?;
            }
        } else {
            for chunk in data.chunks(w.sealer.cap()) {
                w.sealer
                    .seal_record_into(chunk, &mut w.out)
                    .map_err(invalid)?;
            }
        }
        write_pending(&mut **io, &mut w.out, &mut w.out_off)
    }

    /// `SsStream::next_record` on this transport.
    pub(crate) fn next_record(&mut self, out: &mut [u8]) -> io::Result<usize> {
        let mut r = self.r.lock().expect("read side");
        let mut io = self.io.lock().expect("transport");
        loop {
            match try_decode(&mut r).map_err(invalid)? {
                Some(true) => {
                    let n = r.plain.len() - r.off;
                    if n > out.len() {
                        r.awaiting = None;
                        return Err(invalid(format!(
                            "record of {n} bytes does not fit the {}-byte datagram buffer",
                            out.len()
                        )));
                    }
                    out[..n].copy_from_slice(&r.plain[r.off..]);
                    r.off = r.plain.len();
                    return Ok(n);
                }
                Some(false) => return Ok(0),
                None => {}
            }
            match fill(&mut r, &mut **io) {
                Ok(0) => {
                    if r.wire.len() == r.wire_off && r.awaiting.is_none() {
                        return Ok(0);
                    }
                    return Err(invalid("stream ended inside a record".into()));
                }
                Ok(_) => {}
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    return Err(io::ErrorKind::WouldBlock.into());
                }
                Err(e) => return Err(e),
            }
        }
    }
}

/// `sub_157B80`-level granularity: `next_record` flattens a payload record,
/// the empty-record FIN marker, and transport EOF into the same `Ok(0)` —
/// the snell session pump has to tell them apart.
pub(crate) enum RecordUnit {
    /// A non-empty record's plaintext.
    Data(Vec<u8>),
    /// `ss::Record::Eof` — the zero-length record a member close emits.
    Fin,
    /// Transport EOF with no pending bytes.
    Eof,
}

impl RecordStream {
    /// `dup` without the `dyn` erasure — the snell session pump owns a
    /// second socket handle that shares the ciphered `w`/`r` sides.
    pub(crate) fn dup_inner(&self) -> io::Result<RecordStream> {
        Ok(RecordStream {
            io: Arc::new(Mutex::new(self.io.lock().expect("transport").dup()?)),
            w: Arc::clone(&self.w),
            r: Arc::clone(&self.r),
        })
    }

    /// `next_record` with the three ends kept distinct for the session layer.
    pub(crate) fn next_unit(&mut self) -> io::Result<RecordUnit> {
        let mut r = self.r.lock().expect("read side");
        let mut io = self.io.lock().expect("transport");
        loop {
            match try_decode(&mut r).map_err(invalid)? {
                Some(true) => {
                    let data = r.plain[r.off..].to_vec();
                    r.off = r.plain.len();
                    return Ok(RecordUnit::Data(data));
                }
                Some(false) => return Ok(RecordUnit::Fin),
                None => {}
            }
            match fill(&mut r, &mut **io) {
                Ok(0) => {
                    if r.wire.len() == r.wire_off && r.awaiting.is_none() {
                        return Ok(RecordUnit::Eof);
                    }
                    return Err(invalid("stream ended inside a record".into()));
                }
                Ok(_) => {}
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    return Err(io::ErrorKind::WouldBlock.into());
                }
                Err(e) => return Err(e),
            }
        }
    }
}

impl Read for RecordStream {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        if out.is_empty() {
            return Ok(0);
        }
        let mut r = self.r.lock().expect("read side");
        // Decoding buffered records needs no carrier lock. Only a refill
        // reaches the shared TLS/mux transport; the write side can progress
        // independently while this side authenticates its buffered data.
        read_plain(&mut r, out, |r, may_block| {
            if !may_block {
                return Err(io::ErrorKind::WouldBlock.into());
            }
            fill(r, &mut **self.io.lock().expect("transport"))
        })
    }
}

impl Write for RecordStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        let mut guard = self.w.lock().expect("write side");
        let w: &mut WriteSide = &mut guard;
        let mut io = self.io.lock().expect("transport");
        if !w.out.is_empty() {
            write_pending(&mut **io, &mut w.out, &mut w.out_off)?;
            if !w.out.is_empty() {
                return Ok(0);
            }
        }
        let mut off = 0usize;
        if !w.salt_sent {
            off = emit_first(w, buf)?;
        }
        while off < buf.len() {
            let n = (buf.len() - off).min(w.sealer.cap());
            w.sealer
                .seal_record_into(&buf[off..off + n], &mut w.out)
                .map_err(invalid)?;
            off += n;
        }
        write_pending(&mut **io, &mut w.out, &mut w.out_off)?;
        Ok(off)
    }

    fn flush(&mut self) -> io::Result<()> {
        let mut guard = self.w.lock().expect("write side");
        let w: &mut WriteSide = &mut guard;
        let mut io = self.io.lock().expect("transport");
        write_pending(&mut **io, &mut w.out, &mut w.out_off)?;
        io.flush()
    }
}

impl Stream for RecordStream {
    // Framing preserves the underlying transport's scheduling constraint.
    fn shareable_across_threads(&self) -> bool {
        self.io
            .lock()
            .expect("transport")
            .shareable_across_threads()
    }

    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(RecordStream {
            io: Arc::new(Mutex::new(self.io.lock().expect("transport").dup()?)),
            w: Arc::clone(&self.w),
            r: Arc::clone(&self.r),
        }))
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.io.lock().expect("transport").set_nonblocking(on)
    }

    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        let queued = self.w.lock().map(|w| !w.out.is_empty()).unwrap_or(false);
        self.io
            .lock()
            .expect("transport")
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
            .expect("transport")
            .poll_stream_set(out, readable, writable || queued)
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.io.lock().expect("transport").poll_socket()
    }

    fn wants_write(&self) -> bool {
        let queued = match self.w.lock() {
            Ok(w) => !w.out.is_empty(),
            Err(_) => false,
        };
        queued || self.io.lock().expect("transport").wants_write()
    }

    fn shutdown_write(&self) -> io::Result<()> {
        let mut guard = self
            .w
            .lock()
            .map_err(|_| io::Error::other("record write side poisoned"))?;
        let w: &mut WriteSide = &mut guard;
        if w.salt_sent && !w.eof_sent {
            let eof = w.sealer.seal_eof().map_err(invalid)?;
            w.out.extend_from_slice(&eof);
            w.eof_sent = true;
        }
        let mut io = self.io.lock().expect("transport");
        write_pending(&mut **io, &mut w.out, &mut w.out_off)?;
        if !w.out.is_empty() {
            return Err(io::ErrorKind::WouldBlock.into());
        }
        io.shutdown_write()
    }

    fn kill(&self) -> io::Result<()> {
        self.io.lock().expect("transport").kill()
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::socks::decode_addr;
    use std::net::{SocketAddr, TcpListener};
    use std::time::Duration;

    fn node(host: &str, port: u16) -> Server {
        Server {
            kind: "Shadowsocks".into(),
            host: host.into(),
            port,
            password: "shadowcore-interop".into(),
            // The script runs this per cipher family.
            method: std::env::var("SHADOWCORE_SS_METHOD").unwrap_or_else(|_| "aes-256-gcm".into()),
            forward: false,
            tls: false,
            sni: String::new(),
            cert: String::new(),
            ..Default::default()
        }
    }

    #[test]
    fn the_registry_builds_it_and_refuses_bad_configurations() {
        let b = new(&node("127.0.0.1", 8388)).expect("build");
        assert_eq!(b.name(), "Shadowsocks");

        // An unknown method is a configuration error, not a silent default.
        let mut s = node("127.0.0.1", 8388);
        s.method = "rc4-md5".into();
        assert!(new(&s).err().expect("refused").contains("unsupported"));

        // Missing host or port is refused up front rather than at dial time.
        assert!(new(&node("", 8388)).is_err());
        assert!(new(&node("127.0.0.1", 0)).is_err());

        // An empty method means the SS default.
        let mut s = node("127.0.0.1", 8388);
        s.method = String::new();
        assert!(new(&s).is_ok());
    }

    /// `forwardBuffer:payload:` picks two different address encoders: UoT v2
    /// requests go through `sub_1000C1C14` (std SOCKS atyp 1/3/4) while v1
    /// frames carry `sub_1000C1CF4` (mapped atyp 0/1/2). Pin both alphabets
    /// across every address family.
    #[test]
    fn uot_address_alphabets_split_by_version() {
        use crate::socks::encode_addr_parts;

        // v2 → std atyp: v4=1, dom=3, v6=4.
        assert_eq!(
            encode_addr_parts("8.8.4.4", 53).unwrap(),
            [1u8, 8, 8, 4, 4, 0, 53]
        );
        assert_eq!(
            encode_addr_parts("dns.test", 443).unwrap(),
            [&[3u8, 8][..], b"dns.test", &[1u8, 187]].concat()
        );
        let a = encode_addr_parts("2001:db8::1", 853).unwrap();
        assert_eq!(a.len(), 1 + 16 + 2);
        assert_eq!(a[0], 4);
        assert_eq!(u16::from_be_bytes([a[17], a[18]]), 853);

        // v1 → mapped atyp: v4=0, dom=2, v6=1.
        assert_eq!(uot_addr("8.8.4.4", 53).unwrap(), [0u8, 8, 8, 4, 4, 0, 53]);
        assert_eq!(
            uot_addr("dns.test", 443).unwrap(),
            [&[2u8, 8][..], b"dns.test", &[1u8, 187]].concat()
        );
        let a = uot_addr("2001:db8::1", 853).unwrap();
        assert_eq!(a.len(), 1 + 16 + 2);
        assert_eq!(a[0], 1);
        assert_eq!(u16::from_be_bytes([a[17], a[18]]), 853);
    }

    /// `handshakeBuffer:`'s padding arm: `len16 ‖ arc4random_uniform(0x384)`
    /// lands right behind the address; the flag off leaves it untouched.
    #[test]
    fn the_padding_flag_appends_a_bounded_random_pad() {
        let mut srv = node("127.0.0.1", 8388);
        srv.padding = true;
        let mut head = vec![1u8, 127, 0, 0, 1, 0, 80];
        handshake_padding(&srv, &mut head);
        let n = u16::from_be_bytes([head[7], head[8]]) as usize;
        assert!(n < 0x384, "the 0x384 bound: {n}");
        assert_eq!(head.len(), 7 + 2 + n);

        srv.padding = false;
        let mut head = vec![3u8];
        handshake_padding(&srv, &mut head);
        assert_eq!(head, [3]);
    }

    #[test]
    fn ss2022_address_only_open_has_nonempty_padding() {
        let mut srv = node("127.0.0.1", 8388);
        srv.method = "2022-blake3-aes-256-gcm".into();
        for host in ["127.0.0.1", "::1", "example.com"] {
            let address = encode_addr_parts(host, 443).unwrap();
            let mut header = address.clone();
            handshake_padding(&srv, &mut header);
            assert_eq!(&header[..address.len()], address);
            let pad =
                u16::from_be_bytes([header[address.len()], header[address.len() + 1]]) as usize;
            assert!((1..0x384).contains(&pad));
            assert_eq!(header.len(), address.len() + 2 + pad);
        }
    }

    /// `sub_100110228`'s `+115` arm seals the whole first payload as ONE
    /// record whose length truncates into the head's u16; our writer caps
    /// at u16::MAX so the stream stays decodable and the tail flows on as
    /// ordinary records. The classic arm emits the bare salt.
    #[test]
    fn the_first_write_bounds_the_2022_record_at_u16() {
        let psk = [9u8; 32];
        let keys = Arc::new(cipher::ss2022::parse_password(
            &crate::ssr::base64_encode(&psk),
            32,
            "2022-blake3-aes-256-gcm",
        ));
        let salt = vec![0x5Au8; 32];
        let subkey = cipher::ss2022::session_subkey(&keys.psk, &salt, 32);
        let side = |s2022: Option<Arc<cipher::ss2022::Keys>>| WriteSide {
            sealer: ss::Sealer::with_cap(
                Dispatch::by_name("2022-blake3-aes-256-gcm", &subkey).unwrap(),
                salt.clone(),
                ss::MAX_CHUNK,
            ),
            salt_sent: false,
            s2022,
            prefix: None,
            out: Vec::new(),
            out_off: 0,
            eof_sent: false,
        };

        // Over the boundary: the head declares 65535 and the rest is the
        // caller's ordinary records.
        let mut w = side(Some(keys));
        let consumed = emit_first(&mut w, &vec![7u8; u16::MAX as usize + 5]).unwrap();
        assert_eq!(consumed, u16::MAX as usize);
        assert!(w.salt_sent);
        // salt32 ‖ seal(hdr 11B) ‖ seal(65535B)
        assert_eq!(w.out.len(), 32 + 27 + 65551);

        // Empty still emits `salt ‖ seal(hdr len16=0) ‖ seal(∅)`.
        let mut w = side(Some(Arc::new(cipher::ss2022::parse_password(
            &crate::ssr::base64_encode(&[9u8; 32]),
            32,
            "2022-blake3-aes-256-gcm",
        ))));
        assert_eq!(emit_first(&mut w, &[]).unwrap(), 0);
        assert_eq!(w.out.len(), 32 + 27 + 16);

        // No `+115` keys — the classic arm is the bare salt, nothing read.
        let mut w = side(None);
        assert_eq!(emit_first(&mut w, b"anything").unwrap(), 0);
        assert_eq!(w.out.len(), 32);
    }

    /// The obfs table from `backendConnectWithHost`: the recognized names
    /// build, anything else is a configuration error. The TLS names also
    /// build without `cert` — PacketTunnel verifies against public roots.
    #[test]
    fn the_registry_validates_the_obfs_name() {
        for obfs in [
            "http",
            "cdn",
            "h1",
            "httpupgrade",
            "tls",
            "websocket",
            "ws",
            "wss",
            "ssl",
        ] {
            let mut s = node("127.0.0.1", 8388);
            s.obfs = obfs.into();
            assert!(new(&s).is_ok(), "{obfs} must build");
        }
        let mut s = node("127.0.0.1", 8388);
        s.obfs = "mptcp".into();
        assert!(new(&s).err().expect("refused").contains("obfs"));
    }

    /// `sub_100110228`'s `+114` first write: `v6+8` (the X25519 ephemeral
    /// public key) rides before the salt, then ordinary framed records.
    #[test]
    fn emit_first_writes_the_114_prefix_before_the_salt() {
        let subkey = vec![1u8; 32];
        let mut w = WriteSide {
            sealer: ss::Sealer::with_len_width(
                Dispatch::by_name("aes-256-gcm", &subkey).unwrap(),
                vec![0x5Au8; 32],
                ss::MAX_CHUNK,
                4,
            ),
            salt_sent: false,
            s2022: None,
            prefix: Some([0xEE; 32]),
            out: Vec::new(),
            out_off: 0,
            eof_sent: false,
        };
        assert_eq!(emit_first(&mut w, b"anything").unwrap(), 0);
        assert_eq!(w.out.len(), 32 + 32);
        assert_eq!(&w.out[..32], &[0xEE; 32]);
        assert_eq!(&w.out[32..], &[0x5A; 32]);
        // Once the salt is out the prefix is not repeated.
        w.out.clear();
        assert_eq!(emit_first(&mut w, b"x").unwrap(), 0);
        assert!(w.out.is_empty() || w.salt_sent);
    }

    /// `Ss::new` + `params()` for a 64-hex password pick the `Ps` kx
    /// recipe, four-byte lengths and the ephemeral prefix — while a
    /// non-hex 64-char password still takes `EVP_BytesToKey`.
    #[test]
    fn a_64_hex_password_selects_the_114_params() {
        let mut srv = node("127.0.0.1", 8388);
        srv.password = "ab".repeat(32);
        let pk = ss::hex_key(srv.password.as_bytes(), 32).unwrap();
        let b = Shadowsocks {
            srv: srv.clone(),
            master: pk.to_vec(),
            method: "aes-256-gcm".into(),
            key_len: 32,
            s2022: None,
            hex_pk: Some(pk),
            h2_pool: crate::backend::H2Pool::new(&srv),
            kcp_sessions: Mutex::new(Vec::new()),
            cloak_sessions: Mutex::new(Vec::new()),
            gost_sessions: Mutex::new(Vec::new()),
        };
        let p = b.params();
        assert!(matches!(p.subkey, Subkey::Ps { .. }), "kx recipe selected");
        assert_eq!(p.len_width, 4);
        assert!(p.prefix.is_some(), "the ephemeral pk prefix is queued");

        // A 64-char non-hex password is ordinary KDF input, not a key.
        srv.password = "x!".repeat(32);
        assert!(ss::hex_key(srv.password.as_bytes(), 32).is_none());
    }

    /// `SsHexUdpLayer` on the wire: the first datagram leads with the 32
    /// zeroed `v6+8` slot then `[salt][sealed]`; later datagrams drop the
    /// prefix and rotate the salt; the response has no prefix at all.
    #[test]
    fn the_hex_udp_layer_prefixes_only_the_first_datagram() {
        let mut srv = node("127.0.0.1", 8388);
        srv.method = "aes-256-gcm".into();
        srv.password = "0123456789abcdef".repeat(4);
        let mut l = udp_layer(&srv).expect("hex udp layer");

        let p1 = l.encrypt(b"one", "1.2.3.4", 53).unwrap();
        assert_eq!(&p1[..32], &[0u8; 32], "first datagram carries v6+8");
        // salt follows the scratch: 32 more bytes then the seal+tag.
        assert_eq!(p1.len(), 32 + 32 + (7 + 3) + 16);

        let p2 = l.encrypt(b"two", "1.2.3.4", 53).unwrap();
        assert_eq!(p2.len(), 32 + (7 + 3) + 16, "later datagrams drop it");
        assert_ne!(&p2[..32], &p1[32..64], "each datagram re-salts");

        // The response wire shape is plain `[salt][sealed]` — round-trip
        // the second packet through the same layer's decrypt.
        let plain = l.decrypt(&p2).expect("open response");
        assert_eq!(plain, b"two");
    }

    /// End-to-end +114 TCP: the client sends `[eph_pk][salt][records]`;
    /// a manual "server" completes `crypto_kx` and opens the stream —
    /// the same kx the real peer does.
    #[test]
    fn the_114_tcp_stream_kx_round_trips() {
        use blake2::Digest as _;
        use x25519_dalek::{PublicKey, StaticSecret};

        let server_sk = StaticSecret::from([0x42u8; 32]);
        let server_pk = PublicKey::from(&server_sk);
        let (client, mut server) = connected_pair();

        let h = ss::HexKeys::tcp(server_pk.as_bytes());
        let params = Params {
            master: server_pk.as_bytes().to_vec(),
            method: "aes-256-gcm".into(),
            key_len: 32,
            salt_len: 32,
            cap: ss::MAX_CHUNK,
            read_cap: ss::MAX_CHUNK,
            subkey: Subkey::Ps {
                enc: h.enc,
                dec: h.dec,
            },
            s2022: None,
            len_width: 4,
            prefix: Some(h.prefix),
        };
        let mut st = SsStream::with_tcp(client, params).unwrap();
        st.write_all(b"hello 114").unwrap();

        // The server reads the ephemeral key, the salt, then records.
        let mut eph = [0u8; 32];
        server.read_exact(&mut eph).unwrap();
        let mut salt = [0u8; 32];
        server.read_exact(&mut salt).unwrap();

        let q = server_sk.diffie_hellman(&PublicKey::from(eph));
        let mut h = blake2::Blake2b512::new();
        h.update(q.as_bytes());
        h.update(eph);
        h.update(server_pk.as_bytes());
        let okm = h.finalize();
        // The server decrypts the client's tx direction: ikm = okm[32..].
        let key = ss::subkey_label(&salt, &okm[32..], b"ps-subkey", 32).unwrap();
        let mut op = ss::Opener::with_len_width(
            Dispatch::by_name("aes-256-gcm", &key).unwrap(),
            ss::MAX_CHUNK,
            4,
        );
        let mut len_rec = vec![0u8; op.length_record_len()];
        server.read_exact(&mut len_rec).unwrap();
        let n = match op.payload_len(&len_rec).unwrap() {
            ss::Record::Payload(n) => n,
            ss::Record::Eof => panic!("first record was EOF"),
        };
        assert_eq!(op.take_skip(), 0);
        let mut pay = vec![0u8; op.payload_record_len(n)];
        server.read_exact(&mut pay).unwrap();
        assert_eq!(op.payload(&pay).unwrap(), b"hello 114");
    }

    fn connected_pair() -> (TcpStream, TcpStream) {
        let l = TcpListener::bind("127.0.0.1:0").expect("bind");
        let addr: SocketAddr = l.local_addr().unwrap();
        let c = TcpStream::connect(addr).unwrap();
        let (s, _) = l.accept().unwrap();
        (c, s)
    }

    /// A remote that stays idle must not retain the read pump after the
    /// sibling closes the whole SS flow. Close the peer even on failure
    /// so this regression cannot leave a detached blocking read behind.
    #[test]
    fn audit_ss_kill_wakes_a_parked_duplicate() {
        let (client, server) = connected_pair();
        client
            .set_read_timeout(Some(crate::testscale::dur_secs(2)))
            .unwrap();
        let stream = test_stream(&[9u8; 32], &[5u8; 32], client);
        let mut reader = stream.dup().unwrap();
        let (entered_tx, entered_rx) = std::sync::mpsc::channel();
        let (done_tx, done_rx) = std::sync::mpsc::channel();
        let worker = std::thread::spawn(move || {
            entered_tx.send(()).unwrap();
            let _ = done_tx.send(reader.read(&mut [0u8; 32]));
        });
        entered_rx
            .recv_timeout(crate::testscale::dur_secs(2))
            .unwrap();
        std::thread::sleep(Duration::from_millis(50));
        stream.kill().unwrap();
        let wake = done_rx.recv_timeout(crate::testscale::dur_ms(250));
        let _ = server.shutdown(Shutdown::Both);
        worker.join().unwrap();
        assert!(
            wake.is_ok(),
            "SS kill did not wake its parked read: {wake:?}"
        );
        assert!(matches!(wake.unwrap(), Ok(0) | Err(_)));
    }

    fn reply_records(key: &[u8], payloads: &[&[u8]], eof: bool) -> Vec<u8> {
        let salt = vec![0x37; key.len()];
        let subkey = ss::subkey(key, &salt, key.len()).unwrap();
        let mut sealer = ss::Sealer::new(
            Dispatch::by_name("aes-256-gcm", &subkey).unwrap(),
            salt.clone(),
        );
        let mut wire = salt;
        for payload in payloads {
            sealer.seal_record_into(payload, &mut wire).unwrap();
        }
        if eof {
            wire.extend_from_slice(&sealer.seal_eof().unwrap());
        }
        wire
    }

    /// The peer keeps the connection open while waiting for the client's
    /// next request. Already authenticated bytes must be returned without
    /// waiting for another packet or for the caller's buffer to fill.
    #[test]
    fn ss_batched_read_returns_a_short_reply_on_an_open_socket() {
        let (client, _server) = connected_pair();
        client
            .set_read_timeout(Some(crate::testscale::dur_ms(100)))
            .unwrap();
        let key = [9u8; 32];
        let mut stream = test_stream(&key, &[5u8; 32], client);
        stream.seed_read(&reply_records(&key, &[b"pong"], false));
        let mut out = [0u8; 32 * 1024];
        let n = stream.read(&mut out).expect("return the buffered reply");
        assert_eq!(&out[..n], b"pong");
    }

    #[test]
    fn ss_batched_read_includes_records_already_queued_on_the_socket() {
        let (client, mut server) = connected_pair();
        client
            .set_read_timeout(Some(crate::testscale::dur_ms(100)))
            .unwrap();
        let key = [9u8; 32];
        let mut stream = test_stream(&key, &[5u8; 32], client);
        let wire = reply_records(&key, &[b"first", b"second"], false);
        let first_end = 32 + 2 + 16 + b"first".len() + 16;
        stream.seed_read(&wire[..first_end]);
        server.write_all(&wire[first_end..]).unwrap();
        let fd = stream.tcp.poll_socket().unwrap();
        assert!(crate::poller::poll_one(fd, crate::poller::POLLIN, 2000).unwrap() > 0);
        assert!(crate::poller::queued_tcp_bytes(fd).unwrap() > 0);
        let mut out = [0u8; 1024];
        let n = stream
            .read(&mut out)
            .expect("drain both received records, then return");
        assert_eq!(&out[..n], b"firstsecond");
    }

    /// A deterministic transport sentinel: an extra read is the attempted
    /// wait for the next request. This also verifies batching across two
    /// locally available records on arbitrary (e.g. TLS) transports.
    #[test]
    fn ss_batched_record_read_does_not_wait_after_buffered_records() {
        use std::sync::atomic::{AtomicUsize, Ordering};

        struct WaitForRequest(Arc<AtomicUsize>);
        impl Read for WaitForRequest {
            fn read(&mut self, _: &mut [u8]) -> io::Result<usize> {
                self.0.fetch_add(1, Ordering::Relaxed);
                Err(io::Error::new(
                    io::ErrorKind::TimedOut,
                    "peer is waiting for the next request",
                ))
            }
        }
        impl Write for WaitForRequest {
            fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
                Ok(buf.len())
            }
            fn flush(&mut self) -> io::Result<()> {
                Ok(())
            }
        }
        impl Stream for WaitForRequest {
            fn dup(&self) -> io::Result<Box<dyn Stream>> {
                Err(io::ErrorKind::Unsupported.into())
            }
        }

        let reads = Arc::new(AtomicUsize::new(0));
        let params = params_for("aes-256-gcm", "short-reply").unwrap();
        let wire = reply_records(&params.master, &[b"first", b"second"], false);
        let mut stream =
            RecordStream::over(Box::new(WaitForRequest(reads.clone())), params).unwrap();
        stream.seed_read(&wire);
        let mut out = [0u8; 32 * 1024];
        let n = stream.read(&mut out).expect("return all buffered records");
        assert_eq!(&out[..n], b"firstsecond");
        assert_eq!(reads.load(Ordering::Relaxed), 0, "no extra transport read");
        assert_eq!(
            stream.read(&mut out).unwrap_err().kind(),
            io::ErrorKind::TimedOut
        );
        assert_eq!(reads.load(Ordering::Relaxed), 1);
    }

    #[test]
    fn ss_batched_eof_is_retained_after_delivering_a_short_reply() {
        let (client, _server) = connected_pair();
        client
            .set_read_timeout(Some(crate::testscale::dur_ms(100)))
            .unwrap();
        let key = [9u8; 32];
        let mut stream = test_stream(&key, &[5u8; 32], client);
        stream.seed_read(&reply_records(&key, &[b"last reply"], true));
        let mut out = [0u8; 1024];
        let n = stream.read(&mut out).unwrap();
        assert_eq!(&out[..n], b"last reply");
        // The FIN record was consumed in the same batch, but TCP is still
        // open. Repeated reads must not wait on that socket again.
        assert_eq!(stream.read(&mut out).unwrap(), 0);
        assert_eq!(stream.read(&mut out).unwrap(), 0);
    }

    #[test]
    fn ss_batched_short_reply_preserves_the_partial_next_record() {
        let (client, _server) = connected_pair();
        let key = [9u8; 32];
        let mut stream = test_stream(&key, &[5u8; 32], client);
        stream
            .set_read_timeout(Some(crate::testscale::dur_ms(250)))
            .unwrap();
        stream.set_nonblocking(true).unwrap();
        let wire = reply_records(&key, &[b"first", b"second"], false);
        let split = wire.len() - 3;
        stream.seed_read(&wire[..split]);
        let mut out = [0u8; 1024];
        let n = stream.read(&mut out).unwrap();
        assert_eq!(&out[..n], b"first");
        assert_eq!(
            stream.read(&mut out).unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        stream.seed_read(&wire[split..]);
        let n = stream.read(&mut out).unwrap();
        assert_eq!(&out[..n], b"second");
        assert_eq!(
            stream.read(&mut out).unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
    }

    #[cfg(windows)]
    #[test]
    fn ss_native_initial_wait_does_not_allocate_a_wire_buffer() {
        let (client, mut peer) = connected_pair();
        let stream = test_stream(&[9u8; 32], &[5u8; 32], client);
        stream
            .set_read_timeout(Some(crate::testscale::dur_ms(20)))
            .unwrap();
        let mut state = stream.r.lock().unwrap();
        assert_eq!(state.wire.capacity(), 0);
        assert_eq!(
            fill_tcp(&mut state, &stream.tcp, false).unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
        assert_eq!(state.wire.capacity(), 0, "idle poll must not allocate wire");
        assert_eq!(
            fill_tcp(&mut state, &stream.tcp, true).unwrap_err().kind(),
            io::ErrorKind::TimedOut
        );
        assert_eq!(
            state.wire.capacity(),
            0,
            "timed-out wait must not allocate wire"
        );

        stream
            .tcp
            .set_read_timeout(Some(crate::testscale::dur_secs(2)))
            .unwrap();
        let wire = reply_records(&[9u8; 32], &[b"first reply"], false);
        peer.write_all(&wire).unwrap();
        peer.shutdown(Shutdown::Write).unwrap();
        while state.wire.len() < wire.len() {
            assert!(fill_tcp(&mut state, &stream.tcp, true).unwrap() > 0);
        }
        assert_eq!(state.wire, wire, "peek must preserve the leading salt byte");
        assert_eq!(fill_tcp(&mut state, &stream.tcp, true).unwrap(), 0);

        let (client, peer) = connected_pair();
        let empty = test_stream(&[9u8; 32], &[5u8; 32], client);
        empty
            .set_read_timeout(Some(crate::testscale::dur_secs(2)))
            .unwrap();
        peer.shutdown(Shutdown::Write).unwrap();
        let mut state = empty.r.lock().unwrap();
        assert_eq!(fill_tcp(&mut state, &empty.tcp, true).unwrap(), 0);
        assert_eq!(state.wire.capacity(), 0, "empty EOF must not allocate wire");
    }

    #[test]
    fn ss_native_refill_keeps_only_received_bytes_and_preserves_a_partial_record() {
        let (client, mut peer) = connected_pair();
        let stream = test_stream(&[9u8; 32], &[5u8; 32], client);
        stream
            .set_read_timeout(Some(crate::testscale::dur_ms(250)))
            .unwrap();
        let mut state = stream.r.lock().unwrap();
        state.wire.extend_from_slice(b"done:tail");
        state.wire_off = 5;
        state.awaiting = Some(12);
        let error = fill_tcp(&mut state, &stream.tcp, false).unwrap_err();
        assert_eq!(error.kind(), io::ErrorKind::WouldBlock);
        assert_eq!(state.wire.len(), 4, "unused spare capacity is not input");
        assert_eq!(state.wire, b"tail");
        peer.write_all(b"next input").unwrap();
        peer.shutdown(Shutdown::Write).unwrap();
        let expected = b"tailnext input";
        while state.wire.len() < expected.len() {
            let before = state.wire.len();
            let n = fill_tcp(&mut state, &stream.tcp, true).unwrap();
            assert!(n > 0 && n <= expected.len() - before);
            assert_eq!(state.wire.len(), before + n);
            assert_eq!(state.wire, &expected[..before + n]);
        }
        assert_eq!(fill_tcp(&mut state, &stream.tcp, true).unwrap(), 0);
        assert_eq!(state.wire, expected, "EOF must not expose spare bytes");
    }

    #[test]
    fn ss_batched_wire_budget_fills_two_windows_without_a_tiny_tail_read() {
        let key = [9u8; 32];
        let payload: Vec<u8> = (0..16384u32).flat_map(u32::to_be_bytes).collect();
        let chunks: Vec<&[u8]> = payload.chunks(ss::MAX_CHUNK).collect();
        assert_eq!(chunks.last().unwrap().len(), 4);
        let wire = reply_records(&key, &chunks, false);
        let (client, _server) = connected_pair();
        let stream = test_stream(&key, &[5u8; 32], client);
        let mut state = stream.r.lock().unwrap();
        let mut available = io::Cursor::new(wire);
        let mut refills = 0;
        let mut received = vec![0u8; payload.len()];
        for out in received.chunks_mut(32 * 1024) {
            let n = read_plain(&mut state, out, |state, _| {
                refills += 1;
                fill(state, &mut available)
            })
            .unwrap();
            assert_eq!(n, out.len(), "available tail bytes share the same window");
        }
        assert_eq!(received, payload);
        assert_eq!(
            refills, 1,
            "the read budget must include AEAD wire overhead"
        );
    }

    #[test]
    fn ss_batched_read_delivers_authenticated_bytes_before_a_transport_reset() {
        let (client, _server) = connected_pair();
        let key = [9u8; 32];
        let mut stream = test_stream(&key, &[5u8; 32], client);
        stream.seed_read(&reply_records(&key, &[b"valid response"], false));
        let mut state = stream.r.lock().unwrap();
        let mut out = [0u8; 1024];
        let n = read_plain(&mut state, &mut out, |_, may_block| {
            assert!(!may_block, "the response has already been decoded");
            Err(io::ErrorKind::ConnectionReset.into())
        })
        .unwrap();
        assert_eq!(&out[..n], b"valid response");
        let error = read_plain(&mut state, &mut out, |_, _| {
            panic!("the pending reset must be reported without another recv")
        })
        .unwrap_err();
        assert_eq!(error.kind(), io::ErrorKind::ConnectionReset);
        assert_eq!(
            read_plain(&mut state, &mut out, |_, _| panic!()).unwrap(),
            0
        );
    }

    #[test]
    fn ss_batched_bad_tag_never_exposes_failed_plaintext_on_retry() {
        let (client, _server) = connected_pair();
        let key = [9u8; 32];
        let mut stream = test_stream(&key, &[5u8; 32], client);
        stream
            .set_read_timeout(Some(crate::testscale::dur_ms(250)))
            .unwrap();
        let mut wire = reply_records(&key, &[b"verified", b"must not escape"], false);
        *wire.last_mut().unwrap() ^= 1;
        stream.seed_read(&wire);
        let mut out = [0u8; 1024];
        let n = stream.read(&mut out).unwrap();
        assert_eq!(&out[..n], b"verified");
        assert_eq!(
            stream.read(&mut out).unwrap_err().kind(),
            io::ErrorKind::InvalidData
        );
        assert_eq!(
            stream.read(&mut out).unwrap(),
            0,
            "failed scratch is never readable"
        );
    }

    #[test]
    fn ss_batched_2022_zero_first_length_continues_the_received_batch() {
        let method = "2022-blake3-aes-256-gcm";
        let params = params_for(method, &crate::ssr::base64_encode(&[9u8; 32])).unwrap();
        let salt = vec![0x37; 32];
        let subkey = params.subkey(&salt, true).unwrap();
        let (client, _server) = connected_pair();
        let mut stream = SsStream::with_tcp(client, params).unwrap();
        stream
            .set_read_timeout(Some(crate::testscale::dur_ms(250)))
            .unwrap();
        stream.set_nonblocking(true).unwrap();
        // The response's unframed header: type, timestamp, echoed request
        // salt, and a zero first-payload length. Ordinary records follow it.
        let mut head = vec![0u8; 32 + 11];
        head[0] = 1;
        head[1..9].copy_from_slice(&unix_secs().to_be_bytes());
        head[9..41].copy_from_slice(stream.w.lock().unwrap().sealer.salt());
        let mut sealer = ss::Sealer::new(Dispatch::by_name(method, &subkey).unwrap(), salt.clone());
        let mut wire = salt;
        wire.extend_from_slice(&sealer.seal_raw(&head).unwrap());
        sealer
            .seal_record_into(b"after empty head", &mut wire)
            .unwrap();
        stream.seed_read(&wire);
        let mut out = [0u8; 1024];
        let n = stream
            .read(&mut out)
            .expect("decode the already received record");
        assert_eq!(&out[..n], b"after empty head");
        assert_eq!(
            stream.read(&mut out).unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
    }

    #[test]
    fn ss_batched_fin_keeps_the_next_session_member_aligned() {
        let params = params_for("aes-256-gcm", "member-fin").unwrap();
        let salt = vec![0x37; 32];
        let subkey = params.subkey(&salt, true).unwrap();
        let mut sealer = ss::Sealer::new(
            Dispatch::by_name("aes-256-gcm", &subkey).unwrap(),
            salt.clone(),
        );
        let mut wire = salt;
        for payload in [b"first".as_slice(), b"second".as_slice()] {
            sealer.seal_record_into(payload, &mut wire).unwrap();
            wire.extend_from_slice(&sealer.seal_eof().unwrap());
        }
        let (client, _server) = connected_pair();
        let carrier = crate::io_util::TcpStreamBox::new(client);
        carrier.set_nonblocking(true).unwrap();
        let mut stream = RecordStream::over(Box::new(carrier), params).unwrap();
        stream.seed_read(&wire);
        for payload in [b"first".as_slice(), b"second".as_slice()] {
            match stream.next_unit().unwrap() {
                RecordUnit::Data(data) => assert_eq!(data, payload),
                _ => panic!("expected the member's data"),
            }
            assert!(matches!(stream.next_unit().unwrap(), RecordUnit::Fin));
        }
    }

    #[test]
    fn ss_batched_eof_inside_an_authenticated_record_is_an_error() {
        let key = [9u8; 32];
        for payload in [b"unfinished".as_slice(), b"".as_slice()] {
            let wire = reply_records(&key, &[payload], false);
            // A complete salt and authenticated length, with the entire
            // payload/tag missing. Buffer compaction must not hide this
            // pending record and turn a truncated transport into clean EOF.
            let (client, server) = connected_pair();
            server.shutdown(Shutdown::Write).unwrap();
            let mut stream = test_stream(&key, &[5u8; 32], client);
            stream.seed_read(&wire[..32 + 2 + 16]);
            let error = stream.read(&mut [0u8; 1024]).unwrap_err();
            assert_eq!(error.kind(), io::ErrorKind::InvalidData);
        }
    }

    /// Count the production decoder's actual allocations and ciphertext
    /// compaction after key setup/buffer warmup. The copy budget is linear
    /// in input size, so moving the same tail after each record fails it.
    #[test]
    fn ss_batched_records_have_no_steady_allocations_and_linear_compaction() {
        const RECORDS: usize = 32;
        const TOTAL: usize = RECORDS * 4096;
        let payload = [0xA5u8; 4096];
        let records = vec![payload.as_slice(); 2 * RECORDS];
        let key = [9u8; 32];
        let wire = reply_records(&key, &records, false);
        let (client, _server) = connected_pair();
        let mut stream = test_stream(&key, &[5u8; 32], client);
        stream.seed_read(&wire);
        let mut out = vec![0u8; TOTAL];
        assert_eq!(stream.read(&mut out).unwrap(), TOTAL);
        COMPACTED_BYTES.with(|count| count.set(0));
        let before = crate::alloc_count::count();
        let n = stream.read(&mut out).unwrap();
        let allocations = crate::alloc_count::count() - before;
        let copied = COMPACTED_BYTES.with(|count| count.get());
        assert_eq!(n, TOTAL);
        assert!(out.iter().all(|&b| b == 0xA5));
        assert_eq!(allocations, 0, "steady record decoding must not allocate");
        assert!(copied <= wire.len(), "repeated tail copies: {copied} bytes");
        eprintln!("[ss-batch] records={RECORDS} plaintext={TOTAL} allocations={allocations} compacted_bytes={copied}");
    }

    /// A record delivered a few bytes at a time must still be decoded, and the
    /// reader must report "nothing yet" rather than a frame error: this is the
    /// non-blocking contract the poll loop depends on, and it is what a short
    /// read on a real socket looks like.
    #[test]
    fn a_record_split_across_reads_is_reassembled() {
        let (client, server) = connected_pair();
        let key: Vec<u8> = (0..32).collect();
        let salt = vec![0x11u8; 32];
        let subkey = ss::subkey(&key, &salt, 32).unwrap();
        let mut sealer = ss::Sealer::new(
            Dispatch::by_name("aes-256-gcm", &subkey).unwrap(),
            salt.clone(),
        );
        let mut wire = Vec::new();
        wire.extend_from_slice(sealer.salt());
        wire.extend_from_slice(&sealer.seal_record(b"a split record").unwrap());

        // Feed it in 5-byte pieces from another thread.
        let mut peer = server;
        let feeder = std::thread::spawn(move || {
            for piece in wire.chunks(5) {
                let _ = peer.write_all(piece);
                let _ = peer.flush();
                std::thread::sleep(Duration::from_millis(2));
            }
        });

        let mut r = ReadSide {
            params: Params {
                master: key,
                method: "aes-256-gcm".into(),
                key_len: 32,
                salt_len: 32,
                cap: ss::MAX_CHUNK,
                read_cap: ss::MAX_CHUNK,
                subkey: Subkey::Ss,
                s2022: None,
                len_width: 2,
                prefix: None,
            },
            opener: None,
            wire: Vec::new(),
            wire_off: 0,
            awaiting: None,
            s2022_head: false,
            skip: 0,
            plain: Vec::new(),
            off: 0,
            read_eof: false,
            pending_error: None,
        };
        let mut sock = client;
        sock.set_nonblocking(true).unwrap();

        let mut got = Vec::new();
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(5 as u64);
        while got.len() < b"a split record".len() {
            assert!(std::time::Instant::now() < deadline, "record never arrived");
            match try_decode(&mut r).map_err(invalid).unwrap() {
                Some(true) => {
                    got.extend_from_slice(&r.plain[r.off..]);
                    break;
                }
                Some(false) => panic!("unexpected end of stream"),
                None => {}
            }
            match fill(&mut r, &mut sock) {
                Ok(_) => {}
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    std::thread::sleep(Duration::from_millis(1));
                }
                Err(e) => panic!("fill: {e}"),
            }
        }
        assert_eq!(got, b"a split record");
        feeder.join().unwrap();
    }

    /// A stream for tests: a real socket to `peer`, with the write side keyed
    /// by `salt` and the read side waiting for the peer's salt.
    fn test_stream(key: &[u8], salt: &[u8], peer: TcpStream) -> SsStream {
        let key_len = key.len();
        let subkey = ss::subkey(key, salt, key_len).unwrap();
        SsStream {
            tcp: TcpStreamBox::new(peer),
            w: Arc::new(Mutex::new(WriteSide {
                sealer: ss::Sealer::new(
                    Dispatch::by_name("aes-256-gcm", &subkey).unwrap(),
                    salt.to_vec(),
                ),
                salt_sent: false,
                s2022: None,
                prefix: None,
                out: Vec::new(),
                out_off: 0,
                eof_sent: false,
            })),
            r: Arc::new(Mutex::new(ReadSide {
                params: Params {
                    master: key.to_vec(),
                    method: "aes-256-gcm".into(),
                    key_len,
                    salt_len: key_len,
                    cap: ss::MAX_CHUNK,
                    read_cap: ss::MAX_CHUNK,
                    subkey: Subkey::Ss,
                    s2022: None,
                    len_width: 2,
                    prefix: None,
                },
                opener: None,
                wire: Vec::new(),
                wire_off: 0,
                awaiting: None,
                s2022_head: false,
                skip: 0,
                plain: Vec::new(),
                off: 0,
                read_eof: false,
                pending_error: None,
            })),
        }
    }

    /// F05: the end of the write direction is a sealed eof record followed by
    /// the FIN, in that order, and asking twice must not queue the record
    /// twice. Verified on the wire: the ciphertext is byte-identical to a
    /// reference sealer run through the same sequence.
    #[test]
    fn shutdown_write_sends_one_eof_record_then_fin() {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = l.local_addr().unwrap();
        let key = vec![7u8; 32];
        let salt = vec![3u8; 32];

        let tcp = TcpStream::connect(addr).unwrap();
        let (mut peer, _) = l.accept().unwrap();
        peer.set_read_timeout(Some(crate::testscale::dur_secs(5 as u64)))
            .unwrap();
        let mut s = test_stream(&key, &salt, tcp);

        s.write_all(b"hi").unwrap();
        s.flush().unwrap();
        // The relay may retry shutdown while the queue drains; asking twice
        // must be a no-op, not a second eof record.
        s.shutdown_write().unwrap();
        s.shutdown_write().unwrap();

        let mut wire = Vec::new();
        peer.read_to_end(&mut wire).unwrap();

        // Reference wire bytes: salt, one sealed record for "hi", one eof.
        let subkey = ss::subkey(&key, &salt, 32).unwrap();
        let mut ref_sealer = ss::Sealer::new(
            Dispatch::by_name("aes-256-gcm", &subkey).unwrap(),
            salt.clone(),
        );
        let mut expected = salt;
        expected.extend_from_slice(&ref_sealer.seal_record(b"hi").unwrap());
        expected.extend_from_slice(&ref_sealer.seal_eof().unwrap());
        assert_eq!(wire, expected, "wire bytes differ from the reference run");
    }

    /// F05, the event-loop half: with the send buffer choked, the eof record
    /// queues behind undrained ciphertext and `shutdown_write` must report
    /// WouldBlock - retryable - rather than firing the FIN early. Once the
    /// peer drains, the retry completes and the FIN follows the record on the
    /// wire. The socket's non-blocking mode must survive the whole exchange.
    #[test]
    fn shutdown_write_waits_for_the_queue_not_the_socket_mode() {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = l.local_addr().unwrap();
        let key = vec![9u8; 32];
        let salt = vec![5u8; 32];

        let tcp = TcpStream::connect(addr).unwrap();
        let (mut peer, _) = l.accept().unwrap();
        peer.set_read_timeout(Some(crate::testscale::dur_secs(10 as u64)))
            .unwrap();
        let mut s = test_stream(&key, &salt, tcp);
        s.tcp.set_nonblocking(true).unwrap();

        // Choke the kernel send buffer, so the sealed bytes cannot all go out
        // at once. The filler is raw socket bytes; the sealed queue starts
        // after it.
        let filler = vec![0x55u8; 8 * 1024 * 1024];
        for _ in 0..64 {
            match (&s.tcp).write(&filler) {
                Ok(_) => {}
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                Err(e) => panic!("fill: {e}"),
            }
        }

        // A record that cannot be pushed is accepted into the queue.
        s.write_all(b"hi").unwrap();
        s.flush().unwrap();

        // The eof record rides behind the queued ciphertext: the shutdown must
        // say WouldBlock rather than cut it off with a FIN.
        let e = s.shutdown_write().expect_err("queue still draining");
        assert_eq!(e.kind(), io::ErrorKind::WouldBlock);
        // A second ask while still choked is still WouldBlock, not a FIN and
        // not a duplicate record.
        assert_eq!(
            s.shutdown_write().unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );

        // Drive the drain the way the relay does: keep flushing and retrying
        // the shutdown on another thread while the peer reads everything.
        let closer = std::thread::spawn(move || {
            loop {
                let _ = s.flush();
                match s.shutdown_write() {
                    Ok(()) => break,
                    Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                        std::thread::sleep(Duration::from_millis(2));
                    }
                    Err(e) => panic!("shutdown: {e}"),
                }
            }
            s
        });

        let mut wire = Vec::new();
        peer.read_to_end(&mut wire).unwrap();
        let mut s = closer.join().unwrap();

        // Wire order: filler bytes, then salt + record + eof, then the FIN
        // (which is what ended the read). The tail must match a reference run
        // exactly - a doubled or reordered eof record would differ.
        let subkey = ss::subkey(&key, &salt, 32).unwrap();
        let mut ref_sealer = ss::Sealer::new(
            Dispatch::by_name("aes-256-gcm", &subkey).unwrap(),
            salt.clone(),
        );
        let mut tail = salt;
        tail.extend_from_slice(&ref_sealer.seal_record(b"hi").unwrap());
        tail.extend_from_slice(&ref_sealer.seal_eof().unwrap());
        assert!(
            wire.len() >= tail.len() && wire.ends_with(&tail),
            "the sealed tail did not arrive intact before the FIN"
        );
        assert!(
            wire[..wire.len() - tail.len()].iter().all(|&b| b == 0x55),
            "filler bytes were corrupted"
        );

        // Still non-blocking: a flipped socket would make this read wait out
        // the timeout instead of answering WouldBlock.
        s.tcp
            .set_read_timeout(Some(crate::testscale::dur_ms(400 as u64)))
            .unwrap();
        let mut buf = [0u8; 16];
        match s.tcp.read(&mut buf) {
            Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {}
            Err(ref e) if e.kind() == io::ErrorKind::TimedOut => {
                panic!("the socket was switched back to blocking")
            }
            other => panic!("expected WouldBlock, got {other:?}"),
        }
    }

    /// The U1 gate that needs no real node: our backend, with its own salt
    /// generation, subkey derivation, framing and address header, against a
    /// server written in Go. Run by scripts/interop.sh.
    #[test]
    #[ignore = "needs the Go server: run scripts/interop.sh"]
    fn ss_backend_reaches_the_go_server() {
        let addr = std::env::var("SHADOWCORE_SS_INTEROP")
            .expect("set SHADOWCORE_SS_INTEROP=host:port (scripts/interop.sh does)");
        let (host, port) = addr.split_once(':').expect("host:port");
        let backend = new(&node(host, port.parse().expect("port"))).expect("backend");

        let mut conn = backend.dial("example.com:443").expect("dial");
        conn.write_all(b"ping").expect("write");
        conn.flush().expect("flush");

        // The server acknowledges the header, then echoes each payload. The
        // banner carries no newline, so read exactly its length rather than
        // waiting for a line that never ends.
        const BANNER: &[u8] = b"SHADOWCORE-SS-OK";
        let mut banner = [0u8; BANNER.len()];
        conn.read_exact(&mut banner).expect("banner");
        assert_eq!(&banner, BANNER);

        let mut echo = [0u8; 4];
        conn.read_exact(&mut echo).expect("echo");
        assert_eq!(&echo, b"ping");
    }

    /// The obfs transports from `backendConnectWithHost`'s flag table,
    /// exercised against the Go node's own implementations of them —
    /// `SHADOWCORE_SS_OBFS` picks the disguise, `SHADOWCORE_SS_CERT` pins
    /// the certificate wss/ssl need. The echo protocol underneath is the
    /// plain leg's unchanged: banner then echo, so a pass means the
    /// disguise round-tripped on two independent implementations.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn ss_over_obfs_reaches_the_go_server() {
        let addr = std::env::var("SHADOWCORE_SS_INTEROP")
            .expect("set SHADOWCORE_SS_INTEROP=host:port (scripts/interop.sh does)");
        let (host, port) = addr.split_once(':').expect("host:port");
        let mut s = node(host, port.parse().expect("port"));
        s.obfs = std::env::var("SHADOWCORE_SS_OBFS").unwrap_or_default();
        if let Ok(cert) = std::env::var("SHADOWCORE_SS_CERT") {
            s.hpkp = crate::tls::pin_hex_of_file(&cert).expect("pin");
        }
        if let Ok(sni) = std::env::var("SHADOWCORE_SS_SNI") {
            s.sni = sni;
        }
        if let Ok(path) = std::env::var("SHADOWCORE_SS_PATH") {
            s.path = path;
        }
        let backend = new(&s).expect("backend");

        // `SHADOWCORE_SS_TARGET` switches the leg from the Go echoer to a
        // real relay (Xray, sing-box): dial the origin it names and expect
        // the marker its HTTP body carries. Unset keeps the echo contract.
        let (target, probe, want): (String, &[u8], &[u8]) =
            match std::env::var("SHADOWCORE_SS_TARGET") {
                Ok(t) => (
                    t,
                    b"GET / HTTP/1.1\r\nHost: origin.test\r\nConnection: close\r\n\r\n",
                    b"SHADOWCORE-ORIGIN-OK",
                ),
                Err(_) => ("example.com:443".into(), b"ping", b"SHADOWCORE-SS-OKping"),
            };
        let mut conn = backend.dial(&target).expect("dial");
        conn.write_all(probe).expect("write");
        conn.flush().expect("flush");

        // A broken disguise stalls rather than answers, so this borrows
        // the boundary leg's nonblocking read + deadline.
        conn.set_nonblocking(true).expect("nonblocking");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        let mut got = Vec::with_capacity(64);
        let mut buf = [0u8; 1024];
        loop {
            match conn.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    got.extend_from_slice(&buf[..n]);
                    if got.windows(want.len()).any(|w| w == want) {
                        break;
                    }
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "peer stalled: nothing arrived within the deadline"
                    );
                    std::thread::sleep(Duration::from_millis(5));
                }
                Err(e) => panic!("read: {e}"),
            }
        }
        assert!(
            got.windows(want.len()).any(|w| w == want),
            "missing marker in {got:?}"
        );
    }

    /// The record-length boundary is the channel's own contract: an AEAD
    /// payload record may carry at most 0x3FFF bytes. The Go node pads its
    /// first reply record to whatever size it is started with and does not
    /// share the limit, so a 0x3FFF record must arrive whole and a 0x4000
    /// record must be refused - not truncated, not buffered past the cap.
    ///
    /// scripts/interop.sh runs this twice: `SHADOWCORE_SS_FIRST_LEN=0x3FFF
    /// SHADOWCORE_SS_EXPECT=accept`, then `0x4000` / `refuse`.
    #[test]
    #[ignore = "needs the Go node: run scripts/interop.sh"]
    fn the_record_length_boundary_is_enforced() {
        let addr = std::env::var("SHADOWCORE_SS_INTEROP")
            .expect("set SHADOWCORE_SS_INTEROP=host:port (scripts/interop.sh does)");
        let want_len: usize = std::env::var("SHADOWCORE_SS_FIRST_LEN")
            .expect("set the record size the peer sends")
            .parse()
            .expect("a byte count");
        let refuse =
            std::env::var("SHADOWCORE_SS_EXPECT").unwrap_or_else(|_| "accept".into()) == "refuse";
        let (host, port) = addr.split_once(':').expect("host:port");
        let backend = new(&node(host, port.parse().expect("port"))).expect("backend");

        let mut conn = backend.dial("example.com:443").expect("dial");
        conn.write_all(b"ping").expect("write");
        conn.flush().expect("flush");

        const BANNER: &[u8] = b"SHADOWCORE-SS-OK";
        // The peer may stall instead of answering: a non-blocking read plus an
        // outer deadline makes that a failure here rather than a hang the
        // harness's watchdog has to clean up.
        conn.set_nonblocking(true).expect("nonblocking");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        let mut got = Vec::with_capacity(want_len);
        let mut buf = [0u8; 16384];
        let mut refused = false;
        while got.len() < want_len {
            match conn.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => got.extend_from_slice(&buf[..n]),
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(
                        std::time::Instant::now() < deadline,
                        "peer stalled: nothing arrived within the deadline"
                    );
                    std::thread::sleep(Duration::from_millis(5));
                }
                Err(_) => {
                    refused = true;
                    break;
                }
            }
        }
        if refuse {
            assert!(
                refused,
                "a {want_len:#x}-byte payload record must be refused, not delivered"
            );
            return;
        }
        assert!(!refused, "a {want_len:#x}-byte record must be accepted");
        assert_eq!(got.len(), want_len, "the record must arrive whole");
        assert_eq!(&got[..BANNER.len()], BANNER, "the record's own payload");
    }

    /// The UoT channel against a real node: `SHADOWCORE_SS_UOT` picks the
    /// version sing-box speaks for its magic host (`sp.udp-over-tcp.arpa`
    /// for anything but 2, `sp.v2.udp-over-tcp.arpa` for 2), and the echo
    /// proves the datagram survives both directions.
    #[test]
    #[ignore = "needs a UoT-capable node: run scripts/interop.sh"]
    fn ss_uot_carries_a_datagram_both_ways_through_a_node() {
        let addr = std::env::var("SHADOWCORE_SS_INTEROP")
            .expect("set SHADOWCORE_SS_INTEROP=host:port (scripts/interop.sh does)");
        let target =
            std::env::var("SHADOWCORE_INTEROP_UDP_TARGET").expect("set the udp echo address");
        let (host, port) = addr.split_once(':').expect("host:port");
        let (thost, tport) = target.split_once(':').expect("host:port");

        let mut s = node(host, port.parse().expect("port"));
        s.uot = std::env::var("SHADOWCORE_SS_UOT")
            .ok()
            .and_then(|v| v.parse().ok())
            .unwrap_or(0);
        if let Ok(obfs) = std::env::var("SHADOWCORE_SS_OBFS") {
            s.obfs = obfs;
        }
        if let Ok(cert) = std::env::var("SHADOWCORE_SS_CERT") {
            s.hpkp = crate::tls::pin_hex_of_file(&cert).expect("pin");
        }
        if let Ok(sni) = std::env::var("SHADOWCORE_SS_SNI") {
            s.sni = sni;
        }
        if let Ok(path) = std::env::var("SHADOWCORE_SS_PATH") {
            s.path = path;
        }
        let backend = new(&s).expect("backend");
        assert!(backend.udp_capable(), "the backend advertises UDP");
        let mut chan = backend
            .dial_udp(thost, tport.parse().expect("port"), 1, false)
            .expect("dial_udp");

        const MSG: &[u8] = b"SHADOWCORE-SS-UOT";
        chan.send(MSG).expect("send the datagram");
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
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
                        "uot: node stalled; the echo never arrived within the deadline"
                    );
                    std::thread::sleep(Duration::from_millis(5));
                }
                Err(e) => panic!("uot: read through the node: {e}"),
            }
        }
    }

    /// One record off the wire: `[sealed len:2][sealed payload]`.
    fn read_record(c: &mut TcpStream, rd: &mut ss::Opener) -> Vec<u8> {
        let mut lr = vec![0u8; rd.length_record_len()];
        c.read_exact(&mut lr).expect("length record");
        let n = match rd.payload_len(&lr).expect("length") {
            cipher::ss::Record::Payload(n) => n,
            cipher::ss::Record::Eof => panic!("eof record"),
        };
        let mut pr = vec![0u8; rd.payload_record_len(n)];
        c.read_exact(&mut pr).expect("payload record");
        rd.payload(&pr).expect("payload")
    }

    /// The reference UoT node: accepts the stream, reads the salt, then
    /// `[sealed len][sealed payload]` records — first plaintext is the
    /// `sp.udp-over-tcp.arpa` head, then the v1 `[tag-addr][len][payload]`
    /// datagrams, each echoed back under the same frame shape.
    fn uot_peer() -> (u16, std::thread::JoinHandle<Vec<u8>>) {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = l.local_addr().unwrap().port();
        let master = ss::evp_bytes_to_key(b"shadowcore-interop", 32);
        let h = std::thread::spawn(move || {
            let (mut c, _) = l.accept().unwrap();
            c.set_read_timeout(Some(crate::testscale::dur_secs(10 as u64)))
                .unwrap();
            let mut salt = vec![0u8; 32];
            c.read_exact(&mut salt).unwrap();
            let mut rd = ss::Opener::new(
                Dispatch::by_name("aes-256-gcm", &ss::subkey(&master, &salt, 32).unwrap()).unwrap(),
            );
            let mut wr_salt = vec![0xAAu8; 32];
            let mut wr = ss::Sealer::new(
                Dispatch::by_name("aes-256-gcm", &ss::subkey(&master, &wr_salt, 32).unwrap())
                    .unwrap(),
                std::mem::take(&mut wr_salt),
            );
            c.write_all(wr.salt()).unwrap();
            let head = read_record(&mut c, &mut rd);
            let (h, p, atyp, _) = decode_addr(&head).expect("uot head");
            assert_eq!((h.as_str(), p, atyp), ("sp.udp-over-tcp.arpa", 0, 3));
            // One datagram: v1 `[tag-addr][len:2][payload]` — parse, echo.
            let d = read_record(&mut c, &mut rd);
            let reply = {
                let k = match d[0] {
                    0 => 7,
                    1 => 19,
                    2 => 2 + d[1] as usize + 2,
                    t => panic!("uot tag {t}"),
                };
                let n = u16::from_be_bytes([d[k], d[k + 1]]) as usize;
                assert_eq!(&d[k + 2..k + 2 + n], b"hi");
                let mut r = d[..k].to_vec();
                r.extend_from_slice(&(4u16).to_be_bytes());
                r.extend_from_slice(b"pong");
                r
            };
            let rec = wr.seal_record(&reply).unwrap();
            c.write_all(&rec).unwrap();
            d
        });
        (port, h)
    }

    /// The SS datagram channel is UoT-over-TCP: head to the magic host,
    /// then `[tag 0|1|2 + addr + port][len][payload]` frames inside the
    /// same AEAD stream — verified against a peer implementing the wire
    /// contract from scratch.
    #[test]
    fn uot_packets_round_trip_through_a_reference_peer() {
        let (port, peer) = uot_peer();
        let mut n = node("127.0.0.1", port);
        n.uot = 1;
        let backend = new(&n).expect("backend");
        assert!(backend.udp_capable());
        let mut chan = backend.dial_udp("1.2.3.4", 53, 1, false).expect("dial_udp");
        chan.send(b"hi").expect("send");

        let mut out = [0u8; 512];
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        loop {
            match chan.recv(&mut out) {
                Ok(n) => {
                    assert_eq!(&out[..n], b"pong", "decrypted reply payload");
                    break;
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(std::time::Instant::now() < deadline, "no reply");
                    std::thread::sleep(Duration::from_millis(5));
                }
                Err(e) => panic!("recv: {e}"),
            }
        }
        let d = peer.join().unwrap();
        // The v1 frame the peer captured: tag 0, IPv4, port, len, payload.
        assert_eq!(d[0], 0, "v1 tag for IPv4");
        assert_eq!(&d[1..5], &[1, 2, 3, 4]);
        assert_eq!(&d[5..7], &53u16.to_be_bytes());
        assert_eq!(&d[7..9], &2u16.to_be_bytes());
        assert_eq!(&d[9..], b"hi");
    }

    /// `uot == 0` — `DLWUdpRelaySocket` + `DLWSSRelay`: raw UDP datagrams,
    /// each `salt‖sealed(addr‖payload)`. The loopback peer decrypts the
    /// head, echoes `head‖pong`, and the channel strips the head back off.
    #[test]
    fn native_udp_round_trip_through_a_reference_peer() {
        let sock = std::net::UdpSocket::bind(("127.0.0.1", 0)).unwrap();
        let port = sock.local_addr().unwrap().port();
        let h = std::thread::spawn(move || {
            let mut pkt = [0u8; 2048];
            let (n, peer) = sock.recv_from(&mut pkt).unwrap();
            let mut dec =
                crate::ssr::cipher::Decryptor::new("aes-256-gcm", b"shadowcore-interop").unwrap();
            let plain = dec.decrypt_udp(&pkt[..n]).unwrap();
            let hl = addr_block_len(&plain).expect("head");
            assert_eq!(&plain[..hl], &[1, 1, 2, 3, 4, 0, 53]);
            assert_eq!(&plain[hl..], b"hi");
            let mut enc =
                crate::ssr::cipher::Encryptor::new("aes-256-gcm", b"shadowcore-interop").unwrap();
            let mut out = plain[..hl].to_vec();
            out.extend_from_slice(b"pong");
            sock.send_to(&enc.encrypt_udp(&out).unwrap(), peer).unwrap();
        });
        let backend = new(&node("127.0.0.1", port)).expect("backend");
        let mut chan = backend.dial_udp("1.2.3.4", 53, 1, false).expect("dial_udp");
        chan.send(b"hi").expect("send");
        let mut out = [0u8; 512];
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        loop {
            match chan.recv(&mut out) {
                Ok(0) => {
                    assert!(std::time::Instant::now() < deadline, "no reply");
                    std::thread::sleep(Duration::from_millis(5));
                }
                Ok(n) => {
                    assert_eq!(&out[..n], b"pong");
                    break;
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(std::time::Instant::now() < deadline, "no reply");
                    std::thread::sleep(Duration::from_millis(5));
                }
                Err(e) => panic!("recv: {e}"),
            }
        }
        h.join().unwrap();
    }

    /// `DLWSSRelay` addresses datagrams through `DLWBackendAddress` — the
    /// standard SOCKS alphabet `{1:v4, 3:domain, 4:v6}` in both
    /// directions, never the `{0,1,2}` remap `uot_addr` makes for v1 UoT.
    /// Replies carrying a tag outside the standard set are drops.
    #[test]
    fn native_udp_uses_the_standard_socks_atyp() {
        let cases: [(String, Vec<u8>); 3] = [
            ("1.2.3.4".into(), vec![1, 1, 2, 3, 4, 0, 53]),
            (
                "::1".into(),
                [&[4u8][..], &[0u8; 15][..], &[1u8][..], &[0u8, 53][..]].concat(),
            ),
            (
                "example.com".into(),
                [&[3u8, 11][..], b"example.com", &[0u8, 53][..]].concat(),
            ),
        ];
        let sock = std::net::UdpSocket::bind(("127.0.0.1", 0)).unwrap();
        let port = sock.local_addr().unwrap().port();
        let expects: Vec<Vec<u8>> = cases.iter().map(|(_, e)| e.clone()).collect();
        let h = std::thread::spawn(move || {
            let mut dec =
                crate::ssr::cipher::Decryptor::new("aes-256-gcm", b"shadowcore-interop").unwrap();
            let mut enc =
                crate::ssr::cipher::Encryptor::new("aes-256-gcm", b"shadowcore-interop").unwrap();
            let mut pkt = [0u8; 2048];
            for want in &expects {
                let (n, peer) = sock.recv_from(&mut pkt).unwrap();
                let plain = dec.decrypt_udp(&pkt[..n]).unwrap();
                let hl = addr_block_len(&plain).expect("std head");
                assert_eq!(&plain[..hl], &want[..], "wire address block");
                assert_eq!(&plain[hl..], b"hi");
                let mut out = plain[..hl].to_vec();
                out.extend_from_slice(b"pong");
                sock.send_to(&enc.encrypt_udp(&out).unwrap(), peer).unwrap();
            }
            // A reply whose head sits outside the {1,3,4} alphabet — here
            // the v1-UoT tag 0 — parses as a drop, not an address.
            let (_n, peer) = sock.recv_from(&mut pkt).unwrap();
            let mut bad = vec![0u8, 1, 2, 3, 4, 0, 53];
            bad.extend_from_slice(b"nope");
            sock.send_to(&enc.encrypt_udp(&bad).unwrap(), peer).unwrap();
        });
        let backend = new(&node("127.0.0.1", port)).expect("backend");
        for (host, _) in &cases {
            let mut chan = backend.dial_udp(host, 53, 1, false).expect("dial_udp");
            chan.send(b"hi").expect("send");
            let mut out = [0u8; 512];
            let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
            loop {
                match chan.recv(&mut out) {
                    Ok(0) => {
                        assert!(std::time::Instant::now() < deadline, "no reply");
                        std::thread::sleep(Duration::from_millis(5));
                    }
                    Ok(n) => {
                        assert_eq!(&out[..n], b"pong", "{host}");
                        break;
                    }
                    Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                        assert!(std::time::Instant::now() < deadline, "no reply");
                        std::thread::sleep(Duration::from_millis(5));
                    }
                    Err(e) => panic!("recv: {e}"),
                }
            }
        }
        // The bad-tag reply is consumed as `Ok(0)` — a drop.
        let mut chan = backend.dial_udp("1.2.3.4", 53, 1, false).expect("dial_udp");
        chan.send(b"hi").expect("send");
        let mut out = [0u8; 512];
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        loop {
            match chan.recv(&mut out) {
                Ok(0) => break,
                Ok(n) => panic!("bad-tag reply should drop, got {n} bytes"),
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(std::time::Instant::now() < deadline, "no reply");
                    std::thread::sleep(Duration::from_millis(5));
                }
                Err(e) => panic!("recv: {e}"),
            }
        }
        h.join().unwrap();
    }

    /// The v2 form: first datagram carries `01 || std-addr`, every later
    /// one is `[len][payload]` only (`isUoTRequest` latches); replies are
    /// `[len][payload]` with no address at all.
    #[test]
    fn uot_v2_writes_the_address_once() {
        let l = TcpListener::bind("127.0.0.1:0").unwrap();
        let port = l.local_addr().unwrap().port();
        let master = ss::evp_bytes_to_key(b"shadowcore-interop", 32);
        let peer = std::thread::spawn(move || {
            let (mut c, _) = l.accept().unwrap();
            c.set_read_timeout(Some(crate::testscale::dur_secs(10 as u64)))
                .unwrap();
            let mut salt = vec![0u8; 32];
            c.read_exact(&mut salt).unwrap();
            let mut rd = ss::Opener::new(
                Dispatch::by_name("aes-256-gcm", &ss::subkey(&master, &salt, 32).unwrap()).unwrap(),
            );
            let mut wr_salt = vec![0xBBu8; 32];
            let mut wr = ss::Sealer::new(
                Dispatch::by_name("aes-256-gcm", &ss::subkey(&master, &wr_salt, 32).unwrap())
                    .unwrap(),
                std::mem::take(&mut wr_salt),
            );
            c.write_all(wr.salt()).unwrap();
            let head = read_record(&mut c, &mut rd);
            let (h, p, atyp, _) = decode_addr(&head).expect("v2 head");
            assert_eq!((h.as_str(), p, atyp), ("sp.v2.udp-over-tcp.arpa", 0, 3));
            let d1 = read_record(&mut c, &mut rd);
            let d2 = read_record(&mut c, &mut rd);
            let mut reply = Vec::new();
            reply.extend_from_slice(&(4u16).to_be_bytes());
            reply.extend_from_slice(b"pong");
            let rec = wr.seal_record(&reply).unwrap();
            c.write_all(&rec).unwrap();
            (d1, d2)
        });

        let mut n = node("127.0.0.1", port);
        n.uot = 2;
        let backend = new(&n).expect("backend");
        let mut chan = backend.dial_udp("1.2.3.4", 53, 1, false).expect("dial_udp");
        chan.send(b"hi").expect("send 1");
        chan.send(b"hi2").expect("send 2");
        let (d1, d2) = peer.join().unwrap();
        // First: `01 || [01][1.2.3.4][00 35] || len || payload`.
        assert_eq!(d1[0], 1, "v2 request marker");
        assert_eq!(d1[1], 1, "std-form IPv4 tag");
        assert_eq!(&d1[2..6], &[1, 2, 3, 4]);
        assert_eq!(&d1[6..8], &53u16.to_be_bytes());
        assert_eq!(&d1[8..10], &2u16.to_be_bytes());
        assert_eq!(&d1[10..], b"hi");
        // Later datagrams are bare `[len][payload]`.
        assert_eq!(&d2[..2], &3u16.to_be_bytes());
        assert_eq!(&d2[2..], b"hi2");

        let mut out = [0u8; 512];
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(10 as u64);
        loop {
            match chan.recv(&mut out) {
                Ok(n) => {
                    assert_eq!(&out[..n], b"pong", "v2 reply payload");
                    break;
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(std::time::Instant::now() < deadline, "no reply");
                    std::thread::sleep(Duration::from_millis(5));
                }
                Err(e) => panic!("recv: {e}"),
            }
        }
    }

    /// The v1 reply parser's resync: a tag byte ≥3 is skipped one at a
    /// time in state 3, so garbage ahead of a valid frame costs the
    /// garbage only — the frame still decodes.
    #[test]
    fn uot_recv_resyncs_past_garbage_bytes() {
        let mut u = SsUoT {
            s: Box::new(crate::io_util::TcpStreamBox::new(connected_pair().0)),
            v2: false,
            addr: Vec::new(),
            request_sent: false,
            out: Vec::new(),
            out_off: 0,
            state: 3,
            first_state: 3,
            chunk_len: 0,
            chunk_off: 0,
            addr_skip: 0,
            chunk: Vec::new(),
            packets: std::collections::VecDeque::new(),
        };
        // 0xEE,0x09 are not address tags; then a full v1 reply frame.
        let mut wire = vec![0xEEu8, 0x09];
        wire.extend_from_slice(&[0x00, 1, 2, 3, 4]); // tag 0 + IPv4
        wire.extend_from_slice(&53u16.to_be_bytes());
        wire.extend_from_slice(&4u16.to_be_bytes());
        wire.extend_from_slice(b"pong");
        u.feed(&wire).unwrap();
        let pkt = u.packets.pop_front().expect("one packet parsed");
        assert_eq!(pkt, b"pong");
    }

    /// A closed channel reports the end, not a hang and not silence.
    #[test]
    fn uot_recv_reports_channel_close() {
        let (client, server) = connected_pair();
        drop(server);
        client.set_nonblocking(true).unwrap();
        let mut u = SsUoT {
            s: Box::new(crate::io_util::TcpStreamBox::new(client)),
            v2: false,
            addr: Vec::new(),
            request_sent: false,
            out: Vec::new(),
            out_off: 0,
            state: 3,
            first_state: 3,
            chunk_len: 0,
            chunk_off: 0,
            addr_skip: 0,
            chunk: Vec::new(),
            packets: std::collections::VecDeque::new(),
        };
        client_close_then(&mut u);
    }

    fn client_close_then(u: &mut SsUoT) {
        // The peer socket is already gone: the first read must surface
        // the EOF as UnexpectedEof, not WouldBlock-forever.
        let deadline = std::time::Instant::now() + crate::testscale::dur_secs(5 as u64);
        loop {
            match u.recv(&mut [0u8; 64]) {
                Err(ref e) if e.kind() == io::ErrorKind::UnexpectedEof => return,
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(std::time::Instant::now() < deadline, "close never surfaced");
                    std::thread::sleep(Duration::from_millis(5));
                }
                other => panic!("expected UnexpectedEof, got {other:?}"),
            }
        }
    }

    /// AEAD against sing-box's own shadowsocks inbound — salt, HKDF
    /// subkey, chunked AEAD records, and the target header all checked
    /// by code we did not write.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn ss_exchanges_with_a_sing_box_node() {
        use crate::backend::interop_test::{assert_echo, echo_origin, sing_box_node};
        let origin = echo_origin();
        let (port, mut node_proc) = sing_box_node(
            r#"{"type":"shadowsocks","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"method":"aes-256-gcm","password":"shadowcore-ss"}"#,
        );
        let mut s = node("127.0.0.1", port);
        s.password = "shadowcore-ss".into();
        s.method = "aes-256-gcm".into();
        let backend = new(&s).expect("backend");
        let mut conn = backend
            .dial(&origin.to_string())
            .expect("dial through the sing-box shadowsocks node");
        assert_echo(&mut *conn, b"SHADOWCORE-ORIGIN-OK", "shadowsocks/sing-box");
        let _ = node_proc.kill();
    }

    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn ss2022_exchanges_with_a_sing_box_node() {
        use crate::backend::interop_test::{assert_echo, echo_origin, sing_box_node};
        let origin = echo_origin();
        let (port, mut node_proc) = sing_box_node(
            r#"{"type":"shadowsocks","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"method":"2022-blake3-aes-256-gcm","password":"AAECAwQFBgcICQoLDA0ODxAREhMUFRYXGBkaGxwdHh8="}"#,
        );
        let mut server = node("127.0.0.1", port);
        server.method = "2022-blake3-aes-256-gcm".into();
        server.password = "AAECAwQFBgcICQoLDA0ODxAREhMUFRYXGBkaGxwdHh8=".into();
        let backend = new(&server).unwrap();
        let mut stream = backend.dial(&origin.to_string()).unwrap();
        assert_echo(&mut *stream, b"SHADOWCORE-ORIGIN-OK", "ss2022/sing-box");
        let _ = node_proc.kill();
    }

    /// Native ss-udp against the same inbound — `[salt][addr][payload]`
    /// AEAD datagrams on the node's own UDP socket, not UoT.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn ss_carries_a_native_datagram_through_a_sing_box_node() {
        use crate::backend::interop_test::{assert_udp_echo, sing_box_node, udp_echo_origin};
        let origin = udp_echo_origin();
        let (port, mut node_proc) = sing_box_node(
            r#"{"type":"shadowsocks","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"method":"aes-256-gcm","password":"shadowcore-ss"}"#,
        );
        let mut s = node("127.0.0.1", port);
        s.password = "shadowcore-ss".into();
        s.method = "aes-256-gcm".into();
        s.uot = 0;
        let backend = new(&s).expect("backend");
        let mut chan = backend
            .dial_udp(&origin.ip().to_string(), origin.port(), 1, false)
            .expect("dial_udp");
        assert_udp_echo(&mut *chan, b"SHADOWCORE-ORIGIN-OK", "ss-udp/sing-box");
        let _ = node_proc.kill();
    }

    /// shadow-tls v3 through sing-box — the mimic handshake is proxied to
    /// a real rustls TLS server (quic.test leaf), the HMAC switch rides a
    /// forged handshake record, then shadowsocks AEAD flows via the
    /// inbound's `detour`. One cell pins the whole chain.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn shadowtls_wraps_shadowsocks_through_a_sing_box_node() {
        use crate::backend::interop_test::{assert_echo, echo_origin, sing_box_node};
        use rustls::pki_types::{CertificateDer, PrivateKeyDer};
        use std::sync::Arc;

        // The mimic target — sing-box relays the ClientHello/ServerHello
        // flight here while it watches for the v3 switch.
        let mimic_l = TcpListener::bind("127.0.0.1:0").unwrap();
        let mimic_port = mimic_l.local_addr().unwrap().port();
        std::thread::spawn(move || {
            let cfg = rustls::ServerConfig::builder()
                .with_no_client_auth()
                .with_single_cert(
                    vec![
                        CertificateDer::from(crate::doq::tests::pem_der(
                            crate::doq::tests::LEAF_PEM,
                        )),
                        CertificateDer::from(crate::doq::tests::pem_der(crate::doq::tests::CA_PEM)),
                    ],
                    PrivateKeyDer::try_from(crate::doq::tests::pem_der(crate::doq::tests::KEY_PEM))
                        .expect("key"),
                )
                .expect("tls cfg");
            if let Ok((sock, _)) = mimic_l.accept() {
                let conn = rustls::ServerConnection::new(Arc::new(cfg)).unwrap();
                let mut owned = rustls::StreamOwned::new(conn, sock);
                loop {
                    match owned.conn.complete_io(&mut owned.sock) {
                        Ok(_) => {
                            if !owned.conn.is_handshaking() && !owned.conn.wants_write() {
                                break;
                            }
                        }
                        // The client abandons the mimic flight once the
                        // v3 switch is authorized — EOF/reset here is the
                        // server tearing down the camouflage session.
                        Err(_) => return,
                    }
                }
                let mut sink = [0u8; 4096];
                while owned.read(&mut sink).map(|n| n > 0).unwrap_or(false) {}
            }
        });

        let ss_port = TcpListener::bind("127.0.0.1:0")
            .unwrap()
            .local_addr()
            .unwrap()
            .port();
        let origin = echo_origin();
        let inbound = format!(
            r#"{{"type":"shadowtls","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"version":3,"users":[{{"name":"t","password":"shadowcore-stls"}}],"handshake":{{"server":"127.0.0.1","server_port":{mimic_port}}},"detour":"ssin"}},{{"type":"shadowsocks","tag":"ssin","listen":"127.0.0.1","listen_port":{ss_port},"method":"aes-256-gcm","password":"shadowcore-ss"}}"#,
        );
        let (port, mut node_proc) = sing_box_node(&inbound);
        let mut s = node("127.0.0.1", port);
        s.password = "shadowcore-ss".into();
        s.method = "aes-256-gcm".into();
        s.plugin = "shadow-tls".into();
        s.plugin_param =
            r#"{"version":3,"host":"quic.test","password":"shadowcore-stls","allowInsecure":true}"#
                .into();
        let backend = new(&s).expect("backend");
        let mut conn = backend
            .dial(&origin.to_string())
            .expect("dial through the shadowtls-wrapped sing-box node");
        assert_echo(&mut *conn, b"SHADOWCORE-ORIGIN-OK", "shadowtls+ss/sing-box");
        let _ = node_proc.kill();
    }

    /// A scripted in-process SS peer: accepts the node socket, derives the
    /// subkey from the wire salt, and echoes every decrypted record back as
    /// its own record until the peer's eof record or FIN. Reports how much
    /// plaintext arrived and whether the eof record was seen — so a dropped
    /// tail is attributed to the send or the receive direction exactly.
    struct EchoPeer {
        received: usize,
        eof_record: bool,
        sent: usize,
    }

    fn echo_peer(
        l: TcpListener,
        key: Vec<u8>,
        echo_back: bool,
    ) -> std::thread::JoinHandle<EchoPeer> {
        std::thread::spawn(move || {
            let (mut tcp, _) = l.accept().unwrap();
            let mut salt = vec![0u8; key.len()];
            tcp.read_exact(&mut salt).unwrap();
            let subkey = ss::subkey(&key, &salt, key.len()).unwrap();
            let mut opener = ss::Opener::new(Dispatch::by_name("aes-256-gcm", &subkey).unwrap());

            let mut my_salt = vec![0u8; key.len()];
            crate::ssr::rand_bytes(&mut my_salt);
            tcp.write_all(&my_salt).unwrap();
            let my_sub = ss::subkey(&key, &my_salt, key.len()).unwrap();
            let mut sealer =
                ss::Sealer::new(Dispatch::by_name("aes-256-gcm", &my_sub).unwrap(), my_salt);

            let mut wire = Vec::new();
            let mut buf = [0u8; 65536];
            let mut received = 0usize;
            let mut sent = 0usize;
            let mut saw_eof = false;
            let mut awaiting: Option<usize> = None;
            let mut done = false;
            while !done {
                let n = tcp.read(&mut buf).unwrap();
                if n == 0 {
                    break;
                }
                wire.extend_from_slice(&buf[..n]);
                loop {
                    let n = match awaiting {
                        Some(n) => n,
                        None => {
                            let ll = opener.length_record_len();
                            if wire.len() < ll {
                                break;
                            }
                            match opener.payload_len(&wire[..ll]).unwrap() {
                                ss::Record::Eof => {
                                    saw_eof = true;
                                    done = true;
                                    break;
                                }
                                ss::Record::Payload(p) => {
                                    wire.drain(..ll);
                                    awaiting = Some(p);
                                    p
                                }
                            }
                        }
                    };
                    let prl = opener.payload_record_len(n);
                    if wire.len() < prl {
                        break;
                    }
                    let mut rec: Vec<u8> = wire.drain(..prl).collect();
                    if !opener.payload_in_place(&mut rec).unwrap() {
                        panic!("peer: payload record failed authentication");
                    }
                    awaiting = None;
                    received += rec.len();
                    if echo_back {
                        let sealed = sealer.seal_record(&rec).unwrap();
                        tcp.write_all(&sealed).unwrap();
                        sent += rec.len();
                    }
                }
            }
            if echo_back {
                let eof = sealer.seal_eof().unwrap();
                tcp.write_all(&eof).unwrap();
            }
            let _ = tcp.shutdown(std::net::Shutdown::Both);
            EchoPeer {
                received,
                eof_record: saw_eof,
                sent,
            }
        })
    }

    /// R085 bisector: the same bulk shape as the sing-box cell but against
    /// the scripted peer — deterministic bytes both ways, the peer's own
    /// received/eof counters, and no external implementation. `pipe` and
    /// `poll_pipe` are both tried: a truncated transfer names the guilty
    /// direction and shape exactly.
    fn bulk_through(shape_poll: bool, total: usize) {
        use crate::io_util::{pipe, poll_pipe, TcpStreamBox};
        use std::net::Shutdown;
        use std::time::Instant;

        let pattern = |i: usize| (i >> 6) as u8 ^ i as u8;

        let key = [7u8; 32];
        let salt = [3u8; 32];
        let pl = TcpListener::bind("127.0.0.1:0").unwrap();
        let paddr = pl.local_addr().unwrap();
        let peer = echo_peer(pl, key.to_vec(), true);
        let node = test_stream(&key, &salt, std::net::TcpStream::connect(paddr).unwrap());

        let cl = TcpListener::bind("127.0.0.1:0").unwrap();
        let mut client = std::net::TcpStream::connect(cl.local_addr().unwrap()).unwrap();
        let (server_side, _) = cl.accept().unwrap();
        let relay = std::thread::spawn(move || {
            if shape_poll {
                poll_pipe(Box::new(TcpStreamBox::new(server_side)), Box::new(node))
                    .expect("poll_pipe");
            } else if let Err((_c, _r)) =
                pipe(Box::new(TcpStreamBox::new(server_side)), Box::new(node))
            {
                panic!("pipe refused the shareable pair");
            }
        });

        let writer = {
            let mut w = client.try_clone().unwrap();
            std::thread::spawn(move || {
                let mut buf = vec![0u8; 65536];
                let mut off = 0usize;
                while off < total {
                    let n = (total - off).min(buf.len());
                    for (k, b) in buf[..n].iter_mut().enumerate() {
                        *b = pattern(off + k);
                    }
                    w.write_all(&buf[..n]).unwrap();
                    off += n;
                }
                w.shutdown(Shutdown::Write).unwrap();
            })
        };

        let t0 = Instant::now();
        let mut got = 0usize;
        let mut buf = [0u8; 65536];
        loop {
            match client.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    for (k, b) in buf[..n].iter().enumerate() {
                        assert_eq!(*b, pattern(got + k), "byte {} diverged", got + k);
                    }
                    got += n;
                }
                Err(e) => panic!("client read: {e}"),
            }
        }
        let dt = t0.elapsed();
        writer.join().unwrap();
        let rep = peer.join().unwrap();
        eprintln!(
            "[ss-bulk-{}] peer received {} B (eof_record={}), client got {} B back in {dt:?} = {:.1} MB/s",
            if shape_poll { "poll" } else { "pipe" },
            rep.received,
            rep.eof_record,
            got,
            got as f64 / dt.as_secs_f64() / 1048576.0
        );
        let _ = relay.join();
        assert_eq!(rep.received, total, "the send path dropped bytes");
        assert!(rep.eof_record, "the peer never saw the eof record");
        assert_eq!(got, total, "the receive path dropped bytes");
    }

    #[test]
    fn pipe_carries_a_bulk_stream_without_dropping_the_tail() {
        bulk_through(false, 8 * 1024 * 1024);
    }

    /// The `SC_RELAY_POLL` shape — the same bulk transfer driven through
    /// `poll_pipe`'s nonblocking WouldBlock/wants_write machinery.
    #[test]
    fn poll_pipe_carries_a_bulk_stream_without_dropping_the_tail() {
        bulk_through(true, 8 * 1024 * 1024);
    }

    /// R085 regression pin — the write side must take the caller's whole
    /// buffer in one `write`, splitting at the 0x3FFF record cap. The
    /// one-record-per-call version returned `Ok(16383)` here and turned a
    /// 64 KiB pump write into four lock/seal/drain cycles; the reference
    /// opener on the peer proves every record still frames and decrypts
    /// byte-exact, in order, and the sealed eof record ends the stream.
    #[test]
    fn a_large_write_is_sealed_as_many_records_in_one_call() {
        const TOTAL: usize = 4 * ss::MAX_CHUNK + 1000;
        let pattern = |i: usize| (i >> 6) as u8 ^ i as u8;

        let key = [9u8; 32];
        let salt = [5u8; 32];
        let pl = TcpListener::bind("127.0.0.1:0").unwrap();
        let paddr = pl.local_addr().unwrap();
        let peer = echo_peer(pl, key.to_vec(), false);
        let mut st = test_stream(&key, &salt, std::net::TcpStream::connect(paddr).unwrap());

        let mut buf = vec![0u8; TOTAL];
        for (i, b) in buf.iter_mut().enumerate() {
            *b = pattern(i);
        }
        // One call consumes the lot: the ciphertext is queued, so the
        // plaintext is the stream's responsibility now.
        let n = st.write(&buf).unwrap();
        assert_eq!(
            n, TOTAL,
            "write must consume the whole buffer, not one record"
        );
        st.shutdown_write().unwrap();

        let rep = peer.join().unwrap();
        assert_eq!(rep.received, TOTAL, "the peer's opener lost or split bytes");
        assert!(rep.eof_record, "the eof record did not follow the data");
    }

    /// R085 batching pin: all four *buffered* records (65,532 plaintext
    /// bytes) fit in one call. TCP is a byte stream and may deliver fewer
    /// records per recv, so network packet timing cannot be this assertion's
    /// precondition. Waiting for unreceived records would deadlock keep-alive.
    #[test]
    fn a_read_fills_the_caller_buffer_across_records() {
        const RECORDS: usize = 4;
        const TOTAL: usize = RECORDS * ss::MAX_CHUNK;
        let pattern = |i: usize| (i >> 6) as u8 ^ i as u8;

        let key = [9u8; 32];
        let salt = [5u8; 32];
        let (client, _server) = connected_pair();
        let mut st = test_stream(&key, &salt, client);
        let payload: Vec<_> = (0..TOTAL).map(pattern).collect();
        let records: Vec<_> = payload.chunks(ss::MAX_CHUNK).collect();
        st.seed_read(&reply_records(&key, &records, false));
        let mut buf = [0u8; TOTAL];
        let n = st.read(&mut buf).unwrap();
        assert_eq!(
            n, TOTAL,
            "read must drain every decoded record into the caller's buffer"
        );
        for (i, b) in buf.iter().enumerate() {
            assert_eq!(*b, pattern(i), "byte {i} diverged");
        }
    }

    /// Independent-peer keep-alive: the origin sends the next short response
    /// only after the previous one reached the client. Returning data must
    /// not depend on the origin closing or filling a relay buffer.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn ss_keepalive_short_responses_through_a_sing_box_node() {
        use crate::backend::interop_test::sing_box_node;
        use std::time::Instant;

        for method in ["aes-256-gcm", "chacha20-ietf-poly1305"] {
            let (port, _node) = sing_box_node(&format!(
                r#"{{"type":"shadowsocks","tag":"ss","listen":"127.0.0.1","listen_port":__PORT__,"method":"{method}","password":"shadowcore-ss"}}"#,
            ));
            let listener = TcpListener::bind("127.0.0.1:0").unwrap();
            let target = listener.local_addr().unwrap().to_string();
            listener.set_nonblocking(true).unwrap();
            let origin = std::thread::spawn(move || -> io::Result<usize> {
                let deadline = Instant::now() + crate::testscale::dur_secs(5);
                let mut tcp = loop {
                    match listener.accept() {
                        Ok((tcp, _)) => break tcp,
                        Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                            if Instant::now() >= deadline {
                                return Err(io::ErrorKind::TimedOut.into());
                            }
                            std::thread::sleep(Duration::from_millis(2));
                        }
                        Err(e) => return Err(e),
                    }
                };
                // Winsock accepts can inherit the listener's nonblocking
                // mode. The request/response origin uses blocking reads.
                tcp.set_nonblocking(false)?;
                tcp.set_read_timeout(Some(crate::testscale::dur_secs(5)))?;
                tcp.set_write_timeout(Some(crate::testscale::dur_secs(5)))?;
                for round in 0..3u32 {
                    let mut request = [0u8; 4];
                    tcp.read_exact(&mut request)?;
                    assert_eq!(request, round.to_be_bytes());
                    let mut response = *b"PONG0000";
                    response[4..].copy_from_slice(&request);
                    tcp.write_all(&response)?;
                }
                let mut done = [0u8; 4];
                tcp.read_exact(&mut done)?;
                assert_eq!(&done, b"DONE");
                tcp.shutdown(Shutdown::Both)?;
                Ok(3)
            });
            let mut server = node("127.0.0.1", port);
            server.method = method.into();
            server.password = "shadowcore-ss".into();
            let mut remote = new(&server).unwrap().dial(&target).unwrap();
            let mut response = [0u8; 32 * 1024];
            for round in 0..3u32 {
                remote.write_all(&round.to_be_bytes()).unwrap();
                remote.flush().unwrap();
                let n = remote.read(&mut response).expect("keep-alive reply");
                assert_eq!(n, 8, "{method}: one reply before the next request");
                assert_eq!(&response[..4], b"PONG");
                assert_eq!(&response[4..n], &round.to_be_bytes());
            }
            remote.write_all(b"DONE").unwrap();
            remote.flush().unwrap();
            assert_eq!(remote.read(&mut response).unwrap(), 0);
            assert_eq!(origin.join().unwrap().unwrap(), 3);
            eprintln!("[ss-keepalive] {method}: 3/3 replies, one connection, clean EOF");
        }
    }

    /// The R085 harness shape against a real peer: a finite origin that
    /// answers a small request with a position-dependent body, then closes.
    /// sing-box relays the response; the cell verifies every byte back and
    /// the clean EOF — a truncated body or a premature stream end shows up
    /// as an exact byte position, and the origin's send count is the peer
    /// hit count. (A bulk-echo cell was tried first: sing-box's SS server
    /// tears down both directions on the client's upstream FIN — with or
    /// without the eof record, a bare FIN truncates identically — so the
    /// echo shape can never assert full return bytes through it. The
    /// server-closes shape is what the real harness measures.)
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn ss_downloads_a_full_body_through_a_sing_box_node() {
        download_full_body_from_sing_box("aes-256-gcm", "shadowcore-ss");
    }

    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn ss2022_downloads_a_full_body_through_a_sing_box_node() {
        download_full_body_from_sing_box(
            "2022-blake3-aes-256-gcm",
            "AAECAwQFBgcICQoLDA0ODxAREhMUFRYXGBkaGxwdHh8=",
        );
    }

    fn download_full_body_from_sing_box(method: &str, password: &str) {
        use crate::backend::interop_test::sing_box_node;
        use crate::io_util::{pipe, TcpStreamBox};
        use std::time::Instant;

        const TOTAL: usize = 8 * 1024 * 1024;
        let pattern = |i: usize| (i >> 6) as u8 ^ i as u8;

        // The origin: read the request marker, stream the body, close.
        let ol = TcpListener::bind("127.0.0.1:0").unwrap();
        let oaddr = ol.local_addr().unwrap();
        let origin = std::thread::spawn(move || {
            let (mut tcp, _) = ol.accept().unwrap();
            tcp.set_read_timeout(Some(crate::testscale::dur_secs(8)))
                .unwrap();
            tcp.set_write_timeout(Some(crate::testscale::dur_secs(8)))
                .unwrap();
            let mut seen = Vec::new();
            let mut b = [0u8; 4096];
            while !seen.windows(2).any(|w| w == b"GO") {
                let n = tcp.read(&mut b).unwrap();
                assert!(n > 0, "origin: client went away before the request");
                seen.extend_from_slice(&b[..n]);
            }
            let mut buf = vec![0u8; 65536];
            let mut sent = 0usize;
            while sent < TOTAL {
                let n = (TOTAL - sent).min(buf.len());
                for (k, x) in buf[..n].iter_mut().enumerate() {
                    *x = pattern(sent + k);
                }
                tcp.write_all(&buf[..n]).unwrap();
                sent += n;
            }
            tcp.shutdown(Shutdown::Both).unwrap();
            sent
        });

        let config = format!(
            r#"{{"type":"shadowsocks","tag":"ss","listen":"127.0.0.1","listen_port":__PORT__,"method":"{method}","password":"{password}"}}"#
        );
        let (ss_port, _node) = sing_box_node(&config);
        let mut s = node("127.0.0.1", ss_port);
        s.password = password.into();
        s.method = method.into();
        let remote = new(&s)
            .expect("backend")
            .dial(&oaddr.to_string())
            .expect("dial through sing-box");

        let cl = TcpListener::bind("127.0.0.1:0").unwrap();
        let mut client = std::net::TcpStream::connect(cl.local_addr().unwrap()).unwrap();
        client
            .set_read_timeout(Some(crate::testscale::dur_secs(8)))
            .unwrap();
        let (server_side, _) = cl.accept().unwrap();
        let relay = std::thread::spawn(move || {
            if let Err((_c, _r)) = pipe(Box::new(TcpStreamBox::new(server_side)), remote) {
                panic!("pipe refused the shareable pair");
            }
        });

        client.write_all(b"GO").unwrap();
        // The body must come back byte-exact and then end with a clean EOF.
        let t0 = Instant::now();
        let mut got = 0usize;
        let mut buf = [0u8; 65536];
        loop {
            match client.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    for (k, b) in buf[..n].iter().enumerate() {
                        assert_eq!(
                            *b,
                            pattern(got + k),
                            "byte {} diverged on the return path",
                            got + k
                        );
                    }
                    got += n;
                }
                Err(e) => panic!("client read: {e}"),
            }
        }
        let dt = t0.elapsed();
        // The origin has finished its direction. Finish ours before joining
        // the two-sided relay, whose other pump is still reading the client.
        client.shutdown(Shutdown::Write).unwrap();
        let sent = origin.join().unwrap();
        let _ = relay.join();
        eprintln!(
            "[ss-body] {sent} B served, {got} B received in {dt:?} = {:.1} MB/s",
            got as f64 / dt.as_secs_f64() / 1048576.0
        );
        assert_eq!(sent, TOTAL, "the origin did not finish the body");
        assert_eq!(
            got, TOTAL,
            "the download path dropped or truncated bytes ({got} of {TOTAL} arrived)"
        );
    }

    /// shadow-tls v2 — same detour chain as v3 but no sid forgery: the
    /// mimic handshake completes over a consistent transcript, then the
    /// first data record carries `trunc8(hmac)` answering the
    /// server-bytes transcript challenge.
    #[test]
    #[ignore = "needs .tools/peers sing-box — run with --ignored"]
    fn shadowtls_v2_wraps_shadowsocks_through_a_sing_box_node() {
        use crate::backend::interop_test::{assert_echo, echo_origin, sing_box_node};
        use rustls::pki_types::{CertificateDer, PrivateKeyDer};
        use std::sync::Arc;

        let mimic_l = TcpListener::bind("127.0.0.1:0").unwrap();
        let mimic_port = mimic_l.local_addr().unwrap().port();
        std::thread::spawn(move || {
            let cfg = rustls::ServerConfig::builder()
                .with_no_client_auth()
                .with_single_cert(
                    vec![
                        CertificateDer::from(crate::doq::tests::pem_der(
                            crate::doq::tests::LEAF_PEM,
                        )),
                        CertificateDer::from(crate::doq::tests::pem_der(crate::doq::tests::CA_PEM)),
                    ],
                    PrivateKeyDer::try_from(crate::doq::tests::pem_der(crate::doq::tests::KEY_PEM))
                        .expect("key"),
                )
                .expect("tls cfg");
            if let Ok((sock, _)) = mimic_l.accept() {
                let conn = rustls::ServerConnection::new(Arc::new(cfg)).unwrap();
                let mut owned = rustls::StreamOwned::new(conn, sock);
                let _ = owned.conn.complete_io(&mut owned.sock);
                let mut sink = [0u8; 4096];
                while owned.read(&mut sink).map(|n| n > 0).unwrap_or(false) {}
            }
        });

        let ss_port = TcpListener::bind("127.0.0.1:0")
            .unwrap()
            .local_addr()
            .unwrap()
            .port();
        let origin = echo_origin();
        let inbound = format!(
            r#"{{"type":"shadowtls","tag":"in","listen":"127.0.0.1","listen_port":__PORT__,"version":2,"password":"shadowcore-stls2","handshake":{{"server":"127.0.0.1","server_port":{mimic_port}}},"detour":"ssin"}},{{"type":"shadowsocks","tag":"ssin","listen":"127.0.0.1","listen_port":{ss_port},"method":"aes-256-gcm","password":"shadowcore-ss"}}"#,
        );
        let (port, mut node_proc) = sing_box_node(&inbound);
        let mut s = node("127.0.0.1", port);
        s.password = "shadowcore-ss".into();
        s.method = "aes-256-gcm".into();
        s.plugin = "shadow-tls".into();
        s.plugin_param =
            r#"{"version":2,"host":"quic.test","password":"shadowcore-stls2","allowInsecure":true}"#
                .into();
        let backend = new(&s).expect("backend");
        let mut conn = backend
            .dial(&origin.to_string())
            .expect("dial through the shadowtls-v2-wrapped sing-box node");
        assert_echo(
            &mut *conn,
            b"SHADOWCORE-ORIGIN-OK",
            "shadowtls-v2+ss/sing-box",
        );
        let _ = node_proc.kill();
    }
}
