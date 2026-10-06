"""Clash / mihomo document parser (YAML or the JSON encoding of the same).

Reads the top-level ``proxies`` list. Unknown types -> unsupported nodes.
"""

from __future__ import annotations

from ..models import (Node, TLSConf, Transport, PROTO_SS, PROTO_SSR,
                      PROTO_VMESS, PROTO_VLESS, PROTO_TROJAN, PROTO_HYSTERIA,
                      PROTO_HYSTERIA2, PROTO_TUIC, PROTO_WIREGUARD,
                      PROTO_SNELL, PROTO_SOCKS5, PROTO_HTTP)
from ..secrets import Secret


def _s(v) -> str:
    return "" if v is None else str(v)


def _b(v) -> bool:
    return v is True or (isinstance(v, str) and v.lower() in ("true", "1", "yes"))


def _port(v, w: list) -> int:
    try:
        n = int(str(v).strip())
        if 0 < n < 65536:
            return n
    except (ValueError, TypeError):
        pass
    w.append(f"invalid_port:{v!r}")
    return -1


def _transport(p: dict, w: list) -> Transport:
    net = _s(p.get("network") or "tcp")
    t = Transport(network={"ws": "ws", "websocket": "ws", "tcp": "tcp",
                           "grpc": "grpc", "h2": "h2", "http": "h2",
                           "httpupgrade": "httpupgrade", "xhttp": "xhttp",
                           "kcp": "mkcp", "mkcp": "mkcp", "quic": "quic"}.get(net, net))
    ws = p.get("ws-opts") or {}
    if t.network == "ws" and isinstance(ws, dict):
        t.path = _s(ws.get("path"))
        headers = ws.get("headers") or {}
        t.host = _s(headers.get("Host") or headers.get("host"))
        t.headers.update({str(k): _s(v) for k, v in headers.items()})
    grpc = p.get("grpc-opts") or {}
    if t.network == "grpc" and isinstance(grpc, dict):
        t.service_name = _s(grpc.get("grpc-service-name"))
    h2 = p.get("h2-opts") or {}
    if t.network == "h2" and isinstance(h2, dict):
        t.path = _s(h2.get("path"))
        hosts = h2.get("host") or []
        t.host = _s(hosts[0]) if isinstance(hosts, list) and hosts else _s(hosts)
    if net not in ("tcp", "ws", "websocket", "grpc", "h2", "http",
                   "httpupgrade", "xhttp", "kcp", "mkcp", "quic"):
        w.append(f"unknown_network:{net}")
    return t


def _tls(p: dict) -> TLSConf:
    skip = _b(p.get("skip-cert-verify"))
    alpn = p.get("alpn") or []
    if isinstance(alpn, str):
        alpn = [alpn]
    reality = p.get("reality-opts") or {}
    tls = TLSConf(enabled=_b(p.get("tls")),
                  sni=_s(p.get("servername") or p.get("sni")),
                  alpn=[str(a) for a in alpn],
                  allow_insecure=skip,
                  fingerprint=_s(p.get("client-fingerprint")))
    if isinstance(reality, dict) and reality:
        tls.reality_public_key = _s(reality.get("public-key"))
        tls.reality_short_id = _s(reality.get("short-id"))
        tls.enabled = True
    return tls


_TYPE_MAP = {
    "ss": PROTO_SS, "shadowsocks": PROTO_SS,
    "ssr": PROTO_SSR, "shadowsocksr": PROTO_SSR,
    "vmess": PROTO_VMESS, "vless": PROTO_VLESS, "trojan": PROTO_TROJAN,
    "hysteria": PROTO_HYSTERIA, "hysteria2": PROTO_HYSTERIA2, "hy2": PROTO_HYSTERIA2,
    "tuic": PROTO_TUIC, "wireguard": PROTO_WIREGUARD, "wg": PROTO_WIREGUARD,
    "snell": PROTO_SNELL, "socks5": PROTO_SOCKS5, "socks": PROTO_SOCKS5,
    "http": PROTO_HTTP, "https": PROTO_HTTP,
}


def parse_proxy(p: dict, warnings: list) -> Node:
    w: list = []
    typ = _s(p.get("type")).lower()
    proto = _TYPE_MAP.get(typ)
    if proto is None:
        n = Node(protocol=f"unknown:{typ or '?'}", address=_s(p.get("server")),
                 port=_port(p.get("port"), w), name=_s(p.get("name")),
                 status="unsupported", raw_scheme=typ or "?")
        n.warnings.append("unsupported_clash_type")
        n.warnings.extend(w)
        return n

    node = Node(protocol=proto, name=_s(p.get("name")),
                address=_s(p.get("server") or p.get("host")),
                port=_port(p.get("port") or p.get("server_port"), w),
                raw_scheme=typ)

    if proto == PROTO_SS:
        node.method = _s(p.get("cipher"))
        node.password = Secret(_s(p.get("password")))
        node.plugin = _s(p.get("plugin"))
        opts = p.get("plugin-opts") or p.get("plugin_opts")
        if isinstance(opts, dict):
            node.plugin_opts = ";".join(f"{k}={v}" for k, v in opts.items())
        elif opts:
            node.plugin_opts = _s(opts)
        node.udp = _b(p.get("udp", True))
    elif proto == PROTO_SSR:
        node.method = _s(p.get("cipher"))
        node.password = Secret(_s(p.get("password")))
        node.proto = _s(p.get("protocol"))
        node.proto_param = _s(p.get("protocol-param"))
        node.obfs = _s(p.get("obfs"))
        node.obfs_param = _s(p.get("obfs-param"))
        node.udp = _b(p.get("udp", True))
    elif proto == PROTO_VMESS:
        node.uuid = Secret(_s(p.get("uuid")))
        node.alter_id = _s(p.get("alterId") if p.get("alterId") is not None else "0")
        node.method = _s(p.get("cipher") or "auto")
        node.tls = _tls(p)
        node.transport = _transport(p, w)
        node.udp = _b(p.get("udp", True))
    elif proto == PROTO_VLESS:
        node.uuid = Secret(_s(p.get("uuid")))
        node.flow = _s(p.get("flow"))
        node.encryption = _s(p.get("encryption"))
        node.tls = _tls(p)
        node.transport = _transport(p, w)
        node.udp = _b(p.get("udp", True))
    elif proto == PROTO_TROJAN:
        node.password = Secret(_s(p.get("password")))
        node.tls = _tls(p)
        node.tls.enabled = True
        if not node.tls.sni:
            node.tls.sni = node.address
        node.transport = _transport(p, w)
        node.udp = _b(p.get("udp", True))
    elif proto == PROTO_HYSTERIA:
        node.password = Secret(_s(p.get("auth_str") or p.get("auth-str")
                                  or p.get("auth") or p.get("password")))
        node.obfs = _s(p.get("obfs"))
        node.obfs_param = _s(p.get("obfs-param"))
        node.extra_auth["upmbps"] = _s(p.get("up"))
        node.extra_auth["downmbps"] = _s(p.get("down"))
        node.tls = TLSConf(enabled=True, sni=_s(p.get("sni")) or node.address,
                           allow_insecure=_b(p.get("skip-cert-verify")))
        node.udp = True
    elif proto == PROTO_HYSTERIA2:
        node.password = Secret(_s(p.get("password")))
        node.obfs = _s(p.get("obfs"))
        node.obfs_param = _s(p.get("obfs-password"))
        node.tls = TLSConf(enabled=True, sni=_s(p.get("sni")) or node.address,
                           allow_insecure=_b(p.get("skip-cert-verify")))
        node.udp = True
    elif proto == PROTO_TUIC:
        node.uuid = Secret(_s(p.get("uuid")))
        node.password = Secret(_s(p.get("password")))
        node.congestion_control = _s(p.get("congestion-controller"))
        node.extra_auth["udp_relay_mode"] = _s(p.get("udp-relay-mode"))
        node.tls = TLSConf(enabled=True, sni=_s(p.get("sni")) or node.address,
                           alpn=[str(a) for a in (p.get("alpn") or [])],
                           allow_insecure=_b(p.get("skip-cert-verify")))
        node.udp = True
    elif proto == PROTO_WIREGUARD:
        node.extra_auth["private_key"] = Secret(_s(p.get("private-key") or p.get("private_key")))
        node.extra_auth["public_key"] = _s(p.get("public-key") or p.get("public_key"))
        ip = p.get("ip")
        node.extra_auth["address"] = ",".join(
            [_s(ip)] if ip else [] + [_s(p.get("ipv6"))] if p.get("ipv6") else [])
        node.extra_auth["mtu"] = _s(p.get("mtu"))
        node.extra_auth["reserved"] = _s(p.get("reserved"))
        node.extra_auth["dns"] = ",".join(str(x) for x in (p.get("dns") or []))
        node.udp = True
    elif proto == PROTO_SNELL:
        node.password = Secret(_s(p.get("psk")))
        node.version = _s(p.get("version"))
        obfs_opts = p.get("obfs-opts") or {}
        if isinstance(obfs_opts, dict):
            node.obfs = _s(obfs_opts.get("mode"))
            node.obfs_param = _s(obfs_opts.get("host"))
        node.udp = _b(p.get("udp", False))
    elif proto == PROTO_SOCKS5:
        node.user = Secret(_s(p.get("username")))
        node.password = Secret(_s(p.get("password")))
        node.tls = _tls(p)
        node.udp = _b(p.get("udp", True))
    elif proto == PROTO_HTTP:
        node.user = Secret(_s(p.get("username")))
        node.password = Secret(_s(p.get("password")))
        node.tls = _tls(p)

    # anything left that we don't model is kept for the canonical hash
    known = {"name", "type", "server", "host", "port", "server_port", "cipher",
             "password", "uuid", "alterId", "protocol", "protocol-param",
             "obfs", "obfs-param", "plugin", "plugin-opts", "plugin_opts",
             "network", "ws-opts", "grpc-opts", "h2-opts", "tls", "servername",
             "sni", "alpn", "skip-cert-verify", "client-fingerprint",
             "reality-opts", "flow", "encryption", "udp", "auth_str",
             "auth-str", "auth", "up", "down", "obfs-password",
             "congestion-controller", "udp-relay-mode", "private-key",
             "private_key", "public-key", "public_key", "ip", "ipv6", "mtu",
             "reserved", "dns", "psk", "version", "obfs-opts", "username"}
    for k, v in p.items():
        if k not in known:
            node.extras[f"clash_{k}"] = v
    node.warnings.extend(w)
    return node


def parse_document(doc: dict, warnings: list) -> list[Node]:
    proxies = doc.get("proxies") or doc.get("Proxy") or []
    if not isinstance(proxies, list):
        warnings.append("clash_proxies_not_list")
        return []
    nodes: list[Node] = []
    for p in proxies:
        if not isinstance(p, dict):
            warnings.append("clash_proxy_not_dict")
            continue
        nodes.append(parse_proxy(p, warnings))
    return nodes
