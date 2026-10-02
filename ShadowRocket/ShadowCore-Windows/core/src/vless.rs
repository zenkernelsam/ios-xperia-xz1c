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
//! optional `VLESS_STREAM_set_enc_ctx` binding (VLESS Encryption, §6.2) lives in
//! `vless_stream.rs`/`vless_enc.rs` — the ticket handshake and record layer.

use crate::vmess::addr_and_port;

/// VLESS numbers its own version, and it is not VMess's.
pub const VERSION: u8 = 0;

/// UDP over TCP takes `cmd = 0x02` (`crate::vmess::CMD_UDP`) in the head,
/// then every datagram is `[len(2)][payload]` on the stream — the
/// destination lives in the head, so the packets carry no address of their
/// own.

/// `sub_1001D3B20`'s addons block: when the server's `xtls` int is nonzero
/// the head carries the `Flow` protobuf — `0A 10` + `xtls-rprx-vision` for
/// xtls 2, `0A 10` + `xtls-rprx-direct` otherwise (rodata `0x10055FFA6` /
/// `0x10055FFB8`, selected by `CMP W20, #2` at `0x1001D3C34`). Both blobs
/// are 18 bytes, which is why the addon length is always `0x12`.
pub fn flow_addons(xtls: u8) -> Vec<u8> {
    const VISION: &[u8] = b"xtls-rprx-vision";
    const DIRECT: &[u8] = b"xtls-rprx-direct";
    let name = if xtls == 2 { VISION } else { DIRECT };
    let mut a = Vec::with_capacity(2 + name.len());
    a.push(0x0A);
    a.push(name.len() as u8);
    a.extend_from_slice(name);
    a
}

/// The request head `vlessStreamHandshake` writes: version, credential, the
/// addons block, the command, then the port and only then the address
/// type and address.
///
/// That order is not the one VMess uses, and it is not guessable from the VMess
/// layout: VLESS configures its address parser to put the port first. It was the
/// first thing an independent node rejected here, which is why the two halves come
/// back separated from the shared encoder rather than as one blob.
pub fn request_head(uuid: &[u8; 16], cmd: u8, target: &str, xtls: u8) -> Result<Vec<u8>, String> {
    let (addr, port) = addr_and_port(target)?;
    let addons = if xtls != 0 {
        flow_addons(xtls)
    } else {
        Vec::new()
    };
    let mut out = Vec::with_capacity(1 + 16 + 1 + addons.len() + 1 + 2 + addr.len());
    out.push(VERSION);
    out.extend_from_slice(uuid);
    out.push(addons.len() as u8);
    out.extend_from_slice(&addons);
    out.push(cmd);
    out.extend_from_slice(&port);
    out.extend_from_slice(&addr);
    Ok(out)
}

/// The mux session's head: `sub_1001D3B20` with `a3 == 0` — command byte 3
/// (`v14 = 3`) and no `[port][atype][addr]` section. Each mux stream then
/// carries its own destination. The addons block still emits on xtls.
pub fn request_head_mux(uuid: &[u8; 16], xtls: u8) -> Vec<u8> {
    let addons = if xtls != 0 {
        flow_addons(xtls)
    } else {
        Vec::new()
    };
    let mut out = Vec::with_capacity(19 + addons.len());
    out.push(VERSION);
    out.extend_from_slice(uuid);
    out.push(addons.len() as u8);
    out.extend_from_slice(&addons);
    out.push(3);
    out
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
    use crate::vmess::CMD_TCP;

    const UUID: [u8; 16] = [
        0xde, 0x30, 0x5d, 0x54, 0x75, 0xb4, 0x43, 0x1b, 0xad, 0xb2, 0xeb, 0x6b, 0x9e, 0x54, 0x60,
        0x14,
    ];

    /// The head layout, asserted on bytes rather than through a lossy string: the
    /// port's 0xbb is not valid UTF-8 and a lossy conversion would move every
    /// offset after it. The port coming before the address type is the detail that
    /// an independent node rejected when it was the other way round.
    #[test]
    fn the_request_head_is_the_wire_layout() {
        let head = request_head(&UUID, CMD_TCP, "example.com:443", 0).expect("head");
        assert_eq!(head[0], VERSION);
        assert_eq!(&head[1..17], &UUID);
        assert_eq!(head[17], 0, "the addons block is empty");
        assert_eq!(head[18], CMD_TCP);
        assert_eq!(&head[19..21], &[0x01, 0xbb], "443, before the address");
        // Address type 2 is a domain here, where SOCKS5 would say 3.
        assert_eq!(head[21], 2);
        assert_eq!(head[22], "example.com".len() as u8);
        assert_eq!(&head[23..34], b"example.com");
        assert_eq!(head.len(), 34, "no payload yet, and no trailer");
    }

    #[test]
    fn an_ipv4_target_uses_the_other_type_table() {
        let head = request_head(&UUID, CMD_TCP, "1.2.3.4:80", 0).expect("head");
        assert_eq!(&head[19..21], &[0, 80]);
        let addr = &head[21..];
        assert_eq!(addr[0], 1, "IPv4 is 1 in both tables");
        assert_eq!(&addr[1..5], &[1, 2, 3, 4]);
    }

    /// An address type with no equivalent here is refused rather than sent as a
    /// byte the peer would read as something else.
    #[test]
    fn the_response_head_length_counts_its_addons() {
        assert_eq!(response_head_len(0), 2);
        assert_eq!(response_head_len(5), 7);
    }
}
