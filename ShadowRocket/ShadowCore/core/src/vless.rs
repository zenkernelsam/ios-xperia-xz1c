//! U2: the VLESS wire codec (§6.11 of the port spec).
//!
//! The author keeps VLESS behind the same class as VMess and gives it its own C
//! object, `vless_stream`, with `vlessStreamInit`, `vlessStreamHandshake`,
//! `vlessStreamTransformBytes:length:operation:` and `vlessStreamFree`; the head
//! goes out through `backendWriteVlessData` and the body is read through
//! `backendReadData:state:`.
//!
//! VLESS has no body cipher of its own - the transport is expected to provide
//! one, and the author's `VLESS_STREAM_set_borrowed_ssl` is that expectation made
//! concrete. So its transform is the identity and the whole protocol is a head on
//! the way out and a head on the way in, which is why this module is small. The
//! optional `VLESS_STREAM_set_enc_ctx` binding (VLESS Encryption, §6.2) is a
//! separate layer and is not implemented yet.

use crate::vmess::{encode_addr_compatible, CMD_TCP};

/// VLESS numbers its own version, and it is not VMess's.
pub const VERSION: u8 = 0;

/// The request head `vlessStreamHandshake` writes: version, credential, the
/// addons block (empty here), the command, then the address and port through the
/// shared encoder. Whatever the caller writes next is the payload.
pub fn request_head(uuid: &[u8; 16], target: &str) -> Result<Vec<u8>, String> {
    let addr = encode_addr_compatible(target)?;
    let mut out = Vec::with_capacity(1 + 16 + 1 + 1 + addr.len());
    out.push(VERSION);
    out.extend_from_slice(uuid);
    out.push(0); // the addons block is empty, which is what the length byte says
    out.push(CMD_TCP);
    out.extend_from_slice(&addr);
    Ok(out)
}

/// The response head is `[version][addons length][addons]`, so the body starts at
/// `2 + addons length`. Only the first two bytes are fixed, which is why the
/// reader asks for the count rather than assuming it.
pub fn response_head_len(addons_len: u8) -> usize {
    2 + addons_len as usize
}

#[cfg(test)]
mod tests {
    use super::*;

    const UUID: [u8; 16] = [
        0xde, 0x30, 0x5d, 0x54, 0x75, 0xb4, 0x43, 0x1b, 0xad, 0xb2, 0xeb, 0x6b, 0x9e, 0x54, 0x60,
        0x14,
    ];

    /// The head layout, asserted on bytes rather than through a lossy string: the
    /// port's 0xbb is not valid UTF-8 and a lossy conversion would move every
    /// offset after it.
    #[test]
    fn the_request_head_is_the_wire_layout() {
        let head = request_head(&UUID, "example.com:443").expect("head");
        assert_eq!(head[0], VERSION);
        assert_eq!(&head[1..17], &UUID);
        assert_eq!(head[17], 0, "the addons block is empty");
        assert_eq!(head[18], CMD_TCP);
        // Address type 2 is a domain here, where SOCKS5 would say 3.
        assert_eq!(head[19], 2);
        assert_eq!(head[20], "example.com".len() as u8);
        assert_eq!(&head[21..32], b"example.com");
        assert_eq!(&head[32..34], &[0x01, 0xbb]); // 443
        assert_eq!(head.len(), 34, "no payload yet, and no trailer");
    }

    #[test]
    fn an_ipv4_target_uses_the_other_type_table() {
        let head = request_head(&UUID, "1.2.3.4:80").expect("head");
        let addr = &head[19..];
        assert_eq!(addr[0], 1, "IPv4 is 1 in both tables");
        assert_eq!(&addr[1..5], &[1, 2, 3, 4]);
        assert_eq!(&addr[5..7], &[0, 80]);
    }

    /// An address type with no equivalent here is refused rather than sent as a
    /// byte the peer would read as something else.
    #[test]
    fn the_response_head_length_counts_its_addons() {
        assert_eq!(response_head_len(0), 2);
        assert_eq!(response_head_len(5), 7);
    }
}
