//! BadVPN-udpgw framing — `DLWUDPGWPacketParser` (receive) and
//! `-[DLWSSHBackend backendWriteData:]` (send), plus the DNS fallback the
//! backend uses for v1 + domain targets (`buildDNSData`/`parseDnsResponse`).
//!
//! Two dialects, selected by `server.udp`:
//!
//! - v1: `[len:2 LE][flags][connid:2 LE][addr][port:2 BE][payload]` —
//!   `len` covers everything after itself; `flags & 0x08` selects a 16-byte
//!   IPv6 address (else 4-byte IPv4); no domain form (a domain target sends a
//!   DNS query instead).
//! - v2: `[len:2 BE][flags=2][connid:2 LE][atyp][addr][port:2 BE][payload]` —
//!   explicit atyp byte: 1=v4, 4=v6, 3=1-byte-len domain.
//!
//! Receive quirks cloned verbatim: connid is little-endian in BOTH dialects;
//! `skip` (v1 flag&1, v2 !(flags&2)) packets return the machine to the length
//! state immediately after connid, so any remaining frame bytes are parsed as
//! a fresh header — that desync-on-skip is the binary's literal behaviour.

use std::collections::VecDeque;

#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub(crate) enum Dialect {
    V1,
    V2,
}

impl Dialect {
    pub fn from_udp(v: u8) -> Dialect {
        if v == 2 {
            Dialect::V2
        } else {
            Dialect::V1
        }
    }
}

#[derive(Clone, Debug)]
pub(crate) enum Addr {
    V4([u8; 4]),
    V6([u8; 16]),
    Domain(String),
}

impl Addr {
    /// From the backend's `host` string — `inet_pton` then domain fallback,
    /// exactly the handshake's `v6 = 1/4/3` selection.
    pub fn parse(host: &str) -> Addr {
        if let Ok(v4) = host.parse::<std::net::Ipv4Addr>() {
            Addr::V4(v4.octets())
        } else if let Ok(v6) = host.parse::<std::net::Ipv6Addr>() {
            Addr::V6(v6.octets())
        } else {
            Addr::Domain(host.to_string())
        }
    }
}

/// `backendWriteData:` — one outgoing gateway frame. Returns `None` for a
/// domain on v1 (the binary returns nil there; the DNS path handles it).
/// `len` covers everything after the 2-byte length field.
pub(crate) fn frame(
    d: Dialect,
    connid: u16,
    addr: &Addr,
    port: u16,
    payload: &[u8],
) -> Option<Vec<u8>> {
    let (addr_bytes, flags, atyp) = match addr {
        Addr::V4(a) => (a.to_vec(), 0u8, 1u8),
        Addr::V6(a) => (
            a.to_vec(),
            if d == Dialect::V1 { 8 } else { 0 },
            4u8,
        ),
        Addr::Domain(h) => {
            if d == Dialect::V1 {
                return None;
            }
            let mut v = Vec::with_capacity(h.len() + 1);
            v.push(h.len() as u8);
            v.extend_from_slice(h.as_bytes());
            (v, 0, 3)
        }
    };
    let hdr = match d {
        Dialect::V1 => 3 + addr_bytes.len() + 2,
        Dialect::V2 => 4 + addr_bytes.len() + 2,
    };
    let mut out = Vec::with_capacity(hdr + payload.len() + 2);
    match d {
        Dialect::V1 => {
            let len = (hdr + payload.len()) as u16;
            out.extend_from_slice(&len.to_le_bytes());
            out.push(flags);
            out.extend_from_slice(&connid.to_le_bytes());
            out.extend_from_slice(&addr_bytes);
        }
        Dialect::V2 => {
            let len = (hdr + payload.len()) as u16;
            out.extend_from_slice(&len.to_be_bytes());
            out.push(2);
            out.extend_from_slice(&connid.to_le_bytes());
            out.push(atyp);
            out.extend_from_slice(&addr_bytes);
        }
    }
    out.extend_from_slice(&port.to_be_bytes());
    out.extend_from_slice(payload);
    Some(out)
}

// ---------------------------------------------------------------------------
// Receive parser — a literal port of -[DLWUDPGWPacketParser parseWithData:]
// ---------------------------------------------------------------------------

pub(crate) struct GwParser {
    state: u8,
    dialect: Dialect,
    chunk_len: u16,
    chunk_loc: u16,
    header_len: u8,
    flags: u8,
    connid: u16,
    skip: bool,
    payload: Vec<u8>,
    packets: VecDeque<Vec<u8>>,
}

impl GwParser {
    pub fn new(d: Dialect) -> Self {
        GwParser {
            state: 0,
            dialect: d,
            chunk_len: 0,
            chunk_loc: 0,
            header_len: 0,
            flags: 0,
            connid: 0,
            skip: false,
            payload: Vec::new(),
            packets: VecDeque::new(),
        }
    }

    pub fn feed(&mut self, mut data: &[u8]) {
        while !data.is_empty() {
            let b = data[0];
            match self.state {
                0 => {
                    // length byte 1 — v2 big-endian, v1 little-endian.
                    self.chunk_len = if self.dialect == Dialect::V2 {
                        (b as u16) << 8
                    } else {
                        b as u16
                    };
                    self.state = 1;
                }
                1 => {
                    if self.dialect == Dialect::V2 {
                        self.chunk_len |= b as u16;
                    } else {
                        self.chunk_len |= (b as u16) << 8;
                    }
                    self.state = 2;
                }
                2 => {
                    self.flags = b;
                    self.state = 3;
                    if self.dialect == Dialect::V2 {
                        self.skip = (b & 2) == 0;
                        // headerLen = 6-1 after the shared decrement below.
                        self.chunk_len = self.chunk_len.wrapping_sub(6);
                        self.header_len = 5;
                    } else {
                        self.skip = (b & 1) != 0;
                        let sub = if (b & 8) != 0 { 21u16 } else { 9u16 };
                        self.chunk_len = self.chunk_len.wrapping_sub(sub);
                        self.header_len = (sub - 1) as u8;
                    }
                    data = &data[1..];
                    continue;
                }
                3 => {
                    self.connid = b as u16;
                    self.state = 4;
                    self.header_len = self.header_len.wrapping_sub(1);
                    data = &data[1..];
                    continue;
                }
                4 => {
                    self.connid |= (b as u16) << 8;
                    if self.skip {
                        self.state = 0;
                    } else if self.dialect == Dialect::V2 {
                        self.state = 5;
                    } else {
                        self.state = 7;
                    }
                    self.header_len = self.header_len.wrapping_sub(1);
                    data = &data[1..];
                    continue;
                }
                5 => {
                    // v2 atyp byte.
                    match b {
                        1 => {
                            self.header_len += 4;
                            self.chunk_len = self.chunk_len.wrapping_sub(4);
                            self.state = 7;
                        }
                        4 => {
                            self.header_len += 16;
                            self.chunk_len = self.chunk_len.wrapping_sub(16);
                            self.state = 7;
                        }
                        3 => {
                            self.state = 6;
                        }
                        _ => {}
                    }
                    self.header_len = self.header_len.wrapping_sub(1);
                    data = &data[1..];
                    continue;
                }
                6 => {
                    // v2 domain length byte — `chunkLength += ~(_WORD)b`
                    // (16-bit NOT, i.e. -(b+1)), then headerLength += b - 1.
                    self.state = 7;
                    self.chunk_len = self.chunk_len.wrapping_add(!(b as u16));
                    self.header_len = self
                        .header_len
                        .wrapping_add(b)
                        .wrapping_sub(1);
                    data = &data[1..];
                    continue;
                }
                7 => {
                    // skip `header_len` header bytes (addr + port).
                    let n = (self.header_len as usize).min(data.len());
                    data = &data[n..];
                    self.header_len -= n as u8;
                    if self.header_len == 0 {
                        self.state = 8;
                        if !self.skip {
                            self.payload = Vec::with_capacity(self.chunk_len as usize);
                        }
                    }
                    continue;
                }
                8 => {
                    let want = (self.chunk_len - self.chunk_loc) as usize;
                    let n = want.min(data.len());
                    if !self.skip {
                        self.payload.extend_from_slice(&data[..n]);
                    }
                    data = &data[n..];
                    self.chunk_loc += n as u16;
                    if self.chunk_loc == self.chunk_len {
                        if !self.skip {
                            self.packets
                                .push_back(std::mem::take(&mut self.payload));
                        }
                        self.state = 0;
                        self.chunk_loc = 0;
                    }
                    continue;
                }
                _ => {
                    self.state = 0;
                    data = &data[1..];
                    continue;
                }
            }
            data = &data[1..];
        }
    }

    pub fn next_packet(&mut self) -> Option<Vec<u8>> {
        self.packets.pop_front()
    }

    /// The connid of the last packet consumed — the parser retains it but the
    /// ObjC layer discards it (`readNextPacket` returns payload only).
    pub fn last_connid(&self) -> u16 {
        self.connid
    }
}

// ---------------------------------------------------------------------------
// DNS fallback for v1 + domain targets (buildDNSData / parseDnsResponse)
// ---------------------------------------------------------------------------

/// `buildDNSData`: a v1 frame to 8.8.8.8:53 carrying an A query; connid is
/// the DNS transaction id (big-endian inside the query), flags=4.
pub(crate) fn build_dns_query(host: &str, connid: u16) -> Vec<u8> {
    let mut q = Vec::with_capacity(64);
    // DNS header: id=connid, flags=0x0100 (RD), qd=1, an/ns/ar=0.
    q.extend_from_slice(&connid.to_be_bytes());
    q.extend_from_slice(&[0x01, 0x00, 0x00, 0x01, 0, 0, 0, 0, 0, 0]);
    for label in host.split('.') {
        let l = label.len().min(63) as u8;
        q.push(l);
        q.extend_from_slice(&label.as_bytes()[..l as usize]);
    }
    q.push(0);
    q.extend_from_slice(&1u16.to_be_bytes()); // QTYPE A
    q.extend_from_slice(&1u16.to_be_bytes()); // QCLASS IN
    // Wrap in the v1 gateway frame: len LE, flags=4, connid=0 LE, 8.8.8.8, 53.
    let len = (3 + 4 + 2 + q.len()) as u16;
    let mut out = Vec::with_capacity(len as usize + 2);
    out.extend_from_slice(&len.to_le_bytes());
    out.push(4);
    out.extend_from_slice(&0u16.to_le_bytes());
    out.extend_from_slice(&[8, 8, 8, 8]);
    out.extend_from_slice(&53u16.to_be_bytes());
    out.extend_from_slice(&q);
    out
}

/// `parseDnsResponse`: first A/AAAA answer → resolved addr.
pub(crate) fn parse_dns_response(data: &[u8]) -> Option<Addr> {
    if data.len() < 12 {
        return None;
    }
    let qd = u16::from_be_bytes([data[4], data[5]]) as usize;
    let an = u16::from_be_bytes([data[6], data[7]]) as usize;
    let mut off = 12;
    // skip the question section
    for _ in 0..qd {
        off = skip_name(data, off)? + 4;
    }
    for _ in 0..an {
        off = skip_name(data, off)?;
        if off + 10 > data.len() {
            return None;
        }
        let rtype = u16::from_be_bytes([data[off], data[off + 1]]);
        let rdlen = u16::from_be_bytes([data[off + 8], data[off + 9]]) as usize;
        let rdata = &data[off + 10..];
        if rdata.len() < rdlen {
            return None;
        }
        if rtype == 1 && rdlen == 4 {
            let mut a = [0u8; 4];
            a.copy_from_slice(&rdata[..4]);
            return Some(Addr::V4(a));
        }
        if rtype == 28 && rdlen == 16 {
            let mut a = [0u8; 16];
            a.copy_from_slice(&rdata[..16]);
            return Some(Addr::V6(a));
        }
        off += 10 + rdlen;
    }
    None
}

fn skip_name(data: &[u8], mut off: usize) -> Option<usize> {
    loop {
        let l = *data.get(off)? as usize;
        if l & 0xc0 == 0xc0 {
            return Some(off + 2);
        }
        if l == 0 {
            return Some(off + 1);
        }
        off += 1 + l;
    }
}
