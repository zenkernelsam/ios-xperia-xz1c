"""base64 body decode + every URI parser shape the spec requires."""

from __future__ import annotations

import base64
import json

from clientbench.subscription.decode import decode_body, b64_maybe_decode
from clientbench.subscription.parse import parse_decoded
from clientbench.subscription.uri import parse_uri

from conftest import (b64, b64url, ss_uri, ss_uri_blob, ssr_uri, vmess_uri,
                      vless_uri, trojan_uri)


def _one(text: str):
    w: list = []
    return parse_uri(text, w), w


# ---------------------------------------------------------------- decode
def test_base64_body_with_uri_list():
    inner = ss_uri() + "\n" + trojan_uri() + "\n"
    body = base64.b64encode(inner.encode())
    dec = decode_body(body)
    assert dec.format == "base64-uri-list"
    doc = parse_decoded(dec)
    assert len(doc.nodes) == 2
    assert doc.nodes[0].protocol == "ss"
    assert doc.nodes[1].protocol == "trojan"


def test_base64_urlsafe_nopad():
    inner = "ss://abc:def@1.2.3.4:8388#x"
    enc = base64.urlsafe_b64encode(inner.encode()).decode().rstrip("=")
    assert b64_maybe_decode(enc) == inner


def test_invalid_base64_falls_back_to_lines():
    dec = decode_body(b"not base64 !!! ###")
    assert dec.format in ("unknown", "uri-list")


def test_json_sniffed():
    dec = decode_body(b'{"outbounds":[]}')
    assert dec.format == "json"


def test_clash_yaml_sniffed():
    dec = decode_body(b"proxies:\n  - {name: a, type: ss, server: 1.1.1.1, port: 1}\n")
    assert dec.format == "yaml"


def test_empty_body():
    assert decode_body(b"  \n").format == "empty"


# ------------------------------------------------------------------- ss
def test_ss_sip002_userinfo_b64():
    n, w = _one(ss_uri(name="n1"))
    assert n.protocol == "ss"
    assert (n.address, n.port) == ("1.2.3.4", 8388)
    assert n.method == "aes-256-gcm"
    assert n.password.reveal() == "test-pw"
    assert n.name == "n1"


def test_ss_whole_blob_b64():
    n, w = _one(ss_uri_blob(name="blob"))
    assert n.method == "aes-256-gcm" and n.port == 8388
    assert n.password.reveal() == "test-pw"


def test_ss_plain_cred():
    n, w = _one("ss://aes-128-gcm:pw@1.2.3.4:8388")
    assert n.method == "aes-128-gcm" and n.password.reveal() == "pw"


def test_ss_plugin():
    n, _ = _one("ss://" + b64("aes-256-gcm:pw") + "@1.2.3.4:8388/?plugin=" +
                "obfs-local%3Bobfs%3Dhttp%3Bobfs-host%3Da.b")
    assert n.plugin == "obfs-local"
    assert "obfs=http" in n.plugin_opts


def test_ss_ipv6():
    n, _ = _one("ss://" + b64("aes-256-gcm:pw") + "@[::1]:8388#v6")
    assert n.address == "::1"


def test_ss_bad_port_flagged():
    n, w = _one("ss://" + b64("aes-256-gcm:pw") + "@1.2.3.4:99999")
    assert "invalid_port:99999" in n.warnings
    assert n.port == -1


def test_ss_unicode_name():
    n, _ = _one(ss_uri(name="%E9%A6%99%E6%B8%AF%E8%8A%82%E7%82%B9-%F0%9F%87%AD%F0%9F%87%B0"))
    assert n.name == "香港节点-🇭🇰"


# ------------------------------------------------------------------ ssr
def test_ssr_full():
    n, _ = _one(ssr_uri())
    assert n.protocol == "ssr"
    assert n.proto == "auth_aes128_md5"
    assert n.method == "aes-256-cfb"
    assert n.obfs == "tls1.2_ticket_auth"
    assert n.password.reveal() == "test-pw"
    assert n.name == "n"


def test_ssr_bad_b64():
    n, _ = _one("ssr://!!!not-base64!!!")
    assert n.status == "parse_error"


# ---------------------------------------------------------------- vmess
def test_vmess_json_blob():
    n, _ = _one(vmess_uri())
    assert n.protocol == "vmess"
    assert n.uuid.reveal() == "11111111-2222-3333-4444-555555555555"
    assert n.transport.network == "ws"
    assert n.transport.host == "cdn.example"
    assert n.tls.enabled and n.tls.sni == "sni.example"


def test_vmess_bad_json_is_parse_error():
    n, _ = _one("vmess://" + b64("{not json"))
    assert n.status == "parse_error"


# ---------------------------------------------------------------- vless
def test_vless_tls_ws():
    n, _ = _one(vless_uri())
    assert n.protocol == "vless"
    assert n.uuid.reveal().startswith("11111111")
    assert n.tls.enabled and n.tls.sni == "sni.example"
    assert n.transport.network == "ws" and n.transport.path == "/x"
    assert n.tls.fingerprint == "chrome"


def test_vless_reality():
    n, _ = _one("vless://u-u-i-d@h:443?security=reality&pbk=PK&sid=ab&sni=x#r")
    assert n.tls.reality_public_key == "PK"
    assert n.tls.reality_short_id == "ab"


def test_vless_missing_uuid_warns():
    n, w = _one("vless://@h:443?security=none")
    assert "missing_uuid" in n.warnings


# --------------------------------------------------------------- trojan
def test_trojan_basic():
    n, _ = _one(trojan_uri())
    assert n.protocol == "trojan"
    assert n.password.reveal() == "pw123"
    assert n.tls.enabled and n.tls.sni == "sni.example"


# ------------------------------------------------------------- hysteria
def test_hysteria_v1():
    n, _ = _one("hysteria://h:443?protocol=udp&auth=YXV0aA&peer=p.example"
                "&insecure=1&upmbps=100&downmbps=200&obfs=xplus#hy1")
    assert n.protocol == "hysteria"
    assert n.tls.sni == "p.example" and n.tls.allow_insecure
    assert n.obfs == "xplus" and n.udp is True


def test_hysteria2():
    n, _ = _one("hysteria2://pw@h:443?sni=s.example&insecure=1"
                "&obfs=salamander&obfs-password=op#hy2")
    assert n.protocol == "hysteria2"
    assert n.password.reveal() == "pw"
    assert n.obfs == "salamander" and n.obfs_param == "op"
    n2, _ = _one("hy2://pw@h:443?sni=s")
    assert n2.protocol == "hysteria2"


# ----------------------------------------------------------------- tuic
def test_tuic():
    n, _ = _one("tuic://11111111-2222-3333-4444-555555555555:pw@h:443?"
                "sni=s&alpn=h3&congestion_control=bbr#t")
    assert n.protocol == "tuic"
    assert n.uuid.reveal().startswith("11111111")
    assert n.password.reveal() == "pw"
    assert n.congestion_control == "bbr"
    assert "h3" in n.tls.alpn


# ------------------------------------------------------------ wireguard
def test_wireguard_best_effort():
    n, w = _one("wireguard://PRIV@h:51820?publickey=PUB&mtu=1420"
                "&address=10.0.0.2/32#wg")
    assert n.protocol == "wireguard"
    assert n.extra_auth["public_key"] == "PUB"
    assert "wireguard_uri_best_effort" in n.warnings


# ---------------------------------------------------------------- snell
def test_snell():
    n, _ = _one("snell://psk-value@h:4400?version=4#sn")
    assert n.protocol == "snell" and n.password.reveal() == "psk-value"
    assert n.version == "4"


# -------------------------------------------------------------- socks5
def test_socks5():
    n, _ = _one("socks5://u:p@h:1080#s5")
    assert n.protocol == "socks5"
    assert n.user.reveal() == "u" and n.password.reveal() == "p"


# ------------------------------------------------------------- negative
def test_unknown_scheme_kept():
    n, _ = _one("magicproto://user@host:123/x?y=1")
    assert n.protocol == "unknown:magicproto"
    assert n.status == "unsupported"


def test_garbage_line():
    n, _ = _one("this is not a uri at all")
    assert n is not None and n.protocol == "garbage-line"


def test_comment_line_skipped():
    n, _ = _one("# just a comment")
    assert n is None


def test_blank_line_skipped():
    n, _ = _one("   ")
    assert n is None


def test_extra_params_preserved():
    n, _ = _one("vless://u@h:443?security=tls&weirdParam=zzz&other=1")
    assert n.extras.get("weirdParam") == "zzz" and n.extras.get("other") == "1"


def test_port_string_junk():
    n, w = _one("trojan://pw@h:notaport")
    assert any("invalid_port" in x for x in n.warnings)


def test_mixed_document_lines():
    text = ss_uri() + "\n" + "magic://x@y:1" + "\n" + trojan_uri() + "\n"
    dec = decode_body(text.encode())
    doc = parse_decoded(dec)
    protos = [n.protocol for n in doc.nodes]
    assert protos == ["ss", "unknown:magic", "trojan"]
