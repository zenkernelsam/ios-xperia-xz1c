//! `DLWTunnelControlDispatcher` — the request/response channel the app opens at
//! the fake-IP gateway address on UDP port 80.
//!
//! The wire format is not bare JSON. `dlw_encryptedNetworkData` frames every
//! message as `"DLWENC1" || iv(16) || AES-256-CBC/PKCS7(json)` under a 32-byte
//! key the original keeps in the app-group defaults
//! (`…NetworkDataEncryptionKey.v1`, generated once and persisted). Here the key
//! is provisioned through `control_key` in the config, or generated per start
//! and logged once — the equivalent of a first run with nothing stored.
//!
//! `dlw_decryptedNetworkData` passes unframed data through untouched, so a
//! plaintext JSON request is still a request; the answer is always framed.
//!
//! The envelope (`DLWTunnelControlMessage`) is
//! `{"version":1,"id":…,"action":…,"payload":{…}}` — version must be the number
//! one, `id` and `action` nonempty strings, `payload` a dictionary when present.
//! A message that fails any of that is consumed without a response, which is
//! also what `handlePacket:` does with an unparseable datagram.
//!
//! Answers (`writeResponsePayload:error:request:`):
//!
//! ```json
//! {"version":1,"id":…,"action":…,"ok":true,"payload":{…}}
//! {"version":1,"id":…,"action":…,"ok":false,"error":"…"}
//! ```
//!
//! The success `payload` key is always present — the dispatcher coalesces a nil
//! payload to the empty dictionary. The error form carries no payload key.
//!
//! `handlePacket:` dispatches exactly four actions and refuses the rest with
//! `"unsupported action"`: `stats.read`, `group.read`, `tsnet.read`,
//! `dns.lookup`. The reply travels back as the reverse of the request's
//! datagram — the `packetWithHeader:` swap, which `udp_packet::reply` already
//! builds — written to the packet flow with protocol 2.

use std::sync::{Arc, Mutex};
use std::time::{Instant, SystemTime, UNIX_EPOCH};

use cbc::cipher::block_padding::Pkcs7;
use cbc::cipher::{BlockModeDecrypt, BlockModeEncrypt, KeyIvInit};
use serde_json::{json, Map, Value};

use crate::dns_tunnel::SharedResolver;

/// `dlw_isEncryptedNetworkData`'s seven-byte magic.
const MAGIC: &[u8; 7] = b"DLWENC1";
/// The prefix ahead of the ciphertext: magic(7) + IV(16). The decrypt path
/// refuses anything under 24 bytes outright.
const PREFIX: usize = 7 + 16;
/// `kCCKeySizeAES256`.
pub const KEY_LEN: usize = 32;

type Enc = cbc::Encryptor<aes::Aes256>;
type Dec = cbc::Decryptor<aes::Aes256>;

/// Parse a `control_key` config value: 64 hex characters, one 32-byte key.
pub fn parse_key(text: &str) -> Result<[u8; KEY_LEN], String> {
    let text = text.trim();
    if text.len() != KEY_LEN * 2 {
        return Err(format!(
            "control_key needs {} hex characters, got {}",
            KEY_LEN * 2,
            text.len()
        ));
    }
    let mut key = [0u8; KEY_LEN];
    for (i, b) in key.iter_mut().enumerate() {
        *b = u8::from_str_radix(&text[i * 2..i * 2 + 2], 16)
            .map_err(|_| format!("control_key is not hex at byte {i}"))?;
    }
    Ok(key)
}

/// `dlw_encryptedNetworkData`: magic ‖ fresh IV ‖ AES-256-CBC/PKCS7.
fn seal(key: &[u8; KEY_LEN], plaintext: &[u8]) -> Vec<u8> {
    let mut iv = [0u8; 16];
    getrandom::fill(&mut iv).expect("system randomness");
    let ct = Enc::new(key.into(), &iv.into()).encrypt_padded_vec::<Pkcs7>(plaintext);
    let mut out = Vec::with_capacity(PREFIX + ct.len());
    out.extend_from_slice(MAGIC);
    out.extend_from_slice(&iv);
    out.extend_from_slice(&ct);
    out
}

/// `dlw_decryptedNetworkData`: framed input decrypts, unframed input passes
/// through as its own plaintext. A framed input that fails to open is nil —
/// which upstream turns into a silently consumed datagram.
fn open(key: &[u8; KEY_LEN], wire: &[u8]) -> Option<Vec<u8>> {
    if wire.len() >= PREFIX + 1 && &wire[..MAGIC.len()] == MAGIC {
        let mut iv = [0u8; 16];
        iv.copy_from_slice(&wire[MAGIC.len()..PREFIX]);
        Dec::new(key.into(), &iv.into())
            .decrypt_padded_vec::<Pkcs7>(&wire[PREFIX..])
            .ok()
    } else {
        Some(wire.to_vec())
    }
}

/// A request that survived `messageWithData:`'s validation.
struct Request {
    id: String,
    action: String,
    payload: Option<Map<String, Value>>,
}

/// `messageWithData:` — the envelope checks: a dictionary, numeric `version`
/// equal to one, nonempty string `id` and `action`. `payload` is read by the
/// handlers through the dictionary accessor, so a non-dictionary value behaves
/// as no payload at all.
fn parse_request(plain: &[u8]) -> Option<Request> {
    let v: Value = serde_json::from_slice(plain).ok()?;
    let o = v.as_object()?;
    // NSNumber compares by value: 1 and 1.0 both pass `unsignedIntValue == 1`.
    let version_ok = match o.get("version") {
        Some(Value::Number(n)) => n.as_f64() == Some(1.0),
        _ => false,
    };
    if !version_ok {
        return None;
    }
    let id = o.get("id")?.as_str()?;
    if id.is_empty() {
        return None;
    }
    let action = o.get("action")?.as_str()?;
    if action.is_empty() {
        return None;
    }
    let payload = o.get("payload").and_then(|p| p.as_object()).cloned();
    Some(Request {
        id: id.to_string(),
        action: action.to_string(),
        payload,
    })
}

/// `-[NSObject boolValue]` across the JSON types NSJSONSerialization produces:
/// booleans and numbers for `NSNumber`, the string scan for `NSString`.
fn ns_bool(v: Option<&Value>) -> bool {
    match v {
        Some(Value::Bool(b)) => *b,
        Some(Value::Number(n)) => n.as_f64().is_some_and(|f| f != 0.0),
        Some(Value::String(s)) => {
            let s = s.trim_start();
            let c = s.chars().next().unwrap_or('\0');
            if matches!(c, 'y' | 'Y' | 't' | 'T') {
                return true;
            }
            s.parse::<f64>().is_ok_and(|f| f != 0.0)
        }
        _ => false,
    }
}

/// `responseDataWithAction:messageId:payload:` —
/// `{version:1,id,action,ok:true,payload}`, the payload key always present.
fn ok_envelope(req: &Request, payload: Value) -> Vec<u8> {
    json!({
        "version": 1,
        "id": req.id,
        "action": req.action,
        "ok": true,
        "payload": payload,
    })
    .to_string()
    .into_bytes()
}

/// `errorDataWithAction:messageId:error:` —
/// `{version:1,id,action,ok:false,error}`, and never a payload key.
fn err_envelope(req: &Request, error: &str) -> Vec<u8> {
    json!({
        "version": 1,
        "id": req.id,
        "action": req.action,
        "ok": false,
        "error": error,
    })
    .to_string()
    .into_bytes()
}

/// The `DLWNetworkStats` snapshot behind `stats.read`.
///
/// `dictionary:` emits the fifteen counters verbatim plus `startTime`, the two
/// summed rates `inPerBytes`/`outPerBytes`, and — on the readJSON path —
/// `successes`/`failures`. The `*PerBytes` fields are rates: bytes moved inside
/// the current one-second window, which is the granularity the original's
/// monitor updates them at. `wifi`/`cellular` stay zero — this port has no such
/// interfaces — and `successes`/`failures` count flow outcomes the TCP side
/// will report when it grows accounting of its own.
#[derive(Default)]
pub struct Stats {
    pub reject_reqs: u64,
    pub direct_reqs: u64,
    pub direct_in_bytes: u64,
    pub direct_out_bytes: u64,
    pub proxy_reqs: u64,
    pub proxy_in_bytes: u64,
    pub proxy_out_bytes: u64,
    pub wifi_in_bytes: u64,
    pub wifi_out_bytes: u64,
    pub cellular_in_bytes: u64,
    pub cellular_out_bytes: u64,
    pub successes: u64,
    pub failures: u64,
    started_wall: Option<SystemTime>,
    started: Option<Instant>,
    direct_in_rate: Rate,
    direct_out_rate: Rate,
    proxy_in_rate: Rate,
    proxy_out_rate: Rate,
}

/// Bytes inside the current one-second window.
#[derive(Default)]
struct Rate {
    window_ms: u64,
    bytes: u64,
}

impl Rate {
    fn add(&mut self, now_ms: u64, n: u64) {
        if now_ms.saturating_sub(self.window_ms) >= 1000 {
            self.window_ms = now_ms;
            self.bytes = 0;
        }
        self.bytes += n;
    }

    fn value(&self, now_ms: u64) -> u64 {
        if now_ms.saturating_sub(self.window_ms) >= 1000 {
            0
        } else {
            self.bytes
        }
    }
}

impl Stats {
    pub fn new() -> Stats {
        Stats {
            started_wall: Some(SystemTime::now()),
            started: Some(Instant::now()),
            ..Default::default()
        }
    }

    fn now_ms(&self) -> u64 {
        self.started
            .map(|t| t.elapsed().as_millis() as u64)
            .unwrap_or(0)
    }

    /// A refused client request — rule reject, demux reject, whitelist refuse.
    pub fn note_reject(&mut self) {
        self.reject_reqs += 1;
    }

    /// A datagram left through the direct relay. `new_flow` counts the request
    /// once per flow key, the way `directReqs` counts requests and not bytes.
    pub fn note_direct_out(&mut self, n: u64, new_flow: bool) {
        let now = self.now_ms();
        if new_flow {
            self.direct_reqs += 1;
        }
        self.direct_out_bytes += n;
        self.direct_out_rate.add(now, n);
    }

    /// A datagram came back through the direct relay.
    pub fn note_direct_in(&mut self, n: u64) {
        let now = self.now_ms();
        self.direct_in_bytes += n;
        self.direct_in_rate.add(now, n);
    }

    /// A datagram left on a backend's channel.
    pub fn note_proxy_out(&mut self, n: u64, new_flow: bool) {
        let now = self.now_ms();
        if new_flow {
            self.proxy_reqs += 1;
        }
        self.proxy_out_bytes += n;
        self.proxy_out_rate.add(now, n);
    }

    /// A datagram came back on a backend's channel.
    pub fn note_proxy_in(&mut self, n: u64) {
        let now = self.now_ms();
        self.proxy_in_bytes += n;
        self.proxy_in_rate.add(now, n);
    }

    /// `dictionary:` — the property block plus `startTime`, the summed rates,
    /// and the flow outcome counters `readJSONWithBlock:` adds.
    pub fn snapshot(&self) -> Value {
        let now = self.now_ms();
        let start_time = self
            .started_wall
            .and_then(|t| t.duration_since(UNIX_EPOCH).ok())
            .map(|d| d.as_secs_f64())
            .unwrap_or(0.0);
        let direct_in = self.direct_in_rate.value(now);
        let direct_out = self.direct_out_rate.value(now);
        let proxy_in = self.proxy_in_rate.value(now);
        let proxy_out = self.proxy_out_rate.value(now);
        json!({
            "rejectReqs": self.reject_reqs,
            "directReqs": self.direct_reqs,
            "directInBytes": self.direct_in_bytes,
            "directOutBytes": self.direct_out_bytes,
            "directInPerBytes": direct_in,
            "directOutPerBytes": direct_out,
            "proxyReqs": self.proxy_reqs,
            "proxyInBytes": self.proxy_in_bytes,
            "proxyOutBytes": self.proxy_out_bytes,
            "proxyInPerBytes": proxy_in,
            "proxyOutPerBytes": proxy_out,
            "wifiInBytes": self.wifi_in_bytes,
            "wifiOutBytes": self.wifi_out_bytes,
            "cellularInBytes": self.cellular_in_bytes,
            "cellularOutBytes": self.cellular_out_bytes,
            "startTime": start_time,
            "inPerBytes": direct_in + proxy_in,
            "outPerBytes": direct_out + proxy_out,
            "successes": self.successes,
            "failures": self.failures,
        })
    }
}

/// The dispatcher: the key and the shared counters.
pub struct Dispatcher {
    key: [u8; KEY_LEN],
    stats: Arc<Mutex<Stats>>,
}

impl Dispatcher {
    pub fn new(key: [u8; KEY_LEN], stats: Arc<Mutex<Stats>>) -> Dispatcher {
        Dispatcher { key, stats }
    }

    /// `handlePacket:` — consume the datagram's UDP payload and answer with the
    /// framed response bytes, or nothing when the message never parsed. The
    /// caller wraps the bytes in the reverse-direction packet.
    ///
    /// `resolver` is the entry's own upstream resolver — `dns.lookup` is the
    /// `lookup:options:queue:block:` call, run synchronously here because the
    /// packet loop has no queue to defer to.
    pub fn handle(
        &mut self,
        resolver: Option<&SharedResolver>,
        now: u64,
        payload: &[u8],
    ) -> Option<Vec<u8>> {
        let plain = open(&self.key, payload)?;
        let req = parse_request(&plain)?;
        let body = match req.action.as_str() {
            "stats.read" => ok_envelope(&req, self.stats.lock().expect("stats").snapshot()),
            "group.read" => ok_envelope(&req, self.group_read()),
            "tsnet.read" => ok_envelope(&req, Self::tsnet_read()),
            "dns.lookup" => match self.dns_lookup(&req, resolver, now) {
                Ok(payload) => ok_envelope(&req, payload),
                Err(error) => err_envelope(&req, error),
            },
            _ => err_envelope(&req, "unsupported action"),
        };
        Some(seal(&self.key, &body))
    }

    /// `handleGroupRequest:` — `allPolicyGroupResults`, each group name
    /// uppercased to its selected policy string. This port has no policy-group
    /// model, which is the original's unconfigured answer: the empty dict.
    fn group_read(&self) -> Value {
        json!({})
    }

    /// `handleTailscaleRequest:` — the status snapshot a provider with no
    /// Tailscale configured emits. `devices` is always present.
    fn tsnet_read() -> Value {
        json!({
            "enabled": false,
            "running": false,
            "configured": false,
            "routeReady": false,
            "exitNode": "",
            "devices": [],
        })
    }

    /// `handleDNSLookupRequest:` — `host` must be a nonempty string
    /// (`"missing host"`), `preferIPv6` picks the family the way options 6/4
    /// did, and the result is `DLWDNSResult`'s `ips` order: ip4 then ip6, each
    /// when present. `state` is the query completion's status — zero on the
    /// path that answered.
    fn dns_lookup(
        &self,
        req: &Request,
        resolver: Option<&SharedResolver>,
        now: u64,
    ) -> Result<Value, &'static str> {
        let payload = req.payload.as_ref();
        let host = payload
            .and_then(|p| p.get("host"))
            .and_then(|v| v.as_str())
            .filter(|s| !s.is_empty())
            .ok_or("missing host")?;
        let prefer = ns_bool(payload.and_then(|p| p.get("preferIPv6")));
        let resolver = resolver.ok_or("dns lookup failed")?;
        let result = resolver
            .resolve(
                host,
                &crate::dns_tunnel::ResolveOptions {
                    prefer_ipv6: prefer,
                    ..resolver.default_options()
                },
                now,
            )
            .map_err(|_| "dns lookup failed")?;
        let ips: Vec<String> = [
            result.ip4.map(|a| a.to_string()),
            result.ip6.map(|a| a.to_string()),
        ]
        .into_iter()
        .flatten()
        .collect();
        if ips.is_empty() {
            return Err("dns lookup failed");
        }
        Ok(json!({
            "host": host,
            "ips": ips,
            "preferIPv6": prefer,
            "state": 0,
        }))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use serde_json::json;

    const KEY: [u8; 32] = [0xAB; 32];

    fn dispatcher() -> Dispatcher {
        Dispatcher::new(KEY, Arc::new(Mutex::new(Stats::new())))
    }

    /// What the app's `sendAction:` puts on the wire for a request.
    fn request_wire(action: &str, payload: Value) -> Vec<u8> {
        let plain = json!({
            "version": 1,
            "id": "TEST-ID-1",
            "action": action,
            "payload": payload,
        })
        .to_string();
        seal(&KEY, plain.as_bytes())
    }

    /// Open a response the way the app side would.
    fn response_json(wire: &[u8]) -> Value {
        let plain = open(&KEY, wire).expect("response opens");
        serde_json::from_slice(&plain).expect("response is json")
    }

    #[test]
    fn key_parsing_accepts_only_64_hex() {
        let good = "aa".repeat(32);
        assert_eq!(parse_key(&good).unwrap(), [0xAA; 32]);
        assert!(parse_key("abcd").is_err());
        assert!(parse_key(&"zz".repeat(32)).is_err());
        assert!(parse_key(&"aa".repeat(33)).is_err());
    }

    #[test]
    fn sealed_roundtrip_and_the_plaintext_passthrough() {
        let wire = seal(&KEY, b"hello");
        assert_eq!(&wire[..7], MAGIC);
        assert_eq!(open(&KEY, &wire).unwrap(), b"hello");
        // Unframed input is its own plaintext — dlw_decryptedNetworkData's
        // early return on the magic check.
        assert_eq!(open(&KEY, b"{\"version\":1}").unwrap(), b"{\"version\":1}");
    }

    #[test]
    fn a_framed_message_under_the_wrong_key_is_nil() {
        let other = [0x11; 32];
        // CBC carries no MAC: decrypting under the wrong key is only nil when
        // the padding check fails, which a lucky last byte can pass. Whatever
        // survives is garbage the dispatcher then consumes silently — so the
        // observable contract is that handle() never answers such a packet.
        for pt in [
            b"hello".as_slice(),
            b"x".as_slice(),
            b"n".repeat(64).as_slice().as_ref(),
        ] {
            let wire = seal(&other, pt);
            let mut d = dispatcher();
            assert!(d.handle(None, 0, &wire).is_none());
        }
        // Truncated ciphertext is also nil, not a passthrough.
        let wire = seal(&KEY, b"hello");
        assert!(open(&KEY, &wire[..PREFIX + 3]).is_none());
    }

    #[test]
    fn an_unparseable_message_is_consumed_silently() {
        let mut d = dispatcher();
        // Garbage, a non-dict, bad version, empty id, empty action — all nil.
        for plain in [
            &b"garbage"[..],
            b"[1,2]",
            &seal(&KEY, br#"{"version":2,"id":"x","action":"stats.read"}"#)[..],
            &seal(&KEY, br#"{"version":1,"id":"","action":"stats.read"}"#)[..],
            &seal(&KEY, br#"{"version":1,"id":"x","action":""}"#)[..],
        ] {
            assert!(d.handle(None, 0, plain).is_none());
        }
    }

    #[test]
    fn unknown_action_answers_unsupported() {
        let mut d = dispatcher();
        let wire = request_wire("bogus.action", json!({}));
        let resp = response_json(&d.handle(None, 0, &wire).unwrap());
        assert_eq!(resp["version"], 1);
        assert_eq!(resp["id"], "TEST-ID-1");
        assert_eq!(resp["action"], "bogus.action");
        assert_eq!(resp["ok"], false);
        assert_eq!(resp["error"], "unsupported action");
        assert!(resp.get("payload").is_none(), "errors carry no payload key");
    }

    #[test]
    fn plaintext_requests_are_answered_framed() {
        let mut d = dispatcher();
        let plain = br#"{"version":1,"id":"p","action":"group.read"}"#;
        let resp_wire = d.handle(None, 0, plain).unwrap();
        // The answer is framed even though the request was not.
        assert_eq!(&resp_wire[..7], MAGIC);
        let resp = response_json(&resp_wire);
        assert_eq!(resp["ok"], true);
        assert_eq!(resp["payload"], json!({}));
    }

    #[test]
    fn group_read_is_the_empty_policy_map() {
        let mut d = dispatcher();
        let resp = response_json(
            &d.handle(None, 0, &request_wire("group.read", json!({})))
                .unwrap(),
        );
        assert_eq!(resp["ok"], true);
        assert_eq!(resp["payload"], json!({}));
    }

    #[test]
    fn tsnet_read_is_the_unconfigured_snapshot() {
        let mut d = dispatcher();
        let resp = response_json(
            &d.handle(
                None,
                0,
                &request_wire("tsnet.read", json!({"refreshRTT": true})),
            )
            .unwrap(),
        );
        let p = &resp["payload"];
        assert_eq!(resp["ok"], true);
        assert_eq!(p["enabled"], false);
        assert_eq!(p["running"], false);
        assert_eq!(p["routeReady"], false);
        assert_eq!(p["exitNode"], "");
        assert_eq!(p["devices"], json!([]), "devices is always present");
    }

    #[test]
    fn stats_read_reports_the_counters() {
        let stats = Arc::new(Mutex::new(Stats::new()));
        {
            let mut s = stats.lock().unwrap();
            s.note_direct_out(100, true);
            s.note_direct_out(50, false);
            s.note_direct_in(70);
            s.note_proxy_out(40, true);
            s.note_proxy_in(30);
            s.note_reject();
        }
        let mut d = Dispatcher::new(KEY, stats);
        let resp = response_json(
            &d.handle(None, 0, &request_wire("stats.read", json!({})))
                .unwrap(),
        );
        let p = &resp["payload"];
        assert_eq!(resp["ok"], true);
        assert_eq!(p["rejectReqs"], 1);
        assert_eq!(p["directReqs"], 1);
        assert_eq!(p["directOutBytes"], 150);
        assert_eq!(p["directInBytes"], 70);
        assert_eq!(p["proxyReqs"], 1);
        assert_eq!(p["proxyOutBytes"], 40);
        assert_eq!(p["proxyInBytes"], 30);
        assert_eq!(p["directInPerBytes"], 70);
        assert_eq!(p["directOutPerBytes"], 150);
        assert_eq!(p["inPerBytes"], 100);
        assert_eq!(p["outPerBytes"], 190);
        assert_eq!(p["wifiInBytes"], 0);
        assert_eq!(p["cellularOutBytes"], 0);
        assert!(p["startTime"].as_f64().unwrap() > 0.0);
        assert_eq!(p["successes"], 0);
        assert_eq!(p["failures"], 0);
    }

    #[test]
    fn dns_lookup_without_host_is_missing_host() {
        let mut d = dispatcher();
        let resp = response_json(
            &d.handle(None, 0, &request_wire("dns.lookup", json!({})))
                .unwrap(),
        );
        assert_eq!(resp["ok"], false);
        assert_eq!(resp["error"], "missing host");
        // A non-string host misses the same way.
        let wire = request_wire("dns.lookup", json!({"host": 42}));
        let resp = response_json(&d.handle(None, 0, &wire).unwrap());
        assert_eq!(resp["error"], "missing host");
    }

    #[test]
    fn dns_lookup_without_a_resolver_fails_the_lookup() {
        let mut d = dispatcher();
        let wire = request_wire("dns.lookup", json!({"host": "example.com"}));
        let resp = response_json(&d.handle(None, 0, &wire).unwrap());
        assert_eq!(resp["ok"], false);
        assert_eq!(resp["error"], "dns lookup failed");
    }

    #[test]
    fn the_prefer_flag_reads_like_nsstring_boolvalue() {
        for (v, want) in [
            (json!(true), true),
            (json!(1), true),
            (json!(0), false),
            (json!("yes"), true),
            (json!("true"), true),
            (json!("no"), false),
            (json!("0"), false),
        ] {
            assert_eq!(ns_bool(Some(&v)), want, "{v}");
        }
    }
}
