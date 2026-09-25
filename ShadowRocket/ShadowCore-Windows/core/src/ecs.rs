//! `DLWEDNSClientSubnet` — the EDNS client-subnet (RFC 7871) a DNS server
//! fragment pins with `ecs=`/`subnet=` and `ecs-override=true`.
//!
//! `initWithString:` takes `|` separated `addr[/prefix]` parts; the first
//! parseable v4 and v6 each win, and a missing or out-of-range prefix is
//! clamped to the binary's defaults (`/32` v4, `/56` v6 — not the family
//! maxima). `parseAddress:length:prefix:` truncates the address to
//! `ceil(prefix/8)` bytes and masks the partial tail byte.
//!
//! `writeDNSData:type:` applies the subnet to every outbound query when
//! `supportsType:` holds, and `writeFallbackDNSData:type:` does the same
//! before re-writing an h3 query on the h2 channel. `supportsType:` wants
//! the v4 form for an A question, v6 for AAAA, either for anything else.
//! Inside `dataByApplyingToDNSMessage:type:` a `type` of 255 (the client's
//! raw payload) re-derives the real qtype from the question, a PTR looks
//! for an `ip6.arpa` question, and a missing family falls through to the
//! other one for non-A/AAAA types. An existing ECS option is kept unless
//! `ecs-override`; without an OPT RR a fresh one is appended (class 1232,
//! ARCOUNT bumped).

#[derive(Clone, Debug, Default)]
pub struct ClientSubnet {
    /// `(truncated wire bytes, source prefix)` for the IPv4 family.
    v4: Option<(Vec<u8>, u8)>,
    v6: Option<(Vec<u8>, u8)>,
    /// `ecs-override=true` — replace ECS options the client already sent.
    forced: bool,
}

/// `-[NSString intValue]` — leading whitespace, an optional sign, then a
/// digit run; a non-numeric start is 0 and the byte truncates.
fn int_value(s: &str) -> u8 {
    let s = s.trim_start();
    let (neg, digits) = match s.as_bytes().first() {
        Some(b'-') => (true, &s[1..]),
        Some(b'+') => (false, &s[1..]),
        _ => (false, s),
    };
    let end = digits
        .as_bytes()
        .iter()
        .position(|b| !b.is_ascii_digit())
        .unwrap_or(digits.len());
    let v: i32 = digits[..end].parse().unwrap_or(0);
    if neg {
        (-v) as u8
    } else {
        v as u8
    }
}

/// `parseAddress:length:prefix:` — keep `ceil(prefix/8)` bytes with the
/// partial tail byte masked to the prefix boundary.
fn truncate(addr: &[u8], prefix: u8) -> Vec<u8> {
    let n = ((prefix as usize) + 7) >> 3;
    let mut bytes = addr[..n.min(addr.len())].to_vec();
    if prefix & 7 != 0 {
        if let Some(last) = bytes.last_mut() {
            *last &= 0xff << (8 - (prefix & 7));
        }
    }
    bytes
}

impl ClientSubnet {
    /// `initWithString:` + `ecs-override` — parse the fragment value.
    pub fn parse(spec: &str, forced: bool) -> ClientSubnet {
        let mut subnet = ClientSubnet::default();
        subnet.forced = forced;
        for part in spec.split('|') {
            if part.is_empty() {
                continue;
            }
            let (addr, prefix) = match part.find('/') {
                Some(i) => (&part[..i], int_value(&part[i + 1..])),
                None => (part, 0),
            };
            if addr.contains(':') {
                if subnet.v6.is_none() {
                    if let Ok(v6) = addr.parse::<std::net::Ipv6Addr>() {
                        // `v15 > 56` and `v15 == 0` both clamp to /56.
                        let prefix = if prefix == 0 || prefix > 56 {
                            56
                        } else {
                            prefix
                        };
                        let bytes = truncate(&v6.octets(), prefix);
                        subnet.v6 = Some((bytes, prefix));
                    }
                }
            } else if subnet.v4.is_none() {
                // `setPrefix:` runs before the address parse — it lands even
                // when the text is not dotted-quad.
                let prefix = if (1..=32).contains(&prefix) {
                    prefix
                } else {
                    32
                };
                let octets = match addr.parse::<std::net::Ipv4Addr>() {
                    Ok(v4) => v4.octets(),
                    // The manual arm: `componentsSeparatedByString:"."`,
                    // `intValue` per component, missing components are 0.
                    Err(_) => {
                        let mut octets = [0u8; 4];
                        for (i, comp) in addr.split('.').take(4).enumerate() {
                            octets[i] = int_value(comp);
                        }
                        octets
                    }
                };
                subnet.v4 = Some((truncate(&octets, prefix), prefix));
            }
        }
        subnet
    }

    /// `isAvaiable` — either family present.
    pub fn available(&self) -> bool {
        self.v4.is_some() || self.v6.is_some()
    }

    /// `supportsType:` — A wants a v4 subnet, AAAA a v6 one, anything else
    /// either.
    fn supports_type(&self, qtype: u16) -> bool {
        match qtype {
            1 => self.v4.is_some(),
            28 => self.v6.is_some(),
            _ => self.available(),
        }
    }

    /// `dataByApplyingToDNSMessage:type:` with `type` the wire query's own
    /// qtype — the `255` payload arm and the typed arms converge once the
    /// question is read, so the declared type is derived here.
    pub fn apply_wire(&self, msg: &[u8]) -> Vec<u8> {
        let Some(qtype) = question(msg).map(|(_, qtype)| qtype) else {
            return msg.to_vec();
        };
        self.apply(msg, qtype)
    }

    /// `dataByApplyingToDNSMessage:type:` — the wire rewrite. The returned
    /// buffer is the original bytes whenever any gate or parse fails.
    pub fn apply(&self, msg: &[u8], qtype: u16) -> Vec<u8> {
        if msg.len() < 12 {
            return msg.to_vec();
        }
        let mut family_v6 = match qtype {
            28 => true,
            12 => match question(msg) {
                Some((name, _)) => is_ip6_arpa(&name),
                None => return msg.to_vec(),
            },
            _ => false,
        };
        if !self.supports_type(qtype) {
            return msg.to_vec();
        }
        // The family pick: v6 when the question asked for it, v4 otherwise;
        // a missing family falls back to the other for non-A/AAAA types.
        let (entry, family) = match if family_v6 { &self.v6 } else { &self.v4 } {
            Some(entry) => (entry, family_v6),
            None => {
                if qtype == 1 || qtype == 28 {
                    return msg.to_vec();
                }
                family_v6 = !family_v6;
                let entry = if family_v6 { &self.v6 } else { &self.v4 };
                match entry {
                    Some(entry) => (entry, family_v6),
                    None => return msg.to_vec(),
                }
            }
        };
        let (addr, prefix) = entry;
        // [code 8][len][family 1|2][source prefix][scope 0][addr bytes]
        let mut opt = Vec::with_capacity(4 + 4 + addr.len());
        opt.extend_from_slice(&8u16.to_be_bytes());
        opt.extend_from_slice(&(4 + addr.len() as u16).to_be_bytes());
        opt.extend_from_slice(&(if family { 2u16 } else { 1u16 }).to_be_bytes());
        opt.push(*prefix);
        opt.push(0);
        opt.extend_from_slice(addr);

        let ar = u16::from_be_bytes([msg[10], msg[11]]) as usize;
        let opt_rr = find_opt_rr(msg);
        match opt_rr {
            Err(()) => msg.to_vec(),
            Ok(None) => {
                // No OPT in the additional section — append one and bump
                // ARCOUNT (the `counts[3] == 0` and not-found arms share it).
                let rdlen = opt.len();
                let mut out = Vec::with_capacity(msg.len() + 11 + rdlen);
                out.extend_from_slice(msg);
                out.push(0);
                out.extend_from_slice(&41u16.to_be_bytes());
                out.extend_from_slice(&1232u16.to_be_bytes());
                out.extend_from_slice(&0u32.to_be_bytes());
                out.extend_from_slice(&(rdlen as u16).to_be_bytes());
                out.extend_from_slice(&opt);
                out[10] = ((ar + 1) >> 8) as u8;
                out[11] = ((ar + 1) & 0xff) as u8;
                out
            }
            Ok(Some((rdlen_off, rdata_off, rdlen))) => {
                let rdata = &msg[rdata_off..rdata_off + rdlen];
                // Walk the existing options: every entry is code+len+data and
                // must consume rdata exactly — a malformed tail leaves the
                // message untouched.
                let mut spans = Vec::new();
                let mut at = 0usize;
                while rdata.len() - at > 3 {
                    let code = u16::from_be_bytes([rdata[at], rdata[at + 1]]);
                    let len = u16::from_be_bytes([rdata[at + 2], rdata[at + 3]]) as usize + 4;
                    if len > rdata.len() - at {
                        return msg.to_vec();
                    }
                    if code == 8 {
                        spans.push((at, len));
                    }
                    at += len;
                }
                if at != rdata.len() {
                    return msg.to_vec();
                }
                if !spans.is_empty() && !self.forced {
                    return msg.to_vec();
                }
                let (replace_off, replace_len) = if spans.is_empty() {
                    // No ECS option — append at the rdata tail.
                    (rdata.len(), 0)
                } else if spans.len() == 1 {
                    spans[0]
                } else {
                    // Several ECS options: drop them all and append the new
                    // one (the binary rebuilds the rdata in place).
                    let mut rebuilt = Vec::with_capacity(rdata.len() + opt.len());
                    let mut at = 0usize;
                    while rdata.len() - at > 3 {
                        let len = u16::from_be_bytes([rdata[at + 2], rdata[at + 3]]) as usize + 4;
                        if u16::from_be_bytes([rdata[at], rdata[at + 1]]) != 8 {
                            rebuilt.extend_from_slice(&rdata[at..at + len]);
                        }
                        at += len;
                    }
                    rebuilt.extend_from_slice(&opt);
                    let mut out = msg.to_vec();
                    out.splice(rdata_off..rdata_off + rdata.len(), rebuilt.iter().copied());
                    let new_rdlen = rebuilt.len() as u16;
                    out[rdlen_off] = (new_rdlen >> 8) as u8;
                    out[rdlen_off + 1] = (new_rdlen & 0xff) as u8;
                    return out;
                };
                let mut out = msg.to_vec();
                out.splice(
                    rdata_off + replace_off..rdata_off + replace_off + replace_len,
                    opt.iter().copied(),
                );
                let new_rdlen = (rdata.len() - replace_len + opt.len()) as u16;
                out[rdlen_off] = (new_rdlen >> 8) as u8;
                out[rdlen_off + 1] = (new_rdlen & 0xff) as u8;
                out
            }
        }
    }
}

/// The `ends with ip6.arpa` check from the PTR arm: the name equals
/// `ip6.arpa` or carries it after a label boundary, case-insensitive.
fn is_ip6_arpa(name: &str) -> bool {
    let name = name.strip_suffix('.').unwrap_or(name);
    name.len() == 8 && name.eq_ignore_ascii_case("ip6.arpa")
        || name.len() > 8 && name[name.len() - 9..].eq_ignore_ascii_case(".ip6.arpa")
}

/// Question 0's decoded name and qtype; `None` on any wire malformation.
fn question(msg: &[u8]) -> Option<(String, u16)> {
    if msg.len() < 12 || u16::from_be_bytes([msg[4], msg[5]]) == 0 {
        return None;
    }
    let (name, end) = crate::dns::decode_name(msg, 12).ok()?;
    if end + 4 > msg.len() {
        return None;
    }
    let qtype = u16::from_be_bytes([msg[end], msg[end + 1]]);
    Some((name, qtype))
}

/// Skip a name at `pos` (labels or a terminal pointer); returns the offset
/// just past it.
fn skip_name(msg: &[u8], mut pos: usize) -> Option<usize> {
    loop {
        let len = *msg.get(pos)? as usize;
        if len & 0xc0 == 0xc0 {
            return Some(pos + 2);
        }
        if len == 0 {
            return Some(pos + 1);
        }
        if len & 0xc0 != 0 {
            return None;
        }
        pos += 1 + len;
        if pos > msg.len() {
            return None;
        }
    }
}

/// `(rdlen offset, rdata offset, rdlen)` of the first OPT RR in the
/// additional section, `Ok(None)` when none is present, `Err` when the
/// walk is malformed or a TSIG/SIG record arrives first.
fn find_opt_rr(msg: &[u8]) -> Result<Option<(usize, usize, usize)>, ()> {
    if msg.len() < 12 {
        return Err(());
    }
    let qd = u16::from_be_bytes([msg[4], msg[5]]) as usize;
    let an = u16::from_be_bytes([msg[6], msg[7]]) as usize;
    let ns = u16::from_be_bytes([msg[8], msg[9]]) as usize;
    let ar = u16::from_be_bytes([msg[10], msg[11]]) as usize;
    if ar == 0 {
        return Ok(None);
    }
    let mut pos = 12;
    for _ in 0..qd {
        pos = skip_name(msg, pos).ok_or(())? + 4;
    }
    for _ in 0..an + ns {
        pos = skip_name(msg, pos).ok_or(())?;
        if pos + 10 > msg.len() {
            return Err(());
        }
        let rdlen = u16::from_be_bytes([msg[pos + 8], msg[pos + 9]]) as usize;
        pos += 10 + rdlen;
        if pos > msg.len() {
            return Err(());
        }
    }
    for _ in 0..ar {
        let head = skip_name(msg, pos).ok_or(())?;
        if head + 10 > msg.len() {
            return Err(());
        }
        let rtype = u16::from_be_bytes([msg[head], msg[head + 1]]);
        let rdlen = u16::from_be_bytes([msg[head + 8], msg[head + 9]]) as usize;
        match rtype {
            // TSIG / SIG stop the walk — a signed message is left alone.
            250 | 24 => return Err(()),
            41 if head + 10 + rdlen <= msg.len() => {
                return Ok(Some((head + 8, head + 10, rdlen)));
            }
            41 => return Err(()),
            _ => pos = head + 10 + rdlen,
        }
        if pos > msg.len() {
            return Err(());
        }
    }
    Ok(None)
}

#[cfg(test)]
mod tests {
    use super::*;

    /// The wire tail after the original message: `[00][00 29][04 d0]
    /// [ttl 0][rdlen][option]`.
    fn opt_tail(msg: &[u8], orig: usize) -> &[u8] {
        &msg[orig..]
    }

    #[test]
    fn a_v4_subnet_truncates_and_masks_to_the_prefix() {
        let s = ClientSubnet::parse("1.2.3.4/25", false);
        let (bytes, prefix) = s.v4.as_ref().expect("v4");
        assert_eq!(*prefix, 25);
        assert_eq!(bytes, &[1, 2, 3, 0x80 & !0xff]);
    }

    #[test]
    fn missing_and_out_of_range_prefixes_clamp_the_binarys_way() {
        // `/32` v4 and `/56` v6 are the defaults, and anything past them
        // clamps back — not to the family maximum.
        let s = ClientSubnet::parse("1.2.3.4|2001:db8::/64", false);
        assert_eq!(s.v4.as_ref().unwrap().1, 32);
        assert_eq!(s.v6.as_ref().unwrap().1, 56);
        let s = ClientSubnet::parse("1.2.3.4/0|2001:db8::/129", false);
        assert_eq!(s.v4.as_ref().unwrap().1, 32);
        assert_eq!(s.v6.as_ref().unwrap().1, 56);
    }

    #[test]
    fn the_first_parseable_entry_per_family_wins() {
        let s = ClientSubnet::parse("junk|9.8.7.6|2001:db8::/56|::1/128", false);
        // "junk" is not dotted or coloned — the v4 manual arm intValues it
        // to all zeros, so it DOES win the v4 slot.
        let (bytes, prefix) = s.v4.as_ref().unwrap();
        assert_eq!((*prefix, &bytes[..]), (32, &[0, 0, 0, 0][..]));
        assert_eq!(s.v6.as_ref().unwrap().1, 56);
    }

    #[test]
    fn an_a_query_gains_an_appended_opt_rr() {
        let s = ClientSubnet::parse("9.8.7.0/24", false);
        let q = crate::dns::query_a(0x1234, "ecs.test").expect("query");
        let out = s.apply_wire(&q);
        // ARCOUNT is patched in place — the rest of the head is untouched.
        assert_eq!(&out[..10], &q[..10]);
        assert_eq!(&out[12..q.len()], &q[12..]);
        assert_eq!(u16::from_be_bytes([out[10], out[11]]), 1);
        let tail = opt_tail(&out, q.len());
        assert_eq!(
            tail,
            &[
                0x00, 0x00, 0x29, 0x04, 0xd0, 0, 0, 0, 0, 0x00, 0x0b, 0x00, 0x08, 0x00, 0x07, 0x00,
                0x01, 24, 0x00, 9, 8, 7
            ]
        );
    }

    #[test]
    fn an_aaaa_query_needs_a_v6_subnet() {
        let q = crate::dns::query_aaaa(0x1234, "ecs.test").expect("query");
        let v4 = ClientSubnet::parse("9.8.7.0/24", false);
        assert_eq!(v4.apply_wire(&q), q);
        let s = ClientSubnet::parse("1.2.3.4|2001:db8::/48", false);
        let out = s.apply_wire(&q);
        let tail = opt_tail(&out, q.len());
        // family 2, source 48 → 6 address bytes.
        assert_eq!(
            tail,
            &[
                0x00, 0x00, 0x29, 0x04, 0xd0, 0, 0, 0, 0, 0x00, 0x0e, 0x00, 0x08, 0x00, 0x0a, 0x00,
                0x02, 48, 0x00, 0x20, 0x01, 0x0d, 0xb8, 0x00, 0x00
            ]
        );
    }

    #[test]
    fn a_ptr_picks_the_family_from_the_name() {
        let s = ClientSubnet::parse("9.8.7.0/24|2001:db8::/48", false);
        let v6 = crate::dns::query(1, "1.0.0.0.ip6.arpa", 12).expect("q");
        let out = s.apply_wire(&v6);
        assert!(opt_tail(&out, v6.len())
            .windows(2)
            .any(|w| w == [0x00, 0x02]));
        let v4 = crate::dns::query(1, "1.0.0.127.in-addr.arpa", 12).expect("q");
        let out = s.apply_wire(&v4);
        assert!(opt_tail(&out, v4.len())
            .windows(2)
            .any(|w| w == [0x00, 0x01]));
    }

    /// A query already carrying an OPT RR (NSID option, code 3).
    fn with_opt(q: &[u8], rdata: &[u8]) -> Vec<u8> {
        let mut m = q.to_vec();
        m[10] = 0;
        m[11] = 1;
        m.extend_from_slice(&[0x00, 0x00, 0x29, 0x04, 0xd0]);
        m.extend_from_slice(&0u32.to_be_bytes());
        m.extend_from_slice(&(rdata.len() as u16).to_be_bytes());
        m.extend_from_slice(rdata);
        m
    }

    #[test]
    fn an_existing_opt_gains_the_option_at_the_rdata_tail() {
        let s = ClientSubnet::parse("9.8.7.0/24", false);
        let q = crate::dns::query_a(0x1234, "ecs.test").expect("query");
        let bare_len = q.len();
        let q = with_opt(&q, &[0x00, 0x03, 0x00, 0x04, 0xde, 0xad, 0xbe, 0xef]);
        let out = s.apply_wire(&q);
        // ARCOUNT stays 1; the NSID option is kept and the ECS lands after it.
        assert_eq!(&out[10..12], &[0, 1]);
        let rdata_off = bare_len + 11;
        assert_eq!(
            &out[rdata_off..],
            &[
                0x00, 0x03, 0x00, 0x04, 0xde, 0xad, 0xbe, 0xef, 0x00, 0x08, 0x00, 0x07, 0x00, 0x01,
                24, 0x00, 9, 8, 7
            ]
        );
    }

    #[test]
    fn an_existing_ecs_option_survives_unless_forced() {
        let ecs_opt = [0x00, 0x08, 0x00, 0x07, 0x00, 0x01, 24, 0x00, 5, 6, 7];
        let q = crate::dns::query_a(0x1234, "ecs.test").expect("query");
        let bare_len = q.len();
        let q = with_opt(&q, &ecs_opt);
        let soft = ClientSubnet::parse("9.8.7.0/24", false);
        assert_eq!(soft.apply_wire(&q), q);
        let hard = ClientSubnet::parse("9.8.7.0/24", true);
        let out = hard.apply_wire(&q);
        let rdata_off = bare_len + 11;
        assert_eq!(
            &out[rdata_off..],
            &[0x00, 0x08, 0x00, 0x07, 0x00, 0x01, 24, 0x00, 9, 8, 7]
        );
    }

    #[test]
    fn a_malformed_option_tail_leaves_the_message_untouched() {
        let s = ClientSubnet::parse("9.8.7.0/24", true);
        let q = crate::dns::query_a(0x1234, "ecs.test").expect("query");
        // An option header claiming a body past the rdlen boundary.
        let q = with_opt(&q, &[0x00, 0x03, 0x00, 0x40, 0xde]);
        assert_eq!(s.apply_wire(&q), q);
    }
}
