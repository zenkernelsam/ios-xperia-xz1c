"""Xray-core adapter — `xray run -c config.json`.

SOCKS inbound enforces user/password auth, matching the benchmark spec.
"""

from __future__ import annotations

from pathlib import Path

from ..canonical import json_hash
from ..models import (Node, PROTO_SS, PROTO_VMESS, PROTO_VLESS,
                      PROTO_TROJAN, PROTO_WIREGUARD, PROTO_SOCKS5,
                      PROTO_HTTP, PROTO_DIRECT)
from ..secrets import Redactor
from .base import CoreAdapter, PreparedCore, dumps_pretty


def _int(v, default=0):
    try:
        return int(str(v).strip())
    except (TypeError, ValueError):
        return default


def _stream(node: Node) -> dict:
    """streamSettings for tls/reality + transport network."""
    out: dict = {"network": "tcp"}
    t = node.transport
    net = {"ws": "ws", "grpc": "grpc", "h2": "http", "http": "http",
           "httpupgrade": "httpupgrade", "xhttp": "xhttp",
           "mkcp": "kcp", "tcp": "tcp"}.get(t.network, "tcp")
    out["network"] = net
    if net == "ws":
        out["wsSettings"] = {"path": t.path or "/",
                             "headers": dict(t.headers)}
        if t.host:
            out["wsSettings"]["headers"].setdefault("Host", t.host)
    elif net == "grpc":
        out["grpcSettings"] = {"serviceName": t.service_name or t.path,
                               "multiMode": False}
    elif net == "http":
        out["httpSettings"] = {"path": t.path or "/",
                               "host": [t.host] if t.host else []}
    elif net == "httpupgrade":
        out["httpUpgradeSettings"] = {"path": t.path or "/",
                                      "host": t.host or ""}
    elif net == "xhttp":
        out["xhttpSettings"] = {"path": t.path or "/", "host": t.host or "",
                                "mode": "auto"}
    elif net == "kcp":
        out["kcpSettings"] = {"header": {"type": "none"}}
        if t.params.get("seed"):
            out["kcpSettings"]["seed"] = t.params["seed"]

    if node.tls.reality_public_key:
        out["security"] = "reality"
        out["realitySettings"] = {
            "serverName": node.tls.sni or node.address,
            "publicKey": node.tls.reality_public_key,
            "shortId": node.tls.reality_short_id,
            "fingerprint": node.tls.fingerprint or "chrome",
        }
    elif node.tls.enabled:
        out["security"] = "tls"
        tls = {"serverName": node.tls.sni or node.address,
               "allowInsecure": node.tls.allow_insecure}
        if node.tls.alpn:
            tls["alpn"] = node.tls.alpn
        if node.tls.fingerprint:
            tls["fingerprint"] = node.tls.fingerprint
        out["tlsSettings"] = tls
    else:
        out["security"] = "none"
    return out


def _outbound(node: Node) -> dict:
    p = node.protocol
    if p == PROTO_DIRECT:
        return {"protocol": "freedom", "tag": "out", "settings": {}}
    stream = _stream(node)
    if p == PROTO_SS:
        return {"protocol": "shadowsocks", "tag": "out",
                "settings": {"servers": [{
                    "address": node.address, "port": node.port,
                    "method": node.method or "aes-256-gcm",
                    "password": node.password.reveal(), "level": 0}]},
                "streamSettings": stream}
    if p == PROTO_VMESS:
        return {"protocol": "vmess", "tag": "out",
                "settings": {"vnext": [{
                    "address": node.address, "port": node.port,
                    "users": [{"id": node.uuid.reveal(),
                               "alterId": _int(node.alter_id),
                               "security": node.method or "auto"}]}]},
                "streamSettings": stream}
    if p == PROTO_VLESS:
        user = {"id": node.uuid.reveal(),
                "encryption": node.encryption or "none"}
        if node.flow:
            user["flow"] = node.flow
        return {"protocol": "vless", "tag": "out",
                "settings": {"vnext": [{
                    "address": node.address, "port": node.port,
                    "users": [user]}]},
                "streamSettings": stream}
    if p == PROTO_TROJAN:
        out = {"protocol": "trojan", "tag": "out",
               "settings": {"servers": [{
                   "address": node.address, "port": node.port,
                   "password": node.password.reveal()}]}}
        if node.tls.enabled or node.tls.reality_public_key:
            out["streamSettings"] = stream
        return out
    if p == PROTO_WIREGUARD:
        addrs = [a.strip() for a in (node.extra_auth.get("address") or "").split(",")
                 if a.strip()]
        reserved = node.extra_auth.get("reserved", "")
        res = [int(x) for x in reserved.split(",") if x.strip().lstrip("-").isdigit()]
        return {"protocol": "wireguard", "tag": "out",
                "settings": {
                    "secretKey": (node.extra_auth.get("private_key").reveal()
                                  if node.extra_auth.get("private_key") else ""),
                    "address": addrs,
                    "peers": [{"publicKey": node.extra_auth.get("public_key", ""),
                               "endpoint": f"{node.address}:{node.port}",
                               "allowedIPs": ["0.0.0.0/0", "::/0"],
                               "keepAlive": 25}],
                    "mtu": _int(node.extra_auth.get("mtu"), 1420),
                    "reserved": res}}
    if p == PROTO_SOCKS5:
        users = ([{"user": node.user.reveal(), "pass": node.password.reveal()}]
                 if node.user or node.password else [])
        return {"protocol": "socks", "tag": "out",
                "settings": {"servers": [{
                    "address": node.address, "port": node.port,
                    "users": users}]},
                "streamSettings": stream}
    if p == PROTO_HTTP:
        users = ([{"user": node.user.reveal(), "pass": node.password.reveal()}]
                 if node.user or node.password else [])
        return {"protocol": "http", "tag": "out",
                "settings": {"servers": [{
                    "address": node.address, "port": node.port,
                    "users": users}]},
                "streamSettings": stream}
    raise ValueError(f"no xray mapping for {p}")


class XrayAdapter(CoreAdapter):
    name = "xray"
    inbound_auth = True

    def _version_argv(self) -> list[str]:
        return [str(self.bin_path), "version"]

    def validate_argv(self, config_path: Path) -> list[str] | None:
        return [str(self.bin_path), "run", "-test", "-c", str(config_path)]

    def build(self, node: Node, socks_port: int, socks_user: str,
              socks_pass: str, redactor: Redactor) -> PreparedCore:
        cfg = {
            "log": {"loglevel": "warning"},
            "inbounds": [{
                "tag": "socks-in", "protocol": "socks",
                "listen": "127.0.0.1", "port": socks_port,
                "settings": {"auth": "password",
                             "accounts": [{"user": socks_user,
                                           "pass": socks_pass}],
                             "udp": False, "timeout": 0},
                "sniffing": {"enabled": False},
            }],
            "outbounds": [_outbound(node)],
        }
        text = dumps_pretty(cfg)
        return PreparedCore(
            argv=[str(self.bin_path), "run", "-c", "xray.json"],
            config_text=text, config_filename="xray.json",
            config_redacted=redactor.redact_obj(cfg),
            config_hash=json_hash(text),
            socks_host="127.0.0.1", socks_port=socks_port,
            socks_user=socks_user, socks_pass=socks_pass,
            auth_required=True)
