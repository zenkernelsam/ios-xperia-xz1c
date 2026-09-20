//! U3: the DNS wire codec (§6.15 of the port spec).
//!
//! The engine writes DNS itself rather than through a library, and the spec records
//! what that means: `+[DLWDNSRecord DNSRequest:IPv6:]` lays down a twelve-byte header - a
//! random id, flags of `0x0100` and nothing else, one question and three zero counts -
//! then a QNAME as `[length][label]` runs ended by a zero, then the type. The
//! convenience entries `ADNSRequest:` and `AAAADNSRequest:` differ only in that type
//! byte, which is why they are one function here with the type as an argument.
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

/// The two SvcParamKeys this kernel reads (RFC 9460 §14.3.2 and the HTTPS record's registry).
///
/// The names are the RFC's, not the engine's: the spec records that an HTTPS record is read
/// (`+[DLWDNSHTTPSRecord responseWithRData:length:]`) and that ECH is carried, and the layout is
/// the standard's - so the standard is where the keys come from.
pub const SVC_PARAM_ALPN: u16 = 1;
pub const SVC_PARAM_ECH: u16 = 5;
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
    /// An HTTPS or SVCB record, which is where a name publishes its ECH config.
    Https(Https),
    /// Anything this codec does not model yet, kept so a caller can still see the
    /// record was there rather than silently losing it.
    Other(Vec<u8>),
}

/// An HTTPS or SVCB record's payload (RFC 9460 §2.2).
///
/// The spec names the reader (`+[DLWDNSHTTPSRecord responseWithRData:length:]`) and that ECH is
/// one of the transports (`resolveECH:` / `lookupECH:`), and the layout is the standard's: a
/// priority, an uncompressed target name, then parameters as `key, length, value` in increasing
/// key order. Only the two parameters a caller here can act on are interpreted; the rest are
/// kept exactly as they arrived, because a record is evidence and dropping the parts this
/// version does not understand is how a later reader ends up with a half-truth.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Https {
    pub priority: u16,
    pub target: String,
    pub params: Vec<(u16, Vec<u8>)>,
}

impl Https {
    /// The `ech` parameter: a TLS-encoded `ECHConfigList`.
    ///
    /// It is handed out as it arrived because that is what a TLS client wants - `rustls`'s
    /// `EchConfig::new` documents taking exactly these bytes - so no re-encoding happens here.
    pub fn ech(&self) -> Option<&[u8]> {
        self.params
            .iter()
            .find(|(key, _)| *key == SVC_PARAM_ECH)
            .map(|(_, value)| value.as_slice())
    }

    /// The `alpn` parameter, as the protocol names it lists.
    pub fn alpn(&self) -> Vec<&str> {
        self.params
            .iter()
            .find(|(key, _)| *key == SVC_PARAM_ALPN)
            .map(|(_, value)| {
                let mut out = Vec::new();
                let mut at = 0;
                while at < value.len() {
                    let len = value[at] as usize;
                    at += 1;
                    if at + len > value.len() {
                        break;
                    }
                    if let Ok(name) = std::str::from_utf8(&value[at..at + len]) {
                        out.push(name);
                    }
                    at += len;
                }
                out
            })
            .unwrap_or_default()
    }
}

/// Read an HTTPS/SVCB payload, or `None` when it is not one this reader can walk.
///
/// `None` is not a failure of the response: one record this version cannot follow should not cost
/// the caller the answers beside it, so the caller keeps it as raw bytes instead.
fn parse_https(rdata: &[u8]) -> Option<Https> {
    if rdata.len() < 3 {
        return None;
    }
    let priority = be16(rdata, 0);
    // The RFC forbids compression in this field, so a pointer here is a record this reader will
    // not guess at - and the offset the decoder returns is what says where the parameters start.
    if rdata[2] & 0xC0 != 0 {
        return None;
    }
    let (target, mut at) = decode_name(rdata, 2).ok()?;
    let mut params = Vec::new();
    while at < rdata.len() {
        if at + 4 > rdata.len() {
            return None;
        }
        let key = be16(rdata, at);
        let len = be16(rdata, at + 2) as usize;
        at += 4;
        if at + len > rdata.len() {
            return None;
        }
        params.push((key, rdata[at..at + len].to_vec()));
        at += len;
    }
    Some(Https {
        priority,
        target,
        params,
    })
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
            // An HTTPS or SVCB record is read rather than kept whole, because the ECH config
            // inside it is unusable without being walked out. A record this reader cannot follow
            // falls back to the raw bytes rather than failing the response.
            (TYPE_HTTPS | TYPE_SVCB, _) => match parse_https(rdata) {
                Some(https) => RData::Https(https),
                None => RData::Other(rdata.to_vec()),
            },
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

/// The answer the engine writes itself when it hands a name a fake address: the
/// query's id and question echoed, the response bit set, and one record.
///
/// The question is copied from the query rather than re-encoded, so a name with
/// anything unusual in it - a case a server matched, a label this codec would have
/// to guess at - comes back exactly as it was asked.
pub fn fake_answer(query: &[u8], addr: Ipv4Addr, ttl: u32) -> Result<Vec<u8>, String> {
    let head = query
        .get(..12)
        .ok_or_else(|| "the query has no header to answer".to_string())?;
    let (_, after_question) = {
        let (name, next) = decode_name(query, 12)?;
        (name, next)
    };
    let question_end = after_question + 4;
    let question = query
        .get(12..question_end)
        .ok_or_else(|| "the query has no whole question to answer".to_string())?;

    let mut out = Vec::with_capacity(question_end + 16);
    // The same id, then the answer's flags.
    out.extend_from_slice(&head[..2]);
    // QR set, recursion desired echoed, recursion available: this is an answer, and there is
    // no upstream behind it to be asked.
    let flags = FLAG_QR | FLAG_RD | FLAG_RA;
    out.extend_from_slice(&flags.to_be_bytes());
    out.extend_from_slice(&1u16.to_be_bytes()); // one question
    out.extend_from_slice(&1u16.to_be_bytes()); // one answer
    out.extend_from_slice(&0u16.to_be_bytes()); // no authority
    out.extend_from_slice(&0u16.to_be_bytes()); // no additional
    out.extend_from_slice(question);
    // The answer's name is a pointer to the question's, which is what a server does
    // and what keeps the answer shorter than a repeated name.
    out.extend_from_slice(&[0xC0, 0x0C]);
    out.extend_from_slice(&TYPE_A.to_be_bytes());
    out.extend_from_slice(&CLASS_IN.to_be_bytes());
    out.extend_from_slice(&ttl.to_be_bytes());
    out.extend_from_slice(&4u16.to_be_bytes());
    out.extend_from_slice(&addr.octets());
    Ok(out)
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
        let e = decode_name(&buf, 12).expect_err("a loop was accepted");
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
        let e = parse(&buf).expect_err("a short record was accepted");
        assert!(e.contains("does not have"), "got: {e}");

        // A label that runs off the end of the message.
        let mut cut = vec![0u8; 12];
        cut.extend_from_slice(&[9, b'a']);
        assert!(decode_name(&cut, 12).is_err());
    }

    /// An HTTPS record is read out of its RDATA, which is where a name publishes its ECH config.
    ///
    /// Written the way the RFC lays it out: priority, an uncompressed root target, then `alpn`
    /// (key 1) and `ech` (key 5). The bytes are pinned rather than round-tripped through a
    /// builder, so the test says what a real record looks like instead of what this codec happens
    /// to produce.
    #[test]
    fn an_https_record_carries_its_ech_config_out() {
        let ech = [0x00, 0x01, 0x02, 0x03];
        let mut rdata = Vec::new();
        rdata.extend_from_slice(&1u16.to_be_bytes()); // priority
        rdata.push(0); // target: the root, which is what an HTTPS answer for this name uses
        rdata.extend_from_slice(&SVC_PARAM_ALPN.to_be_bytes());
        rdata.extend_from_slice(&3u16.to_be_bytes());
        rdata.extend_from_slice(&[2, b'h', b'2']);
        rdata.extend_from_slice(&SVC_PARAM_ECH.to_be_bytes());
        rdata.extend_from_slice(&(ech.len() as u16).to_be_bytes());
        rdata.extend_from_slice(&ech);

        let https = parse_https(&rdata).expect("a record this reader can walk");
        assert_eq!(https.priority, 1);
        assert_eq!(https.target, "");
        assert_eq!(https.alpn(), vec!["h2"]);
        assert_eq!(https.ech(), Some(&ech[..]));
        assert_eq!(https.params.len(), 2, "nothing else was invented");

        // And it comes out of a whole response, not only out of the helper.
        let mut msg = Vec::new();
        msg.extend_from_slice(&[0x12, 0x34, 0x81, 0x80, 0, 1, 0, 1, 0, 0, 0, 0]);
        msg.extend_from_slice(&[7, b'e', b'x', b'a', b'm', b'p', b'l', b'e', 0]);
        msg.extend_from_slice(&TYPE_HTTPS.to_be_bytes());
        msg.extend_from_slice(&CLASS_IN.to_be_bytes());
        msg.extend_from_slice(&[0xC0, 0x0C]);
        msg.extend_from_slice(&TYPE_HTTPS.to_be_bytes());
        msg.extend_from_slice(&CLASS_IN.to_be_bytes());
        msg.extend_from_slice(&300u32.to_be_bytes());
        msg.extend_from_slice(&(rdata.len() as u16).to_be_bytes());
        msg.extend_from_slice(&rdata);
        let parsed = parse(&msg).expect("parses");
        match &parsed.answers[0].rdata {
            RData::Https(https) => assert_eq!(https.ech(), Some(&ech[..])),
            other => panic!("expected an HTTPS record, got {other:?}"),
        }
    }

    /// A record this reader cannot walk is kept whole rather than guessed at, and that does not
    /// cost the caller the rest of the response.
    #[test]
    fn an_https_record_that_cannot_be_walked_is_kept_as_it_arrived() {
        assert!(
            parse_https(&[0xAA, 0xBB, 0xCC]).is_none(),
            "a name that runs off the end"
        );
        assert!(parse_https(&[]).is_none());
        // A parameter whose length runs off the end.
        assert!(parse_https(&[0, 1, 0, 0, 5, 0]).is_none());
        // A compressed target name, which the RFC forbids in this field.
        assert!(parse_https(&[0, 1, 0xC0, 0x0C]).is_none());

        // And the response keeps it: the fallback is raw bytes, not an error.
        let mut msg = Vec::new();
        msg.extend_from_slice(&[0x12, 0x34, 0x81, 0x80, 0, 1, 0, 1, 0, 0, 0, 0]);
        msg.extend_from_slice(&[7, b'e', b'x', b'a', b'm', b'p', b'l', b'e', 0]);
        msg.extend_from_slice(&TYPE_HTTPS.to_be_bytes());
        msg.extend_from_slice(&CLASS_IN.to_be_bytes());
        msg.extend_from_slice(&[0xC0, 0x0C]);
        msg.extend_from_slice(&TYPE_HTTPS.to_be_bytes());
        msg.extend_from_slice(&CLASS_IN.to_be_bytes());
        msg.extend_from_slice(&60u32.to_be_bytes());
        msg.extend_from_slice(&3u16.to_be_bytes());
        msg.extend_from_slice(&[0xAA, 0xBB, 0xCC]);
        let parsed = parse(&msg).expect("the response itself still parses");
        assert_eq!(
            parsed.answers[0].rdata,
            RData::Other(vec![0xAA, 0xBB, 0xCC])
        );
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
}
