"""Per-core capability matrix — protocol, cipher and transport support.

Built from the actual cores (ShadowCore-Windows backend registry,
xray-core protocols, sing-box outbound types). Anything outside the
matrix reports UNSUPPORTED_BY_CORE honestly — no guessing.
"""

from __future__ import annotations

from ..models import (Node, PROTO_SS, PROTO_SSR, PROTO_VMESS, PROTO_VLESS,
                      PROTO_TROJAN, PROTO_HYSTERIA, PROTO_HYSTERIA2,
                      PROTO_TUIC, PROTO_WIREGUARD, PROTO_SNELL,
                      PROTO_SOCKS5, PROTO_HTTP, PROTO_DIRECT)

# ShadowCore AEAD ciphers (core/src/cipher.rs dispatch table)
SHADOWCORE_SS_METHODS = {
    "aes-128-gcm", "aes-256-gcm",
    "chacha20-ietf-poly1305", "chacha20-poly1305",
    "xchacha20-ietf-poly1305", "sodium-aes-256-gcm",
    "2022-blake3-aes-128-gcm", "2022-blake3-aes-256-gcm",
    "2022-blake3-chacha20-poly1305", "aegis-128l", "aegis-256",
}
# xray AEAD (shadowsocks outbound)
XRAY_SS_METHODS = {
    "aes-128-gcm", "aes-256-gcm", "chacha20-ietf-poly1305",
    "xchacha20-ietf-poly1305", "aes-128-ccm", "aes-256-ccm",
    "2022-blake3-aes-128-gcm", "2022-blake3-aes-256-gcm",
    "2022-blake3-chacha20-poly1305", "none", "plain",
}
SINGBOX_SS_METHODS = {
    "aes-128-gcm", "aes-256-gcm", "chacha20-ietf-poly1305",
    "xchacha20-ietf-poly1305", "aes-128-cfb", "aes-192-cfb",
    "aes-256-cfb", "aes-128-ctr", "aes-192-ctr", "aes-256-ctr",
    "chacha20", "chacha20-ietf", "rc4-md5",
    "2022-blake3-aes-128-gcm", "2022-blake3-aes-256-gcm",
    "2022-blake3-chacha20-poly1305", "none",
}

_PROTOCOLS: dict[str, set[str]] = {
    "shadowcore": {PROTO_SS, PROTO_SSR, PROTO_VMESS, PROTO_VLESS,
                   PROTO_TROJAN, PROTO_HYSTERIA, PROTO_HYSTERIA2,
                   PROTO_TUIC, PROTO_WIREGUARD, PROTO_SNELL,
                   PROTO_SOCKS5, PROTO_HTTP, PROTO_DIRECT},
    "xray": {PROTO_SS, PROTO_VMESS, PROTO_VLESS, PROTO_TROJAN,
             PROTO_WIREGUARD, PROTO_SOCKS5, PROTO_HTTP, PROTO_DIRECT},
    "sing-box": {PROTO_SS, PROTO_VMESS, PROTO_VLESS, PROTO_TROJAN,
                 PROTO_HYSTERIA, PROTO_HYSTERIA2, PROTO_TUIC,
                 PROTO_WIREGUARD, PROTO_SNELL, PROTO_SOCKS5,
                 PROTO_HTTP, PROTO_DIRECT},
}

# transports each core can speak below the proxy protocol
_TRANSPORTS: dict[str, set[str]] = {
    "shadowcore": {"tcp", "ws", "httpupgrade", "h2", "http", "grpc",
                   "xhttp", "mkcp", "quic"},
    "xray": {"tcp", "ws", "grpc", "h2", "httpupgrade", "xhttp", "mkcp"},
    "sing-box": {"tcp", "ws", "grpc", "h2", "httpupgrade", "quic"},
}

_SS_METHODS = {"shadowcore": SHADOWCORE_SS_METHODS,
               "xray": XRAY_SS_METHODS,
               "sing-box": SINGBOX_SS_METHODS}


def supports(core: str, node: Node) -> tuple[bool, str]:
    """(supported, reason-if-not). Reasons are stable strings."""
    if node.status == "parse_error":
        return False, "node_parse_error"
    if node.status == "unsupported" or node.protocol.startswith("unknown"):
        return False, "protocol_unknown_to_harness"
    if node.protocol not in _PROTOCOLS.get(core, set()):
        return False, f"protocol_not_in_{core}"
    if node.protocol == PROTO_SS and node.method:
        m = node.method.lower()
        if m not in _SS_METHODS.get(core, set()):
            return False, f"cipher_not_in_{core}:{m}"
    if node.transport.network not in _TRANSPORTS.get(core, set()):
        return False, f"transport_not_in_{core}:{node.transport.network}"
    if node.tls.reality_public_key and core == "shadowcore":
        return False, "reality_not_in_shadowcore"
    if node.plugin and core == "xray":
        return False, "ss_plugin_not_in_xray"
    return True, ""
