"""Per-scheme proxy URI parsers.

Every parser returns a Node (not finalized). Failures produce a Node with
status ``unsupported`` or ``parse_error`` — never an exception that kills
the pipeline. Unknown schemes become ``unknown:<scheme>`` nodes so the
inventory honestly counts them.
"""

from __future__ import annotations

import base64
import binascii
import json
import re
from urllib.parse import parse_qsl, unquote, urlparse

from ..models import (Node, PROTO_DIRECT, PROTO_HTTP, PROTO_HYSTERIA,
                      PROTO_HYSTERIA2, PROTO_SNELL, PROTO_SOCKS5, PROTO_SS,
                      PROTO_SSR, PROTO_TROJAN, PROTO_TUIC, PROTO_VLESS,
                      PROTO_VMESS, PROTO_WIREGUARD, TLSConf, Transport)
from ..secrets import Secret
from .decode import b64_line_decode

_SCHEME = re.compile(r"^([a-zA-Z][a-zA-Z0-9+.-]*)://(.*)$", re.S)
_TRUE = {"1", "true", "yes", "y"}


def _b64(s: str) -> str | None:
    return b64_line_decode(s)


def _qs(q: str) -> dict[str, str]:
    return {k: v for k, v in parse_qsl(q, keep_blank_values=True)}


def _port(v: str | int | None, warnings: list[str], default: int = 0) -> int:
    if v is None:
        warnings.append("missing_port")
        return default
    try:
        n = int(str(v).strip())
    except ValueError:
        warnings.append(f"invalid_port:{v!r}")
        return -1
    if not (0 < n < 65536):
        warnings.append(f"invalid_port:{n}")
        return -1
    return n


def _port_of(parsed, warnings: list[str]) -> int:
    """parsed.port raises ValueError on non-numeric/out-of-range ports —
    recover the raw text so the node degrades to a warning, not parse_error."""
    try:
        return _port(parsed.port, warnings)
    except ValueError:
        netloc = parsed.netloc.rsplit("@", 1)[-1]
        if netloc.endswith("]"):
            return _port(None, warnings)
        tail = netloc.rsplit(":", 1)[-1] if ":" in netloc else ""
        return _port(tail or None, warnings)


def _host_of(parsed) -> str:
    try:
        return parsed.hostname or ""
    except ValueError:
        return ""


def _mk(protocol: str, name: str, address: str, port: int) -> Node:
    n = Node(protocol=protocol, name=name, address=address, port=port)
    n.raw_scheme = protocol
    return n


def _bad(scheme: str, line: str, warnings: list[str], status: str = "parse_error") -> Node:
    n = Node(protocol=scheme if scheme.startswith("unknown") else scheme,
               name="", address="", port=0)
    n.raw_scheme = scheme
    n.status = status
    n.warnings.extend(warnings)
    # keep a digest of the raw line for dedup without storing payload
    n.extras["raw_sha256"] = __import__("hashlib").sha256(line.encode()).hexdigest()[:16]
    return n


def parse_uri(line: str, warnings_out: list[str]) -> Node | None:
    """Parse one URI line. Returns None for comments/blank."""
    raw = line.strip()
    if not raw or raw.startswith("#") and not raw.startswith("#", 1):
        # '#' only marks a fragment inside a URI, a leading '#' is a comment
        if not _SCHEME.match(raw):
            return None
    m = _SCHEME.match(raw)
    if not m:
        # possibly a bare base64 line that decodes into a URI (v2rayN mixes)
        dec = _b64(raw)
        if dec and "://" in dec:
            return parse_uri(dec.strip().splitlines()[0], warnings_out)
        return _bad("garbage-line", raw, ["not_a_uri"])
    scheme, rest = m.group(1).lower(), m.group(2)
    try:
        fn = _PARSERS.get(scheme)
        if fn is None:
            return _bad(f"unknown:{scheme}", raw, ["unsupported_scheme"], "unsupported")
        return fn(rest, raw)
    except Exception as e:  # a parser bug must not abort the document
        return _bad(scheme, raw, [f"parser_exception:{type(e).__name__}"])


# ---------------------------------------------------------------- ss -----
def _parse_ss_plugin(query: dict[str, str], node: Node) -> None:
    plugin = query.get("plugin", "")
    if plugin:
        parts = plugin.split(";", 1)
        node.plugin = unquote(parts[0])
        if len(parts) > 1:
            node.plugin_opts = unquote(parts[1])


def parse_ss(rest: str, raw: str) -> Node:
    w: list[str] = []
    frag = ""
    if "#" in rest:
        rest, frag = rest.split("#", 1)
    query = ""
    if "?" in rest:
        rest, query = rest.split("?", 1)
    name = unquote(frag) if frag else ""

    node = _mk(PROTO_SS, name, "", 0)
    userinfo = hostpart = ""
    if "@" in rest:
        userinfo, hostpart = rest.rsplit("@", 1)
        decoded = _b64(userinfo)
        cred = decoded if decoded is not None else unquote(userinfo)
        if ":" not in cred:
            w.append("ss_bad_userinfo")
        method, _, pw = cred.partition(":")
        node.method = method
        node.password = Secret(pw)
    else:
        decoded = _b64(rest)
        if decoded is None:
            w.append("ss_base64_failed")
            node.status = "parse_error"
            node.warnings.extend(w)
            return node
        # method:password@host:port (SIP002 whole-blob)
        cred, sep, hostpart = decoded.rpartition("@")
        if not sep:
            hostpart, cred = "", decoded
        method, _, pw = cred.partition(":")
        node.method = method
        node.password = Secret(pw)

    # hostpart may be host:port or [v6]:port, possibly with trailing /?junk
    hostpart = hostpart.split("?", 1)[0].rstrip("/")
    p = urlparse("//" + hostpart)
    node.address = _host_of(p)
    node.port = _port_of(p, w)
    if not node.method:
        w.append("missing_method")
    if not node.password:
        w.append("missing_password")
    _parse_ss_plugin(_qs(query), node)
    node.extras.update({k: v for k, v in _qs(query).items() if k != "plugin"})
    node.warnings.extend(w)
    return node


def parse_ssr(rest: str, raw: str) -> Node:
    w: list[str] = []
    decoded = _b64(rest)
    if decoded is None:
        return _bad(PROTO_SSR, raw, ["ssr_base64_failed"])
    head, _, query = decoded.partition("/?")
    parts = head.split(":")
    if len(parts) < 6:
        return _bad(PROTO_SSR, raw, ["ssr_too_few_fields"])
    host, port, proto, method, obfs = parts[0], parts[1], parts[2], parts[3], parts[4]
    pw_b64 = ":".join(parts[5:])
    node = _mk(PROTO_SSR, "", host, _port(port, w))
    node.proto = proto
    node.method = method
    node.obfs = obfs
    node.password = Secret(_b64(pw_b64) or "")
    q = _qs(query)
    node.obfs_param = _b64(q.get("obfsparam", "")) or q.get("obfsparam", "")
    node.proto_param = _b64(q.get("protoparam", "")) or q.get("protoparam", "")
    node.name = _b64(q.get("remarks", "")) or ""
    for k in ("obfsparam", "protoparam", "remarks", "group"):
        q.pop(k, None)
    node.extras.update(q)
    node.warnings.extend(w)
    return node


def parse_vmess(rest: str, raw: str) -> Node:
    w: list[str] = []
    decoded = _b64(rest.split("#", 1)[0])
    if decoded is not None and decoded.lstrip().startswith("{"):
        try:
            d = json.loads(decoded)
        except json.JSONDecodeError:
            return _bad(PROTO_VMESS, raw, ["vmess_json_invalid"])
        node = _mk(PROTO_VMESS, str(d.get("ps") or ""), str(d.get("add") or ""),
                   _port(d.get("port"), w))
        node.uuid = Secret(str(d.get("id") or ""))
        node.alter_id = str(d.get("aid", "0"))
        node.method = str(d.get("scy") or d.get("security") or "")
        net = str(d.get("net") or "tcp")
        node.transport = _transport_from_vmess(net, d)
        tls = str(d.get("tls") or "")
        node.tls = TLSConf(enabled=tls in ("tls", "reality") or bool(d.get("sni")),
                           sni=str(d.get("sni") or ""),
                           alpn=[a for a in str(d.get("alpn") or "").split(",") if a],
                           fingerprint=str(d.get("fp") or ""))
        for k in ("v", "ps", "add", "port", "id", "aid", "scy", "security",
                  "net", "type", "host", "path", "tls", "sni", "alpn", "fp"):
            d.pop(k, None)
        if d:
            node.extras["vmess_extra"] = d
        node.warnings.extend(w)
        return node
    # URI-style vmess://uuid@host:port?params
    p = urlparse(raw)
    node = _mk(PROTO_VMESS, unquote(p.fragment or ""),
               _host_of(p), _port_of(p, w))
    node.uuid = Secret(unquote(p.username or ""))
    q = _qs(p.query)
    node.transport = _transport_from_query(q)
    node.tls = _tls_from_query(q, node.transport)
    node.warnings.extend(w)
    return node


def _transport_from_vmess(net: str, d: dict) -> Transport:
    mapping = {"ws": "ws", "websocket": "ws", "tcp": "tcp", "http": "h2",
               "h2": "h2", "grpc": "grpc", "kcp": "mkcp", "mkcp": "mkcp",
               "quic": "quic", "httpupgrade": "httpupgrade", "xhttp": "xhttp"}
    t = Transport(network=mapping.get(net, net))
    host = str(d.get("host") or "")
    path = str(d.get("path") or "")
    if t.network == "grpc":
        t.service_name = path or host
    else:
        t.path, t.host = path, host
        if host:
            t.headers["Host"] = host
    if d.get("type") and d["type"] != "none":
        t.params["type"] = d["type"]
    return t


def _transport_from_query(q: dict[str, str]) -> Transport:
    net = (q.get("type") or q.get("network") or "tcp").lower()
    mapping = {"ws": "ws", "websocket": "ws", "tcp": "tcp", "http": "h2",
               "h2": "h2", "grpc": "grpc", "kcp": "mkcp", "mkcp": "mkcp",
               "quic": "quic", "httpupgrade": "httpupgrade", "xhttp": "xhttp"}
    t = Transport(network=mapping.get(net, net))
    t.path = q.get("path", "")
    t.host = q.get("host", "")
    t.service_name = q.get("serviceName") or q.get("service_name") or q.get("grpc_service", "")
    if t.host:
        t.headers["Host"] = t.host
    for k in ("mode", "headerType", "seed", "authority"):
        if k in q:
            t.params[k] = q[k]
    return t


def _tls_from_query(q: dict[str, str], t: Transport) -> TLSConf:
    sec = (q.get("security") or "").lower()
    tls = TLSConf(enabled=sec in ("tls", "reality", "xtls"))
    tls.sni = q.get("sni") or q.get("servername") or q.get("peer") or ""
    tls.fingerprint = q.get("fp") or ""
    alpn = q.get("alpn") or ""
    tls.alpn = [a for a in alpn.split(",") if a]
    tls.allow_insecure = (q.get("allowInsecure") or q.get("insecure")
                          or "").lower() in _TRUE
    if sec == "reality":
        tls.reality_public_key = q.get("pbk") or q.get("publicKey") or ""
        tls.reality_short_id = q.get("sid") or q.get("shortId") or ""
    return tls


def parse_vless(rest: str, raw: str) -> Node:
    w: list[str] = []
    p = urlparse(raw)
    node = _mk(PROTO_VLESS, unquote(p.fragment or ""),
               _host_of(p), _port_of(p, w))
    node.uuid = Secret(unquote(p.username or ""))
    q = _qs(p.query)
    node.encryption = q.get("encryption", "")
    node.flow = q.get("flow", "")
    node.transport = _transport_from_query(q)
    node.tls = _tls_from_query(q, node.transport)
    for k in ("encryption", "flow", "security", "sni", "fp", "alpn",
              "pbk", "sid", "publicKey", "shortId", "allowInsecure",
              "insecure", "type", "network", "path", "host", "serviceName",
              "service_name", "grpc_service", "peer", "servername",
              "mode", "headerType", "seed", "authority"):
        q.pop(k, None)
    node.extras.update(q)
    if not node.uuid:
        w.append("missing_uuid")
    node.warnings.extend(w)
    return node


def parse_trojan(rest: str, raw: str) -> Node:
    w: list[str] = []
    p = urlparse(raw)
    node = _mk(PROTO_TROJAN, unquote(p.fragment or ""),
               _host_of(p), _port_of(p, w))
    node.password = Secret(unquote(p.username or ""))
    q = _qs(p.query)
    node.tls = _tls_from_query(q, node.transport)
    if not node.tls.enabled:
        node.tls.enabled = True          # trojan is TLS by definition
        if not node.tls.sni:
            node.tls.sni = node.address
    node.transport = _transport_from_query(q)
    if not node.tls.sni:
        node.tls.sni = node.address
    for k in ("security", "sni", "fp", "alpn", "allowInsecure", "insecure",
              "type", "network", "path", "host", "serviceName", "peer",
              "mode", "headerType"):
        q.pop(k, None)
    node.extras.update(q)
    if not node.password:
        w.append("missing_password")
    node.warnings.extend(w)
    return node


def parse_hysteria(rest: str, raw: str) -> Node:
    w: list[str] = []
    p = urlparse(raw)
    node = _mk(PROTO_HYSTERIA, unquote(p.fragment or ""),
               _host_of(p), _port_of(p, w))
    q = _qs(p.query)
    node.password = Secret(q.get("auth") or q.get("auth_str") or
                           unquote(p.username or ""))
    node.obfs = q.get("obfs", "")
    node.obfs_param = q.get("obfsParam") or q.get("obfs-param") or ""
    node.extra_auth["upmbps"] = q.get("upmbps", "")
    node.extra_auth["downmbps"] = q.get("downmbps", "")
    node.extra_auth["protocol"] = q.get("protocol", "")
    node.tls = TLSConf(enabled=True,
                       sni=q.get("peer") or q.get("sni") or node.address,
                       allow_insecure=(q.get("insecure") or "").lower() in _TRUE)
    node.udp = True
    for k in list(q):
        if k not in node.extras:
            node.extras[k] = q[k]
    node.warnings.extend(w)
    return node


def parse_hysteria2(rest: str, raw: str) -> Node:
    w: list[str] = []
    p = urlparse(raw)
    node = _mk(PROTO_HYSTERIA2, unquote(p.fragment or ""),
               _host_of(p), _port_of(p, w))
    q = _qs(p.query)
    # hy2://password@host or hy2://user:password@host
    pw = unquote(p.username or "")
    if p.password:
        node.user = Secret(pw)
        pw = unquote(p.password)
    node.password = Secret(pw)
    node.obfs = q.get("obfs", "")
    node.obfs_param = q.get("obfs-password") or q.get("obfs_password") or ""
    node.tls = TLSConf(enabled=True,
                       sni=q.get("sni") or node.address,
                       allow_insecure=(q.get("insecure") or "").lower() in _TRUE)
    node.extra_auth["mport"] = q.get("mport", "")
    node.udp = True
    node.warnings.extend(w)
    return node


def parse_tuic(rest: str, raw: str) -> Node:
    w: list[str] = []
    p = urlparse(raw)
    node = _mk(PROTO_TUIC, unquote(p.fragment or ""),
               _host_of(p), _port_of(p, w))
    node.uuid = Secret(unquote(p.username or ""))
    node.password = Secret(unquote(p.password or ""))
    q = _qs(p.query)
    node.congestion_control = q.get("congestion_control") or q.get("congestion-controller") or ""
    node.tls = TLSConf(enabled=True,
                       sni=q.get("sni") or node.address,
                       alpn=[a for a in (q.get("alpn") or "").split(",") if a],
                       allow_insecure=(q.get("allow_insecure") or q.get("insecure")
                                       or "").lower() in _TRUE)
    node.extra_auth["udp_relay_mode"] = q.get("udp_relay_mode") or q.get("udp-relay-mode") or ""
    node.udp = True
    node.warnings.extend(w)
    return node


def parse_wireguard(rest: str, raw: str) -> Node:
    w: list[str] = []
    p = urlparse(raw)
    node = _mk(PROTO_WIREGUARD, unquote(p.fragment or ""),
               _host_of(p), _port_of(p, w))
    q = _qs(p.query)
    # several spellings in the wild
    node.extra_auth["private_key"] = Secret(
        q.get("privatekey") or q.get("private_key") or unquote(p.username or ""))
    node.extra_auth["public_key"] = q.get("publickey") or q.get("public_key") or q.get("peerpublickey") or ""
    node.extra_auth["address"] = q.get("address") or q.get("ip") or ""
    node.extra_auth["mtu"] = q.get("mtu", "")
    node.extra_auth["reserved"] = q.get("reserved", "")
    node.extra_auth["dns"] = q.get("dns", "")
    node.udp = True
    w.append("wireguard_uri_best_effort")
    node.warnings.extend(w)
    return node


def parse_snell(rest: str, raw: str) -> Node:
    w: list[str] = []
    p = urlparse(raw)
    node = _mk(PROTO_SNELL, unquote(p.fragment or ""),
               _host_of(p), _port_of(p, w))
    q = _qs(p.query)
    psk = q.get("psk") or q.get("password") or unquote(p.username or "")
    node.password = Secret(psk)
    node.version = q.get("version", "")
    node.obfs = q.get("obfs", "")
    w.append("snell_uri_best_effort")
    node.warnings.extend(w)
    return node


def parse_socks5(rest: str, raw: str) -> Node:
    w: list[str] = []
    p = urlparse(raw)
    node = _mk(PROTO_SOCKS5, unquote(p.fragment or ""),
               _host_of(p), _port_of(p, w))
    node.user = Secret(unquote(p.username or ""))
    node.password = Secret(unquote(p.password or ""))
    node.warnings.extend(w)
    return node


def parse_http(rest: str, raw: str) -> Node:
    w: list[str] = []
    p = urlparse(raw)
    port = _port_of(p, w)
    if port <= 0:
        port = 443 if p.scheme == "https" else 80
        w = [x for x in w if x != "missing_port"]
        w.append("port_defaulted")
    node = _mk(PROTO_HTTP, unquote(p.fragment or ""), _host_of(p), port)
    node.user = Secret(unquote(p.username or ""))
    node.password = Secret(unquote(p.password or ""))
    node.tls.enabled = p.scheme == "https"
    w.append("ambiguous_scheme_http")
    node.warnings.extend(w)
    return node


_PARSERS = {
    "ss": parse_ss, "ssr": parse_ssr, "vmess": parse_vmess,
    "vless": parse_vless, "trojan": parse_trojan,
    "hysteria": parse_hysteria, "hy": parse_hysteria,
    "hysteria2": parse_hysteria2, "hy2": parse_hysteria2,
    "tuic": parse_tuic, "wireguard": parse_wireguard, "wg": parse_wireguard,
    "snell": parse_snell,
    "socks5": parse_socks5, "socks": parse_socks5,
    "http": parse_http, "https": parse_http,
}
