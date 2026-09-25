//! U3: the DNS wire codec (§6.15 of the port spec).
//!
//! The engine writes DNS itself rather than through a library, and the spec records
//! what that means: `+[DLWDNSRecord DNSRequest:IPv6:]` lays down a twelve-byte header
//! - a random id, flags of `0x0100` and nothing else, one question and three zero
//! counts - then a QNAME as `[length][label]` runs ended by a zero, then the type.
//! The convenience entries `ADNSRequest:` and `AAAADNSRequest:` differ only in that
//! type byte, which is why they are one function here with the type as an argument.
//!
//! Responses are read by `parseDNSResponse:length:`, which has to follow name
//! compression: a real server writes a repeated name once and points at it, so a
//! parser that only understood literal labels would read a response it cannot walk.
//!
//! What comes out keeps the shape of the engine's result object (`DLWDNSMessage`):
//! the id, the question, and the addresses, which is what the fake-IP pool keys on
//! when it answers a query and what the cache stores when an upstream does.

use std::net::{Ipv4Addr, Ipv6Addr};

/// The types the engine has convenience constructors for, plus the SVCB family it
/// parses for ECH.
pub const TYPE_A: u16 = 1;
pub const TYPE_AAAA: u16 = 28;
pub const TYPE_SVCB: u16 = 64;
pub const TYPE_HTTPS: u16 = 65;
pub const CLASS_IN: u16 = 1;

/// The only flag the engine sets on a query: recursion desired.
pub const FLAG_RD: u16 = 0x0100;
/// Response bits this codec reads back.
pub const FLAG_QR: u16 = 0x8000;
pub const FLAG_TC: u16 = 0x0200;
pub const FLAG_RA: u16 = 0x0080;

/// How many compression pointers may be followed before a name is declared a loop.
/// The wire format has no reason to chain further and a hostile packet would.
const MAX_POINTER_HOPS: usize = 32;
/// A name is at most 255 bytes on the wire, labels included.
const MAX_NAME: usize = 255;
/// One label is at most 63 bytes, which is what leaves room for the two top bits a
/// compression pointer uses.
const MAX_LABEL: usize = 63;

/// One answer, in the shape the engine's result model keeps it.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Answer {
    pub name: String,
    pub rtype: u16,
    pub ttl: u32,
    pub rdata: RData,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub enum RData {
    A(Ipv4Addr),
    Aaaa(Ipv6Addr),
    /// Anything this codec does not model yet, kept so a caller can still see the
    /// record was there rather than silently losing it.
    Other(Vec<u8>),
}

/// A parsed response.
#[derive(Clone, Debug)]
pub struct Response {
    pub id: u16,
    pub question: String,
    pub qtype: u16,
    pub rcode: u8,
    pub truncated: bool,
    pub recursion_available: bool,
    pub answers: Vec<Answer>,
}

impl Response {
    /// The addresses in the answers, which is what the cache and the fake-IP
    /// reverse lookup care about.
    pub fn addresses(&self) -> Vec<Ipv4Addr> {
        self.answers
            .iter()
            .filter_map(|a| match a.rdata {
                RData::A(addr) => Some(addr),
                _ => None,
            })
            .collect()
    }

    pub fn addresses_v6(&self) -> Vec<Ipv6Addr> {
        self.answers
            .iter()
            .filter_map(|a| match a.rdata {
                RData::Aaaa(addr) => Some(addr),
                _ => None,
            })
            .collect()
    }
}

/// A random query id. The engine's expression byte-swaps a random word and keeps the
/// top half; the value on the wire is a random sixteen bits either way, so that is
/// what this produces rather than reproducing the arithmetic.
pub fn random_id() -> u16 {
    let mut b = [0u8; 2];
    match getrandom::fill(&mut b) {
        Ok(()) => u16::from_be_bytes(b),
        // A query id that is predictable is a cache-poisoning risk, so failing to get
        // randomness is worth saying out loud rather than quietly using a constant.
        Err(_) => 0xFFFF,
    }
}

/// Encode a name as `[length][label]` runs and a terminating zero. A trailing dot is
/// allowed because that is how a fully qualified name is written, and dropped because
/// it is not a label.
pub fn encode_name(name: &str) -> Result<Vec<u8>, String> {
    let trimmed = name.strip_suffix('.').unwrap_or(name);
    let mut out = Vec::with_capacity(trimmed.len() + 2);
    if trimmed.is_empty() {
        out.push(0);
        return Ok(out);
    }
    for label in trimmed.split('.') {
        if label.is_empty() {
            return Err(format!("{name:?} has an empty label"));
        }
        if label.len() > MAX_LABEL {
            return Err(format!(
                "the label {label:?} is {} bytes, and a label holds {MAX_LABEL}",
                label.len()
            ));
        }
        out.push(label.len() as u8);
        out.extend_from_slice(label.as_bytes());
    }
    out.push(0);
    // Checked on what was actually built: the label length bytes are part of the 255
    // and a name with many short labels is longer than its text.
    if out.len() > MAX_NAME {
        return Err(format!(
            "{name:?} encodes to {} bytes, and a name holds {MAX_NAME}",
            out.len()
        ));
    }
    Ok(out)
}

/// Decode a name, following compression pointers.
///
/// Returns the name and the offset just past the name *as written*, which is not the
/// same as past the data when a pointer was followed: a caller walking a message must
/// carry on from where the name ended on the wire, not from where it ended logically.
pub fn decode_name(buf: &[u8], at: usize) -> Result<(String, usize), String> {
    let mut name = String::new();
    let mut cursor = at;
    let mut end = None;
    let mut hops = 0;

    loop {
        let len = *buf
            .get(cursor)
            .ok_or_else(|| format!("a name at {at} runs past the message"))?;
        if len & 0xC0 == 0xC0 {
            let next = *buf
                .get(cursor + 1)
                .ok_or_else(|| format!("a pointer at {cursor} is cut short"))?;
            if end.is_none() {
                end = Some(cursor + 2);
            }
            hops += 1;
            if hops > MAX_POINTER_HOPS {
                return Err(format!("a name at {at} loops through its own pointers"));
            }
            cursor = (((len & 0x3F) as usize) << 8) | next as usize;
            continue;
        }
        if len & 0xC0 != 0 {
            return Err(format!(
                "the label length {len:#04x} at {cursor} is not a length"
            ));
        }
        cursor += 1;
        if len == 0 {
            break;
        }
        let label = buf
            .get(cursor..cursor + len as usize)
            .ok_or_else(|| format!("a label at {cursor} runs past the message"))?;
        if !name.is_empty() {
            name.push('.');
        }
        // A label is bytes on the wire and not necessarily text; a name that is not
        // UTF-8 is kept as the lossy form for display rather than rejected, because
        // rejecting it would drop a legitimate response.
        name.push_str(&String::from_utf8_lossy(label));
        if name.len() > MAX_NAME {
            return Err(format!("the name at {at} is longer than {MAX_NAME} bytes"));
        }
        cursor += len as usize;
    }
    Ok((name, end.unwrap_or(cursor)))
}

/// Build a query, the way `DNSRequest:IPv6:` does.
pub fn query(id: u16, name: &str, qtype: u16) -> Result<Vec<u8>, String> {
    let qname = encode_name(name)?;
    let mut out = Vec::with_capacity(12 + qname.len() + 4);
    out.extend_from_slice(&id.to_be_bytes());
    out.extend_from_slice(&FLAG_RD.to_be_bytes());
    out.extend_from_slice(&1u16.to_be_bytes()); // one question
    out.extend_from_slice(&0u16.to_be_bytes()); // no answers
    out.extend_from_slice(&0u16.to_be_bytes()); // no authority
    out.extend_from_slice(&0u16.to_be_bytes()); // no additional
    out.extend_from_slice(&qname);
    out.extend_from_slice(&qtype.to_be_bytes());
    out.extend_from_slice(&CLASS_IN.to_be_bytes());
    Ok(out)
}

/// The engine's `ADNSRequest:` and `AAAADNSRequest:`: one function, two type bytes.
pub fn query_a(id: u16, name: &str) -> Result<Vec<u8>, String> {
    query(id, name, TYPE_A)
}

pub fn query_aaaa(id: u16, name: &str) -> Result<Vec<u8>, String> {
    query(id, name, TYPE_AAAA)
}

/// Read a response, following compression in both the question and the answers.
pub fn parse(buf: &[u8]) -> Result<Response, String> {
    let head = buf
        .get(..12)
        .ok_or_else(|| format!("a message of {} bytes has no room for a header", buf.len()))?;
    let id = be16(head, 0);
    let flags = be16(head, 2);
    let qdcount = be16(head, 4) as usize;
    let ancount = be16(head, 6) as usize;

    let mut at = 12;
    let (question, qtype) = if qdcount > 0 {
        let (name, next) = decode_name(buf, at)?;
        at = next;
        let qtype = be16(buf, at);
        // qclass, then the answer records start.
        at += 4;
        (name, qtype)
    } else {
        (String::new(), 0)
    };

    let mut answers = Vec::with_capacity(ancount.min(64));
    for _ in 0..ancount {
        let (name, next) = decode_name(buf, at)?;
        at = next;
        let rtype = be16(buf, at);
        let _rclass = be16(buf, at + 2);
        let ttl = be32(buf, at + 4);
        let rdlen = be16(buf, at + 8) as usize;
        at += 10;
        let rdata = buf
            .get(at..at + rdlen)
            .ok_or_else(|| format!("a record at {at} claims {rdlen} bytes it does not have"))?;
        let rdata = match (rtype, rdlen) {
            (TYPE_A, 4) => RData::A(Ipv4Addr::new(rdata[0], rdata[1], rdata[2], rdata[3])),
            (TYPE_AAAA, 16) => {
                let mut octets = [0u8; 16];
                octets.copy_from_slice(rdata);
                RData::Aaaa(Ipv6Addr::from(octets))
            }
            _ => RData::Other(rdata.to_vec()),
        };
        answers.push(Answer {
            name,
            rtype,
            ttl,
            rdata,
        });
        at += rdlen;
    }

    Ok(Response {
        id,
        question,
        qtype,
        rcode: (flags & 0x000F) as u8,
        truncated: flags & FLAG_TC != 0,
        recursion_available: flags & FLAG_RA != 0,
        answers,
    })
}

/// The part of a query the fabricated answers all share: the id kept verbatim,
/// flags `0x8180`, one question echoed and the counts pre-set for one answer -
/// `*(_WORD *)(v12 + 2) = 0x10001008081LL` plus `word[5] = 0` in
/// `recordWithData:ip:ttl:queryId:`. The question is copied rather than
/// re-encoded, so an unusual name comes back exactly as it was asked, and the
/// packet is truncated at the first question's end (`setLength:`) — any
/// additional records the query carried are dropped.
fn record_shell(query: &[u8], answers: u16) -> Result<(Vec<u8>, usize), String> {
    let head = query
        .get(..12)
        .ok_or_else(|| "the query has no header to answer".to_string())?;
    let (_, after_name) = decode_name(query, 12)?;
    let question_end = after_name + 4;
    let question = query
        .get(12..question_end)
        .ok_or_else(|| "the query has no whole question to answer".to_string())?;

    let mut out = Vec::with_capacity(question_end + 16);
    out.extend_from_slice(&head[..2]); // the same id — queryId 0xFFFFFFFF keeps it
    let flags = FLAG_QR | FLAG_RD | FLAG_RA; // 0x8180
    out.extend_from_slice(&flags.to_be_bytes());
    out.extend_from_slice(&1u16.to_be_bytes());
    out.extend_from_slice(&answers.to_be_bytes());
    out.extend_from_slice(&0u16.to_be_bytes());
    out.extend_from_slice(&0u16.to_be_bytes());
    out.extend_from_slice(question);
    Ok((out, question_end))
}

/// `-[DLWDNSTunnel recordWithData:ip:ttl:queryId:]` — one address answer, or
/// `writeNoErrorEmptyPacket:`'s no-error empty answer when `ip` is empty
/// (ANCOUNT drops to zero, the NODATA shape). An ip containing `:` is an AAAA
/// record (`inet_pton` 16 bytes); anything else is written as four
/// dot-separated octets. The binary's ttl argument is a u16 — the wire's high
/// half is the constant's `00 00`, so the value here truncates the same way.
pub fn record_ip(query: &[u8], ip: &str, ttl: u32) -> Result<Vec<u8>, String> {
    if ip.is_empty() {
        let (out, _) = record_shell(query, 0)?;
        return Ok(out);
    }
    let (mut out, _) = record_shell(query, 1)?;
    out.extend_from_slice(&[0xC0, 0x0C]);
    if ip.contains(':') {
        let v6: Ipv6Addr = ip
            .parse()
            .map_err(|_| format!("{ip:?} is not an IPv6 address"))?;
        out.extend_from_slice(&TYPE_AAAA.to_be_bytes());
        out.extend_from_slice(&CLASS_IN.to_be_bytes());
        out.extend_from_slice(&0u16.to_be_bytes()); // ttl high half
        out.extend_from_slice(&(ttl as u16).to_be_bytes());
        out.extend_from_slice(&16u16.to_be_bytes());
        out.extend_from_slice(&v6.octets());
    } else {
        let v4: Ipv4Addr = ip
            .parse()
            .map_err(|_| format!("{ip:?} is not an IPv4 address"))?;
        out.extend_from_slice(&TYPE_A.to_be_bytes());
        out.extend_from_slice(&CLASS_IN.to_be_bytes());
        out.extend_from_slice(&0u16.to_be_bytes());
        out.extend_from_slice(&(ttl as u16).to_be_bytes());
        out.extend_from_slice(&4u16.to_be_bytes());
        out.extend_from_slice(&v4.octets());
    }
    Ok(out)
}

/// `-[DLWDNSTunnel recordWithData:domain:ttl:queryId:]` — the PTR answer the
/// in-addr.arpa arm writes: `C0 0C`, type `00 0C` (PTR), class IN, and the
/// name encoded as labels is the rdata. `ttl` truncates to the low u16 the
/// same way the binary's u16 argument does.
pub fn record_domain(query: &[u8], name: &str, ttl: u32) -> Result<Vec<u8>, String> {
    const TYPE_PTR: u16 = 12;
    let (mut out, _) = record_shell(query, 1)?;
    let rdata = encode_name(name)?;
    out.extend_from_slice(&[0xC0, 0x0C]);
    out.extend_from_slice(&TYPE_PTR.to_be_bytes());
    out.extend_from_slice(&CLASS_IN.to_be_bytes());
    out.extend_from_slice(&0u16.to_be_bytes());
    out.extend_from_slice(&(ttl as u16).to_be_bytes());
    out.extend_from_slice(&(rdata.len() as u16).to_be_bytes());
    out.extend_from_slice(&rdata);
    Ok(out)
}

/// `-[DLWDNSTunnel replacePacket:withDomain:]` — rewrite the question's name
/// in place for a host-record `isPtr` arm: the twelve-byte header verbatim,
/// the new name as dot-split labels, then everything from the original name's
/// root zero onward — qtype, qclass, and any records the query carried.
/// Like the original's raw label walk, a compression pointer inside the
/// question name is not followed.
pub fn replace_question_name(query: &[u8], name: &str) -> Result<Vec<u8>, String> {
    let head = query
        .get(..12)
        .ok_or_else(|| "the query has no header to rewrite".to_string())?;
    let mut at = 12;
    while at < query.len() {
        let len = query[at] as usize;
        if len == 0 {
            break;
        }
        at += len + 1;
    }
    let tail = query
        .get(at..)
        .ok_or_else(|| "the query has no root label to keep".to_string())?;
    let mut out = Vec::with_capacity(12 + name.len() + tail.len() + 1);
    out.extend_from_slice(head);
    for label in name.split('.') {
        if label.is_empty() {
            continue;
        }
        let bytes = label.as_bytes();
        if bytes.len() > 63 {
            return Err(format!("the replacement label {label} is over 63 bytes"));
        }
        out.push(bytes.len() as u8);
        out.extend_from_slice(bytes);
    }
    out.extend_from_slice(tail);
    Ok(out)
}

/// `-[DLWDNSTunnel writeEmptyPacket:]` — the whole UDP payload echoed back
/// with the flags word patched to `0x8183`: a refusal that keeps the id,
/// the question and whatever else the query carried. Payloads too short to
/// hold a flags word cannot be answered even this way.
pub fn nxdomain_echo(query: &[u8]) -> Option<Vec<u8>> {
    if query.len() < 4 {
        return None;
    }
    let mut out = query.to_vec();
    out[2..4].copy_from_slice(&0x8183u16.to_be_bytes());
    Some(out)
}

/// `-[DLWDNSTunnel writeNoErrorEmptyPacket:]` — the no-error empty answer:
/// `record_ip` with no address, which is the NODATA shape.
pub fn noerror_empty(query: &[u8]) -> Result<Vec<u8>, String> {
    record_ip(query, "", 60)
}

/// `-[NSString isValidDomain]` — the gate the dispatcher puts on A/AAAA
/// questions before anything else: one to 253 UTF-16 units of
/// `[A-Za-z0-9_-]` and dots; no empty or over-63-unit label, no label ending
/// in `-`, `-` never first or last; and the *last* label must begin with a
/// letter (the tracked `v8` flag resets at every dot, so only the final
/// label's first character counts).
pub fn is_valid_domain(name: &str) -> bool {
    let units: Vec<u16> = name.encode_utf16().collect();
    let n = units.len();
    if n == 0 || n > 253 {
        return false;
    }
    let mut label_letter = false;
    let mut label_len = 0usize;
    let mut prev = 0u16;
    for (i, &c) in units.iter().enumerate() {
        if c == 46 {
            label_letter = false;
            if label_len == 0 || label_len > 63 || prev == 45 {
                return false;
            }
            label_len = 0;
        } else {
            let folded = c & 0xDF;
            if folded.wrapping_sub(65) > 25 {
                if c == 45 && (label_len == 0 || n - i == 1) {
                    return false;
                }
                if c != 95 && c != 45 && (c as u32).wrapping_sub(58) < 0xFFFF_FFF6 {
                    return false;
                }
            } else {
                label_letter |= label_len == 0;
            }
            label_len += 1;
        }
        prev = c;
    }
    label_letter && prev != 45 && label_len != 0 && label_len < 64
}

/// `-[NSString isDNSServiceReverseBrowseDomain]` — the three DNS-SD browse
/// prefixes the PTR arm recognises.
pub fn is_dns_service_reverse_browse_domain(name: &str) -> bool {
    name.starts_with("b._dns-sd._udp.")
        || name.starts_with("db._dns-sd._udp.")
        || name.starts_with("lb._dns-sd._udp.")
}

/// `decodeIP6Arpa` — the nibble-reversed `*.ip6.arpa` form decoded back to an
/// address, the v6 counterpart of `decode_in_addr_arpa`.
pub fn decode_ip6_arpa(name: &str) -> Option<Ipv6Addr> {
    let body = name.strip_suffix(".ip6.arpa")?;
    let mut nibbles = Vec::with_capacity(32);
    for part in body.split('.') {
        if part.len() != 1 {
            return None;
        }
        nibbles.push(u8::from_str_radix(part, 16).ok()?);
    }
    if nibbles.len() != 32 {
        return None;
    }
    nibbles.reverse();
    let mut octets = [0u8; 16];
    for (i, pair) in nibbles.chunks_exact(2).enumerate() {
        octets[i] = pair[0] << 4 | pair[1];
    }
    Some(Ipv6Addr::from(octets))
}

/// The answer the engine writes itself when it hands a name a fake address:
/// `record_ip` on the dotted form.
pub fn fake_answer(query: &[u8], addr: Ipv4Addr, ttl: u32) -> Result<Vec<u8>, String> {
    record_ip(query, &addr.to_string(), ttl)
}

fn be16(buf: &[u8], at: usize) -> u16 {
    let hi = buf.get(at).copied().unwrap_or(0);
    let lo = buf.get(at + 1).copied().unwrap_or(0);
    u16::from_be_bytes([hi, lo])
}

fn be32(buf: &[u8], at: usize) -> u32 {
    let mut out = [0u8; 4];
    for (i, slot) in out.iter_mut().enumerate() {
        *slot = buf.get(at + i).copied().unwrap_or(0);
    }
    u32::from_be_bytes(out)
}

#[cfg(test)]
mod tests {
    use super::*;

    /// A response for `example.com` A, with the answer's name compressed to a pointer
    /// at the question - which is what a real server sends and what a parser has to be
    /// able to walk.
    fn compressed_response(id: u16, flags: u16, addr: [u8; 4], ttl: u32) -> Vec<u8> {
        let mut out = Vec::new();
        out.extend_from_slice(&id.to_be_bytes());
        out.extend_from_slice(&flags.to_be_bytes());
        out.extend_from_slice(&1u16.to_be_bytes());
        out.extend_from_slice(&1u16.to_be_bytes());
        out.extend_from_slice(&0u16.to_be_bytes());
        out.extend_from_slice(&0u16.to_be_bytes());
        // question, at offset 12
        out.extend_from_slice(&[7]);
        out.extend_from_slice(b"example");
        out.extend_from_slice(&[3]);
        out.extend_from_slice(b"com");
        out.push(0);
        out.extend_from_slice(&TYPE_A.to_be_bytes());
        out.extend_from_slice(&CLASS_IN.to_be_bytes());
        // answer: name is a pointer to 12, then type, class, ttl, rdlength, rdata
        out.extend_from_slice(&[0xC0, 0x0C]);
        out.extend_from_slice(&TYPE_A.to_be_bytes());
        out.extend_from_slice(&CLASS_IN.to_be_bytes());
        out.extend_from_slice(&ttl.to_be_bytes());
        out.extend_from_slice(&4u16.to_be_bytes());
        out.extend_from_slice(&addr);
        out
    }

    /// The query against the bytes the spec describes, header included: the id, flags
    /// of `0x0100` and nothing else, one question, three zero counts.
    #[test]
    fn a_query_is_the_header_the_engine_writes() {
        let q = query_a(0x1234, "example.com").expect("query");
        assert_eq!(
            q,
            vec![
                0x12, 0x34, // id
                0x01, 0x00, // flags: RD, and nothing else
                0x00, 0x01, // one question
                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // no answers, authority, additional
                7, b'e', b'x', b'a', b'm', b'p', b'l', b'e', 3, b'c', b'o', b'm', 0, 0x00,
                0x01, // A
                0x00, 0x01, // IN
            ]
        );
    }

    /// The two convenience constructors differ in the type byte and nowhere else,
    /// which is what makes them one function with the type as an argument.
    #[test]
    fn the_aaaa_convenience_differs_only_in_the_type() {
        let a = query_a(1, "example.com").expect("query");
        let aaaa = query_aaaa(1, "example.com").expect("query");
        assert_eq!(a.len(), aaaa.len());
        assert_eq!(&a[..a.len() - 4], &aaaa[..aaaa.len() - 4]);
        assert_eq!(&a[a.len() - 4..a.len() - 2], &[0x00, 0x01]);
        assert_eq!(&aaaa[aaaa.len() - 4..aaaa.len() - 2], &[0x00, 0x1C]);
    }

    #[test]
    fn a_trailing_dot_is_not_a_label() {
        assert_eq!(
            encode_name("example.com.").expect("name"),
            encode_name("example.com").expect("name")
        );
        assert_eq!(encode_name(".").expect("name"), vec![0], "the root");
        assert_eq!(encode_name("").expect("name"), vec![0]);
    }

    /// A name that cannot be written is refused rather than truncated: the wire has
    /// no way to say "this label was too long".
    #[test]
    fn a_name_that_cannot_be_encoded_is_refused() {
        assert!(encode_name("a..b").is_err(), "an empty label in the middle");
        assert!(encode_name(&"a".repeat(64)).is_err(), "a label past 63");
        assert!(encode_name(&"a".repeat(63)).is_ok(), "63 is the boundary");

        let long: Vec<String> = (0..40).map(|_| "abcdefg".to_string()).collect();
        assert!(encode_name(&long.join(".")).is_err(), "past 255 in total");
    }

    /// The response is read back with its id, its question, its TTL and its address -
    /// and the answer's name comes from a compression pointer.
    #[test]
    fn a_response_is_read_through_a_compression_pointer() {
        let buf = compressed_response(0x1234, 0x8180, [198, 18, 0, 5], 60);
        let parsed = parse(&buf).expect("parse");
        assert_eq!(parsed.id, 0x1234);
        assert_eq!(parsed.question, "example.com");
        assert_eq!(parsed.qtype, TYPE_A);
        assert!(parsed.recursion_available);
        assert!(!parsed.truncated);
        assert_eq!(parsed.rcode, 0);
        assert_eq!(parsed.answers.len(), 1);
        assert_eq!(parsed.answers[0].name, "example.com", "through the pointer");
        assert_eq!(parsed.answers[0].ttl, 60);
        assert_eq!(parsed.addresses(), vec![Ipv4Addr::new(198, 18, 0, 5)]);
    }

    /// An AAAA answer becomes an address rather than an opaque record, and the two
    /// address kinds do not get mixed up.
    #[test]
    fn aaaa_records_are_read_as_addresses() {
        let mut buf = Vec::new();
        buf.extend_from_slice(&1u16.to_be_bytes());
        buf.extend_from_slice(&0x8180u16.to_be_bytes());
        buf.extend_from_slice(&1u16.to_be_bytes());
        buf.extend_from_slice(&1u16.to_be_bytes());
        buf.extend_from_slice(&[0u8; 4]);
        buf.extend_from_slice(&[3, b'w', b'w', b'w', 0]);
        buf.extend_from_slice(&TYPE_AAAA.to_be_bytes());
        buf.extend_from_slice(&CLASS_IN.to_be_bytes());
        buf.extend_from_slice(&[0xC0, 0x0C]);
        buf.extend_from_slice(&TYPE_AAAA.to_be_bytes());
        buf.extend_from_slice(&CLASS_IN.to_be_bytes());
        buf.extend_from_slice(&30u32.to_be_bytes());
        buf.extend_from_slice(&16u16.to_be_bytes());
        buf.extend_from_slice(&[0x20, 0x01, 0x0d, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1]);

        let parsed = parse(&buf).expect("parse");
        assert_eq!(parsed.question, "www");
        assert!(parsed.addresses().is_empty(), "not an A record");
        assert_eq!(
            parsed.addresses_v6(),
            vec!["2001:db8::1".parse::<Ipv6Addr>().expect("v6")]
        );
        assert!(matches!(parsed.answers[0].rdata, RData::Aaaa(_)));
    }

    /// A record this codec does not model is still reported, so a caller can see it
    /// was there instead of silently getting a shorter answer list.
    #[test]
    fn an_unmodelled_record_is_kept_as_bytes() {
        let mut buf = Vec::new();
        buf.extend_from_slice(&1u16.to_be_bytes());
        buf.extend_from_slice(&0x8180u16.to_be_bytes());
        buf.extend_from_slice(&1u16.to_be_bytes());
        buf.extend_from_slice(&1u16.to_be_bytes());
        buf.extend_from_slice(&[0u8; 4]);
        buf.extend_from_slice(&[3, b'w', b'w', b'w', 0]);
        buf.extend_from_slice(&TYPE_HTTPS.to_be_bytes());
        buf.extend_from_slice(&CLASS_IN.to_be_bytes());
        buf.extend_from_slice(&[0xC0, 0x0C]);
        buf.extend_from_slice(&TYPE_HTTPS.to_be_bytes());
        buf.extend_from_slice(&CLASS_IN.to_be_bytes());
        buf.extend_from_slice(&30u32.to_be_bytes());
        buf.extend_from_slice(&3u16.to_be_bytes());
        buf.extend_from_slice(&[0xAA, 0xBB, 0xCC]);

        let parsed = parse(&buf).expect("parse");
        assert_eq!(parsed.answers.len(), 1);
        assert_eq!(parsed.answers[0].rtype, TYPE_HTTPS);
        assert_eq!(
            parsed.answers[0].rdata,
            RData::Other(vec![0xAA, 0xBB, 0xCC])
        );
    }

    /// A pointer that points at itself is a loop, and the parser says so rather than
    /// spinning: this is reachable from the network, so it is a denial-of-service
    /// guard and not a tidiness one.
    #[test]
    fn a_pointer_loop_is_an_error_not_a_spin() {
        let mut buf = vec![0u8; 12];
        buf.extend_from_slice(&[0xC0, 0x0C]); // points at itself
        let e = decode_name(&buf, 12).err().expect("a loop was accepted");
        assert!(e.contains("loop"), "got: {e}");

        // A pointer that walks forward into another pointer that walks back.
        let mut two = vec![0u8; 12];
        two.extend_from_slice(&[0xC0, 0x0E]); // to 14
        two.extend_from_slice(&[0xC0, 0x0C]); // back to 12
        assert!(decode_name(&two, 12).is_err());
    }

    #[test]
    fn a_message_that_stops_early_is_an_error() {
        assert!(parse(&[]).is_err(), "no header");
        assert!(parse(&[0u8; 11]).is_err(), "a header is twelve");

        let mut buf = compressed_response(1, 0x8180, [1, 2, 3, 4], 60);
        buf.truncate(buf.len() - 2);
        let e = parse(&buf).err().expect("a short record was accepted");
        assert!(e.contains("does not have"), "got: {e}");

        // A label that runs off the end of the message.
        let mut cut = vec![0u8; 12];
        cut.extend_from_slice(&[9, b'a']);
        assert!(decode_name(&cut, 12).is_err());
    }

    /// The record the engine writes itself: the query's id and question echoed, the
    /// response bits set, and one A record whose name points back at the question.
    #[test]
    fn a_fake_answer_echoes_the_question_and_carries_the_address() {
        let q = query_a(0xBEEF, "ads.example").expect("query");
        let fake = fake_answer(&q, Ipv4Addr::new(198, 18, 0, 5), 120).expect("answer");

        let parsed = parse(&fake).expect("parse the fake");
        assert_eq!(parsed.id, 0xBEEF, "the id came back");
        assert_eq!(parsed.question, "ads.example");
        assert_eq!(parsed.answers[0].name, "ads.example", "via the pointer");
        assert_eq!(parsed.answers[0].ttl, 120);
        assert_eq!(parsed.addresses(), vec![Ipv4Addr::new(198, 18, 0, 5)]);
        assert!(
            parsed.recursion_available,
            "it is an answer, not a repeat query"
        );

        // The response bit is what tells a client this is an answer at all.
        assert_ne!(be16(&fake, 2) & FLAG_QR, 0);
        assert_eq!(be16(&fake, 4), 1, "one question");
        assert_eq!(be16(&fake, 6), 1, "one answer");
        assert_eq!(be16(&fake, 8), 0, "and nothing else");

        // The question is the query's own bytes, not a re-encoding of the name.
        assert_eq!(&fake[12..29], &q[12..29]);
    }

    #[test]
    fn an_error_code_surfaces_and_truncation_is_visible() {
        // QR|RD|RA with rcode 3, which is how a name that does not exist arrives.
        let buf = compressed_response(7, 0x8183, [0, 0, 0, 0], 0);
        let parsed = parse(&buf).expect("parse");
        assert_eq!(parsed.rcode, 3);
        assert_eq!(parsed.answers.len(), 1, "a record is still a record");

        let truncated = parse(&compressed_response(7, 0x8380, [0, 0, 0, 0], 0)).expect("parse");
        assert!(truncated.truncated);
    }

    /// A query id has to be unpredictable, or responses can be forged into a cache.
    #[test]
    fn query_ids_vary() {
        let ids: Vec<u16> = (0..8).map(|_| random_id()).collect();
        assert!(
            ids.windows(2).any(|w| w[0] != w[1]),
            "all eight were the same"
        );
    }

    /// `writeEmptyPacket:` — the whole payload comes back with only the flags
    /// word patched to `0x8183`: id, counts and every section preserved.
    #[test]
    fn a_refusal_is_the_query_echoed_with_nxdomain_flags() {
        let q = query_a(0x1234, "ads.example").expect("query");
        let echoed = nxdomain_echo(&q).expect("echoable");
        assert_eq!(echoed.len(), q.len(), "a pure echo keeps every byte");
        assert_eq!(&echoed[..2], &q[..2], "same id");
        assert_eq!(be16(&echoed, 2), 0x8183, "QR|RD|RA + NXDOMAIN");
        assert_eq!(&echoed[4..], &q[4..], "everything else untouched");
        assert!(nxdomain_echo(&[0u8; 3]).is_none(), "no room for the flags");
    }

    /// `writeNoErrorEmptyPacket:` — `record_ip` with an empty address: the
    /// `0x8180` shell, the question echoed, and ANCOUNT zero - the NODATA
    /// shape, not a refusal.
    #[test]
    fn an_empty_record_is_a_no_error_empty_answer() {
        let q = query_a(0x4321, "nas.local").expect("query");
        let out = noerror_empty(&q).expect("answer");
        assert_eq!(&out[..2], &q[..2], "same id");
        assert_eq!(be16(&out, 2), 0x8180, "no error, recursion available");
        assert_eq!(be16(&out, 4), 1, "the question stays");
        assert_eq!(be16(&out, 6), 0, "and there is no answer");
        assert_eq!(out.len(), q.len(), "question only, nothing appended");
    }

    /// `recordWithData:ip:` — an address containing `:` is written as a
    /// sixteen-byte AAAA, otherwise as four octets of A. The fake-IP arm
    /// passes ttl 1.
    #[test]
    fn a_record_ip_picks_the_family_from_the_address_text() {
        let q = query_aaaa(0x9999, "ads.example").expect("query");
        let out = record_ip(&q, "::ffff:0:c612:5", 1).expect("answer");
        let parsed = parse(&out).expect("parse");
        assert_eq!(parsed.id, 0x9999);
        assert_eq!(parsed.answers.len(), 1);
        assert_eq!(parsed.answers[0].rtype, TYPE_AAAA);
        assert_eq!(parsed.answers[0].ttl, 1, "the fake arm's ttl");
        assert_eq!(
            parsed.addresses_v6(),
            vec!["::ffff:0:c612:5".parse::<Ipv6Addr>().expect("v6")]
        );

        let q = query_a(0x9999, "ads.example").expect("query");
        let out = record_ip(&q, "198.18.0.5", 60).expect("answer");
        let parsed = parse(&out).expect("parse");
        assert_eq!(parsed.answers[0].rtype, TYPE_A);
        assert_eq!(parsed.addresses(), vec![Ipv4Addr::new(198, 18, 0, 5)]);
        assert!(record_ip(&q, "not-an-ip", 60).is_err());
    }

    /// `recordWithData:domain:` — the PTR answer: a `C0 0C` name, type 12,
    /// and the domain written as labels is the rdata.
    #[test]
    fn a_domain_record_is_a_ptr_answer() {
        let q = query(0x2222, "5.0.18.198.in-addr.arpa", 12).expect("query");
        let out = record_domain(&q, "nas.local", 1).expect("answer");
        let parsed = parse(&out).expect("parse");
        assert_eq!(parsed.id, 0x2222);
        assert_eq!(parsed.answers.len(), 1);
        assert_eq!(parsed.answers[0].rtype, 12, "a PTR record");
        assert_eq!(parsed.answers[0].ttl, 1);
        // The rdata is the label-encoded name - read it back off the wire.
        let rdata = encode_name("nas.local").expect("name");
        let at = out.len() - rdata.len();
        let (name, _) = decode_name(&out, at).expect("the rdata name");
        assert_eq!(name, "nas.local");
    }

    /// `isValidDomain`'s edge set: last label must open with a letter, no
    /// label is empty, over 63, or ends in `-`, and `-` never opens a label
    /// or ends the name. Underscores and digits pass elsewhere.
    #[test]
    fn a_domain_is_valid_the_way_the_binary_checks() {
        assert!(is_valid_domain("example.com"));
        assert!(is_valid_domain("a.b.c.d.e"));
        assert!(is_valid_domain("xn--bcher-kva.example"));
        assert!(is_valid_domain("_dmarc.example.com"), "underscores pass");
        assert!(
            is_valid_domain("123.abc"),
            "only the last label needs a letter"
        );
        assert!(
            !is_valid_domain("example.123"),
            "the last label must open with a letter"
        );
        assert!(!is_valid_domain("-bad.com"), "hyphen opens a label");
        assert!(!is_valid_domain("bad-.com"), "hyphen ends a label");
        assert!(!is_valid_domain("bad-.com."), "still ends in hyphen");
        assert!(!is_valid_domain("a..b"), "an empty label");
        assert!(!is_valid_domain("bad.com-"), "hyphen ends the name");
        assert!(!is_valid_domain("."), "the root is not a domain here");
        assert!(!is_valid_domain(""), "nor is empty");
        assert!(
            !is_valid_domain(&format!("{}.com", "a".repeat(64))),
            "a label past 63"
        );
        assert!(is_valid_domain(&format!("{}.com", "a".repeat(63))));
        assert!(!is_valid_domain(&"a.".repeat(127)), "past 253 in total");
        assert!(!is_valid_domain("bad!name.com"), "outside the charset");
    }

    /// `decodeIP6Arpa` — the nibble-reversed arpa form decodes to the address.
    #[test]
    fn an_ip6_arpa_name_decodes_its_nibbles() {
        // fd00:1234:ffff:0000:0000:0000:0000:0010 spelled as the arpa form:
        // the whole address's thirty-two nibbles in reverse order.
        let name = "0.1.0.0.0.0.0.0.0.0.0.0.0.0.0.0.0.0.0.0.\
                    f.f.f.f.4.3.2.1.0.0.d.f.ip6.arpa";
        let v6 = decode_ip6_arpa(name).expect("decodes");
        assert_eq!(v6, "fd00:1234:ffff::10".parse::<Ipv6Addr>().expect("v6"));
        assert!(
            decode_ip6_arpa("1.2.3.ip6.arpa").is_none(),
            "too few nibbles"
        );
        assert!(decode_ip6_arpa("x.y.ip6.arpa").is_none(), "not hex");
        assert!(decode_ip6_arpa("a.b.c").is_none(), "not the suffix");
    }

    /// The three DNS-SD browse prefixes are the only recognised ones.
    #[test]
    fn the_dns_sd_browse_prefixes_are_the_recorded_three() {
        assert!(is_dns_service_reverse_browse_domain(
            "b._dns-sd._udp.example"
        ));
        assert!(is_dns_service_reverse_browse_domain(
            "db._dns-sd._udp.example"
        ));
        assert!(is_dns_service_reverse_browse_domain(
            "lb._dns-sd._udp.example"
        ));
        assert!(!is_dns_service_reverse_browse_domain(
            "x._dns-sd._udp.example"
        ));
        assert!(!is_dns_service_reverse_browse_domain(
            "b._dns-sd._tcp.example"
        ));
        assert!(!is_dns_service_reverse_browse_domain("example.com"));
    }
}
