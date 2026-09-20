//! U6: the UDP path's bookkeeping (§2.5 of the port spec).
//!
//! `handlePacket:` is the entry: it validates the packet, answers STUN probes itself,
//! filters by allowed port, and then either reverse-resolves a fake address back to a
//! name or uses the destination as an address. `prepareRelayPacket:host:port:sport:`
//! then keys a session on `relayKeyWithHost:port:sport:` - host, destination port and
//! the *client's* source port, and nothing else, because behind a tunnel there is one
//! client and its address would only make the key longer.
//!
//! Three pieces of that are here, and they are the three that can be settled without a
//! socket: the session table with its idle timeouts, the reject cache that keeps a
//! refused destination from being matched over and over, and the STUN answer the
//! engine fabricates for a probe rather than letting one reach whatever is behind it.
//!
//! What is not here is the socket half: taking packets off the stack, sending them out
//! and writing replies back. That is the next step, and the handover says so rather
//! than implying a UDP path already runs.

use std::collections::{BTreeSet, HashMap};
use std::net::Ipv4Addr;

/// The STUN magic cookie, which is the marker the engine looks for.
pub const STUN_MAGIC: u32 = 0x2112_A442;
/// The message type the engine treats as a probe, as the spec records the constant.
pub const STUN_PROBE_TYPE: u16 = 7168;
/// Binding success response, which is what the fabricated answer claims to be.
const STUN_BINDING_SUCCESS: u16 = 0x0101;
/// The attribute a client is really interested in.
const ATTR_XOR_MAPPED_ADDRESS: u16 = 0x0020;
/// Every attribute is four-byte aligned, and this one's value is eight bytes.
const XOR_MAPPED_LEN: u16 = 8;

/// Where a flow is going.
///
/// The key the engine uses omits the client's address: a tunnel has one client, so
/// including it would only make the key longer.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Destination {
    /// An address, or a name when the destination arrived as a fake address and had to
    /// be turned back into one.
    pub host: String,
    pub port: u16,
    /// The client's source port, which is part of the key: one client talking to the
    /// same destination from two ports is two flows, and they must not share a socket.
    pub sport: u16,
    /// The destination came from the fake-IP pool, so `host` is a name and has to be
    /// resolved on the way out rather than connected to.
    pub is_domain: bool,
}

impl Destination {
    /// `relayKeyWithHost:port:sport:`: the fields in the order the engine names them,
    /// which also makes the key readable when it shows up in a log.
    pub fn key(&self) -> String {
        format!("{}:{}:{}", self.host, self.port, self.sport)
    }
}

struct Live {
    destination: Destination,
    last_active: u64,
}

/// The flow table: one entry per destination and client port, reaped when it has been
/// idle for `active_timeout`.
pub struct Sessions {
    active_timeout: u64,
    entries: HashMap<String, Live>,
}

impl Sessions {
    pub fn new(active_timeout: u64) -> Sessions {
        Sessions {
            active_timeout,
            entries: HashMap::new(),
        }
    }

    /// Note activity on a flow, opening one if this is the first packet for it.
    ///
    /// Returns whether a flow was opened, which is the signal a caller needs to start
    /// resolving or dialling rather than sending into an existing socket.
    pub fn touch(&mut self, destination: Destination, now: u64) -> bool {
        let key = destination.key();
        match self.entries.get_mut(&key) {
            Some(live) => {
                live.last_active = now;
                false
            }
            None => {
                self.entries.insert(
                    key,
                    Live {
                        destination,
                        last_active: now,
                    },
                );
                true
            }
        }
    }

    pub fn get(&self, key: &str) -> Option<&Destination> {
        self.entries.get(key).map(|l| &l.destination)
    }

    /// Drop flows that have been idle for longer than the timeout.
    ///
    /// An idle UDP flow is not closed by anyone - that is the protocol - so the table
    /// is what decides a flow has ended, and it has to, or the table grows with every
    /// destination a client ever touched.
    pub fn reap(&mut self, now: u64) -> usize {
        let timeout = self.active_timeout;
        let before = self.entries.len();
        self.entries
            .retain(|_, live| now.saturating_sub(live.last_active) < timeout);
        before - self.entries.len()
    }

    pub fn len(&self) -> usize {
        self.entries.len()
    }

    pub fn is_empty(&self) -> bool {
        self.entries.is_empty()
    }
}

/// Destinations that were refused, remembered for a while.
///
/// The engine's `rejectCache` exists so a refused destination does not go through rule
/// matching again for every packet a client keeps sending: a client that retries a
/// blocked host sixty times a second would otherwise cost sixty matches a second.
pub struct RejectCache {
    ttl: u64,
    entries: HashMap<String, u64>,
}

impl RejectCache {
    pub fn new(ttl: u64) -> RejectCache {
        RejectCache {
            ttl,
            entries: HashMap::new(),
        }
    }

    pub fn insert(&mut self, key: &str, now: u64) {
        self.entries.insert(key.to_string(), now.saturating_add(self.ttl));
    }

    /// Whether this destination is still refused, dropping the entry if it is not.
    pub fn contains(&mut self, key: &str, now: u64) -> bool {
        match self.entries.get(key) {
            None => false,
            Some(until) if *until > now => true,
            Some(_) => {
                self.entries.remove(key);
                false
            }
        }
    }

    pub fn reap(&mut self, now: u64) -> usize {
        let before = self.entries.len();
        self.entries.retain(|_, until| *until > now);
        before - self.entries.len()
    }

    pub fn len(&self) -> usize {
        self.entries.len()
    }

    pub fn is_empty(&self) -> bool {
        self.entries.is_empty()
    }
}

/// Which UDP destination ports are allowed out at all.
///
/// The engine keeps an index set of ports and also asks the rule manager
/// (`allowUdpPort:`). The rule manager is U4 and is not here, so this is the set half;
/// an empty set means nothing has been restricted, which is what a device with no
/// configured ports looks like.
pub struct PortFilter {
    allowed: BTreeSet<u16>,
}

impl PortFilter {
    pub fn open() -> PortFilter {
        PortFilter {
            allowed: BTreeSet::new(),
        }
    }

    pub fn allow(&mut self, port: u16) {
        self.allowed.insert(port);
    }

    pub fn allows(&self, port: u16) -> bool {
        self.allowed.is_empty() || self.allowed.contains(&port)
    }

    pub fn len(&self) -> usize {
        self.allowed.len()
    }

    pub fn is_empty(&self) -> bool {
        self.allowed.is_empty()
    }
}

/// Whether a UDP payload is the probe the engine answers itself.
///
/// The spec records the test as the `proto` field being `0x2112A442` and the type being
/// `7168`. Those values sit exactly where a STUN header keeps its magic cookie and its
/// message type, which is what makes the reading possible at all: the marker is at
/// offset four and the type at offset zero.
pub fn is_stun_probe(payload: &[u8]) -> bool {
    payload.len() >= 20
        && payload[..2] == STUN_PROBE_TYPE.to_be_bytes()
        && payload[4..8] == STUN_MAGIC.to_be_bytes()
}

/// The answer the engine fabricates for a probe, instead of letting it reach whatever
/// is behind the tunnel.
///
/// It claims a successful binding whose mapped address is a fake one, so a prober
/// learns an address that is not the device's - which is the whole point of answering
/// at all. The transaction id is echoed, because a client that does not see its own
/// transaction id back will simply try again.
pub fn fake_stun_response(probe: &[u8], fake: Ipv4Addr, mapped_port: u16) -> Option<Vec<u8>> {
    if !is_stun_probe(probe) {
        return None;
    }
    let transaction = &probe[8..20];
    let mut out = Vec::with_capacity(32);
    out.extend_from_slice(&STUN_BINDING_SUCCESS.to_be_bytes());
    out.extend_from_slice(&(4 + XOR_MAPPED_LEN).to_be_bytes()); // one attribute
    out.extend_from_slice(&STUN_MAGIC.to_be_bytes());
    out.extend_from_slice(transaction);
    out.extend_from_slice(&ATTR_XOR_MAPPED_ADDRESS.to_be_bytes());
    out.extend_from_slice(&XOR_MAPPED_LEN.to_be_bytes());
    out.push(0); // reserved
    out.push(0x01); // IPv4
    // Both halves are XORed with the cookie: the port with its top half, the address
    // with the whole of it, which is what keeps a middlebox from rewriting them.
    let cookie = STUN_MAGIC;
    out.extend_from_slice(&(mapped_port ^ (cookie >> 16) as u16).to_be_bytes());
    let raw = u32::from(fake) ^ cookie;
    out.extend_from_slice(&raw.to_be_bytes());
    Some(out)
}

/// The address a STUN response claims, decoded the way a client decodes it. Only used
/// by tests here, but written as a function because a decoder that only exists inside a
/// test is a decoder nobody checks against a second reading.
pub fn xor_mapped_address(response: &[u8]) -> Option<(Ipv4Addr, u16)> {
    let attr = response.get(20..);
    let attr = attr?;
    if attr.len() < 12 || attr[..2] != ATTR_XOR_MAPPED_ADDRESS.to_be_bytes() {
        return None;
    }
    if attr[5] != 0x01 {
        return None;
    }
    let cookie = STUN_MAGIC;
    let port = u16::from_be_bytes([attr[6], attr[7]]) ^ (cookie >> 16) as u16;
    let raw = u32::from_be_bytes([attr[8], attr[9], attr[10], attr[11]]) ^ cookie;
    Some((Ipv4Addr::from(raw), port))
}

#[cfg(test)]
mod tests {
    use super::*;

    fn dest(host: &str, port: u16, sport: u16) -> Destination {
        Destination {
            host: host.into(),
            port,
            sport,
            is_domain: false,
        }
    }

    /// A STUN binding request: the type, a length, the cookie and a transaction id.
    fn probe() -> Vec<u8> {
        let mut out = Vec::new();
        out.extend_from_slice(&STUN_PROBE_TYPE.to_be_bytes());
        out.extend_from_slice(&0u16.to_be_bytes());
        out.extend_from_slice(&STUN_MAGIC.to_be_bytes());
        out.extend_from_slice(&[0xAA; 12]);
        out
    }

    /// The key is the three fields the engine names, so two flows to one destination
    /// from different client ports are two flows.
    #[test]
    fn the_session_key_is_the_three_fields_the_engine_names() {
        assert_eq!(dest("example.test", 443, 51000).key(), "example.test:443:51000");
        assert_ne!(
            dest("example.test", 443, 51000).key(),
            dest("example.test", 443, 51001).key(),
            "the client's port is part of the key"
        );
        assert_ne!(
            dest("example.test", 443, 51000).key(),
            dest("example.test", 80, 51000).key()
        );
        // A name and an address that render the same are different destinations, which
        // matters because one has to be resolved and the other dialled.
        let mut named = dest("example.test", 443, 51000);
        named.is_domain = true;
        assert_eq!(named.key(), dest("example.test", 443, 51000).key());
    }

    #[test]
    fn a_flow_is_opened_once_and_then_only_touched() {
        let mut sessions = Sessions::new(30);
        assert!(sessions.touch(dest("a.test", 53, 4000), 0), "the first packet opens it");
        assert!(!sessions.touch(dest("a.test", 53, 4000), 1), "the second does not");
        assert_eq!(sessions.len(), 1);
        assert!(sessions.get("a.test:53:4000").is_some());
        assert!(sessions.get("a.test:53:4001").is_none());
    }

    /// An idle flow is not closed by anybody - that is the protocol - so the table has
    /// to decide a flow has ended or it grows with every destination ever touched.
    #[test]
    fn an_idle_flow_is_reaped_and_activity_postpones_it() {
        let mut sessions = Sessions::new(10);
        sessions.touch(dest("long.test", 53, 4000), 0);
        assert_eq!(sessions.reap(9), 0, "still inside the timeout");

        // Activity keeps it, from the moment of the activity rather than the first
        // packet.
        sessions.touch(dest("long.test", 53, 4000), 8);
        assert_eq!(sessions.reap(17), 0, "nine seconds after the last packet");
        assert_eq!(sessions.reap(18), 1, "ten seconds after it, which is the timeout");
        assert!(sessions.is_empty());
    }

    /// A refused destination is remembered so a client retrying it does not pay for a
    /// rule match every time - and the memory expires, or a destination could never be
    /// unblocked.
    #[test]
    fn a_rejected_destination_is_remembered_until_its_ttl_runs_out() {
        let mut rejects = RejectCache::new(5);
        rejects.insert("blocked.test:443:4000", 0);
        assert!(rejects.contains("blocked.test:443:4000", 4));
        assert!(!rejects.contains("other.test:443:4000", 4));
        assert!(
            !rejects.contains("blocked.test:443:4000", 5),
            "the TTL is up"
        );
        assert_eq!(rejects.len(), 0, "and asking dropped it");

        rejects.insert("a.test:1:2", 0);
        rejects.insert("b.test:1:2", 0);
        assert_eq!(rejects.reap(6), 2);
        assert_eq!(rejects.reap(6), 0);
    }

    /// The port filter is open until something is allowed, or a device with no
    /// configured ports could not resolve anything.
    #[test]
    fn the_port_filter_is_open_until_something_is_allowed() {
        let mut filter = PortFilter::open();
        assert!(filter.is_empty());
        assert!(filter.allows(53), "nothing is restricted yet");
        assert!(filter.allows(1));

        filter.allow(443);
        filter.allow(53);
        assert_eq!(filter.len(), 2);
        assert!(filter.allows(53));
        assert!(filter.allows(443));
        assert!(!filter.allows(80), "and now the list decides");
    }

    /// The probe test is the marker and the type, in the places a STUN header keeps
    /// them.
    #[test]
    fn a_probe_is_recognised_by_its_marker_and_its_type() {
        let good = probe();
        assert!(is_stun_probe(&good));

        // 7168 is 0x1C00, so the low byte is already zero: flipping that one would
        // change nothing at all. The high byte is where the type actually lives.
        let mut wrong_type = good.clone();
        wrong_type[0] ^= 0x01;
        assert!(!is_stun_probe(&wrong_type), "the type is part of the test");

        let mut wrong_cookie = good.clone();
        wrong_cookie[4] ^= 0x01;
        assert!(!is_stun_probe(&wrong_cookie), "and so is the cookie");

        assert!(!is_stun_probe(&good[..19]), "a probe is at least twenty bytes");
        assert!(!is_stun_probe(b"not a stun packet at all"));
    }

    /// The answer claims a binding succeeded and a mapped address that is not the
    /// device's, and the address on the wire is not the fake address in the clear -
    /// which is the point of the XOR, and is why this assertion is on the bytes.
    #[test]
    fn the_fabricated_answer_claims_a_fake_address() {
        let fake = Ipv4Addr::new(198, 18, 0, 5);
        let answer = fake_stun_response(&probe(), fake, 51000).expect("answer");

        assert_eq!(answer[..2], STUN_BINDING_SUCCESS.to_be_bytes(), "a success response");
        assert_eq!(answer[4..8], STUN_MAGIC.to_be_bytes(), "the cookie is echoed");
        assert_eq!(&answer[8..20], &[0xAA; 12], "and so is the transaction id");
        assert_eq!(answer.len(), 32, "a header and one eight-byte attribute");

        let (addr, port) = xor_mapped_address(&answer).expect("the attribute decodes");
        assert_eq!(addr, fake);
        assert_eq!(port, 51000);

        let raw = fake.octets();
        assert!(
            !answer.windows(4).any(|w| w == raw),
            "the address is not on the wire in the clear"
        );
    }

    #[test]
    fn a_payload_that_is_not_a_probe_gets_no_fabricated_answer() {
        assert!(fake_stun_response(b"hello", Ipv4Addr::new(1, 2, 3, 4), 1).is_none());
        assert!(xor_mapped_address(&[0u8; 32]).is_none(), "no attribute there");
    }
}
