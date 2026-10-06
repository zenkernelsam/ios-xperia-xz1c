"""Clash YAML/JSON and sing-box JSON document parsing."""

from __future__ import annotations

import json

import pytest

from clientbench.subscription.decode import decode_body
from clientbench.subscription.normalize import deduplicate, finalize_nodes
from clientbench.subscription.parse import parse_decoded

from conftest import CLASH_DOC, singbox_doc


def _parse(text: str):
    doc = parse_decoded(decode_body(text.encode()))
    return doc


def test_clash_yaml_full():
    doc = _parse(CLASH_DOC)
    assert doc.format == "clash"
    assert len(doc.nodes) == 4
    by = {n.name: n for n in doc.nodes}
    ss = by["ss-node"]
    assert ss.protocol == "ss" and ss.method == "aes-256-gcm"
    assert ss.password.reveal() == "test-pw"
    vm = by["vmess-ws"]
    assert vm.protocol == "vmess" and vm.transport.network == "ws"
    assert vm.transport.path == "/ray" and vm.transport.host == "cdn.example"
    assert vm.tls.enabled
    hy = by["hy2-node"]
    assert hy.protocol == "hysteria2" and hy.tls.sni == "hy.example"
    unk = by["unknown-x"]
    assert unk.status == "unsupported" and unk.protocol == "unknown:magicproto"


def test_clash_json():
    doc = {"proxies": [{"name": "n1", "type": "ss", "server": "1.1.1.1",
                        "port": 8388, "cipher": "aes-256-gcm",
                        "password": "p"}]}
    parsed = _parse(json.dumps(doc))
    assert parsed.format == "clash-json"
    assert parsed.nodes[0].protocol == "ss"


def test_clash_invalid_yaml():
    doc = _parse("proxies: [unclosed")
    assert doc.format == "yaml" or doc.format == "unknown"
    assert doc.nodes == [] or any(w for w in doc.warnings)


def test_singbox_json():
    doc = _parse(singbox_doc())
    assert doc.format == "sing-box"
    # direct outbounds are skipped; magic lands in unsupported
    protos = [n.protocol for n in doc.nodes]
    assert "ss" in protos and "trojan" in protos
    assert "unknown:magic" in protos
    assert len(doc.nodes) == 3


def test_singbox_tls_and_transport():
    doc = _parse(json.dumps({"outbounds": [
        {"type": "vmess", "server": "h", "server_port": 443,
         "uuid": "u", "tls": {"enabled": True, "server_name": "s",
                              "utls": {"fingerprint": "chrome"}},
         "transport": {"type": "ws", "path": "/w",
                       "headers": {"Host": "cdn"}}}]}))
    n = doc.nodes[0]
    assert n.tls.enabled and n.tls.sni == "s"
    assert n.tls.fingerprint == "chrome"
    assert n.transport.network == "ws" and n.transport.path == "/w"


def test_dedup_cross_source_provenance():
    from conftest import ss_uri
    text = ss_uri() + "\n" + ss_uri(name="different-name") + "\n"
    doc = _parse(text)
    nodes = finalize_nodes(doc.nodes, "sub-x", doc.format)
    out = deduplicate(nodes)
    assert len(out) == 1                      # name not in dedup key
    assert len(out[0].sources) == 2
    assert {s.index for s in out[0].sources} == {0, 1}


def test_dedup_different_password_keeps_both():
    from conftest import ss_uri
    text = ss_uri(password="pw-a") + "\n" + ss_uri(password="pw-b") + "\n"
    doc = _parse(text)
    nodes = finalize_nodes(doc.nodes, "sub-x", doc.format)
    out = deduplicate(nodes)
    assert len(out) == 2


def test_dedup_different_port_keeps_both():
    from conftest import ss_uri
    text = ss_uri(port=8388) + "\n" + ss_uri(port=9999) + "\n"
    doc = _parse(text)
    nodes = finalize_nodes(doc.nodes, "sub-x", doc.format)
    assert len(deduplicate(nodes)) == 2


def test_missing_fields_warn():
    doc = _parse("ss://bm9wZXM=\n")  # blob decodes but has no method/host
    n = doc.nodes[0]
    assert n is not None
    assert n.warnings or n.status != "ok"


def test_node_public_has_no_plaintext_secrets():
    from conftest import ss_uri
    doc = _parse(ss_uri(password="super-secret-pw"))
    nodes = finalize_nodes(doc.nodes, "sub-x", doc.format)
    pub = nodes[0].public()
    text = json.dumps(pub)
    assert "super-secret-pw" not in text
    assert pub["password_sha256"] is not None
