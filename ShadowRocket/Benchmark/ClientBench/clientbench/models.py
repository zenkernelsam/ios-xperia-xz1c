"""Normalized node / subscription / result models.

The Node model is the single normalized shape every adapter consumes.
Secret material (passwords, uuids, psk, private keys) is stored in Secret
wrappers: it feeds the canonical hash (as digests) and the per-run config
file (via .reveal()), but the public dict only carries digests.
"""

from __future__ import annotations

import time
from dataclasses import dataclass, field
from typing import Any

from .canonical import canonical, canonical_hash
from .secrets import Secret

# Protocol families the harness knows about. Anything else is preserved as
# an `unsupported` node (never silently dropped).
PROTO_SS = "ss"
PROTO_SSR = "ssr"
PROTO_VMESS = "vmess"
PROTO_VLESS = "vless"
PROTO_TROJAN = "trojan"
PROTO_HYSTERIA = "hysteria"
PROTO_HYSTERIA2 = "hysteria2"
PROTO_TUIC = "tuic"
PROTO_WIREGUARD = "wireguard"
PROTO_SNELL = "snell"
PROTO_SOCKS5 = "socks5"
PROTO_HTTP = "http"
PROTO_DIRECT = "direct"   # synthetic control node, never from a subscription

KNOWN_PROTOCOLS = {
    PROTO_SS, PROTO_SSR, PROTO_VMESS, PROTO_VLESS, PROTO_TROJAN,
    PROTO_HYSTERIA, PROTO_HYSTERIA2, PROTO_TUIC, PROTO_WIREGUARD,
    PROTO_SNELL, PROTO_SOCKS5, PROTO_HTTP, PROTO_DIRECT,
}

# protocols whose transport is UDP-based
UDP_PROTOCOLS = {PROTO_SS, PROTO_SSR, PROTO_TROJAN, PROTO_VMESS, PROTO_VLESS,
                 PROTO_HYSTERIA, PROTO_HYSTERIA2, PROTO_TUIC, PROTO_WIREGUARD,
                 PROTO_SNELL, PROTO_SOCKS5}
QUIC_PROTOCOLS = {PROTO_HYSTERIA, PROTO_HYSTERIA2, PROTO_TUIC}

CORES = ("shadowcore", "xray", "sing-box")


@dataclass
class SourceRef:
    subscription_id: str
    index: int            # position inside the subscription document
    format: str           # uri-list | clash | sing-box | raw-line

    def public(self) -> dict:
        return {"subscription_id": self.subscription_id, "index": self.index,
                "format": self.format}


@dataclass
class TLSConf:
    enabled: bool = False
    sni: str = ""
    alpn: list[str] = field(default_factory=list)
    allow_insecure: bool = False
    fingerprint: str = ""            # utls fingerprint name
    reality_public_key: str = ""     # vless reality
    reality_short_id: str = ""
    ech: str = ""

    def public(self) -> dict:
        return {"enabled": self.enabled, "sni": self.sni, "alpn": list(self.alpn),
                "allow_insecure": self.allow_insecure, "fingerprint": self.fingerprint,
                "reality": bool(self.reality_public_key), "ech": bool(self.ech)}


@dataclass
class Transport:
    """Underlying transport below the proxy protocol."""
    network: str = "tcp"   # tcp|ws|grpc|h2|httpupgrade|xhttp|mkcp|quic|http
    path: str = ""
    host: str = ""
    service_name: str = ""          # grpc
    headers: dict = field(default_factory=dict)
    params: dict = field(default_factory=dict)   # mode, security, etc.

    def public(self) -> dict:
        out = {"network": self.network, "path": self.path, "host": self.host,
               "service_name": self.service_name, "headers": dict(self.headers)}
        out.update(self.params)
        return out


@dataclass
class Node:
    protocol: str                    # normalized protocol or "unknown:<scheme>"
    address: str
    port: int
    name: str = ""
    user: Secret = field(default_factory=Secret)        # username / tuic uuid part
    password: Secret = field(default_factory=Secret)    # password / psk
    uuid: Secret = field(default_factory=Secret)        # vmess/vless/tuic id
    method: str = ""                 # ss cipher
    alter_id: str = ""               # vmess legacy aid
    encryption: str = ""             # vless encryption field ("none")
    flow: str = ""                   # vless xtls flow
    proto: str = ""                  # ssr protocol plugin
    obfs: str = ""                   # ssr obfs / ss plugin / hysteria obfs
    obfs_param: str = ""
    proto_param: str = ""
    plugin: str = ""                 # ss plugin name (obfs-local, v2ray-plugin)
    plugin_opts: str = ""
    udp: bool | None = None          # None = unknown
    congestion_control: str = ""     # tuic
    version: str = ""                # snell/hysteria versions
    extra_auth: dict = field(default_factory=dict)  # wireguard keys, hy auth
    tls: TLSConf = field(default_factory=TLSConf)
    transport: Transport = field(default_factory=Transport)
    sources: list[SourceRef] = field(default_factory=list)
    warnings: list[str] = field(default_factory=list)
    status: str = "ok"               # ok | unsupported | parse_error
    raw_scheme: str = ""
    synthetic: bool = False          # locally generated control/fixture node
    extras: dict = field(default_factory=dict)   # unparsed/unknown params kept
    node_id: str = ""
    canonical_hash: str = ""

    # ---- hashing / serialization ------------------------------------
    def _canonical_obj(self) -> dict:
        return {
            "protocol": self.protocol, "address": self.address.lower(),
            "port": self.port, "user": self.user, "password": self.password,
            "uuid": self.uuid, "method": self.method.lower(),
            "alter_id": self.alter_id, "encryption": self.encryption,
            "flow": self.flow, "proto": self.proto, "obfs": self.obfs,
            "obfs_param": self.obfs_param, "proto_param": self.proto_param,
            "plugin": self.plugin, "plugin_opts": self.plugin_opts,
            "congestion_control": self.congestion_control,
            "version": self.version,
            "extra_auth": self.extra_auth,
            "tls": self.tls.public(), "transport": self.transport.public(),
            "extras": self.extras,
        }

    def finalize(self) -> "Node":
        """Compute canonical hash + stable node_id. Call after construction."""
        obj = self._canonical_obj()
        self.canonical_hash = canonical_hash(obj)
        self.node_id = f"{self.protocol[:10]}-{self.canonical_hash[:14]}"
        return self

    def public(self) -> dict:
        """JSON-safe view: secrets become digests, never plaintext."""
        return {
            "node_id": self.node_id,
            "protocol": self.protocol,
            "raw_scheme": self.raw_scheme,
            "name": self.name,
            "address": self.address,
            "port": self.port,
            "user_sha256": self.user.digest() if self.user else None,
            "password_sha256": self.password.digest() if self.password else None,
            "uuid_sha256": self.uuid.digest() if self.uuid else None,
            "method": self.method,
            "alter_id": self.alter_id,
            "encryption": self.encryption,
            "flow": self.flow,
            "proto": self.proto,
            "obfs": self.obfs,
            "obfs_param_sha256": canonical_hash(self.obfs_param) if self.obfs_param else None,
            "proto_param_sha256": canonical_hash(self.proto_param) if self.proto_param else None,
            "plugin": self.plugin,
            "udp": self.udp,
            "quic_capable": self.protocol in QUIC_PROTOCOLS or self.transport.network == "quic",
            "udp_capable": self.udp if self.udp is not None else self.protocol in UDP_PROTOCOLS,
            "congestion_control": self.congestion_control,
            "version": self.version,
            "tls": self.tls.public(),
            "transport": self.transport.public(),
            "sources": [s.public() for s in self.sources],
            "warnings": list(self.warnings),
            "status": self.status,
            "synthetic": self.synthetic,
            "extras": {k: v for k, v in self.extras.items()},
            "canonical_hash": self.canonical_hash,
        }


@dataclass
class Subscription:
    """Fetch + parse provenance. The URL itself never enters artifacts."""
    subscription_id: str
    url_sha256: str
    masked_host: str
    fetched_at: str
    http_status: int | None
    content_sha256: str
    node_count: int = 0
    unsupported_count: int = 0
    source: str = "url"              # url | env | secrets-file | file
    fetch_ms: float | None = None
    # masked final URL after redirects — set only when it differs from
    # the requested masked URL (cross-host redirect evidence)
    final_url_masked: str | None = None
    warnings: list[str] = field(default_factory=list)

    def public(self) -> dict:
        return {
            "subscription_id": self.subscription_id,
            "url_sha256": self.url_sha256,
            "masked_host": self.masked_host,
            "fetched_at": self.fetched_at,
            "http_status": self.http_status,
            "content_sha256": self.content_sha256,
            "node_count": self.node_count,
            "unsupported_count": self.unsupported_count,
            "source": self.source,
            "fetch_ms": self.fetch_ms,
            "final_url_masked": self.final_url_masked,
            "warnings": list(self.warnings),
        }


def utc_now_iso() -> str:
    return time.strftime("%Y-%m-%dT%H:%M:%S", time.gmtime()) + f".{int(time.time()*1000)%1000:03d}Z"


def empty_cell() -> dict:
    """A cells.jsonl record skeleton — every key present, nulls honest."""
    return {
        "run_id": None, "subscription_id": None, "node_id": None,
        "node_protocol": None, "core": None, "test": None,
        "direction": "na", "concurrency": 1, "attempt": 1, "warmup": False,
        "started_at": None, "duration_ms": None, "bytes": 0,
        "ttfb_ms": None, "throughput_mbps": None, "latency_ms": None,
        "jitter_ms": None, "packet_loss": None,
        "cpu_ms": None, "rss_bytes": None, "peak_rss_bytes": None,
        "handles": None, "connections": None,
        "status": None, "error_class": None, "exit_code": None,
        "config_hash": None, "log_path": None,
        # --- performance-observation extension ---
        "root_pid": None, "descendant_pids": [],
        "core_version": None, "node_hash": None, "endpoint": None,
        "startup_ms": None, "socks_ready_ms": None, "teardown_ms": None,
        "user_cpu_ms": None, "kernel_cpu_ms": None, "total_cpu_ms": None,
        "cpu_seconds_per_gib": None,
        "idle_rss_bytes": None, "steady_rss_bytes": None,
        "peak_private_bytes": None,
        "thread_count": None, "handle_count": None, "connection_count": None,
        "reconnect_count": None, "orphan_process_count": None,
        "all_descendants_exited": None,
        # normalized metrics (null when not computable)
        "peak_rss_per_connection": None,
        "steady_rss_delta_from_idle": None,
        "throughput_per_cpu_second": None,
        "bytes_per_handle": None, "bytes_per_thread": None,
        "startup_ms_to_socks_ready": None, "cleanup_ms": None,
        "measurement_limitation": None,
        "comparison_class": None,
        "http_status": None, "connect_ms": None, "tls_ms": None,
        "socks_method": None, "socks_reply": None,
        "proxy_confirmation": None, "detail": None,
    }
