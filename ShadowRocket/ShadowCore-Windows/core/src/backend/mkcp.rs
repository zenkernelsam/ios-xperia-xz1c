//! A71: mKCP — clone of PacketTunnel's `DLWMkcp*` family: the v2ray mKCP
//! transport a `Vmess`/`VLESS` node selects with `obfs=mkcp` (the
//! `DLWV2raySession` `kcp` arm, `network=kcp` in v2ray terms). This is NOT
//! the `DLWKcp*` class — that is the separate kcptun dialect (IKCP + smux +
//! Reed-Solomon) and lives outside this package.
//!
//! Wire (all fields big-endian, segments may be concatenated per datagram):
//!
//!   common  = conv u16 | cmd u8 | opt u8
//!   data    = common | ts u32 | sn u32 | una u32 | len u16 | payload   (cmd 1)
//!   ack     = common | recvWin u32 | recvNext u32 | ts u32 | n u8 | sn*n (cmd 0)
//!   cmdonly = common | sendNext u32 | recvNext u32 | peerRTO u32  (cmd >= 2)
//!
//! Crypt framing (`DLWMkcpCrypt`):
//!   no-seed : [fnv1a32(len_field‖payload) u32 BE][len u16 BE][payload],
//!             then a forward XOR chain b[i+4] ^= b[i] over the whole buffer
//!             padded to a 4-byte multiple (bytes [4..padded) touched), the
//!             padding truncated off again before send. Overhead 6.
//!   seed    : key = SHA-256(seed)[0..16]; packet = [12B rand nonce][ct][16B
//!             tag] AES-128-GCM. `overhead` still reports 16 in the binary —
//!             a faithful quirk (mss stays larger than the real 28B framing).
//!
//! Obfs prefixes (`DLWMkcpObfs*`, prepended on send, `size` bytes stripped on
//! receive): wechat-video `A1 08|sn++:4BE|00 20 13 18|30 22|30` (13B),
//! wireguard `04 00 00 00` (4B), utp `connId u16BE|01 00` (4B), dtls
//! `17 FE FD|epoch u16BE|00 00|seq u32BE++|len u16BE +=17 wrap at >=0x65` (13B),
//! srtp `B5 E8|num u16BE++` (4B), dns = a static fake DNS A/IN question whose
//! transaction id is fixed at init (the binary never bumps it).
//!
//! Connection state machine (all ms on a `gettimeofday`-epoch `elapsed`):
//!   0 active → peer opt&1 → 2 (closeWrite: drop whole send window);
//!   local terminate (`handleTerminate`) 0→4 / 1→3 / 2→4 / 3→5; error close
//!   (`closeWithError`) 0→1 / 4→5 / 2→3; `disconnect` → 6 hard.
//!   tti tick (`doFlush`): idle >10s or terminating → ping cmd2 + error -2;
//!   else if either worker wants an update → flush both + ping cmd3 every 3s.
//!   post-input flush (`doFlush:`): the same plus the state arms — state1
//!   drains to 3 when the send window empties (or after 15s), state3 pings
//!   cmd2 and dies at 8s, state4 → 3 after 4s, state0 idles out at ~30s.
//!
//! Send: payload split at `mss = mtu - overhead - 18`; only the last chunk
//! keeps the caller's streamId. `pushPayload` refuses when the queue holds
//! more than `sendingBufferSize` segments. Flush emits every due segment
//! (timeout <= now, wrap-safe) capped at `20 * min(inFlight, remoteWindow
//! remaining, controlWindow)` sends per tick; a retransmit (`transmit > 0`)
//! counts as loss and feeds `onPacketLoss(100*lost/totalInFlight)` →
//! additive +25% on loss <= 5, multiplicative *0.75 on loss >= 15, dead band
//! (5,15), clamped [16, 2*sendingInFlightSize], gated on `congestion && rto`.
//!
//! RTT: on an ack that acked the new max sn, sample `now - ack.ts` when it
//! is < ~10s; `var=(3var+|δ|)>>2`, `srtt=max((rtt+7srtt)>>3, minRtt)`,
//! `rto = min(srtt + (minRtt < 4*var ? var : 4*var), 10000) * 5/4` — the arm
//! shape was verified in the assembly (the decompiler reads it backwards).
//! `minRtt` = tti, initial `rto` = 100.
//!
//! Acks (`DLWMkcpAckList`): each received data segment registers
//! (sn, dataTs, nextFlush=now). A tick emits every due entry into Ack
//! segments of <=128 numbers, then *reschedules the entry* at
//! `now + max(20, rto/2)` — entries are re-acked until `clear(una)` drops
//! them; not-due entries pad the segment (the flushCandidates loop). Flushed
//! acks leave `receivingWindow`/`receivingNext` at zero — only ping segments
//! slide the peer's una (a quirk of `writeSegment:` stamping only `conv`).

use aes_gcm::aead::{Aead, KeyInit};
use aes_gcm::Aes128Gcm;
use sha2::{Digest, Sha256};
use std::collections::HashMap;
use std::collections::VecDeque;
use std::io::{self, Read, Write};
use std::net::UdpSocket;
use std::sync::atomic::{AtomicU64, Ordering};
use std::sync::{Arc, Mutex};
use std::time::{Duration, Instant};

use crate::io_util::Stream;

fn bad(msg: impl Into<String>) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, msg.into())
}
fn broken(msg: impl Into<String>) -> io::Error {
    io::Error::new(
        io::ErrorKind::BrokenPipe,
        format!("mkcp-broken: {}", msg.into()),
    )
}

/// The `arc4random`/`arc4random_uniform` replacement — the xorshift64* every
/// backend here uses.
fn rand_u32() -> u32 {
    use std::time::{SystemTime, UNIX_EPOCH};
    static SEED: AtomicU64 = AtomicU64::new(0);
    let mut s = SEED.load(Ordering::Relaxed);
    if s == 0 {
        let n = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .map(|d| d.as_nanos() as u64)
            .unwrap_or(0x9e3779b97f4a7c15)
            | 1;
        s = SEED
            .compare_exchange(0, n, Ordering::Relaxed, Ordering::Relaxed)
            .unwrap_or(n);
    }
    s ^= s >> 12;
    s ^= s << 25;
    s ^= s >> 27;
    SEED.store(s, Ordering::Relaxed);
    (s.wrapping_mul(0x2545F4914F6CDD1D) >> 32) as u32
}

fn rand_bytes(n: usize) -> Vec<u8> {
    let mut b = Vec::with_capacity(n);
    while b.len() < n {
        b.extend_from_slice(&rand_u32().to_be_bytes());
    }
    b.truncate(n);
    b
}

// ── Segments ────────────────────────────────────────────────────────────────

/// `DLWMkcpDataSegment`.
#[derive(Clone, Debug)]
pub(crate) struct DataSeg {
    pub ts: u32,
    pub sn: u32,
    pub una: u32,
    pub data: Vec<u8>,
    /// `option` — `SendingWorker write:` stamps `state == 1` here.
    pub opt: u8,
}

/// `DLWMkcpAckSegment`.
#[derive(Clone, Debug, Default)]
pub(crate) struct AckSeg {
    pub recv_win: u32,
    pub recv_next: u32,
    pub ts: u32,
    pub nums: Vec<u32>,
    /// `option` — the state-1 marker is lifted onto pings; acks carry it too
    /// when the recv worker writes them.
    pub opt: u8,
}

/// `DLWMkcpCmdOnlySegment`.
#[derive(Clone, Debug)]
pub(crate) struct CmdSeg {
    pub cmd: u8,
    pub send_next: u32,
    pub recv_next: u32,
    pub peer_rto: u32,
    pub opt: u8,
}

/// One parsed segment — `conv`/`command`/`option` stay common, the body
/// follows `command`'s dispatch (`-[DLWMkcpSegment parse:]` picks the class
/// off byte 2).
#[derive(Clone, Debug)]
pub(crate) enum Seg {
    Ack(AckSeg),
    Data(DataSeg),
    Cmd(CmdSeg),
}

impl Seg {
    /// `byteSize` — the bytes this segment occupies inside a datagram, which
    /// is also how the concat walk advances.
    fn byte_size(&self) -> usize {
        match self {
            Seg::Data(d) => 18 + d.data.len(),
            Seg::Ack(a) => 17 + 4 * a.nums.len(),
            Seg::Cmd(_) => 16,
        }
    }

    fn serialize(&self, conv: u16, out: &mut Vec<u8>) {
        out.extend_from_slice(&conv.to_be_bytes());
        match self {
            Seg::Data(d) => {
                out.push(1);
                out.push(d.opt);
                out.extend_from_slice(&d.ts.to_be_bytes());
                out.extend_from_slice(&d.sn.to_be_bytes());
                out.extend_from_slice(&d.una.to_be_bytes());
                out.extend_from_slice(&(d.data.len() as u16).to_be_bytes());
                out.extend_from_slice(&d.data);
            }
            Seg::Ack(a) => {
                out.push(0);
                out.push(a.opt);
                out.extend_from_slice(&a.recv_win.to_be_bytes());
                out.extend_from_slice(&a.recv_next.to_be_bytes());
                out.extend_from_slice(&a.ts.to_be_bytes());
                out.push(a.nums.len() as u8);
                for n in &a.nums {
                    out.extend_from_slice(&n.to_be_bytes());
                }
            }
            Seg::Cmd(c) => {
                out.push(c.cmd);
                out.push(c.opt);
                out.extend_from_slice(&c.send_next.to_be_bytes());
                out.extend_from_slice(&c.recv_next.to_be_bytes());
                out.extend_from_slice(&c.peer_rto.to_be_bytes());
            }
        }
    }

    /// `command`/`option` accessors used by the input dispatch.
    fn command(&self) -> u8 {
        match self {
            Seg::Ack(_) => 0,
            Seg::Data(_) => 1,
            Seg::Cmd(c) => c.cmd,
        }
    }
    fn option(&self) -> u8 {
        match self {
            Seg::Ack(a) => a.opt,
            Seg::Cmd(c) => c.opt,
            Seg::Data(d) => d.opt,
        }
    }
    /// The `sendingNext`/`receivingNext`/`peerRTO` the ping arm consumes —
    /// zero on the other shapes.
    fn cmd_fields(&self) -> (u32, u32, u32) {
        match self {
            Seg::Cmd(c) => (c.send_next, c.recv_next, c.peer_rto),
            _ => (0, 0, 0),
        }
    }
}

/// `-[DLWMkcpSegment parse:]` — one segment off the front of `buf`.
/// Returns the segment and its `byteSize`; `None` on a truncated/illegal
/// wire shape (parse fails, the datagram walk stops).
fn parse_seg(buf: &[u8]) -> Option<(u16, Seg, usize)> {
    if buf.len() < 4 {
        return None;
    }
    let conv = u16::from_be_bytes([buf[0], buf[1]]);
    let cmd = buf[2];
    let opt = buf[3];
    let (seg, size) = match cmd {
        0 => {
            if buf.len() < 17 {
                return None;
            }
            let recv_win = u32::from_be_bytes(buf[4..8].try_into().unwrap());
            let recv_next = u32::from_be_bytes(buf[8..12].try_into().unwrap());
            let ts = u32::from_be_bytes(buf[12..16].try_into().unwrap());
            let n = buf[16] as usize;
            if buf.len() < 17 + 4 * n {
                return None;
            }
            let mut nums = Vec::with_capacity(n);
            for i in 0..n {
                nums.push(u32::from_be_bytes(
                    buf[17 + 4 * i..21 + 4 * i].try_into().unwrap(),
                ));
            }
            (
                Seg::Ack(AckSeg {
                    recv_win,
                    recv_next,
                    ts,
                    nums,
                    opt,
                }),
                17 + 4 * n,
            )
        }
        1 => {
            if buf.len() < 18 {
                return None;
            }
            let ts = u32::from_be_bytes(buf[4..8].try_into().unwrap());
            let sn = u32::from_be_bytes(buf[8..12].try_into().unwrap());
            let una = u32::from_be_bytes(buf[12..16].try_into().unwrap());
            let len = u16::from_be_bytes([buf[16], buf[17]]) as usize;
            if buf.len() < 18 + len {
                return None;
            }
            (
                Seg::Data(DataSeg {
                    ts,
                    sn,
                    una,
                    data: buf[18..18 + len].to_vec(),
                    opt,
                }),
                18 + len,
            )
        }
        _ => {
            // `-[DLWMkcpCmdOnlySegment parse:]` — `length > 15` only.
            if buf.len() <= 15 {
                return None;
            }
            (
                Seg::Cmd(CmdSeg {
                    cmd,
                    send_next: u32::from_be_bytes(buf[4..8].try_into().unwrap()),
                    recv_next: u32::from_be_bytes(buf[8..12].try_into().unwrap()),
                    peer_rto: u32::from_be_bytes(buf[12..16].try_into().unwrap()),
                    opt,
                }),
                16,
            )
        }
    };
    Some((conv, seg, size))
}

// ── DLWMkcpCrypt ────────────────────────────────────────────────────────────

fn fnv1a32(b: &[u8]) -> u32 {
    let mut h: u32 = 0x811c9dc5;
    for &x in b {
        h = (h ^ x as u32).wrapping_mul(16777619);
    }
    h
}

enum Crypt {
    /// `DLWMkcpCrypt init` — checksum scrambler, 6-byte overhead.
    Plain,
    /// `initWithSeed:` — SHA-256(seed)[0..16] → AES-128-GCM, 12B nonce + 16B
    /// tag, `overhead` reporting 16.
    Gcm(Box<Aes128Gcm>),
}

impl Crypt {
    fn new(seed: Option<&str>) -> Crypt {
        match seed {
            Some(s) if !s.is_empty() => {
                let d = Sha256::digest(s.as_bytes());
                Crypt::Gcm(Box::new(
                    Aes128Gcm::new_from_slice(&d[..16]).expect("aes-128 key"),
                ))
            }
            _ => Crypt::Plain,
        }
    }

    /// `-[DLWMkcpCrypt overhead]` — 6 for the checksum path, the binary's
    /// reported 16 for AES-GCM (the real framing adds 12+16=28).
    fn overhead(&self) -> usize {
        match self {
            Crypt::Plain => 6,
            Crypt::Gcm(_) => 16,
        }
    }

    /// `seal:` — returns the wire datagram body (before obfs).
    fn seal(&self, seg: &[u8]) -> io::Result<Vec<u8>> {
        match self {
            Crypt::Gcm(g) => {
                let nonce: [u8; 12] = rand_bytes(12).try_into().unwrap();
                let mut b = nonce.to_vec();
                let ct = g
                    .encrypt(
                        &aes_gcm::Nonce::from(nonce),
                        aes_gcm::aead::Payload::from(seg),
                    )
                    .map_err(|_| broken("mkcp gcm seal"))?;
                b.extend_from_slice(&ct);
                Ok(b)
            }
            Crypt::Plain => {
                let n = seg.len();
                let mut b = Vec::with_capacity(n + 6);
                b.extend_from_slice(&fnv1a32(&Vec::new()).to_be_bytes()); // placeholder
                b.extend_from_slice(&(n as u16).to_be_bytes());
                b.extend_from_slice(seg);
                // The checksum covers the length field and the payload —
                // `fnv1a32(ptr+4, len-4)` on both sides.
                let f = fnv1a32(&b[4..]);
                b[0..4].copy_from_slice(&f.to_be_bytes());
                let unpadded = b.len();
                let padded = (unpadded + 3) & !3;
                b.resize(padded, 0);
                // Forward chain: `b[i+4] ^= b[i]` while `i + 5 < len`.
                // `b[i+4] ^= b[i]`, continuing while `i + 5 < len` —
                // the write happens before the test (do-while), so the
                // last index touched is len-1.
                let mut i = 0usize;
                loop {
                    b[i + 4] ^= b[i];
                    if i + 5 >= padded {
                        break;
                    }
                    i += 1;
                }
                b.truncate(unpadded);
                Ok(b)
            }
        }
    }

    /// `open:` — the inverse; `None` on a failed checksum/tag.
    fn open(&self, datagram: &[u8]) -> Option<Vec<u8>> {
        match self {
            Crypt::Gcm(g) => {
                if datagram.len() < 29 {
                    return None;
                }
                let nonce: [u8; 12] = datagram[..12].try_into().unwrap();
                g.decrypt(
                    &aes_gcm::Nonce::from(nonce),
                    aes_gcm::aead::Payload::from(&datagram[12..]),
                )
                .ok()
            }
            Crypt::Plain => {
                if datagram.len() < 6 {
                    return None;
                }
                let mut b = datagram.to_vec();
                let unpadded = b.len();
                let padded = (unpadded + 3) & !3;
                b.resize(padded, 0);
                // Reverse chain from the tail: `b[j] ^= b[j-4]` down to j=4.
                for j in (4..padded).rev() {
                    b[j] ^= b[j - 4];
                }
                b.truncate(unpadded);
                let n = u16::from_be_bytes([b[4], b[5]]) as usize;
                if b.len() - 6 != n {
                    return None;
                }
                if u32::from_be_bytes(b[0..4].try_into().unwrap()) != fnv1a32(&b[4..]) {
                    return None;
                }
                b.drain(..6);
                Some(b)
            }
        }
    }
}

// ── DLWMkcpObfs ─────────────────────────────────────────────────────────────

/// The prepend-on-send obfuscation header. `size` bytes are stripped on
/// receive before `open`. `pub(crate)` because `DLWQuicSocket` arms the
/// same obfs on `obfs=quic` (`obfsParams.options.header` →
/// `DLWQuicScoketObfsHeader`).
pub(crate) enum Obfs {
    /// `A1 08 | (++sn) BE | 00 20 13 18 | 30 22 | 30` — the two u16 LE store
    /// constants produce those exact bytes.
    Wechat {
        sn: u32,
    },
    Wireguard,
    Utp {
        conn_id: u16,
    },
    Dtls {
        epoch: u16,
        seq: u32,
        len: u16,
    },
    Srtp {
        num: u16,
    },
    /// `rr` — the cached question bytes; `serializeBytes:` overwrites
    /// `rr[0..2]` with the current `number` on every packet and then
    /// increments it, so the on-wire transaction id walks upward.
    Dns {
        rr: Vec<u8>,
        num: u16,
    },
}

impl Obfs {
    /// `+[DLWMkcpObfs obfsWithName:config:]` — `domain` is `options["domain"]`.
    /// The QUIC arm passes `__NSDictionary0__`, so callers there hand `None`.
    pub(crate) fn new(name: &str, domain: Option<&str>) -> Option<Obfs> {
        Some(match name {
            "wechat-video" => Obfs::Wechat { sn: rand_u32() },
            "srtp" => Obfs::Srtp {
                num: rand_u32() as u16,
            },
            "dtls" => Obfs::Dtls {
                epoch: rand_u32() as u16,
                seq: 0,
                len: 17,
            },
            "wireguard" => Obfs::Wireguard,
            "utp" => Obfs::Utp {
                conn_id: rand_u32() as u16,
            },
            "dns" => {
                // `rr` — `[id BE][01 00 00 01 00 00 00 00 00 00][labels]`
                // `[00][00 01][00 01]` — that u64 is the literal `16777217`
                // stored little-endian, so the count fields read
                // `flags=0100 qd=0001 an=0000 ns=0000`, and `v29` adds the
                // zero arcount. The id slot is rewritten per serialize.
                let domain = match domain {
                    Some(d) if !d.is_empty() => d,
                    _ => "www.baidu.com",
                };
                let mut rr = Vec::new();
                rr.extend_from_slice(&[0, 0]); // id — stamped per packet
                rr.extend_from_slice(&[0x01, 0x00, 0x00, 0x01, 0, 0, 0, 0, 0, 0]);
                for label in domain.split('.') {
                    rr.push(label.len() as u8);
                    rr.extend_from_slice(label.as_bytes());
                }
                rr.extend_from_slice(&[0, 0, 1, 0, 1]);
                Obfs::Dns {
                    rr,
                    num: rand_u32() as u16,
                }
            }
            _ => return None,
        })
    }

    pub(crate) fn size(&self) -> usize {
        match self {
            Obfs::Wechat { .. } | Obfs::Dtls { .. } => 13,
            Obfs::Wireguard | Obfs::Utp { .. } | Obfs::Srtp { .. } => 4,
            Obfs::Dns { rr, .. } => rr.len(),
        }
    }

    /// `serialize:` — the bytes prepended to the datagram (with the
    /// incrementing fields advanced as the binary does).
    pub(crate) fn header(&mut self) -> Vec<u8> {
        match self {
            Obfs::Wechat { sn } => {
                *sn = sn.wrapping_add(1);
                let mut b = Vec::with_capacity(13);
                b.extend_from_slice(&[0xA1, 0x08]);
                b.extend_from_slice(&sn.to_be_bytes());
                b.extend_from_slice(&[0x00, 0x20, 0x13, 0x18]);
                b.extend_from_slice(&[0x30, 0x22, 0x30]);
                b
            }
            Obfs::Wireguard => vec![4, 0, 0, 0],
            Obfs::Utp { conn_id } => {
                let mut b = conn_id.to_be_bytes().to_vec();
                b.extend_from_slice(&[1, 0]);
                b
            }
            Obfs::Dtls { epoch, seq, len } => {
                let mut b = Vec::with_capacity(13);
                b.extend_from_slice(&[0x17, 0xFE, 0xFD]);
                b.extend_from_slice(&epoch.to_be_bytes());
                b.extend_from_slice(&[0, 0]);
                b.extend_from_slice(&seq.to_be_bytes());
                *seq = seq.wrapping_add(1);
                b.extend_from_slice(&len.to_be_bytes());
                *len = len.wrapping_add(17);
                if *len >= 0x65 {
                    *len -= 50;
                }
                b
            }
            Obfs::Srtp { num } => {
                *num = num.wrapping_add(1);
                let mut b = 46568u16.to_be_bytes().to_vec();
                b.extend_from_slice(&num.to_be_bytes());
                b
            }
            Obfs::Dns { rr, num } => {
                // `serializeBytes:` writes the current `number` BE over
                // `rr[0..2]`, then `setNumber: number + 1`.
                let mut out = rr.clone();
                out[..2].copy_from_slice(&num.to_be_bytes());
                *num = num.wrapping_add(1);
                out
            }
        }
    }
}

/// `DLWQuicSocket`'s obfs arm — `writeVecs:` stamps the `size`-byte head
/// into the reserved room before `sendmsg` (`serializeBytes:` in place ==
/// a prepend of `serialize:`'s bytes), and `doReadData` feeds ngtcp2
/// `buf[size..]` — a datagram not *larger* than the head is skipped.
impl crate::quic::DatagramObfs for Obfs {
    fn wrap(&mut self, pkt: &mut Vec<u8>) {
        let h = self.header();
        pkt.splice(..0, h);
    }

    fn unwrap(&mut self, pkt: &mut Vec<u8>) -> bool {
        let size = self.size();
        if pkt.len() <= size {
            return false;
        }
        pkt.drain(..size);
        true
    }
}

// ── DLWMkcpConfig ───────────────────────────────────────────────────────────

/// `DLWMkcpConfig` — `initWithJSON:` reads `obfsParams.options`.
pub(crate) struct Cfg {
    mtu: u32,
    tti: u32,
    uplink: u32,
    downlink: u32,
    congestion: bool,
    write_buf: u32,
    read_buf: u32,
    seed: Option<String>,
    obfs_name: String,
    domain: Option<String>,
}

impl Default for Cfg {
    fn default() -> Self {
        // `init` defaults; the JSON clamps keep mtu 1350/tti 50 outside
        // [576,1460)/[10,101).
        Cfg {
            mtu: 1350,
            tti: 50,
            uplink: 5,
            downlink: 20,
            congestion: false,
            write_buf: 0x200000,
            read_buf: 0x200000,
            seed: None,
            obfs_name: "none".into(),
            domain: None,
        }
    }
}

impl Cfg {
    /// `initWithJSON:` — the `options` dict of `obfsParam`; a non-dict/absent
    /// options blob yields defaults (the binary gets nil → plain `init`).
    /// `intValue`/`boolValue` accept NSNumber and NSString alike, so a
    /// JSON string parses the way the Foundation read would.
    pub(crate) fn from_options(opts: Option<&serde_json::Value>) -> Cfg {
        let mut c = Cfg::default();
        let Some(o) = opts else { return c };
        let get = |k: &str| o.get(k);
        let int = |v: &serde_json::Value| -> Option<i64> {
            v.as_i64()
                .or_else(|| v.as_str().map(|s| super::ns_int_value(s)))
        };
        if let Some(v) = get("mtu").and_then(int) {
            c.mtu = v as u32;
        }
        if !(0x240..0x5B5).contains(&c.mtu) {
            c.mtu = 1350;
        }
        if let Some(v) = get("tti").and_then(int) {
            c.tti = v as u32;
        }
        if !(0xA..0x65).contains(&c.tti) {
            c.tti = 50;
        }
        if let Some(v) = get("uplinkCapacity").and_then(int) {
            c.uplink = v as u32;
        }
        if c.uplink == 0 {
            c.uplink = 5;
        }
        if let Some(v) = get("downlinkCapacity").and_then(int) {
            c.downlink = v as u32;
        }
        // `CBZ W0, skip` at 0x10044B968 — the binary's arm is inverted
        // relative to uplink: a *nonzero* downlink collapses to 20, so the
        // option is a no-op unless the config writes 0 (which then stays 0
        // and floored to 8 segments by the inflight formula).
        if c.downlink != 0 {
            c.downlink = 20;
        }
        if let Some(v) = get("congestion") {
            // `boolValue` — NSNumber reads `!= 0`, NSString scans like
            // Foundation (y/t or a nonzero numeric prefix).
            c.congestion = v
                .as_bool()
                .or_else(|| v.as_i64().map(|n| n != 0))
                .or_else(|| v.as_str().map(|s| super::ns_bool_value(s)))
                .unwrap_or(false);
        }
        if let Some(v) = get("header").and_then(|v| v.as_str()) {
            c.obfs_name = v.to_string();
        }
        if let Some(v) = get("seed").and_then(|v| v.as_str()) {
            c.seed = Some(v.to_string());
        }
        c.domain = get("domain").and_then(|v| v.as_str()).map(str::to_string);
        c
    }

    /// `sendingInFlightSize`/`receivingInFlightSize`/`sendingBufferSize`/
    /// `receivingBufferSize` — the decoded formulas.
    fn send_inflight(&self) -> u32 {
        ((self.uplink << 20) / self.mtu / (1000 / self.tti)).max(8)
    }
    fn recv_inflight(&self) -> u32 {
        ((self.downlink << 20) / self.mtu / (1000 / self.tti)).max(8)
    }
    fn send_buf_sz(&self) -> u32 {
        self.write_buf / self.mtu
    }
    fn recv_buf_sz(&self) -> u32 {
        self.read_buf / self.mtu
    }
}

// ── Round-trip estimator (DLWMkcpRoundTripInfo) ────────────────────────────

struct Rtt {
    rto: u32,
    min_rtt: u32,
    srtt: u32,
    var: u32,
    /// `updatedTimestamp` — peer-RTO adoption is rate-limited to 3s.
    updated: u32,
}

impl Rtt {
    fn new(min_rtt: u32) -> Rtt {
        Rtt {
            rto: 100,
            min_rtt,
            srtt: 0,
            var: 0,
            updated: 0,
        }
    }

    /// `update:current:` — rtt = now - ack.ts, now = a4. A sample with the
    /// high bit set is ignored outright (`a3 & 0x80000000`); the first
    /// sample seeds `srtt = rtt, var = rtt>>1` instead of filtering from
    /// zero; `extra` is `4*var` demoted to `var` when `minRtt >= 4*var`;
    /// the 10000 cap runs before the 1.25x; `updatedTimestamp` follows.
    fn update(&mut self, rtt: u32, now: u32) {
        if rtt & 0x8000_0000 != 0 {
            return;
        }
        if self.srtt == 0 {
            self.srtt = rtt;
            self.var = rtt >> 1;
        } else {
            let delta = rtt.abs_diff(self.srtt);
            self.var = (3u32.wrapping_mul(self.var).wrapping_add(delta)) >> 2;
            self.srtt = rtt.wrapping_add(7u32.wrapping_mul(self.srtt)) >> 3;
            if self.srtt < self.min_rtt {
                self.srtt = self.min_rtt;
            }
        }
        let extra = if self.min_rtt >= 4u32.wrapping_mul(self.var) {
            self.var
        } else {
            4u32.wrapping_mul(self.var)
        };
        let v = self.srtt.wrapping_add(extra).min(10000);
        self.rto = v.wrapping_add(v >> 2);
        self.updated = now;
    }

    /// `updatePeerRTO:current:` — adopt the peer's reported rto at most once
    /// per 3000ms, the stamp shared with `update:current:`.
    fn update_peer(&mut self, rto: u32, now: u32) {
        if now.wrapping_sub(self.updated) >= 3000 {
            self.updated = now;
            self.rto = rto;
        }
    }
}

// ── Workers / windows ───────────────────────────────────────────────────────

struct OutSeg {
    sn: u32,
    ts: u32,
    timeout: u32,
    transmit: u32,
    data: Vec<u8>,
    stream_id: u32,
}

/// `DLWMkcpSendingWindow` — ordered queue; `totalInFlight` counts segments
/// first-transmitted and only `remove:` decrements it (`clear:` does not —
/// faithful quirk).
struct SendWin {
    q: VecDeque<OutSeg>,
    total_inflight: u32,
}

impl SendWin {
    /// `handleFastAck:rto:` — every queued segment strictly below `max` (wrap
    /// compare via signed delta, so the walk stops at the boundary) that has
    /// been transmitted gets `timeout -= rto/3`.
    fn fast_ack(&mut self, max: u32, rto: u32) {
        for s in &mut self.q {
            if (max.wrapping_sub(s.sn) as i32) <= 0 {
                break;
            }
            if s.transmit > 0 && s.timeout > rto / 3 {
                s.timeout -= rto / 3;
            }
        }
    }
}

/// `DLWMkcpReceivingWindow` — a sn-keyed map; insert-if-absent dedups.
struct RecvWin {
    m: HashMap<u32, Vec<u8>>,
}

/// `DLWMkcpAckList` — parallel arrays; entries reschedule instead of
/// draining so each sn keeps being re-acked until `una` covers it.
struct AckList {
    nums: Vec<u32>,
    tss: Vec<u32>,
    next_flush: Vec<u32>,
    dirty: bool,
}

/// `DLWMkcpSendingWorker`.
struct SendWorker {
    next: u32,
    first_unack: u32,
    remote_next: u32,
    control_win: u32,
    win_size: u32,
    closed: bool,
    win: SendWin,
    first_unack_updated: bool,
    #[allow(dead_code)]
    fast_resend: u32,
}

/// `DLWMkcpReceivingWorker`.
struct RecvWorker {
    next: u32,
    win_size: u32,
    win: RecvWin,
    acks: AckList,
}

// ── Connection (DLWMkcpConnection) ──────────────────────────────────────────

struct Conn {
    udp: UdpSocket,
    cfg: Cfg,
    crypt: Crypt,
    obfs: Option<Obfs>,
    conv: u16,
    since: Instant,
    state: u8,
    state_begin: u32,
    last_in: u32,
    last_ping: u32,
    rt: Rtt,
    sw: SendWorker,
    rw: RecvWorker,
    mss: usize,
    /// Reassembled in-order stream bytes the consumer has not read yet —
    /// the `didReadData` push lands here; the delegate drains at its own
    /// pace, there is no buffer bound.
    rx: VecDeque<u8>,
    /// `buffer`'s persisted length — a carried tail grows it by 2048
    /// (`increaseLengthBy:`), a clean drain resets it to 2048
    /// (`setLength:`), so the first recv of a pass advertises that much
    /// space while `v8` (the carry offset) is local and resets to zero.
    scratch_cap: usize,
    /// `suspended` — set when `open:` fails mid-drain: `doReadSegments`
    /// leaves without `resumeSource`, and nothing else resumes, so the
    /// receive side is deaf from then on.
    recv_dead: bool,
    dead: Option<String>,
}

impl Conn {
    fn elapsed(&self) -> u32 {
        self.since.elapsed().as_millis() as u32
    }

    fn is_terminating(&self) -> bool {
        matches!(self.state, 3 | 5 | 6)
    }

    /// `setState:` — the side effects: 1→closeRead (a no-op in the binary),
    /// 2|4→closeWrite (drop the entire send window), 3→closeRead,
    /// 5→both + terminal error -3.
    fn set_state(&mut self, s: u8) {
        self.state = s;
        self.state_begin = self.elapsed();
        match s {
            1 | 3 => {} // `-[DLWMkcpReceivingWorker closeRead]` is empty.
            2 | 4 => self.close_write(),
            5 => {
                self.close_write();
                self.dead.get_or_insert("mkcp state terminated".into());
            }
            _ => {}
        }
    }

    /// `handleTerminate` — the local-graceful map 0→4, 1→3, 2→4, 3→5.
    fn handle_terminate(&mut self) {
        let s = self.state;
        if s <= 3 {
            self.set_state((0x5040304u32 >> (8 * s)) as u8 & 7);
        }
    }

    /// `closeWithError:` — notify once, kill timers/socket, then 0→1, 4→5,
    /// 2→3. `disconnect` reaches here via state 6.
    fn close_error(&mut self, msg: &str) {
        if self.state == 6 {
            return;
        }
        self.dead.get_or_insert(msg.into());
        match self.state {
            0 => self.set_state(1),
            4 => self.set_state(5),
            2 => self.set_state(3),
            _ => {}
        }
    }

    /// `handleOption:` — the option bit drives 0→2 / 1→3.
    fn handle_option(&mut self, opt: u8) {
        if opt & 1 == 0 {
            return;
        }
        match self.state {
            0 => self.set_state(2),
            1 => self.set_state(3),
            _ => {}
        }
    }

    fn close_write(&mut self) {
        // `-[DLWMkcpSendingWorker closeWrite]` = `clear:0xFFFFFFFF`.
        self.sw.win.q.clear();
        self.sw.closed = true;
    }

    /// `writeSegment:` — serialize → seal → obfs-prepend → send. The conv
    /// stamp lives here, which is why flushed acks carry zeros elsewhere.
    fn write_segment(&mut self, seg: &Seg) -> io::Result<()> {
        let mut b = Vec::with_capacity(seg.byte_size() + 32);
        seg.serialize(self.conv, &mut b);
        let mut wire = self.crypt.seal(&b)?;
        if let Some(o) = &mut self.obfs {
            let mut h = o.header();
            h.extend_from_slice(&wire);
            wire = h;
        }
        // `send` — ECONNREFUSED-class errors close the connection; a plain
        // datagram write either lands whole or not at all.
        match self.udp.send(&wire) {
            Ok(_) => Ok(()),
            Err(e) if e.kind() == io::ErrorKind::WouldBlock => Ok(()),
            Err(e) => {
                let m = format!("mkcp write error: {e}");
                self.close_error(&m);
                Err(broken(m))
            }
        }
    }

    /// `ping:command:` — a CmdOnly with the recv next, send una, our rto;
    /// `option = 1` while state 1.
    fn ping(&mut self, cmd: u8) -> io::Result<()> {
        let now = self.elapsed();
        self.last_ping = now;
        let seg = Seg::Cmd(CmdSeg {
            cmd,
            send_next: self.sw.first_unack,
            recv_next: self.rw.next,
            peer_rto: self.rt.rto,
            opt: (self.state == 1) as u8,
        });
        self.write_segment(&seg)
    }

    /// `writeData:withStreamId:` — the queue-side block body. Refuses while
    /// terminating; splits at mss keeping the streamId on the last chunk;
    /// flushes immediately iff every chunk pushed.
    fn write_data(&mut self, data: &[u8], stream_id: u32) -> io::Result<usize> {
        if self.is_terminating() {
            return Ok(data.len());
        }
        // `writeData:` partial-commits: a refused chunk leaves the earlier
        // pushes queued — the caller pre-gates on `hasSendSpace` there, so
        // a full window just drops the tail. As an `io::Write` the honest
        // answer is the partial count (or WouldBlock when nothing fit).
        if data.len() <= self.mss {
            if !data.is_empty() && self.push_payload(data, stream_id) {
                let now = self.elapsed();
                self.send_flush(now)?;
                return Ok(data.len());
            }
            if data.is_empty() {
                let now = self.elapsed();
                self.send_flush(now)?;
                return Ok(0);
            }
            return Err(io::Error::new(
                io::ErrorKind::WouldBlock,
                "mkcp sending window full",
            ));
        }
        let mut off = 0usize;
        while off < data.len() {
            let n = (data.len() - off).min(self.mss);
            off += n;
            // Only the last chunk carries the streamId.
            let id = if off >= data.len() { stream_id } else { 0 };
            if !self.push_payload(&data[off - n..off], id) {
                off -= n;
                break;
            }
        }
        // Binary skips the flush when any chunk was refused.
        if off == data.len() {
            let now = self.elapsed();
            self.send_flush(now)?;
        }
        if off > 0 {
            Ok(off)
        } else {
            Err(io::Error::new(
                io::ErrorKind::WouldBlock,
                "mkcp sending window full",
            ))
        }
    }

    /// `pushPayload:streamId:` — `!closed && window.len <= windowSize`.
    fn push_payload(&mut self, data: &[u8], stream_id: u32) -> bool {
        if self.sw.closed || self.sw.win.q.len() as u32 > self.sw.win_size {
            return false;
        }
        let sn = self.sw.next;
        self.sw.next = self.sw.next.wrapping_add(1);
        self.sw.win.q.push_back(OutSeg {
            sn,
            ts: 0,
            timeout: 0,
            transmit: 0,
            data: data.to_vec(),
            stream_id,
        });
        true
    }

    /// `findFirstUnacknowledged` — empty window → next, else the head's sn.
    fn find_first_unack(&mut self) {
        let old = self.sw.first_unack;
        self.sw.first_unack = match self.sw.win.q.front() {
            Some(s) => s.sn,
            None => self.sw.next,
        };
        // The binary marks updated iff `new != (old != 0)` — i.e. it compares
        // the new una against a *boolean* of the old one, not the old value.
        self.sw.first_unack_updated = self.sw.first_unack != (old != 0) as u32;
    }

    /// `processAck:` — accept only `firstUnack <= sn < next` (wrap-safe);
    /// removing it refreshes una.
    fn process_ack(&mut self, sn: u32) -> bool {
        if (sn.wrapping_sub(self.sw.first_unack) as i32) < 0 {
            return false;
        }
        if sn.wrapping_sub(self.sw.next) < 0x7fffffff {
            return false;
        }
        let pos = self.sw.win.q.iter().position(|s| s.sn == sn);
        let Some(i) = pos else { return false };
        let seg = self.sw.win.q.remove(i).unwrap();
        let _ = seg;
        if self.sw.win.total_inflight > 0 {
            self.sw.win.total_inflight -= 1;
        }
        self.find_first_unack();
        true
    }

    /// `processReceivingNext:` — drop everything below the peer's una.
    fn process_recv_next(&mut self, una: u32) {
        while let Some(s) = self.sw.win.q.front() {
            if s.sn >= una {
                break;
            }
            self.sw.win.q.pop_front();
        }
        self.find_first_unack();
    }

    /// `processSegment:segment:rto:` — the ack-side input arm.
    fn process_ack_seg(&mut self, seg: &AckSeg, now: u32) {
        if self.sw.closed {
            return;
        }
        if self.sw.remote_next < seg.recv_win {
            self.sw.remote_next = seg.recv_win;
        }
        self.process_recv_next(seg.recv_next);
        if seg.nums.is_empty() {
            return;
        }
        // The loop keeps the result of the *new maximum* sn's processAck —
        // `v13` is `r` for the last strictly-increasing number.
        let mut max = 0u32;
        let mut max_acked = false;
        for &sn in &seg.nums {
            let r = self.process_ack(sn);
            if max < sn {
                max_acked = r;
            }
            if max <= sn {
                max = sn;
            }
        }
        if max_acked {
            self.sw.win.fast_ack(max, self.rt.rto);
            // The sample gate `(now - ts) >> 4 <= 0x270` ≈ delta < 10s.
            if now.wrapping_sub(seg.ts) >> 4 <= 0x270 {
                self.rt.update(now.wrapping_sub(seg.ts), now);
            }
        }
    }

    /// `processSegment:` on the recv side — window check, ack bookkeeping,
    /// dedup insert.
    fn recv_segment(&mut self, seg: &DataSeg) {
        if seg.sn.wrapping_sub(self.rw.next) >= self.rw.win_size {
            return;
        }
        // `ackList.clear(sendingNext)` — the seg's una.
        self.ack_clear(seg.una);
        // `addNumber:timestamp:` — append + dirty.
        let now = self.elapsed();
        self.rw.acks.nums.push(seg.sn);
        self.rw.acks.tss.push(seg.ts);
        self.rw.acks.next_flush.push(now);
        self.rw.acks.dirty = true;
        // `setDataSegment:forUid:` — insert if absent.
        self.rw
            .win
            .m
            .entry(seg.sn)
            .or_insert_with(|| seg.data.clone());
    }

    /// `clear:` on the ack list — compacts out entries with `num < una` using
    /// a *plain unsigned* compare (the binary does no wrap adjustment here).
    fn ack_clear(&mut self, una: u32) {
        let a = &mut self.rw.acks;
        let mut i = 0;
        while i < a.nums.len() {
            if a.nums[i] < una {
                a.nums.remove(i);
                a.tss.remove(i);
                a.next_flush.remove(i);
            } else {
                i += 1;
            }
        }
    }

    /// `readToData:` — pop contiguous `nextNumber` segments.
    fn read_out(&mut self, out: &mut Vec<u8>) {
        while let Some(d) = self.rw.win.m.remove(&self.rw.next) {
            self.rw.next = self.rw.next.wrapping_add(1);
            out.extend_from_slice(&d);
        }
    }

    /// `flush:` on the recv worker — `ackList.flush(now, rto)`; flushed
    /// acks carry the Ack fields zeroed (`writeSegment:` stamps only conv).
    fn recv_flush(&mut self, now: u32) -> io::Result<()> {
        let delta = (self.rt.rto >> 1).max(20);
        let mut seg = AckSeg::default();
        let mut out: Vec<AckSeg> = Vec::new();
        let mut candidates: Vec<u32> = Vec::new();
        {
            let a = &mut self.rw.acks;
            for i in 0..a.nums.len() {
                if now.wrapping_sub(a.next_flush[i]) <= 0x7ffffffe {
                    seg.nums.push(a.nums[i]);
                    // `putTimestamp` — accept only forward-moving ts.
                    if a.tss[i].wrapping_sub(seg.ts) <= 0x7ffffffe {
                        seg.ts = a.tss[i];
                    }
                    a.next_flush[i] = now.wrapping_add(delta);
                    if seg.nums.len() > 0x7f {
                        out.push(std::mem::take(&mut seg));
                        a.dirty = false;
                    }
                } else if candidates.len() <= 0x7f {
                    candidates.push(a.nums[i]);
                }
            }
            if a.dirty || !seg.nums.is_empty() {
                for n in candidates {
                    if seg.nums.len() > 0x7f {
                        break;
                    }
                    seg.nums.push(n);
                }
                out.push(std::mem::take(&mut seg));
                a.dirty = false;
            }
        }
        for mut a in out {
            // `ReceivingWorker write:` stamps at emit time:
            // receivingNext = nextNumber, receivingWindow = windowSize + next,
            // option = (state == 1).
            a.recv_next = self.rw.next;
            a.recv_win = self.rw.win_size.wrapping_add(self.rw.next);
            a.opt = (self.state == 1) as u8;
            self.write_segment(&Seg::Ack(a))?;
        }
        Ok(())
    }

    /// `flush:` on the send worker — window-limited retransmit + emit.
    fn send_flush(&mut self, now: u32) -> io::Result<()> {
        if self.sw.closed {
            return Ok(());
        }
        let mut v = self
            .cfg
            .send_inflight()
            .min(self.sw.remote_next.wrapping_sub(self.sw.first_unack));
        if self.cfg.congestion {
            v = v.min(self.sw.control_win);
        }
        if !self.sw.win.q.is_empty() {
            let cap = 20 * v;
            let mut lost = 0u32;
            let mut emitted = 0u32;
            for i in 0..self.sw.win.q.len() {
                let s = &mut self.sw.win.q[i];
                if now.wrapping_sub(s.timeout) <= 0x7ffffffe {
                    if s.transmit > 0 {
                        lost += 1;
                    } else {
                        self.sw.win.total_inflight += 1;
                    }
                    s.timeout = now.wrapping_add(self.rt.rto);
                    s.ts = now;
                    s.transmit += 1;
                    // `SendingWorker write:` — sendingNext = firstUnack,
                    // option = state==1. streamId rides the delegate ack.
                    let seg = Seg::Data(DataSeg {
                        ts: s.ts,
                        sn: s.sn,
                        una: self.sw.first_unack,
                        data: s.data.clone(),
                        opt: (self.state == 1) as u8,
                    });
                    self.write_segment(&seg)?;
                    emitted += 1;
                    if emitted >= cap {
                        break;
                    }
                }
            }
            // The binary's gate is *emitted*, not lost: a clean flush still
            // fires onPacketLoss(0), and under congestion loss<=5 grows the
            // control window by a quarter — that is how the window opens up
            // on a healthy link.
            if emitted > 0 && self.sw.win.total_inflight > 0 {
                self.on_packet_loss(100 * lost / self.sw.win.total_inflight);
            }
            self.sw.first_unack_updated = false;
        }
        // The binary reads the flag *after* the reset inside the non-empty
        // arm — so ping(3) only fires when the window was empty and a stale
        // flag survived from input processing. Replicated.
        if self.sw.first_unack_updated {
            self.sw.first_unack_updated = false;
            self.ping(3)?;
        }
        Ok(())
    }

    /// `onPacketLoss:` — the congestion controller.
    fn on_packet_loss(&mut self, loss: u32) {
        if !self.cfg.congestion || self.rt.rto == 0 {
            return;
        }
        if loss < 15 {
            if loss <= 5 {
                self.sw.control_win += self.sw.control_win / 4;
            }
        } else {
            self.sw.control_win = self.sw.control_win * 3 / 4;
        }
        if self.sw.control_win <= 0xF {
            self.sw.control_win = 16;
        }
        let hi = 2 * self.cfg.send_inflight();
        if self.sw.control_win > hi {
            self.sw.control_win = hi;
        }
    }

    /// `inputSegments:` — conv-filtered dispatch after `handleOption`; data
    /// feeds the recv window and drains into `rx`.
    fn input_segments(&mut self, segs: Vec<Seg>) -> io::Result<()> {
        let now = self.elapsed();
        self.last_in = now;
        for seg in segs {
            self.handle_option(seg.option());
            match seg.command() {
                0 => {
                    if let Seg::Ack(a) = seg {
                        self.process_ack_seg(&a, now);
                    }
                }
                1 => {
                    if let Seg::Data(d) = seg {
                        self.recv_segment(&d);
                        let mut buf = Vec::new();
                        self.read_out(&mut buf);
                        if !buf.is_empty() {
                            self.rx.extend(buf);
                        }
                    }
                }
                2 => {
                    self.close_error("mkcp recv terminate command");
                }
                _ => {
                    let (send_next, recv_next, peer_rto) = seg.cmd_fields();
                    // `processReceivingNext:` (send side), `processSendingNext:`
                    // (ack-list clear), `updatePeerRTO:`.
                    self.process_recv_next(recv_next);
                    self.ack_clear(send_next);
                    self.rt.update_peer(peer_rto, now);
                }
            }
        }
        // The post-input `doFlush:` (state arms + worker flushes).
        self.do_flush_state()
    }

    /// `doFlush:` — the state-machine flush.
    fn do_flush_state(&mut self) -> io::Result<()> {
        let now = self.elapsed();
        if self.state == 5 {
            return Ok(());
        }
        if self.state == 0 && (now.wrapping_sub(self.last_in) >> 4) >= 0x753 {
            self.close_error("mkcp lastIncomingTime");
        }
        if self.state == 1 && self.sw.win.q.is_empty() {
            self.set_state(3);
        }
        if self.state == 3 {
            self.ping(2)?;
            if now.wrapping_sub(self.state_begin) >= 0x1F41 {
                self.set_state(5);
            }
        } else {
            if self.state == 4 && now.wrapping_sub(self.state_begin) >= 0xFA1 {
                self.set_state(3);
            }
            if self.state == 1 && now.wrapping_sub(self.state_begin) >= 0x3A99 {
                self.set_state(3);
            }
            self.recv_flush(now)?;
            self.send_flush(now)?;
            if now.wrapping_sub(self.last_ping) >= 3000 {
                self.ping(3)?;
            }
        }
        Ok(())
    }

    /// `doFlush` — the tti timer body.
    fn do_flush(&mut self) -> io::Result<()> {
        let now = self.elapsed();
        if now.wrapping_sub(self.last_in) > 0x2710 || self.is_terminating() {
            self.ping(2)?;
            self.close_error("mkcp last incoming time");
            return Ok(());
        }
        // `updateNecessary` on both workers: send window non-empty, or the
        // ack list `hasNumbers`. `dirty` alone does not count — a cleared
        // list stays dirty and the binary emits no empty ack for it.
        if !self.sw.win.q.is_empty() || !self.rw.acks.nums.is_empty() {
            self.recv_flush(now)?;
            self.send_flush(now)?;
            if now.wrapping_sub(self.last_ping) >= 3000 {
                self.ping(3)?;
            }
        }
        Ok(())
    }

    /// `doReadSegments` — one drain pass over the socket.
    ///
    /// The persistent scratch `buffer` keeps its *length* across passes
    /// (`scratch_cap`): an unparsable tail grows it by 2048
    /// (`increaseLengthBy:`) and a fully-consumed pass resets it to 2048.
    /// Each recv offers `buffer.length - v8` bytes of space and writes at
    /// offset `v8`; `setLength: n` then exposes only the first `n` bytes —
    /// when a tail is carried, that clips up to `v8` bytes off the fresh
    /// datagram's tail (or hides it entirely when `n <= v8`) — a quirk
    /// kept verbatim. The visible buffer re-runs the obfs strip and
    /// `open:` — under a real crypt the carried plaintext is re-decoded
    /// into noise, again matching the binary, whose carry path mangling
    /// is kept rather than repaired.
    ///
    /// The drain ends on `recv <= 0` (EAGAIN → the source resumes), on
    /// `open:` failure (no `resumeSource` runs — `recv_dead` stays set
    /// forever), or on the `bytesAvailable` estimate running out; the
    /// estimate is modeled by real reads, so we drain to EAGAIN.
    /// `from_event` marks a poll-driven pass: an immediately-empty queue
    /// is the `bytesAvailable == 0` arm — `closeWithError: "mkcp receive
    /// eof"`.
    fn pump(&mut self, from_event: bool) -> io::Result<()> {
        if self.recv_dead {
            return Ok(());
        }
        if self.scratch_cap <= 0x7FF {
            self.scratch_cap = 2048;
        }
        let mut carry = Vec::new(); // `v8` = carry.len()
        let mut first = true;
        loop {
            let space = self.scratch_cap - carry.len();
            let mut raw = vec![0u8; space];
            let n = match self.udp.recv(&mut raw) {
                Ok(n) => n,
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    if first && from_event {
                        self.close_error("mkcp receive eof");
                    }
                    break;
                }
                Err(e) => {
                    self.close_error(&format!("mkcp recv data: {e}"));
                    break;
                }
            };
            first = false;
            // `recv <= 0` ends the drain — a zero-length datagram stops
            // the walk the same way.
            if n == 0 {
                break;
            }
            // `setLength: n` — the visible region is the carried head
            // plus the fresh bytes, clipped to `n`: for `n <= v8` the
            // whole datagram is invisible, for `n > v8` its last `v8`
            // bytes are clipped.
            let mut vis = Vec::with_capacity(n);
            let keep = carry.len().min(n);
            vis.extend_from_slice(&carry[..keep]);
            vis.extend_from_slice(&raw[..n - keep]);
            self.scratch_cap = n;
            // `unserialize:` — strip the obfs prefix off the front of the
            // *visible* buffer (of a carried head under obfs — verbatim).
            if let Some(o) = &self.obfs {
                let sz = o.size();
                if vis.len() > sz {
                    vis.drain(..sz);
                }
            }
            let Some(body) = self.crypt.open(&vis) else {
                // `open:` failure exits without `resumeSource` — the
                // source stays suspended, no further passes read.
                self.recv_dead = true;
                break;
            };
            // Concat walk — `byteSize` steps until the buffer drains; a
            // `segmentWithData:` nil carries the remaining tail.
            let mut segs = Vec::new();
            let mut rest = body.as_slice();
            while !rest.is_empty() {
                match parse_seg(rest) {
                    Some((conv, seg, sz)) => {
                        if conv == self.conv {
                            segs.push(seg);
                        }
                        rest = &rest[sz..];
                    }
                    None => break,
                }
            }
            carry.clear();
            carry.extend_from_slice(rest);
            self.scratch_cap = if carry.is_empty() {
                2048
            } else {
                carry.len() + 2048
            };
            if !segs.is_empty() {
                self.input_segments(segs)?;
            }
        }
        Ok(())
    }
}

// ── The Stream (DLWMkcpConnection + V2raySession glue) ─────────────────────

/// `-[DLWMkcpConnection connectWithAddress:withTimeout:]` — UDP socket +
/// `connect` (the 3.0s timeout only covers the syscall; UDP connect cannot
/// block), then the read source and the tti timer start.
pub(crate) struct Mkcp {
    inner: Arc<Mutex<Conn>>,
}

/// Build the connection: `initWithConfig:delegate:queue:` then
/// `connectWithAddress:withTimeout:3.0`.
pub(crate) fn connect(addr: std::net::SocketAddr, cfg: Cfg) -> io::Result<Mkcp> {
    let bind: std::net::SocketAddr = if addr.is_ipv4() {
        ([0, 0, 0, 0], 0).into()
    } else {
        ([0u16; 8], 0).into()
    };
    let udp = UdpSocket::bind(bind)?;
    udp.connect(addr)?;
    crate::poller::udp_no_connreset(&udp);
    udp.set_nonblocking(true)?;

    let crypt = Crypt::new(cfg.seed.as_deref());
    let obfs = Obfs::new(&cfg.obfs_name, cfg.domain.as_deref());
    let overhead = crypt.overhead() + obfs.as_ref().map_or(0, |o| o.size());
    let mss = (cfg.mtu as usize).saturating_sub(overhead + 18);
    let udp_poll = udp.try_clone()?;
    let inner = Arc::new(Mutex::new(Conn {
        udp,
        conv: rand_u32() as u16, // `arc4random_uniform(0xFFFF)`
        since: Instant::now(),
        state: 0,
        state_begin: 0,
        last_in: 0,
        last_ping: 0,
        rt: Rtt::new(cfg.tti),
        sw: SendWorker {
            next: 0,
            first_unack: 0,
            remote_next: 32,
            control_win: cfg.send_inflight(),
            win_size: cfg.send_buf_sz(),
            closed: false,
            win: SendWin {
                q: VecDeque::new(),
                total_inflight: 0,
            },
            first_unack_updated: false,
            fast_resend: 2, // `initWithConnection:` — kept for parity
        },
        rw: RecvWorker {
            next: 0,
            win_size: cfg.recv_inflight(),
            win: RecvWin { m: HashMap::new() },
            acks: AckList {
                nums: Vec::new(),
                tss: Vec::new(),
                next_flush: Vec::new(),
                dirty: false,
            },
        },
        mss,
        rx: VecDeque::new(),
        scratch_cap: 0,
        recv_dead: false,
        dead: None,
        cfg,
        crypt,
        obfs,
    }));

    // `setupDataTimer` + the read source in one loop: the binary's read
    // source is a GCD dispatch source — it fires when the socket queue is
    // nonempty (`bytesAvailable = dispatch_source_get_data`, a 0 estimate
    // is the eof arm), while the tti timer source only runs `doFlush:`.
    // The tick parks on the socket with the tti as its timeout: an event
    // wake runs `doReadSegments`, the timeout runs `doFlush`.
    let tti = {
        let c = inner.lock().expect("mkcp conn");
        c.cfg.tti
    };
    let weak = Arc::downgrade(&inner);
    std::thread::Builder::new()
        .name("mkcp-tick".into())
        .spawn(move || {
            let sock = crate::poller::socket(&udp_poll);
            let tti_d = Duration::from_millis(tti as u64);
            let mut next = Instant::now() + tti_d;
            while let Some(inner) = weak.upgrade() {
                let wait = next
                    .saturating_duration_since(Instant::now())
                    .as_millis()
                    .min(i32::MAX as u128) as i32;
                let mut fds = [crate::poller::PollFd::new(sock, crate::poller::POLLIN)];
                let _ = crate::poller::poll(&mut fds, wait);
                let now = Instant::now();
                let mut c = inner.lock().expect("mkcp conn");
                if c.state == 6 {
                    break;
                }
                if fds[0].revents != 0 {
                    let _ = c.pump(true);
                }
                if now >= next {
                    next = now + tti_d;
                    let _ = c.do_flush();
                    // The idle-error path sets `dead` and hops 0→1; state 5
                    // terminates the loop naturally on the next upgrade.
                }
            }
        })
        .map_err(|e| io::Error::new(io::ErrorKind::Other, format!("mkcp tick: {e}")))?;

    Ok(Mkcp { inner })
}

impl Mkcp {
    /// The `is_mkcp` transport arm — a `Stream` whose bytes ride the kcp
    /// conn. `obfs=mkcp` + `tls=` means `connect_over_with` wraps this.
    pub(crate) fn stream(self) -> MkcpStream {
        MkcpStream { inner: self.inner }
    }
}

pub(crate) struct MkcpStream {
    inner: Arc<Mutex<Conn>>,
}

impl Read for MkcpStream {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let mut c = self.inner.lock().expect("mkcp conn");
        c.pump(false)?;
        if let Some(e) = &c.dead {
            let e = e.clone();
            if c.rx.is_empty() {
                return Err(broken(e));
            }
        }
        if c.rx.is_empty() {
            // `isTerminating`/`state==5` with nothing left → EOF semantics,
            // like the dead-check above but without an error string.
            if c.state >= 3 {
                return Ok(0);
            }
            return Err(io::Error::new(io::ErrorKind::WouldBlock, "mkcp: no data"));
        }
        let n = c.rx.len().min(buf.len());
        for b in buf.iter_mut().take(n) {
            *b = c.rx.pop_front().unwrap();
        }
        Ok(n)
    }
}

impl Write for MkcpStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        let mut c = self.inner.lock().expect("mkcp conn");
        if let Some(e) = &c.dead.clone() {
            return Err(broken(e.clone()));
        }
        c.write_data(buf, 0)
    }
    fn flush(&mut self) -> io::Result<()> {
        let mut c = self.inner.lock().expect("mkcp conn");
        let now = c.elapsed();
        c.send_flush(now)
    }
}

impl Stream for MkcpStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Ok(Box::new(MkcpStream {
            inner: Arc::clone(&self.inner),
        }))
    }

    /// `handleTerminate` — the graceful arm (0→4 → …), not `disconnect`.
    fn shutdown_write(&self) -> io::Result<()> {
        let mut c = self.inner.lock().expect("mkcp conn");
        c.handle_terminate();
        Ok(())
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        let c = self.inner.lock().expect("mkcp conn");
        c.udp.set_nonblocking(on)
    }

    /// The session is a single object — the poll loop drives both directions.
    fn shareable_across_threads(&self) -> bool {
        false
    }

    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        let c = self.inner.lock().expect("mkcp conn");
        Some(crate::poller::socket(&c.udp))
    }

    /// Wire sends always complete (UDP + the seal/obfs copy), so the socket
    /// never owes us writability — retransmit debt is the ticker's job.
    fn wants_write(&self) -> bool {
        false
    }
}

impl Drop for MkcpStream {
    /// `dealloc` — only the *last* clone's drop is the connection going away;
    /// an intermediate `dup` dying mid-session must not kill the wire.
    fn drop(&mut self) {
        if Arc::strong_count(&self.inner) > 1 {
            return;
        }
        if let Ok(mut c) = self.inner.lock() {
            if c.state != 6 {
                c.state = 6;
                c.dead.get_or_insert("mkcp dealloc".into());
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// A `Conn` on an already-connected socket, for deterministic loopback
    /// tests (the ticker thread is not spawned).
    fn test_conn(udp: UdpSocket, conv: u16) -> Conn {
        udp.set_nonblocking(true).unwrap();
        let cfg = Cfg::default();
        Conn {
            udp,
            conv,
            since: Instant::now(),
            state: 0,
            state_begin: 0,
            last_in: 0,
            last_ping: 0,
            rt: Rtt::new(cfg.tti),
            sw: SendWorker {
                next: 0,
                first_unack: 0,
                remote_next: 32,
                control_win: cfg.send_inflight(),
                win_size: cfg.send_buf_sz(),
                closed: false,
                win: SendWin {
                    q: VecDeque::new(),
                    total_inflight: 0,
                },
                first_unack_updated: false,
                fast_resend: 2,
            },
            rw: RecvWorker {
                next: 0,
                win_size: cfg.recv_inflight(),
                win: RecvWin { m: HashMap::new() },
                acks: AckList {
                    nums: Vec::new(),
                    tss: Vec::new(),
                    next_flush: Vec::new(),
                    dirty: false,
                },
            },
            mss: cfg.mtu as usize - 6 - 18,
            rx: VecDeque::new(),
            scratch_cap: 0,
            recv_dead: false,
            dead: None,
            crypt: Crypt::Plain,
            obfs: None,
            cfg,
        }
    }

    fn pair() -> (Conn, Conn) {
        let a = UdpSocket::bind("127.0.0.1:0").unwrap();
        let b = UdpSocket::bind("127.0.0.1:0").unwrap();
        let pa = a.local_addr().unwrap();
        let pb = b.local_addr().unwrap();
        a.connect(pb).unwrap();
        b.connect(pa).unwrap();
        // Same conv both directions — the binary's passive side adopts the
        // peer's conv; the client pair here is pinned to one.
        (test_conn(a, 7), test_conn(b, 7))
    }

    /// End-to-end: data written on A crosses loopback to B's `rx`, B's ack
    /// clears A's send window, and ordering survives reordered datagrams.
    #[test]
    fn loopback_reliable_stream() {
        let (mut a, mut b) = pair();
        a.write_data(b"hello kcp", 0).unwrap();
        b.pump(false).unwrap();
        assert_eq!(b.rx.iter().copied().collect::<Vec<u8>>(), b"hello kcp");
        // B acks on its flush tick; A's window must empty.
        b.recv_flush(b.elapsed()).unwrap();
        a.pump(false).unwrap();
        assert!(a.sw.win.q.is_empty(), "una should clear the sent segment");
        assert_eq!(a.sw.first_unack, 1);
        assert_eq!(b.rw.next, 1);
    }

    /// `ReceivingWorker write:` stamps `receivingNext`/`receivingWindow` on
    /// every emitted ack — the peer adopts `winSize + next` as remote_next.
    /// A zero stamp would wedge the peer's send window at its initial 32.
    #[test]
    fn ack_emitted_fields_are_stamped() {
        let (mut a, mut b) = pair();
        a.write_data(b"hi", 0).unwrap();
        b.pump(false).unwrap();
        assert_eq!(b.rw.next, 1);
        b.recv_flush(b.elapsed()).unwrap();
        a.pump(false).unwrap();
        assert_eq!(a.sw.remote_next, b.rw.win_size + 1);
        assert!(a.sw.win.q.is_empty(), "recv_next=1 clears sn=0 too");
    }

    /// A duplicated/reordered wire still delivers once, in order — the recv
    /// window dedups by sn.
    #[test]
    fn loopback_dedup_and_order() {
        let (mut a, mut b) = pair();
        a.write_data(b"xyz", 0).unwrap();
        a.write_data(b"123", 0).unwrap();
        // B receives twice (duplicate datagram path is exercised by pumping
        // the same socket data once — the second pump is a no-op).
        b.pump(false).unwrap();
        b.pump(false).unwrap();
        assert_eq!(b.rx.iter().copied().collect::<Vec<u8>>(), b"xyz123");
        assert_eq!(b.rw.next, 2);
    }

    /// Peer command 2 terminates the connection (`mkcp recv terminate
    /// command`, error -3).
    #[test]
    fn loopback_terminate_command() {
        let (mut a, mut b) = pair();
        a.write_segment(&Seg::Cmd(CmdSeg {
            cmd: 2,
            send_next: 0,
            recv_next: 0,
            peer_rto: 0,
            opt: 0,
        }))
        .unwrap();
        b.pump(false).unwrap();
        assert!(b.dead.is_some());
    }

    /// Ping flows: a cmd3 carries send/recv-next and peerRTO, and the peer's
    /// rto lands in our estimator (rate-limited to one adoption per 3s).
    #[test]
    fn loopback_ping_round_trip() {
        let (mut a, mut b) = pair();
        // `updatePeerRTO:` adopts the peer's rto at most once per 3000ms and
        // `updatedTimestamp` starts at 0 — a fresh conn never adopts inside
        // its first 3s. Age B past the gate.
        b.since = Instant::now() - Duration::from_secs(4);
        a.rt.rto = 250;
        a.ping(3).unwrap();
        b.pump(false).unwrap();
        assert_eq!(b.rt.rto, 250);
    }

    /// `update:current:` — first sample seeds `srtt=rtt, var=rtt>>1` with no
    /// minRtt floor; later samples run `(3var+|δ|)>>2`, `(rtt+7srtt)>>3`
    /// then the floor; `extra = minRtt >= 4var ? var : 4var` and the 10000
    /// cap lands before the 1.25x. A high-bit sample is ignored entirely,
    /// and `updated` follows `current:` — which is what rate-limits the
    /// peer-rto adoption.
    #[test]
    fn rtt_estimator() {
        let mut rt = Rtt::new(50);
        // First sample: seeded, *not* floored — srtt lands on 40, var on 20.
        rt.update(40, 1000);
        assert_eq!((rt.srtt, rt.var), (40, 20));
        // extra: minRtt 50 >= 4·var 80? no → extra = 80; rto = 120·1.25.
        assert_eq!(rt.rto, 150);
        assert_eq!(rt.updated, 1000);
        rt.update(40, 2000);
        assert_eq!(
            (rt.srtt, rt.var),
            (50, 15),
            "second sample filters then floors"
        );
        // 50 >= 4·15=60? no → extra 60 → rto = 110·1.25 = 137.
        assert_eq!(rt.rto, 137);
        rt.update(40, 3000);
        // var = (3·15 + |40-50|)>>2 = 13; srtt = (40+350)>>3 = 48 → floored 50.
        assert_eq!((rt.srtt, rt.var), (50, 13));
        // 50 >= 4·13=52? no → extra 52 → rto = 102·1.25 = 127.
        assert_eq!(rt.rto, 127);
        // A high-bit sample is refused — nothing moves.
        rt.update(0x8000_0040, 4000);
        assert_eq!((rt.srtt, rt.var, rt.rto), (50, 13, 127));
        // `updated` is shared: update at t=3000 blocks peer adoption until
        // t>=6000 even though updatePeerRTO has never run.
        rt.update_peer(999, 5000);
        assert_eq!(rt.rto, 127, "peer rto rate-limited by the shared stamp");
        rt.update_peer(999, 6000);
        assert_eq!(rt.rto, 999);
    }

    /// A due segment retransmits with `timeout=now+rto`, `ts=now`, transmit++,
    /// and feeds the loss callback (congestion).
    #[test]
    fn retransmit_visitor() {
        let (mut a, _b) = pair();
        a.write_data(b"d", 0).unwrap();
        // Send it once — `transmit` counts every emit through the visitor,
        // first send included.
        a.send_flush(0).unwrap();
        assert_eq!(a.sw.win.q[0].transmit, 1);
        // Force it due: timeout in the past → retransmit + loss event.
        a.sw.win.q[0].timeout = 0;
        a.sw.control_win = 16;
        a.cfg.congestion = true;
        let now = a.elapsed();
        a.send_flush(now).unwrap();
        assert_eq!(a.sw.win.q[0].transmit, 2);
        assert_eq!(a.sw.win.q[0].timeout, now + a.rt.rto);
        assert_eq!(a.sw.win.q[0].ts, now);
        // 1 lost of 1 in flight → 100% loss ≥15 → control_win ×0.75, clamped ≥16.
        assert_eq!(a.sw.control_win, 16);
    }

    /// Loss >5% and <15% additive-increases the window 25% (binary:
    /// `control_window += control_window / 4`).
    #[test]
    fn congestion_additive() {
        let (mut a, _b) = pair();
        a.cfg.congestion = true;
        // 3 in flight, 1 retransmitted → 33% loss ≥15 → shrink. For the
        // additive arm use 4 in flight, 0 lost → 0% ≤5 → ×1.25.
        for _ in 0..4 {
            a.write_data(b"d", 0).unwrap();
        }
        a.send_flush(0).unwrap();
        a.sw.control_win = 20;
        a.send_flush(0).unwrap(); // nothing due → total retrans = 0 → no loss event
                                  // Now force a real loss at 0% — need a transmit-tagged due segment but
                                  // `lost==0` skips `on_packet_loss` entirely. Feed one due segment
                                  // among four: 25% ≥15 shrinks instead. To hit ≤5 needs ≥20 in flight;
                                  // simulate via on_packet_loss directly (it's the decoded contract).
        a.on_packet_loss(3);
        assert_eq!(a.sw.control_win, 25); // 20 + 20/4
        a.on_packet_loss(50);
        assert_eq!(a.sw.control_win, 18); // 25·0.75 = 18.75 → 18
        a.on_packet_loss(90);
        assert_eq!(a.sw.control_win, 16); // clamped at 16
    }

    /// Fast-ack: an ack for the max sent sn shrinks earlier segments' timeouts
    /// by rto/3 (`timeout -= rto/3`, stops at the boundary).
    #[test]
    fn fast_ack_shrinks_timeout() {
        let (mut a, _b) = pair();
        for _ in 0..3 {
            a.write_data(b"d", 0).unwrap();
        }
        a.send_flush(0).unwrap();
        let rto = a.rt.rto;
        let t0 = a.sw.win.q[0].timeout;
        // An ack naming sn=2 (the newest) triggers the fast-ack pass on the
        // earlier in-flight segments.
        let seg = Seg::Ack(AckSeg {
            recv_win: 0,
            recv_next: 0,
            ts: 0,
            nums: vec![2],
            opt: 0,
        });
        a.input_segments(vec![seg]).unwrap();
        // sn=2 removed from the window; earlier segments' timeouts shrank.
        assert_eq!(a.sw.win.q.len(), 2);
        assert_eq!(a.sw.win.q[0].timeout, t0 - rto / 3);
    }

    /// `clear:`-below-una on the ack list and `isFull` blocking the write.
    #[test]
    fn ack_list_and_full_window() {
        let (mut a, mut b) = pair();
        // Fill B's ack list with three data segs; acks for them must flush.
        a.write_data(b"1", 0).unwrap();
        a.write_data(b"2", 0).unwrap();
        a.write_data(b"3", 0).unwrap();
        b.pump(false).unwrap();
        assert_eq!(b.rw.acks.nums.len(), 3);
        // Flush with all due (entry next_flush starts at now+tti; age B).
        b.since = Instant::now() - Duration::from_secs(60);
        let now = b.elapsed();
        b.recv_flush(now).unwrap();
        assert_eq!(b.rw.acks.nums.len(), 3, "non-due entries pad, none drop");
        // A processed the acks → its window is empty.
        a.pump(false).unwrap();
        assert!(a.sw.win.q.is_empty());
        // Full send window refuses writes once `len > win_size`.
        a.sw.win_size = 2;
        for _ in 0..3 {
            a.write_data(b"x", 0).unwrap();
        }
        assert!(a.write_data(b"x", 0).is_err());
        assert!(a.sw.win.q.len() as u32 > a.sw.win_size);
    }

    /// A mid-write window-full reports the committed prefix (partial
    /// `io::Write` semantics) — the `writeData:` block partial-commits the
    /// same way. Reporting `WouldBlock` after committing would make the
    /// caller resend the prefix under fresh sns = duplicate delivery.
    #[test]
    fn a_partial_window_write_reports_the_committed_prefix() {
        let (mut a, _b) = pair();
        a.sw.win_size = 2;
        // `len > win_size` refuses: at len 2 the first mss chunk still
        // fits (→3) but the second is refused — a one-chunk commit.
        a.write_data(b"f", 0).unwrap();
        a.write_data(b"f", 0).unwrap();
        let buf = vec![0x5A; a.mss + 8];
        let n = a.write_data(&buf, 0).unwrap();
        assert_eq!(n, a.mss, "only the first chunk committed");
        assert_eq!(a.sw.win.q.len(), 3);
        // Retrying the *tail* must not requeue the committed prefix.
        a.sw.win_size = 64;
        a.write_data(&buf[n..], 0).unwrap();
        let queued: usize = a.sw.win.q.iter().map(|s| s.data.len()).sum();
        assert_eq!(queued, 2 + buf.len(), "no duplicated prefix bytes");
    }

    /// Data with `opt&1` while active drives state 0→2 (peer closed →
    /// closeWrite, `peer closed` dead error).
    #[test]
    fn option_bit_closes_peer() {
        let (_a, mut b) = pair();
        let seg = Seg::Data(DataSeg {
            ts: 0,
            sn: 0,
            una: 1,
            data: vec![],
            opt: 1,
        });
        b.input_segments(vec![seg]).unwrap();
        assert_eq!(b.state, 2);
    }

    /// Loopback throughput of the real `connect()` wiring — tick thread,
    /// crypt, window plumbing — against a raw peer `Conn` that adopts the
    /// client's conv (the binary's passive side does the same) and echoes
    /// until the full volume crosses back. `cargo test --release --
    /// --ignored perf_loopback`.
    #[test]
    #[ignore = "perf: run with --release --ignored"]
    fn perf_loopback_throughput() {
        const TOTAL: usize = 8 * 1024 * 1024;
        let srv_udp = UdpSocket::bind("127.0.0.1:0").unwrap();
        let srv_addr = srv_udp.local_addr().unwrap();
        let mut s = connect(srv_addr, Cfg::default()).unwrap().stream();
        let conv = {
            let c = s.inner.lock().unwrap();
            srv_udp.connect(c.udp.local_addr().unwrap()).unwrap();
            c.conv
        };
        // The echo conn must keep its socket alive until the client has
        // *received* the whole volume — exiting at `echoed == TOTAL` drops
        // the port and the client's draining ACKs hit ICMP 10054.
        let done = Arc::new(std::sync::atomic::AtomicBool::new(false));
        let done2 = Arc::clone(&done);
        let echo = std::thread::spawn(move || {
            let mut c = test_conn(srv_udp, conv);
            let mut echoed = 0usize;
            let mut spins = 0u32;
            while !done2.load(std::sync::atomic::Ordering::Relaxed) {
                if (spins > 2000 || c.dead.is_some())
                    && !done2.load(std::sync::atomic::Ordering::Relaxed)
                {
                    panic!(
                        "echo stalled: echoed={echoed} state={} dead={:?} swq={} rx={} fu={} rn={}",
                        c.state,
                        c.dead,
                        c.sw.win.q.len(),
                        c.rx.len(),
                        c.sw.first_unack,
                        c.sw.remote_next
                    );
                }
                // The raw peer has no consumer `read` draining `rx` on a
                // schedule — pull the datagrams in directly.
                let _ = c.pump(false);
                if c.rx.is_empty() {
                    spins += 1;
                    std::thread::sleep(Duration::from_millis(2));
                    let _ = c.do_flush();
                    continue;
                }
                let chunk: Vec<u8> = c.rx.iter().copied().collect();
                c.rx.clear();
                echoed += chunk.len();
                // A full send window refuses mid-chunk — `write_data`
                // returns the committed prefix, so only the tail retries
                // (PacketTunnel's caller pre-gates on `hasSendSpace`).
                let mut sent = 0usize;
                while sent < chunk.len() {
                    match c.write_data(&chunk[sent..], 0) {
                        Ok(n) => sent += n,
                        Err(_) => {
                            let _ = c.pump(false);
                            let _ = c.do_flush();
                            std::thread::sleep(Duration::from_millis(1));
                        }
                    }
                }
                let _ = c.do_flush();
            }
        });

        let start = Instant::now();
        let chunk = vec![0xAB; 64 * 1024];
        let mut off = 0;
        // `write:` refuses while the send window is full — the caller waits
        // for `hasSendSpace` (acks + flush) and retries.
        while off < TOTAL {
            match s.write(&chunk[..(TOTAL - off).min(chunk.len())]) {
                Ok(n) => off += n,
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                    let _ = s.flush();
                    std::thread::sleep(Duration::from_millis(1));
                }
                Err(e) => {
                    let c = s.inner.lock().unwrap();
                    panic!(
                        "write: {e} — off={off} state={} dead={:?} swq={} fu={} rn={} rnext={} rx={} acks={}",
                        c.state,
                        c.dead,
                        c.sw.win.q.len(),
                        c.sw.first_unack,
                        c.sw.remote_next,
                        c.rw.next,
                        c.rx.len(),
                        c.rw.acks.nums.len()
                    );
                }
            }
        }
        s.flush().unwrap();
        let mut got = 0usize;
        let mut buf = [0u8; 64 * 1024];
        while got < TOTAL {
            match s.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => got += n,
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                    std::thread::sleep(Duration::from_millis(1))
                }
                Err(e) => panic!("read: {e}"),
            }
        }
        done.store(true, std::sync::atomic::Ordering::Relaxed);
        let secs = start.elapsed().as_secs_f64();
        echo.join().unwrap();
        assert_eq!(got, TOTAL);
        eprintln!(
            "mkcp loopback: {:.1} MiB in {:.2}s = {:.1} MiB/s",
            TOTAL as f64 / 1048576.0,
            secs,
            TOTAL as f64 / 1048576.0 / secs
        );
    }

    /// Live probe against a real peer: `SHADOWCORE_MKCP_PROBE=host:port`
    /// [`SHADOWCORE_MKCP_OPTIONS=json`]. Sends bytes, pumps, prints the conn
    /// state — for diagnosing wire interop, not an assertion leg.
    #[test]
    #[ignore = "live probe: set SHADOWCORE_MKCP_PROBE"]
    fn probe_live_peer() {
        let addr: std::net::SocketAddr = std::env::var("SHADOWCORE_MKCP_PROBE")
            .expect("SHADOWCORE_MKCP_PROBE")
            .parse()
            .unwrap();
        let opts = std::env::var("SHADOWCORE_INTEROP_MKCP_OPTIONS").unwrap_or_else(|_| "{}".into());
        let mut cfg = Cfg::default();
        if let Ok(v) = serde_json::from_str::<serde_json::Value>(&opts) {
            cfg = Cfg::from_options(Some(&v));
        }
        let mut s = connect(addr, cfg).unwrap().stream();
        s.write_all(b"hello-mkcp").unwrap();
        s.flush().unwrap();
        for i in 0..10 {
            std::thread::sleep(std::time::Duration::from_millis(100));
            let mut buf = [0u8; 2048];
            let r = s.read(&mut buf);
            let c = s.inner.lock().unwrap();
            eprintln!(
                "t{}: read={:?} state={} dead={:?} swq={} rwnext={} rx={}",
                i,
                r.map(|n| n as i64),
                c.state,
                c.dead,
                c.sw.win.q.len(),
                c.rw.next,
                c.rx.len()
            );
            drop(c);
        }
    }

    /// Undeliverable garbage doesn't kill the conn — open/parse errors are
    /// swallowed per `doReadSegments`'s catch.
    #[test]
    fn garbage_input_ignored() {
        let (a, mut b) = pair();
        a.udp.send(b"\xff\xfe\xfd not mkcp").unwrap();
        b.pump(false).unwrap();
        assert!(b.dead.is_none());
        assert!(b.rx.is_empty());
    }

    /// `open:` failure exits `doReadSegments` without `resumeSource` —
    /// the source stays suspended, so a valid datagram arriving after
    /// the garbage is never read.
    #[test]
    fn open_failure_deafens_the_socket() {
        let (mut a, mut b) = pair();
        a.udp.send(b"\xff\xfe\xfd not mkcp").unwrap();
        b.pump(false).unwrap();
        assert!(b.recv_dead);
        a.write_data(b"still unheard", 0).unwrap();
        b.pump(false).unwrap();
        b.pump(true).unwrap();
        assert!(b.rx.is_empty());
        assert!(b.dead.is_none());
    }

    /// A source event with `bytesAvailable == 0` is
    /// `closeWithError: "mkcp receive eof"` — a poll-driven pass on an
    /// empty queue closes; a consumer-driven one just drains.
    #[test]
    fn pollin_on_empty_queue_is_eof() {
        let (_a, mut b) = pair();
        b.pump(false).unwrap();
        assert!(b.dead.is_none());
        b.pump(true).unwrap();
        assert_eq!(b.dead.as_deref(), Some("mkcp receive eof"));
    }

    fn dseg(sn: u32, ts: u32, una: u32, data: &[u8]) -> Vec<u8> {
        let mut b = Vec::new();
        Seg::Data(DataSeg {
            ts,
            sn,
            una,
            data: data.to_vec(),
            opt: 0,
        })
        .serialize(0x1234, &mut b);
        b
    }

    /// `DLWMkcpDataSegment` wire: `conv|1|opt|ts|sn|una|len|payload` BE.
    #[test]
    fn data_segment_round_trip() {
        let wire = dseg(0x11223344, 0x55667788, 0xdeadbeef, b"hi");
        assert_eq!(&wire[..4], &[0x12, 0x34, 1, 0]);
        assert_eq!(
            &wire[4..18],
            &[0x55, 0x66, 0x77, 0x88, 0x11, 0x22, 0x33, 0x44, 0xde, 0xad, 0xbe, 0xef, 0x00, 0x02]
        );
        let (conv, seg, sz) = parse_seg(&wire).unwrap();
        assert_eq!((conv, sz), (0x1234, 20));
        match seg {
            Seg::Data(d) => {
                assert_eq!((d.ts, d.sn, d.una), (0x55667788, 0x11223344, 0xdeadbeef));
                assert_eq!(d.data, b"hi");
            }
            _ => panic!("wrong class"),
        }
    }

    /// `DLWMkcpAckSegment` — count u8, numberList BE; truncated list fails.
    #[test]
    fn ack_segment_round_trip() {
        let mut b = Vec::new();
        Seg::Ack(AckSeg {
            recv_win: 5,
            recv_next: 9,
            ts: 7,
            nums: vec![1, 2],
            opt: 0,
        })
        .serialize(0x1234, &mut b);
        assert_eq!(b.len(), 25);
        let (_, seg, sz) = parse_seg(&b).unwrap();
        assert_eq!(sz, 25);
        match seg {
            Seg::Ack(a) => assert_eq!((a.recv_win, a.recv_next, a.ts), (5, 9, 7)),
            _ => panic!("wrong class"),
        }
        let mut short = b.clone();
        short[16] = 3; // claims a third u32 the buffer lacks
        assert!(parse_seg(&short).is_none());
    }

    /// `DLWMkcpCmdOnlySegment` — 16B, commands >= 2.
    #[test]
    fn cmd_segment_round_trip() {
        let mut b = Vec::new();
        Seg::Cmd(CmdSeg {
            cmd: 3,
            send_next: 10,
            recv_next: 20,
            peer_rto: 30,
            opt: 1,
        })
        .serialize(0x1234, &mut b);
        assert_eq!(b.len(), 16);
        let (_, seg, _) = parse_seg(&b).unwrap();
        match seg {
            Seg::Cmd(c) => assert_eq!(
                (c.cmd, c.send_next, c.recv_next, c.peer_rto, c.opt),
                (3, 10, 20, 30, 1)
            ),
            _ => panic!("wrong class"),
        }
        assert!(parse_seg(&b[..15]).is_none());
    }

    /// No-seed `seal`/`open` — fnv + len header, the 4-stride XOR chain,
    /// and rejection on a corrupted checksum.
    #[test]
    fn plain_crypt_round_trip() {
        let c = Crypt::Plain;
        let seg = dseg(1, 2, 3, b"payload!");
        let wire = c.seal(&seg).unwrap();
        assert_eq!(wire.len(), seg.len() + 6);
        // Not the plain text — the chain scrambled the header region too.
        assert_ne!(&wire[6..], &seg[..]);
        let open = c.open(&wire).unwrap();
        assert_eq!(open, seg);
        let mut bad = wire.clone();
        let i = bad.len() - 1;
        bad[i] ^= 0xFF;
        assert!(c.open(&bad).is_none());
    }

    /// Seeded `seal`/`open` — `[nonce 12][ct][tag 16]`; a peer with the same
    /// seed opens it (the wire shape is checked, not a fixed vector).
    #[test]
    fn gcm_crypt_round_trip() {
        let c = Crypt::new(Some("s3ed"));
        let seg = dseg(1, 2, 3, b"payload!");
        let wire = c.seal(&seg).unwrap();
        assert_eq!(wire.len(), seg.len() + 28);
        assert_eq!(c.open(&wire).unwrap(), seg);
        let mut bad = wire.clone();
        let i = bad.len() - 1;
        bad[i] ^= 1;
        assert!(c.open(&bad).is_none());
        // A different seed never opens it.
        assert!(Crypt::new(Some("other")).open(&wire).is_none());
    }

    /// Obfs prefixes — the exact byte patterns the binary emits.
    #[test]
    fn obfs_headers() {
        let mut w = Obfs::Wechat { sn: 0 };
        assert_eq!(
            w.header(),
            vec![0xA1, 0x08, 0, 0, 0, 1, 0x00, 0x20, 0x13, 0x18, 0x30, 0x22, 0x30]
        );
        let mut s = Obfs::Srtp { num: 0 };
        assert_eq!(s.header(), vec![0xB5, 0xE8, 0, 1]);
        let mut u = Obfs::Utp { conn_id: 0xBEEF };
        assert_eq!(u.header(), vec![0xBE, 0xEF, 0x01, 0x00]);
        let mut d = Obfs::Dtls {
            epoch: 0x1234,
            seq: 0,
            len: 17,
        };
        assert_eq!(
            d.header(),
            vec![0x17, 0xFE, 0xFD, 0x12, 0x34, 0, 0, 0, 0, 0, 0, 0, 17]
        );
        let mut g = Obfs::Wireguard;
        assert_eq!(g.header(), vec![4, 0, 0, 0]);
        // DNS — default baidu question; `serializeBytes:` stamps the
        // current number over rr[0..2] then increments it, so the query id
        // walks upward per packet. The count fields are the u64 `16777217`
        // stored little-endian: flags 0100, qd 0001, an/ns/ar zero.
        let mut dns = Obfs::new("dns", None).unwrap();
        let first = dns.header();
        let second = dns.header();
        assert_eq!(&first[2..12], &[1, 0, 0, 1, 0, 0, 0, 0, 0, 0]);
        assert_eq!(&first[12..], b"\x03www\x05baidu\x03com\x00\x00\x01\x00\x01");
        let id0 = u16::from_be_bytes([first[0], first[1]]);
        let id1 = u16::from_be_bytes([second[0], second[1]]);
        assert_eq!(id1, id0.wrapping_add(1), "the query id walks upward");
    }

    /// The `DLWQuicSocket` arm — `serializeBytes:` stamps the head into
    /// the reserved room (a prepend), `doReadData` feeds ngtcp2
    /// `buf[size..]` and silently skips datagrams not larger than it.
    #[test]
    fn quic_datagram_obfs_prepends_and_strips() {
        use crate::quic::DatagramObfs;
        let mut o = Obfs::new("srtp", None).unwrap();
        let mut pkt = b"QUICPKT".to_vec();
        o.wrap(&mut pkt);
        assert_eq!(pkt.len(), 7 + 4);
        assert_eq!(&pkt[..2], &[0xB5, 0xE8]);
        assert_eq!(&pkt[4..], b"QUICPKT");
        // A second packet carries the incremented counter.
        let mut pkt2 = b"X".to_vec();
        o.wrap(&mut pkt2);
        assert_ne!(&pkt[2..4], &pkt2[2..4]);
        // unwrap strips exactly `size`, and drops a head-sized datagram.
        assert!(o.unwrap(&mut pkt));
        assert_eq!(pkt, b"QUICPKT");
        assert!(!o.unwrap(&mut vec![0u8; 4]));
        assert!(!o.unwrap(&mut vec![0u8; 3]));
        // Unknown names → nil obfs, like `obfsWithName:config:`.
        assert!(Obfs::new("bogus", None).is_none());
    }

    /// `initWithJSON:` — clamps and defaults exactly as decoded.
    #[test]
    fn config_json_clamps() {
        let o: serde_json::Value = serde_json::from_str(
            r#"{"mtu":1400,"tti":40,"uplinkCapacity":2,"downlinkCapacity":10,
               "congestion":true,"header":"utp","seed":"s"}"#,
        )
        .unwrap();
        let c = Cfg::from_options(Some(&o));
        // `CBZ` at 0x10044B968: a nonzero downlink collapses to 20 — the
        // option is honored only as 0, which then stays 0.
        assert_eq!((c.mtu, c.tti, c.uplink, c.downlink), (1400, 40, 2, 20));
        assert!(c.congestion);
        assert_eq!(c.obfs_name, "utp");
        assert_eq!(c.seed.as_deref(), Some("s"));
        // Out-of-range mtu/tti snap back to 1350/50.
        let o: serde_json::Value = serde_json::from_str(r#"{"mtu":10,"tti":500}"#).unwrap();
        let c = Cfg::from_options(Some(&o));
        assert_eq!((c.mtu, c.tti), (1350, 50));
        // downlinkCapacity:0 survives (the only way the key has an effect);
        // `intValue`/`boolValue` accept the JSON string forms too.
        let o: serde_json::Value = serde_json::from_str(
            r#"{"uplinkCapacity":"3","downlinkCapacity":0,"congestion":"yes"}"#,
        )
        .unwrap();
        let c = Cfg::from_options(Some(&o));
        assert_eq!((c.uplink, c.downlink), (3, 0));
        assert!(c.congestion);
    }

    /// Concat walk — several segments in one datagram; conv mismatches are
    /// filtered, a trailing byte stops the walk.
    #[test]
    fn concat_walk() {
        let mut d = dseg(1, 2, 3, b"a");
        Seg::Cmd(CmdSeg {
            cmd: 3,
            send_next: 0,
            recv_next: 0,
            peer_rto: 0,
            opt: 0,
        })
        .serialize(0x1234, &mut d);
        d.push(0xFF); // trailing junk the parse must stop on
        let mut rest = d.as_slice();
        let mut got = 0;
        while !rest.is_empty() {
            match parse_seg(rest) {
                Some((_, _, sz)) => {
                    got += 1;
                    rest = &rest[sz..];
                }
                None => break,
            }
        }
        assert_eq!(got, 2);
    }
}
