//! U7: the control channel the app talks to the tunnel over (§3.3).
//!
//! `DLWTunnelControlDispatcher.handlePacket:` decodes `DLWTunnelControlMessage.messageWithData:`,
//! checks `version == 1` together with a `messageId` and an `action`, and then dispatches:
//! `stats.read` to `handleStatsRequest`, `group.read` to `handleGroupRequest`, `tsnet.read` to
//! `handleTailscaleRequest`, `dns.lookup` to `handleDNSLookupRequest`, and anything else to a
//! response carrying the error `unsupported action`.
//!
//! Here that is the envelope, the checks, and the one action this kernel can answer: `stats.read`,
//! whose content §6.25 records in full. `group.read`, `tsnet.read` and `dns.lookup` answer with the
//! engine's own `unsupported action` - not because the actions are unknown, but because the spec
//! does not describe what a group's members, a Tailscale node or a DNS answer look like *inside* the
//! payload, and a payload invented here would parse and mean nothing.
//!
//! **What is not here is the encryption.** The engine's messages arrive through
//! `dlw_decryptedNetworkData`, and that name is everything the spec records about it: no key, no
//! nonce, no framing. So the message shape can be built and tested, but a message that arrives over a
//! socket cannot be authenticated - and the datagram path therefore refuses one by default, with that
//! as the reason. Accepting an unauthenticated control message would let anything that can send a
//! datagram into the tunnel ask this device for its statistics; `control=plain` turns the door handle
//! for a test or a local peer, and it is this kernel's own switch rather than the engine's.

use crate::usage::{Counters, Stats};
use std::sync::atomic::{AtomicU64, Ordering};

/// The version the dispatcher accepts. It is checked before anything else, as the engine does.
pub const VERSION: u64 = 1;

/// The error the engine answers an action it does not handle with.
pub const UNSUPPORTED: &str = "unsupported action";

/// The two actions that read something.
pub const STATS_READ: &str = "stats.read";
pub const GROUP_READ: &str = "group.read";
pub const TSNET_READ: &str = "tsnet.read";
pub const DNS_LOOKUP: &str = "dns.lookup";

/// One control message: the JSON `DLWTunnelControlMessage` carries.
///
/// `version`/`action`/`payload` and `error` are the field names the spec records. `messageId` is one
/// too, and its *type* is not recorded - only that `newMessageId:` makes one and that the dispatcher
/// checks it is there. A string is what this kernel uses: it can carry a uuid, and it makes a
/// missing id a parse failure rather than a zero.
#[derive(Clone, Debug, PartialEq, Eq, serde::Serialize, serde::Deserialize)]
pub struct Message {
    pub version: u64,
    pub action: String,
    #[serde(rename = "messageId")]
    pub message_id: String,
    #[serde(default, skip_serializing_if = "Option::is_none")]
    pub payload: Option<serde_json::Value>,
    #[serde(default, skip_serializing_if = "Option::is_none")]
    pub error: Option<String>,
}

impl Message {
    /// `requestDataWithAction:payload:messageId:`.
    pub fn request(action: &str, payload: Option<serde_json::Value>, message_id: &str) -> Message {
        Message {
            version: VERSION,
            action: action.to_string(),
            message_id: message_id.to_string(),
            payload,
            error: None,
        }
    }

    /// `responseDataWithAction:messageId:payload:`.
    pub fn response(action: &str, message_id: &str, payload: Option<serde_json::Value>) -> Message {
        Message {
            version: VERSION,
            action: action.to_string(),
            message_id: message_id.to_string(),
            payload,
            error: None,
        }
    }

    /// `errorDataWithAction:messageId:error:`.
    pub fn failure(action: &str, message_id: &str, error: &str) -> Message {
        Message {
            version: VERSION,
            action: action.to_string(),
            message_id: message_id.to_string(),
            payload: None,
            error: Some(error.to_string()),
        }
    }

    /// `actionFromMessage:`.
    pub fn action(&self) -> &str {
        &self.action
    }

    /// `messageIdFromMessage:`.
    pub fn message_id(&self) -> &str {
        &self.message_id
    }

    /// `payloadFromMessage:`.
    pub fn payload(&self) -> Option<&serde_json::Value> {
        self.payload.as_ref()
    }

    /// `isSuccessMessage:`: a message that carries no error. A response and a request both count,
    /// which is what the engine's reader means - the error field is the only thing that makes a
    /// message a failure.
    pub fn is_success(&self) -> bool {
        self.error.is_none()
    }

    /// `messageWithData:`.
    pub fn parse(data: &[u8]) -> Result<Message, String> {
        serde_json::from_slice(data)
            .map_err(|e| format!("the message is not the json this channel carries: {e}"))
    }

    /// The bytes this message goes out as.
    pub fn bytes(&self) -> Result<Vec<u8>, String> {
        serde_json::to_vec(self).map_err(|e| format!("the message cannot be written: {e}"))
    }
}

/// `newMessageId:`: an id that is unique for as long as this process runs, which is the whole of what
/// the engine's reader needs from it - it is echoed back so a reply can be matched to its request.
pub fn new_message_id() -> String {
    static NEXT: AtomicU64 = AtomicU64::new(1);
    format!("sc-{}", NEXT.fetch_add(1, Ordering::Relaxed))
}

/// `handlePacket:`: one message in, one message out.
///
/// The caller does the reaching (the datagram path, on the gateway address at port 80); this does
/// the three checks the spec records and the dispatch. A message that fails a check is an error and
/// not a reply: the engine has nothing to answer to - no id to echo, or an action it cannot name -
/// and neither has this.
pub fn handle(data: &[u8], counters: &Counters) -> Result<Vec<u8>, String> {
    handle_with(data, counters, &mut World::default())
}

/// What the actions ask about beyond the counters.
///
/// `stats.read` needs nothing else, which is why it was the one action this kernel could answer for so
/// long. The other two do: `group.read` asks what each policy group resolved to, and `dns.lookup` asks
/// the tunnel to resolve a name. A caller with neither passes [`World::default`] and gets an engine with
/// no groups and a lookup that fails - which is the same answer the engine gives in those cases.
#[derive(Default)]
pub struct World<'a> {
    /// `<NAME uppercased> -> the member the group resolved to`.
    ///
    /// The engine builds this by walking its groups and reading each one's `policy`
    /// (`-[DLWPolicyGroup policy]`, which is the tester's pick or the selected item), skipping any group
    /// with none - which is why an unresolved group is absent from the reply rather than empty in it.
    pub groups: Vec<(String, String)>,
    /// The resolver, which is the tunnel's own when there is a tunnel to ask.
    pub resolve: Option<&'a mut Resolver<'a>>,
}

/// The tunnel's resolver: `(host, prefer ipv6) -> the addresses`.
///
/// A trait object rather than a generic, because a caller holds a [`World`] that may or may not have
/// one and the two actions that use it do not want to be two code paths - and named rather than spelled
/// out, because the closure is long enough that the linter calls it a type nobody can read.
///
/// `FnMut` rather than `Fn`: the resolver behind it is the tunnel's own, and that one **caches** - a
/// lookup is what fills the cache the device answers its own clients from (`dns_tunnel::Resolver`), so
/// the call is a mutation even though the wire sees only a question. A `Fn` here would have made the
/// caller hide that behind a lock, which is the same mutation with worse plumbing.
pub type Resolver<'a> = dyn FnMut(&str, bool) -> Result<Vec<String>, String> + 'a;

/// `handle` with a world, which is what a caller that has groups or a resolver uses.
pub fn handle_with(data: &[u8], counters: &Counters, world: &mut World) -> Result<Vec<u8>, String> {
    let message = Message::parse(data)?;
    if message.version != VERSION {
        return Err(format!(
            "the message is version {} and this channel speaks {VERSION}",
            message.version
        ));
    }
    if message.message_id.is_empty() {
        return Err("the message carries no id to answer".into());
    }
    if message.action.is_empty() {
        return Err("the message asks for nothing".into());
    }
    dispatch_with(&message, counters, world).bytes()
}

/// The dispatch table on its own, for a caller with nothing to say about groups or names.
pub fn dispatch(message: &Message, counters: &Counters) -> Message {
    dispatch_with(message, counters, &mut World::default())
}

/// The dispatch table, with the engine's own answer to an action it does not handle.
pub fn dispatch_with(message: &Message, counters: &Counters, world: &mut World) -> Message {
    match message.action() {
        STATS_READ => {
            let stats = Stats::from(counters.snapshot());
            // A payload of a plain struct cannot fail to serialise; an empty one would be a reply the
            // caller cannot read, so it is an error rather than a `None`.
            match serde_json::to_value(stats) {
                Ok(payload) => Message::response(STATS_READ, message.message_id(), Some(payload)),
                Err(e) => Message::failure(STATS_READ, message.message_id(), &e.to_string()),
            }
        }
        GROUP_READ => {
            // `allPolicyGroupResults`: a dictionary keyed by each group's name in capitals, whose value
            // is what that group resolved to. A group that has resolved to nothing is left out.
            let mut payload = serde_json::Map::new();
            for (name, policy) in &world.groups {
                if !policy.is_empty() {
                    payload.insert(name.to_uppercase(), serde_json::Value::from(policy.clone()));
                }
            }
            Message::response(
                GROUP_READ,
                message.message_id(),
                Some(serde_json::Value::Object(payload)),
            )
        }
        DNS_LOOKUP => {
            // The request is `{host, preferIPv6}` and the answer is
            // `{host, ips, preferIPv6, state}`. The two error strings are the engine's own, and they
            // are what a caller switches on.
            let payload = message.payload();
            let host = payload
                .as_ref()
                .and_then(|p| p.get("host"))
                .and_then(|h| h.as_str())
                .filter(|h| !h.is_empty());
            let Some(host) = host else {
                return Message::failure(DNS_LOOKUP, message.message_id(), "missing host");
            };
            let prefer_ipv6 = payload
                .as_ref()
                .and_then(|p| p.get("preferIPv6"))
                .and_then(|v| v.as_bool())
                .unwrap_or(false);
            let Some(resolve) = world.resolve.as_mut() else {
                return Message::failure(DNS_LOOKUP, message.message_id(), "dns lookup failed");
            };
            match resolve(host, prefer_ipv6) {
                Ok(ips) => {
                    let answer = serde_json::json!({
                        "host": host,
                        // Ordered by preference, which is what `preferIPv6` in the reply is there to
                        // explain: the engine appends ip4 and ip6 as it finds them.
                        "ips": ips,
                        "preferIPv6": prefer_ipv6,
                        // An unsigned int in the engine's reply. Its numbering is not in the recovered
                        // evidence - only that the key carries one - so this reports the value a
                        // successful lookup has: zero.
                        "state": 0,
                    });
                    Message::response(DNS_LOOKUP, message.message_id(), Some(answer))
                }
                // The engine's own word for a lookup that did not answer.
                Err(_) => Message::failure(DNS_LOOKUP, message.message_id(), "dns lookup failed"),
            }
        }
        TSNET_READ => {
            // The engine answers with `-[DLWTailscaleTunnel tailscaleStatusSnapshotRefreshingRTT:]` - a
            // Tailscale status snapshot. This kernel has no Tailscale at all (the engine embeds
            // wireguard-go, magicsock and derp), so there is nothing to snapshot and the honest answer
            // is the refusal, saying which half is missing rather than that the action is unknown.
            Message::failure(
                TSNET_READ,
                message.message_id(),
                "no tailscale tunnel in this kernel",
            )
        }
        // Anything the engine has no action for either: its own word, so a caller sees what it would
        // see from the engine.
        other => Message::failure(other, message.message_id(), UNSUPPORTED),
    }
}

/// The channel's envelope: `dlw_encryptedNetworkData` / `dlw_decryptedNetworkData`.
///
/// A control message does not travel as JSON on the wire. It goes out as
/// `"DLWENC1" || iv(16) || AES-256-CBC/PKCS7(json)`: the magic is the first seven bytes, the iv is
/// what the decrypting call reads at `bytes+7`, and the ciphertext is `bytes+23` for `len-23` bytes.
/// The key is thirty-two bytes the device keeps to itself and makes on first use
/// (`dlw_networkDataEncryptionKey`, `SecRandomCopyBytes`).
///
/// **There is no MAC.** The engine's call is `CCCrypt(..., kCCOptionPKCS7Padding, ...)` - AES-CBC with
/// padding and nothing else - so this layer is confidentiality only, and a message that arrives is not
/// *authenticated* by it: a wrong key is usually caught by the padding (255 times in 256, not always),
/// and a tampered one is not caught at all. That is kept rather than improved on, because a peer that
/// speaks this channel has to be able to read what this kernel sends. What the datagram path does with
/// that property is in `udp_entry.rs`: the key decides who can talk to the tunnel, and `tun_control=plain`
/// remains the explicit door for a local caller.
pub mod envelope {
    /// `dlw_isEncryptedNetworkData`'s test: seven bytes of magic, and nothing else.
    pub const MAGIC: &[u8; 7] = b"DLWENC1";
    /// The iv the engine writes at offset 7 and reads back.
    pub const IV_LEN: usize = 16;
    /// One AES block, and therefore the unit the padding works in.
    pub const BLOCK: usize = 16;
    /// The key the engine generates and keeps.
    pub const KEY_LEN: usize = 32;

    /// Whether these bytes are the channel's envelope rather than plain JSON.
    pub fn is_encrypted(data: &[u8]) -> bool {
        data.len() >= MAGIC.len() && data[..MAGIC.len()] == MAGIC[..]
    }

    /// Seal a message with a fresh random iv, which is what the engine does per message.
    pub fn seal(key: &[u8], plaintext: &[u8]) -> Result<Vec<u8>, String> {
        let mut iv = [0u8; IV_LEN];
        getrandom::fill(&mut iv).map_err(|e| format!("no randomness for the iv: {e}"))?;
        seal_with_iv(key, &iv, plaintext)
    }

    /// Seal with an iv the caller chose.
    ///
    /// The engine never reuses an iv; this exists so a known-answer test can hold the iv still and
    /// compare the bytes with an implementation that shares no code with this one.
    pub fn seal_with_iv(
        key: &[u8],
        iv: &[u8; IV_LEN],
        plaintext: &[u8],
    ) -> Result<Vec<u8>, String> {
        check_key(key)?;
        let mut out = Vec::with_capacity(MAGIC.len() + IV_LEN + plaintext.len() + BLOCK);
        out.extend_from_slice(MAGIC);
        out.extend_from_slice(iv);
        out.extend_from_slice(&cbc_encrypt(key, iv, plaintext)?);
        Ok(out)
    }

    /// `dlw_decryptedNetworkData`: what is not encrypted comes back as it is, which is how the
    /// engine's own dispatcher can be fed plain JSON at all.
    pub fn open(key: &[u8], data: &[u8]) -> Result<Vec<u8>, String> {
        if !is_encrypted(data) {
            return Ok(data.to_vec());
        }
        if data.len() < MAGIC.len() + IV_LEN + BLOCK {
            return Err("the envelope is shorter than its iv and one block".into());
        }
        check_key(key)?;
        let iv: [u8; IV_LEN] = data[MAGIC.len()..MAGIC.len() + IV_LEN]
            .try_into()
            .expect("sixteen bytes");
        cbc_decrypt(key, &iv, &data[MAGIC.len() + IV_LEN..])
    }

    fn check_key(key: &[u8]) -> Result<(), String> {
        if key.len() != KEY_LEN {
            return Err(format!(
                "the channel key is {} bytes and this envelope is {KEY_LEN}",
                key.len()
            ));
        }
        Ok(())
    }

    fn cipher(key: &[u8]) -> Result<aes::Aes256, String> {
        use aes::cipher::KeyInit;
        aes::Aes256::new_from_slice(key)
            .map_err(|_| "the channel key is not an aes-256 key".to_string())
    }

    /// AES-256-CBC with PKCS7 padding: `kCCOptionPKCS7Padding` and nothing else.
    fn cbc_encrypt(key: &[u8], iv: &[u8; IV_LEN], plaintext: &[u8]) -> Result<Vec<u8>, String> {
        use aes::cipher::{Block, BlockCipherEncrypt};
        let cipher = cipher(key)?;
        let mut padded = plaintext.to_vec();
        // PKCS7 always adds: a plaintext that is already a whole number of blocks gets sixteen bytes.
        let pad = BLOCK - padded.len() % BLOCK;
        padded.resize(padded.len() + pad, pad as u8);
        let mut prev = *iv;
        let mut out = Vec::with_capacity(padded.len());
        for chunk in padded.chunks(BLOCK) {
            let mut block = [0u8; BLOCK];
            for (i, byte) in chunk.iter().enumerate() {
                block[i] = byte ^ prev[i];
            }
            let mut b =
                Block::<aes::Aes256>::try_from(&block[..]).map_err(|_| "a block".to_string())?;
            cipher.encrypt_block(&mut b);
            prev.copy_from_slice(&b);
            out.extend_from_slice(&b);
        }
        Ok(out)
    }

    fn cbc_decrypt(key: &[u8], iv: &[u8; IV_LEN], ciphertext: &[u8]) -> Result<Vec<u8>, String> {
        use aes::cipher::{Block, BlockCipherDecrypt};
        if ciphertext.is_empty() || !ciphertext.len().is_multiple_of(BLOCK) {
            return Err(format!(
                "the ciphertext is {} bytes, which is not whole blocks",
                ciphertext.len()
            ));
        }
        let cipher = cipher(key)?;
        let mut prev = *iv;
        let mut out = Vec::with_capacity(ciphertext.len());
        for chunk in ciphertext.chunks(BLOCK) {
            let mut b = Block::<aes::Aes256>::try_from(chunk).map_err(|_| "a block".to_string())?;
            cipher.decrypt_block(&mut b);
            for i in 0..BLOCK {
                out.push(b[i] ^ prev[i]);
            }
            // The chain runs on the ciphertext, which `chunk` still is: `b` was decrypted in place.
            prev.copy_from_slice(chunk);
        }
        unpad_pkcs7(&mut out)?;
        Ok(out)
    }

    /// Take the padding off, and say so when it is not padding.
    ///
    /// This is not authentication - there is no MAC to check - so it is the only thing standing between
    /// a wrong key and a wrong plaintext, and it catches the wrong key 255 times in 256 rather than
    /// always. The error says which check failed instead of claiming the message was authentic.
    fn unpad_pkcs7(out: &mut Vec<u8>) -> Result<(), String> {
        let n = *out.last().ok_or("the plaintext is empty")? as usize;
        if n == 0
            || n > BLOCK
            || n > out.len()
            || !out[out.len() - n..].iter().all(|b| *b as usize == n)
        {
            return Err("the padding is not pkcs7, so the key or the message is wrong".into());
        }
        out.truncate(out.len() - n);
        Ok(())
    }
}

/// The channel key: thirty-two bytes this device keeps to itself.
///
/// The engine keeps it in the preferences suite it shares with the app
/// (`group.com.liguangming.NetworkDataEncryptionKey.v1`) and makes one with `SecRandomCopyBytes` the
/// first time it is needed. A shared preferences suite is an iOS mechanism, so here the same value
/// lives in a file beside the configuration, written `0600` the moment it is made: the difference is
/// where it is kept, not who can read it.
pub fn load_or_create_key(path: &std::path::Path) -> Result<Vec<u8>, String> {
    match std::fs::read(path) {
        Ok(bytes) if bytes.len() == envelope::KEY_LEN => return Ok(bytes),
        Ok(bytes) => {
            return Err(format!(
                "{} carries {} bytes and the channel key is {}",
                path.display(),
                bytes.len(),
                envelope::KEY_LEN
            ))
        }
        Err(e) if e.kind() == std::io::ErrorKind::NotFound => {}
        Err(e) => return Err(format!("{}: {e}", path.display())),
    }
    let mut key = vec![0u8; envelope::KEY_LEN];
    getrandom::fill(&mut key).map_err(|e| format!("no randomness for the channel key: {e}"))?;
    #[cfg(unix)]
    {
        use std::io::Write as _;
        use std::os::unix::fs::OpenOptionsExt as _;
        // The mode is set at creation, so the key is never readable by anyone else, not even between
        // the write and a later `chmod`.
        let mut f = std::fs::OpenOptions::new()
            .write(true)
            .create_new(true)
            .mode(0o600)
            .open(path)
            .map_err(|e| format!("{}: {e}", path.display()))?;
        f.write_all(&key)
            .map_err(|e| format!("{}: {e}", path.display()))?;
    }
    #[cfg(not(unix))]
    std::fs::write(path, &key).map_err(|e| format!("{}: {e}", path.display()))?;
    Ok(key)
}

#[cfg(test)]
mod tests {
    use super::*;

    /// The three actions the spec did not describe, whose payloads the IDA dig settled:
    /// `-[DLWTunnelControlDispatcher handleGroupRequest:packet:]` answers with
    /// `-[DLWRuleManager allPolicyGroupResults]`, and `handleDNSLookupRequest:packet:` with
    /// `{host, ips, preferIPv6, state}` - with `missing host` and `dns lookup failed` as its own words
    /// for the two ways it can fail.
    fn reply_json(reply: &Message) -> serde_json::Value {
        serde_json::from_slice(&reply.bytes().expect("a reply serialises")).expect("json")
    }

    fn ask(action: &str, payload: Option<&str>) -> Message {
        let text = match payload {
            Some(payload) => format!(
                r#"{{"version":1,"action":"{action}","messageId":"m","payload":{payload}}}"#
            ),
            None => format!(r#"{{"version":1,"action":"{action}","messageId":"m"}}"#),
        };
        Message::parse(text.as_bytes()).expect("a request")
    }

    #[test]
    fn group_read_answers_with_what_each_group_resolved_to() {
        let counters = Counters::new();
        let mut world = World {
            groups: vec![
                ("Proxy".into(), "node-a".into()),
                // A group that has resolved to nothing: the engine skips it, so it is absent rather
                // than present and empty.
                ("auto".into(), String::new()),
            ],
            resolve: None,
        };
        let json = reply_json(&dispatch_with(
            &ask(GROUP_READ, None),
            &counters,
            &mut world,
        ));
        assert!(json["error"].is_null(), "got: {json}");
        assert_eq!(json["payload"]["PROXY"], "node-a", "the name in capitals");
        assert!(json["payload"].get("AUTO").is_none(), "got: {json}");

        // A world with no groups answers with an empty dictionary, which is what an engine with no
        // groups has to say.
        let json = reply_json(&dispatch(&ask(GROUP_READ, None), &counters));
        assert!(json["error"].is_null(), "got: {json}");
        assert_eq!(json["payload"], serde_json::json!({}));
    }

    #[test]
    fn dns_lookup_answers_the_shape_the_engine_builds() {
        let counters = Counters::new();
        // A resolver with a memory, which is what the tunnel's own is: the second lookup sees the
        // first one's state, and that is why `World::resolve` is an `FnMut`.
        let mut asked = 0usize;
        let mut resolve = |_host: &str, prefer: bool| -> Result<Vec<String>, String> {
            asked += 1;
            let mut ips = Vec::new();
            if prefer {
                ips.push("::1".into());
            }
            ips.push(format!("1.2.3.{asked}"));
            Ok(ips)
        };
        let mut world = World {
            groups: Vec::new(),
            resolve: Some(&mut resolve),
        };
        let json = reply_json(&dispatch_with(
            &ask(
                DNS_LOOKUP,
                Some(r#"{"host":"example.com","preferIPv6":true}"#),
            ),
            &counters,
            &mut world,
        ));
        assert!(json["error"].is_null(), "got: {json}");
        assert_eq!(json["payload"]["host"], "example.com");
        assert_eq!(json["payload"]["preferIPv6"], true);
        assert_eq!(
            json["payload"]["ips"][0], "::1",
            "preference is the resolver's order"
        );
        assert_eq!(
            json["payload"]["state"], 0,
            "an unsigned int in the engine's reply"
        );

        // The same world again: the resolver was asked a second time, and its own count is in the
        // answer - which is the difference between an `FnMut` here and a closure a caller would have
        // had to hide a lock behind.
        let json = reply_json(&dispatch_with(
            &ask(DNS_LOOKUP, Some(r#"{"host":"example.com"}"#)),
            &counters,
            &mut world,
        ));
        assert_eq!(json["payload"]["ips"][0], "1.2.3.2", "the save is kept");

        // The two failures, in the engine's own words.
        let json = reply_json(&dispatch_with(
            &ask(DNS_LOOKUP, Some(r#"{"host":""}"#)),
            &counters,
            &mut world,
        ));
        assert_eq!(json["error"], "missing host");

        let mut failing = |_host: &str, _prefer: bool| -> Result<Vec<String>, String> {
            Err("nothing answered".into())
        };
        let mut world = World {
            groups: Vec::new(),
            resolve: Some(&mut failing),
        };
        let json = reply_json(&dispatch_with(
            &ask(DNS_LOOKUP, Some(r#"{"host":"example.com"}"#)),
            &counters,
            &mut world,
        ));
        assert_eq!(json["error"], "dns lookup failed");

        // And with no resolver at all, for a device that has none: the same word the engine uses when
        // its lookup does not answer.
        let json = reply_json(&dispatch(
            &ask(DNS_LOOKUP, Some(r#"{"host":"example.com"}"#)),
            &counters,
        ));
        assert_eq!(json["error"], "dns lookup failed");
    }

    #[test]
    fn the_tailscale_action_says_which_half_is_missing() {
        let counters = Counters::new();
        // The engine answers with a Tailscale status snapshot. This kernel has no Tailscale, so the
        // refusal names that rather than pretending the action is unknown - and an action the engine
        // does not have still gets the engine's own word.
        let json = reply_json(&dispatch(
            &ask(TSNET_READ, Some(r#"{"refreshRTT":true}"#)),
            &counters,
        ));
        assert_eq!(json["error"], "no tailscale tunnel in this kernel");

        let json = reply_json(&dispatch(&ask("something.else", None), &counters));
        assert_eq!(json["error"], UNSUPPORTED);
    }
    use crate::usage::{Direction, Route};

    fn counters_with_data() -> Counters {
        let counters = Counters::new();
        counters.add(Route::Direct, Direction::Out, 1200);
        counters.add(Route::Proxy, Direction::In, 34);
        counters.refused();
        counters
    }

    /// The envelope round-trips, and its field names are the ones the engine's reader looks for.
    #[test]
    fn a_message_carries_the_fields_the_spec_records() {
        let request = Message::request(STATS_READ, None, "id-1");
        let bytes = request.bytes().expect("bytes");
        let text = String::from_utf8(bytes.clone()).expect("json is utf-8");
        assert!(text.contains("\"version\":1"), "got: {text}");
        assert!(text.contains("\"action\":\"stats.read\""), "got: {text}");
        assert!(text.contains("\"messageId\":\"id-1\""), "got: {text}");
        assert!(
            !text.contains("payload") && !text.contains("error"),
            "a request carries neither until it has something to say: {text}"
        );

        let parsed = Message::parse(&bytes).expect("parse");
        assert_eq!(parsed.action(), STATS_READ);
        assert_eq!(parsed.message_id(), "id-1");
        assert!(parsed.is_success(), "a request is not a failure");
        assert_eq!(parsed.payload(), None);

        // The error constructor is what makes a failure, and it is the only thing that does.
        let failure = Message::failure(STATS_READ, "id-1", UNSUPPORTED);
        assert!(!failure.is_success());
        assert_eq!(failure.error.as_deref(), Some(UNSUPPORTED));
    }

    /// Ids do not repeat, because echoing one back is how a reply is matched to its request.
    #[test]
    fn ids_do_not_repeat() {
        let ids: Vec<String> = (0..8).map(|_| new_message_id()).collect();
        let mut unique = ids.clone();
        unique.sort();
        unique.dedup();
        assert_eq!(unique.len(), ids.len(), "got: {ids:?}");
    }

    /// `stats.read` answers with the counters, under the engine's names and inside a `payload`.
    #[test]
    fn stats_read_answers_with_the_counters() {
        let counters = counters_with_data();
        let request = Message::request(STATS_READ, None, "id-7");
        let reply = handle(&request.bytes().expect("bytes"), &counters).expect("an answer");
        let reply = Message::parse(&reply).expect("the reply parses");

        assert_eq!(reply.action(), STATS_READ);
        assert_eq!(reply.message_id(), "id-7", "the id is echoed, not invented");
        assert!(reply.is_success(), "got: {:?}", reply.error);
        let payload = reply.payload().expect("a payload");
        let stats: Stats = serde_json::from_value(payload.clone()).expect("the stats");
        assert_eq!(stats.direct_out_bytes, 1200);
        assert_eq!(stats.proxy_in_bytes, 34);
        assert_eq!(stats.reject, 1);
    }

    /// An action the engine has no handler for either gets the engine's own word. The three that used
    /// to answer with it now answer with their own payloads, so this is the *unknown* case only.
    #[test]
    fn an_action_nothing_handles_gets_the_engines_word() {
        let counters = Counters::new();
        let json = reply_json(&dispatch(&ask("stats.write", None), &counters));
        assert_eq!(json["error"], UNSUPPORTED);

        for action in [GROUP_READ, DNS_LOOKUP, TSNET_READ] {
            let json = reply_json(&dispatch(&ask(action, None), &counters));
            assert_ne!(
                json["error"], UNSUPPORTED,
                "{action} answers for itself now: {json}"
            );
        }
    }

    /// The three checks are checks: a version this channel does not speak, a message with no id to
    /// answer, and one that asks for nothing are all errors rather than replies.
    #[test]
    fn a_message_that_fails_a_check_is_an_error() {
        let counters = Counters::new();
        let cases = [
            (
                br#"{"version":2,"action":"stats.read","messageId":"id"}"#.as_slice(),
                "version",
            ),
            (
                br#"{"version":1,"action":"stats.read","messageId":""}"#.as_slice(),
                "no id",
            ),
            (
                br#"{"version":1,"action":"","messageId":"id"}"#.as_slice(),
                "asks for nothing",
            ),
            // And something that is not a control message at all.
            (b"not json".as_slice(), "not the json"),
        ];
        for (data, want) in cases {
            let e = handle(data, &counters).expect_err(want);
            assert!(e.contains(want), "wanted {want:?} in {e:?}");
        }
    }

    /// A missing `messageId` is a parse failure rather than a zero, which is what choosing a string
    /// for it buys.
    #[test]
    fn a_missing_id_does_not_parse() {
        let e = Message::parse(br#"{"version":1,"action":"stats.read"}"#).expect_err("no id");
        assert!(e.contains("messageId"), "got: {e}");
    }

    /// The fixed bytes the envelope tests work with.
    fn kat_key() -> Vec<u8> {
        (0..32u8).collect()
    }

    fn kat_iv() -> [u8; envelope::IV_LEN] {
        (0x20..0x30u8).collect::<Vec<u8>>().try_into().expect("16")
    }

    const KAT_REQUEST: &str = r#"{"version":1,"action":"stats.read","messageId":"id-1"}"#;

    /// Known answer: the bytes this kernel seals are the bytes an independent AES-256-CBC/PKCS7
    /// implementation produces for the same key, iv and message.
    ///
    /// The vector comes from `openssl enc -aes-256-cbc -K <key> -iv <iv> -nosalt`, which is the same
    /// construction as the engine's `CCCrypt(..., kCCOptionPKCS7Padding, ...)`. It is here because the
    /// envelope is the one place in this kernel that *must* match another implementation byte for byte:
    /// a message the app cannot read is a feature that is not there.
    #[test]
    fn the_envelope_is_the_bytes_an_independent_implementation_makes() {
        // 54 bytes of json, padded to 4 blocks of 16.
        assert_eq!(KAT_REQUEST.len(), 54);
        const WANT: &str = "45eeeaa64863100e0c2a615d218f40c4\
                           4d36bf93e553b8bb12d6f5b9d0449bad\
                           755392191423b6db4fcc01f6c23758f5\
                           da2767c4a838e50c49b41a7aaacd4f9d";
        let want = WANT.replace(['\n', ' '], "");
        let sealed =
            envelope::seal_with_iv(&kat_key(), &kat_iv(), KAT_REQUEST.as_bytes()).expect("seal");

        let mut expected = Vec::new();
        expected.extend_from_slice(envelope::MAGIC);
        expected.extend_from_slice(&kat_iv());
        for i in (0..want.len()).step_by(2) {
            expected.push(u8::from_str_radix(&want[i..i + 2], 16).expect("hex"));
        }

        assert_eq!(
            sealed, expected,
            "the envelope and CCCrypt must agree byte for byte"
        );
        assert_eq!(
            sealed.len(),
            7 + 16 + 64,
            "magic, iv, and four padded blocks"
        );
        assert!(envelope::is_encrypted(&sealed));
    }

    /// A sealed message opens again, and what is *not* sealed is handed back untouched - which is how
    /// the engine's own dispatcher can be fed plain JSON at all.
    #[test]
    fn a_sealed_message_opens_again_and_plain_json_is_already_open() {
        let key = kat_key();
        let sealed = envelope::seal(&key, KAT_REQUEST.as_bytes()).expect("seal");
        assert!(envelope::is_encrypted(&sealed));
        assert_eq!(
            envelope::open(&key, &sealed).expect("open"),
            KAT_REQUEST.as_bytes(),
            "a round trip has to give the message back"
        );

        let plain = KAT_REQUEST.as_bytes();
        assert!(!envelope::is_encrypted(plain));
        assert_eq!(envelope::open(&key, plain).expect("pass through"), plain);

        // And the message that comes out of the envelope is one the dispatcher answers.
        let opened = envelope::open(&key, &sealed).expect("open");
        let answer = handle(&opened, &counters_with_data()).expect("handle");
        let answer = Message::parse(&answer).expect("parse");
        assert_eq!(answer.action(), STATS_READ);
    }

    /// Every message gets its own iv: the engine makes a fresh one per message, and reusing one across
    /// messages is the mistake CBC with a fixed iv makes possible.
    #[test]
    fn two_messages_do_not_share_an_iv() {
        let key = kat_key();
        let a = envelope::seal(&key, KAT_REQUEST.as_bytes()).expect("seal");
        let b = envelope::seal(&key, KAT_REQUEST.as_bytes()).expect("seal");
        assert_ne!(a, b, "the iv has to be fresh per message");
        let ivs = (a[7..23].to_vec(), b[7..23].to_vec());
        assert_ne!(ivs.0, ivs.1);
        assert_eq!(
            envelope::open(&key, &a).expect("open a"),
            envelope::open(&key, &b).expect("open b")
        );
    }

    /// What the envelope does *not* do, asserted rather than assumed: it has no MAC, so a wrong key is
    /// caught by the padding rather than by authentication, and an envelope that is only magic is a
    /// shape error instead of a decode of nothing.
    #[test]
    fn there_is_no_mac_and_a_bad_shape_is_refused() {
        let sealed = envelope::seal(&kat_key(), KAT_REQUEST.as_bytes()).expect("seal");
        let wrong: Vec<u8> = (0x40..0x60u8).collect();
        match envelope::open(&wrong, &sealed) {
            // 255 times in 256 the padding says so; the one time it does not, the plaintext is garbage
            // rather than the message, which is the property being pinned here.
            Err(e) => assert!(e.contains("pkcs7"), "got: {e}"),
            Ok(opened) => assert_ne!(
                opened,
                KAT_REQUEST.as_bytes(),
                "a wrong key cannot give the message"
            ),
        }

        let short = &sealed[..envelope::MAGIC.len() + 4];
        let e = envelope::open(&kat_key(), short).expect_err("half an envelope");
        assert!(e.contains("shorter"), "got: {e}");

        let mut odd = sealed.clone();
        // Long enough to have an iv and a block, but the ciphertext is not a whole number of blocks.
        odd.truncate(envelope::MAGIC.len() + envelope::IV_LEN + 17);
        let e = envelope::open(&kat_key(), &odd).expect_err("not whole blocks");
        assert!(e.contains("whole blocks"), "got: {e}");

        let e = envelope::open(&[0u8; 8], &sealed).expect_err("an 8-byte key");
        assert!(e.contains("32"), "got: {e}");
    }

    /// The key file is made once, is thirty-two bytes, is not readable by anyone else, and is read
    /// back unchanged the next time - which is what makes the channel work across restarts.
    #[test]
    fn the_channel_key_is_made_once_and_kept() {
        let dir = std::env::temp_dir().join(format!("shadowcore-control-{}", std::process::id()));
        std::fs::create_dir_all(&dir).expect("temp dir");
        let path = dir.join("control.key");
        let _ = std::fs::remove_file(&path);

        let first = load_or_create_key(&path).expect("make one");
        assert_eq!(first.len(), envelope::KEY_LEN);
        assert_eq!(
            std::fs::metadata(&path).expect("metadata").len() as usize,
            envelope::KEY_LEN
        );
        #[cfg(unix)]
        {
            use std::os::unix::fs::PermissionsExt as _;
            let mode = std::fs::metadata(&path)
                .expect("metadata")
                .permissions()
                .mode()
                & 0o777;
            assert_eq!(mode, 0o600, "the key is this device's alone");
        }

        let second = load_or_create_key(&path).expect("read it back");
        assert_eq!(first, second, "a restart must find the same key");

        std::fs::write(&path, b"too short").expect("write");
        let e = load_or_create_key(&path).expect_err("the wrong size");
        assert!(e.contains("9 bytes"), "got: {e}");

        let _ = std::fs::remove_dir_all(&dir);
    }
}
