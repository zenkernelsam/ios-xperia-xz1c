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
    dispatch(&message, counters).bytes()
}

/// The dispatch table, with the engine's own answer to an action it does not handle.
pub fn dispatch(message: &Message, counters: &Counters) -> Message {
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
        // The three whose payloads the spec does not describe, and everything else: the engine's own
        // answer, so a caller sees the same word it would from the engine.
        other => Message::failure(other, message.message_id(), UNSUPPORTED),
    }
}

#[cfg(test)]
mod tests {
    use super::*;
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

    /// The actions whose payloads the spec does not describe answer with the engine's own word, and
    /// so does an action that is not in the table at all.
    #[test]
    fn the_other_actions_are_refused_with_the_engines_word() {
        let counters = Counters::new();
        for action in [GROUP_READ, TSNET_READ, DNS_LOOKUP, "something.else"] {
            let request = Message::request(action, None, "id-2");
            let reply = Message::parse(
                &handle(&request.bytes().expect("bytes"), &counters).expect("an answer"),
            )
            .expect("the reply parses");
            assert_eq!(
                reply.action(),
                action,
                "the reply names the action it answers"
            );
            assert_eq!(reply.error.as_deref(), Some(UNSUPPORTED));
            assert!(!reply.is_success());
            assert_eq!(reply.payload(), None);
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
}
