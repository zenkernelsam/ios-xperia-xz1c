"""sing-box JSON document parser — reads top-level ``outbounds``."""

from __future__ import annotations

from ..models import (Node, TLSConf, Transport, PROTO_SS, PROTO_VMESS,
                      PROTO_VLESS, PROTO_TROJAN, PROTO_HYSTERIA,
                      PROTO_HYSTERIA2, PROTO_TUIC, PROTO_WIREGUARD,
                      PROTO_SNELL, PROTO_SOCKS5, PROTO_HTTP)
from ..secrets import Secret
from .clash import _s, _b, _port

_TYPE_MAP = {
    "shadowsocks": PROTO_SS, "ss": PROTO_SS,
    "vmess": PROTO_VMESS, "vless": PROTO_VLESS, "trojan": PROTO_TROJAN,
    "hysteria": PROTO_HYSTERIA, "hysteria2": PROTO_HYSTERIA2,
    "tuic": PROTO_TUIC, "wireguard": PROTO_WIREGUARD, "snell": PROTO_SNELL,
    "socks": PROTO_SOCKS5, "socks5": PROTO_SOCKS5, "http": PROTO_HTTP,
}


def _tls(t: dict) -> TLSConf:
    tls = TLSConf(enabled=_b(t.get("enabled")),
                  sni=_s(t.get("server_name")),
                  allow_insecure=_b(t.get("insecure")),
                  alpn=[str(a) for a in (t.get("alpn") or [])])
    utls = t.get("utls") or {}
    tls.fingerprint = _s(utls.get("fingerprint"))
    reality = t.get("reality") or {}
    if reality.get("enabled"):
        tls.reality_public_key = _s(reality.get("public_key"))
        tls.reality_short_id = _s(reality.get("short_id"))
        tls.enabled = True
    return tls


def _transport(tr: dict, w: list) -> Transport:
    typ = _s(tr.get("type") or "tcp")
    t = Transport(network={"ws": "ws", "websocket": "ws", "grpc": "grpc",
                           "http": "h2", "h2": "h2", "httpupgrade": "httpupgrade",
                           "quic": "quic", "tcp": "tcp"}.get(typ, typ))
    t.path = _s(tr.get("path"))
    t.host = _s(tr.get("host"))
    if isinstance(tr.get("host"), list):
        t.host = _s(tr["host"][0]) if tr["host"] else ""
    t.service_name = _s(tr.get("service_name"))
    headers = tr.get("headers") or {}
    if isinstance(headers, dict):
        t.headers.update({str(k): _s(v) for k, v in headers.items()})
    if tr.get("type") and typ not in ("ws", "websocket", "grpc", "http", "h2",
                                      "httpupgrade", "quic", "tcp"):
        w.append(f"singbox_transport:{typ}")
    return t


def parse_outbound(o: dict, warnings: list) -> Node:
    w: list = []
    typ = _s(o.get("type")).lower()
    proto = _TYPE_MAP.get(typ)
    if proto is None:
        n = Node(protocol=f"unknown:{typ or '?'}", address=_s(o.get("server")),
                 port=_port(o.get("server_port"), w), name=_s(o.get("tag")),
                 status="unsupported", raw_scheme=typ or "?")
        n.warnings.append("unsupported_singbox_type")
        return n
    node = Node(protocol=proto, name=_s(o.get("tag")),
                address=_s(o.get("server")), raw_scheme=typ,
                port=_port(o.get("server_port"), w))

    tls_obj = o.get("tls") or {}
    node.tls = _tls(tls_obj if isinstance(tls_obj, dict) else {})
    tr = o.get("transport")
    if isinstance(tr, dict):
        node.transport = _transport(tr, w)

    if proto == PROTO_SS:
        node.method = _s(o.get("method"))
        node.password = Secret(_s(o.get("password")))
        node.plugin = _s(o.get("plugin"))
        node.plugin_opts = _s(o.get("plugin_opts"))
        node.udp = _b(o.get("udp_over_tcp", True)) or None
    elif proto == PROTO_VMESS:
        node.uuid = Secret(_s(o.get("uuid")))
        node.alter_id = _s(o.get("alter_id") if o.get("alter_id") is not None else "0")
        node.method = _s(o.get("security"))
        node.udp = True
    elif proto == PROTO_VLESS:
        node.uuid = Secret(_s(o.get("uuid")))
        node.flow = _s(o.get("flow"))
        node.udp = True
    elif proto == PROTO_TROJAN:
        node.password = Secret(_s(o.get("password")))
        node.tls.enabled = True
        node.udp = True
    elif proto == PROTO_HYSTERIA:
        node.password = Secret(_s(o.get("auth_str") or o.get("password")))
        node.obfs = _s(o.get("obfs"))
        node.extra_auth["upmbps"] = _s(o.get("up_mbps"))
        node.extra_auth["downmbps"] = _s(o.get("down_mbps"))
        node.udp = True
    elif proto == PROTO_HYSTERIA2:
        node.password = Secret(_s(o.get("password")))
        obfs = o.get("obfs") or {}
        if isinstance(obfs, dict):
            node.obfs = _s(obfs.get("type"))
            node.obfs_param = _s(obfs.get("password"))
        node.udp = True
    elif proto == PROTO_TUIC:
        node.uuid = Secret(_s(o.get("uuid")))
        node.password = Secret(_s(o.get("password")))
        node.congestion_control = _s(o.get("congestion_control"))
        node.extra_auth["udp_relay_mode"] = _s(o.get("udp_relay_mode"))
        node.udp = True
    elif proto == PROTO_WIREGUARD:
        node.extra_auth["private_key"] = Secret(_s(o.get("private_key")))
        node.extra_auth["public_key"] = _s(o.get("peer_public_key"))
        addrs = o.get("local_address") or []
        node.extra_auth["address"] = ",".join(_s(a) for a in addrs)
        node.extra_auth["mtu"] = _s(o.get("mtu"))
        node.extra_auth["reserved"] = _s(o.get("reserved"))
        node.udp = True
    elif proto == PROTO_SNELL:
        node.password = Secret(_s(o.get("psk")))
        node.version = _s(o.get("version"))
    elif proto == PROTO_SOCKS5:
        node.user = Secret(_s(o.get("username")))
        node.password = Secret(_s(o.get("password")))
        node.udp = _b(o.get("udp_over_tcp", False)) or None
    elif proto == PROTO_HTTP:
        node.user = Secret(_s(o.get("username")))
        node.password = Secret(_s(o.get("password")))

    node.warnings.extend(w)
    return node


def parse_document(doc: dict, warnings: list) -> list[Node]:
    outbounds = doc.get("outbounds")
    if not isinstance(outbounds, list):
        warnings.append("singbox_no_outbounds")
        return []
    nodes: list[Node] = []
    for o in outbounds:
        if not isinstance(o, dict):
            warnings.append("singbox_outbound_not_dict")
            continue
        # skip non-server outbounds (direct/block/dns/selectors)
        if _s(o.get("type")).lower() in ("direct", "block", "dns", "selector",
                                        "urltest", "url-test"):
            continue
        nodes.append(parse_outbound(o, warnings))
    return nodes
