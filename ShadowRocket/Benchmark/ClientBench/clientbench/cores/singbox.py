"""sing-box adapter — `sing-box run -c config.json` (+ `check -c` validator)."""

from __future__ import annotations

from pathlib import Path

from ..canonical import json_hash
from ..models import (Node, PROTO_SS, PROTO_VMESS, PROTO_VLESS,
                      PROTO_TROJAN, PROTO_HYSTERIA, PROTO_HYSTERIA2,
                      PROTO_TUIC, PROTO_WIREGUARD, PROTO_SNELL,
                      PROTO_SOCKS5, PROTO_HTTP, PROTO_DIRECT)
from ..secrets import Redactor
from .base import CoreAdapter, PreparedCore, dumps_pretty


def _int(v, default=0):
    try:
        return int(str(v).strip())
    except (TypeError, ValueError):
        return default


def _tls(node: Node) -> dict | None:
    if not (node.tls.enabled or node.tls.reality_public_key):
        return None
    t: dict = {"enabled": True,
               "server_name": node.tls.sni or node.address,
               "insecure": node.tls.allow_insecure}
    if node.tls.alpn:
        t["alpn"] = node.tls.alpn
    if node.tls.fingerprint:
        t["utls"] = {"enabled": True, "fingerprint": node.tls.fingerprint}
    if node.tls.reality_public_key:
        t["reality"] = {"enabled": True,
                        "public_key": node.tls.reality_public_key,
                        "short_id": node.tls.reality_short_id}
    return t


def _transport(node: Node) -> dict | None:
    tr = node.transport
    if tr.network in ("tcp", ""):
        return None
    if tr.network == "ws":
        out = {"type": "ws", "path": tr.path or "/"}
        headers = dict(tr.headers)
        if tr.host:
            headers.setdefault("Host", tr.host)
        if headers:
            out["headers"] = headers
        return out
    if tr.network == "grpc":
        return {"type": "grpc", "service_name": tr.service_name or tr.path}
    if tr.network == "h2":
        return {"type": "http", "host": [tr.host] if tr.host else [],
                "path": tr.path or "/"}
    if tr.network == "httpupgrade":
        return {"type": "httpupgrade", "path": tr.path or "/",
                "host": tr.host or ""}
    if tr.network == "quic":
        return {"type": "quic"}
    return None


def _outbound(node: Node) -> dict:
    p = node.protocol
    if p == PROTO_DIRECT:
        return {"type": "direct", "tag": "out"}
    base = {"server": node.address, "server_port": node.port}
    tls = _tls(node)
    tr = _transport(node)
    if p == PROTO_SS:
        out = {**base, "type": "shadowsocks",
               "method": node.method or "aes-256-gcm",
               "password": node.password.reveal()}
        if node.plugin:
            out["plugin"] = node.plugin
            out["plugin_opts"] = node.plugin_opts
        return out
    if p == PROTO_VMESS:
        out = {**base, "type": "vmess", "uuid": node.uuid.reveal(),
               "security": node.method or "auto",
               "alter_id": _int(node.alter_id)}
    elif p == PROTO_VLESS:
        out = {**base, "type": "vless", "uuid": node.uuid.reveal()}
        if node.flow:
            out["flow"] = node.flow
    elif p == PROTO_TROJAN:
        out = {**base, "type": "trojan", "password": node.password.reveal()}
    elif p == PROTO_HYSTERIA:
        out = {**base, "type": "hysteria",
               "auth_str": node.password.reveal()}
        if node.extra_auth.get("upmbps"):
            out["up_mbps"] = _int(node.extra_auth["upmbps"])
        if node.extra_auth.get("downmbps"):
            out["down_mbps"] = _int(node.extra_auth["downmbps"])
        if node.obfs:
            out["obfs"] = node.obfs
    elif p == PROTO_HYSTERIA2:
        out = {**base, "type": "hysteria2",
               "password": node.password.reveal()}
        if node.obfs:
            out["obfs"] = {"type": node.obfs,
                           "password": node.obfs_param}
    elif p == PROTO_TUIC:
        out = {**base, "type": "tuic", "uuid": node.uuid.reveal(),
               "password": node.password.reveal()}
        if node.congestion_control:
            out["congestion_control"] = node.congestion_control
        if node.extra_auth.get("udp_relay_mode"):
            out["udp_relay_mode"] = node.extra_auth["udp_relay_mode"]
    elif p == PROTO_WIREGUARD:
        addrs = [a.strip() for a in (node.extra_auth.get("address") or "").split(",")
                 if a.strip()]
        reserved = node.extra_auth.get("reserved", "")
        res = [int(x) for x in reserved.split(",") if x.strip().lstrip("-").isdigit()]
        return {**base, "type": "wireguard",
                "local_address": addrs or ["10.0.0.2/32"],
                "private_key": (node.extra_auth.get("private_key").reveal()
                                if node.extra_auth.get("private_key") else ""),
                "peer_public_key": node.extra_auth.get("public_key", ""),
                "reserved": res,
                "mtu": _int(node.extra_auth.get("mtu"), 1420)}
    elif p == PROTO_SNELL:
        return {**base, "type": "snell", "psk": node.password.reveal(),
                "version": _int(node.version, 3)}
    elif p == PROTO_SOCKS5:
        return {**base, "type": "socks", "version": "5",
                "username": node.user.reveal(),
                "password": node.password.reveal()}
    elif p == PROTO_HTTP:
        out = {**base, "type": "http",
               "username": node.user.reveal(),
               "password": node.password.reveal()}
        if tls:
            out["tls"] = tls
        return out
    else:
        raise ValueError(f"no sing-box mapping for {p}")

    if tls:
        out["tls"] = tls
    elif p in (PROTO_TUIC, PROTO_HYSTERIA, PROTO_HYSTERIA2):
        # QUIC-family protocols are TLS-by-definition; force the block even
        # when the source node forgot to mark it.
        out["tls"] = {"enabled": True,
                      "server_name": node.tls.sni or node.address,
                      "alpn": node.tls.alpn or (["h3"] if p == PROTO_TUIC else [])}
    if tr:
        out["transport"] = tr
    return out


class SingBoxAdapter(CoreAdapter):
    name = "sing-box"
    inbound_auth = True

    def _version_argv(self) -> list[str]:
        return [str(self.bin_path), "version"]

    def validate_argv(self, config_path: Path) -> list[str] | None:
        return [str(self.bin_path), "check", "-c", str(config_path)]

    def build(self, node: Node, socks_port: int, socks_user: str,
              socks_pass: str, redactor: Redactor) -> PreparedCore:
        cfg = {
            "log": {"level": "warn", "timestamp": True},
            "inbounds": [{
                "type": "socks", "tag": "in",
                "listen": "127.0.0.1", "listen_port": socks_port,
                "users": [{"username": socks_user,
                           "password": socks_pass}],
            }],
            "outbounds": [_outbound(node)],
        }
        text = dumps_pretty(cfg)
        return PreparedCore(
            argv=[str(self.bin_path), "run", "-c", "sing-box.json"],
            config_text=text, config_filename="sing-box.json",
            config_redacted=redactor.redact_obj(cfg),
            config_hash=json_hash(text),
            socks_host="127.0.0.1", socks_port=socks_port,
            socks_user=socks_user, socks_pass=socks_pass,
            auth_required=True)
