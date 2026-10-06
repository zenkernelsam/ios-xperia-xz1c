"""ShadowCore-Windows adapter (Rust kernel).

Config:  ``{"listen":"127.0.0.1:PORT","servers":[<DLWServer>]}``
Launch:  ``shadowcore.exe -config <path>``

Inbound is a single mixed SOCKS5+HTTP listener. It never asks loopback
peers for credentials (PacketTunnel behavior, inbound/mod.rs:1603), so
this adapter reports auth_required=False and the probes negotiate
no-auth — the random credentials are still generated and recorded as
unused for fairness with the other cores.
"""

from __future__ import annotations

import json
from pathlib import Path

from ..canonical import json_hash
from ..models import (Node, PROTO_SS, PROTO_SSR, PROTO_VMESS, PROTO_VLESS,
                      PROTO_TROJAN, PROTO_HYSTERIA, PROTO_HYSTERIA2,
                      PROTO_TUIC, PROTO_WIREGUARD, PROTO_SNELL,
                      PROTO_SOCKS5, PROTO_HTTP, PROTO_DIRECT)
from ..secrets import Redactor
from .base import CoreAdapter, PreparedCore, dumps_pretty

_TRANSPORT_TO_OBFS = {
    "tcp": "", "ws": "websocket", "httpupgrade": "httpupgrade",
    "h2": "h2", "http": "http", "grpc": "grpc", "xhttp": "xhttp",
    "mkcp": "mkcp", "quic": "quic",
}


def _plugin_param(opts: str) -> str:
    """`obfs=http;obfs-host=x` -> JSON dict string the kernel expects."""
    if not opts:
        return ""
    d: dict[str, str] = {}
    for part in opts.split(";"):
        if "=" in part:
            k, v = part.split("=", 1)
            d[k.strip()] = v.strip()
    return json.dumps(d, ensure_ascii=False) if d else opts


class ShadowCoreAdapter(CoreAdapter):
    name = "shadowcore"
    inbound_auth = False     # loopback clients are never authenticated

    def _version_argv(self) -> list[str]:
        return [str(self.bin_path), "-version"]

    def _server(self, node: Node) -> dict:
        s: dict = {}
        p = node.protocol
        if p == PROTO_DIRECT:
            return {"type": "direct"}
        if p == PROTO_SS:
            s = {"type": "Shadowsocks", "host": node.address, "port": node.port,
                 "password": node.password.reveal(), "method": node.method}
            if node.plugin:
                s["plugin"] = node.plugin
                pp = _plugin_param(node.plugin_opts)
                if pp:
                    s["pluginParam"] = pp
        elif p == PROTO_SSR:
            s = {"type": "ShadowsocksR", "host": node.address, "port": node.port,
                 "password": node.password.reveal(), "method": node.method,
                 "proto": node.proto, "obfs": node.obfs,
                 "proto_param": node.proto_param, "obfs_param": node.obfs_param}
        elif p in (PROTO_VMESS, PROTO_VLESS):
            s = {"type": "Vmess" if p == PROTO_VMESS else "VLESS",
                 "host": node.address, "port": node.port,
                 "password": node.uuid.reveal()}          # uuid in password
            if node.alter_id:
                s["alterId"] = node.alter_id
            if node.encryption:
                s["encryption"] = node.encryption
            if node.flow.startswith("xtls-rprx-vision"):
                s["xtls"] = 2
            elif node.flow.startswith("xtls-rprx"):
                s["xtls"] = 1
            if node.method:
                s["method"] = node.method
        elif p == PROTO_TROJAN:
            s = {"type": "Trojan", "host": node.address, "port": node.port,
                 "password": node.password.reveal()}
        elif p == PROTO_HYSTERIA:
            s = {"type": "Hysteria", "host": node.address, "port": node.port,
                 "password": node.password.reveal(), "obfs": node.obfs,
                 "obfs_param": node.obfs_param}
            if node.extra_auth.get("upmbps"):
                s["upmbps"] = node.extra_auth["upmbps"]
            if node.extra_auth.get("downmbps"):
                s["downmbps"] = node.extra_auth["downmbps"]
            if node.extra_auth.get("protocol"):
                s["proto"] = node.extra_auth["protocol"]
        elif p == PROTO_HYSTERIA2:
            s = {"type": "Hysteria2", "host": node.address, "port": node.port,
                 "password": node.password.reveal(), "obfs": node.obfs,
                 "obfs_param": node.obfs_param}
        elif p == PROTO_TUIC:
            s = {"type": "TUIC", "host": node.address, "port": node.port,
                 "user": node.uuid.reveal(), "password": node.password.reveal(),
                 "alpn": ",".join(node.tls.alpn) if node.tls.alpn else ""}
            if node.extra_auth.get("udp_relay_mode"):
                s["mode"] = node.extra_auth["udp_relay_mode"]
        elif p == PROTO_WIREGUARD:
            s = {"type": "WireGuard", "host": node.address, "port": node.port,
                 "publicKey": node.extra_auth.get("public_key", ""),
                 "privateKey": (node.extra_auth.get("private_key").reveal()
                                if node.extra_auth.get("private_key") else ""),
                 "ip": node.extra_auth.get("address", ""),
                 "dns": node.extra_auth.get("dns", ""),
                 "mtu": _int(node.extra_auth.get("mtu"), 0),
                 "reserved": node.extra_auth.get("reserved", "")}
        elif p == PROTO_SNELL:
            s = {"type": "Snell", "host": node.address, "port": node.port,
                 "password": node.password.reveal()}
            if node.version.isdigit():
                s["version"] = int(node.version)
            elif node.version:
                s["proto"] = node.version
        elif p == PROTO_SOCKS5:
            s = {"type": "Socks5", "host": node.address, "port": node.port,
                 "user": node.user.reveal(), "password": node.password.reveal()}
        elif p == PROTO_HTTP:
            s = {"type": "HTTPS" if node.tls.enabled else "HTTP",
                 "host": node.address, "port": node.port,
                 "user": node.user.reveal(), "password": node.password.reveal()}
        else:
            raise ValueError(f"no shadowcore mapping for {p}")

        # shared knobs
        obfs = _TRANSPORT_TO_OBFS.get(node.transport.network, "")
        if obfs:
            s["obfs"] = obfs
        if node.transport.path:
            s["path"] = node.transport.path
        if node.transport.host:
            s["peer"] = node.transport.host
        if node.tls.enabled and p in (PROTO_VMESS, PROTO_VLESS, PROTO_TROJAN,
                                      PROTO_SOCKS5, PROTO_HTTP):
            s["tls"] = True
        if node.tls.sni and node.tls.sni != node.address:
            s["sni"] = node.tls.sni
        if node.tls.allow_insecure:
            s["allowInsecure"] = True
        if node.tls.alpn and "alpn" not in s:
            s["alpn"] = ",".join(node.tls.alpn)
        if node.udp is not None:
            s["udp"] = 1 if node.udp else 0
        if node.name:
            s["title"] = node.name
        return s

    def build(self, node: Node, socks_port: int, socks_user: str,
              socks_pass: str, redactor: Redactor) -> PreparedCore:
        server = self._server(node)
        cfg = {"listen": f"127.0.0.1:{socks_port}", "servers": [server]}
        text = dumps_pretty(cfg)
        cfg_name = "shadowcore.json"
        work = None  # filled by runner workdir
        argv = [str(self.bin_path), "-config", cfg_name]
        limitations = ["inbound_auth_not_enforced_for_loopback"]
        return PreparedCore(
            argv=argv, config_text=text, config_filename=cfg_name,
            config_redacted=redactor.redact_obj(cfg),
            config_hash=json_hash(text),
            socks_host="127.0.0.1", socks_port=socks_port,
            socks_user=socks_user, socks_pass=socks_pass,
            auth_required=False, limitations=limitations)


def _int(v, default=0):
    try:
        return int(str(v).strip())
    except (TypeError, ValueError):
        return default
