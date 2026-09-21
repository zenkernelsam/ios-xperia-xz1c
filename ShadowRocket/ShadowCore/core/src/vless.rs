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

use crate::vmess::{addr_and_port, CMD_TCP};

/// VLESS numbers its own version, and it is not VMess's.
pub const VERSION: u8 = 0;

/// The request head `vlessStreamHandshake` writes: version, credential, the
/// addons block (empty here), the command, then the port and only then the address
/// type and address.
///
/// That order is not the one VMess uses, and it is not guessable from the VMess
/// layout: VLESS configures its address parser to put the port first. It was the
/// first thing an independent node rejected here, which is why the two halves come
/// back separated from the shared encoder rather than as one blob.
pub fn request_head(uuid: &[u8; 16], target: &str) -> Result<Vec<u8>, String> {
    request_head_with(uuid, target, CMD_TCP)
}

/// The same head with the command chosen: `Mux` is what asks a node for datagrams (`crate::xudp`), and
/// it is the only other command this kernel writes.
pub fn request_head_with(uuid: &[u8; 16], target: &str, command: u8) -> Result<Vec<u8>, String> {
    let mut out = Vec::with_capacity(1 + 16 + 1 + 1 + 2 + 32);
    out.push(VERSION);
    out.extend_from_slice(uuid);
    out.push(0); // the addons block is empty, which is what the length byte says
    out.push(command);
    // A mux request carries **no address**: the node reads the command and makes the destination up
    // (`net.DomainAddress("v1.mux.cool")` in `DecodeRequestHeader`), so what it reads next is the first
    // mux frame. Writing one here is not a harmless extra - the port's two bytes land where a frame's
    // metadata length is read, and the peer answers `invalid metalen 666`, which is exactly how this
    // was found.
    if command != crate::vmess::CMD_MUX {
        let (addr, port) = addr_and_port(target)?;
        out.extend_from_slice(&port);
        out.extend_from_slice(&addr);
    }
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

    /// The other command this head can carry: `Mux` is how a datagram flow and a mux session are asked
    /// for (`crate::xudp`, `crate::mux_pool`), and what it changes is more than one byte - a mux head
    /// carries **no address at all**, because the node makes the destination up from the command.
    ///
    /// That "no address" is not a detail: an address here puts the port's two bytes where the node reads
    /// the first mux frame's metadata length, and a peer answers `invalid metalen 666` and closes. This
    /// test is what pins the head, and it is the reason the interop section exists.
    #[test]
    fn a_datagram_head_carries_the_mux_command_and_no_address() {
        let head =
            request_head_with(&UUID, "v1.mux.cool:666", crate::vmess::CMD_MUX).expect("head");
        assert_eq!(head[18], crate::vmess::CMD_MUX);
        assert_eq!(
            head.len(),
            19,
            "the command is the last byte: nothing after it, not even a port"
        );
        assert_eq!(
            request_head(&UUID, "example.com:443").expect("head")[18],
            CMD_TCP,
            "and a connection's head is unchanged"
        );
    }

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
        let head = request_head(&UUID, "example.com:443").expect("head");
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
        let head = request_head(&UUID, "1.2.3.4:80").expect("head");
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
