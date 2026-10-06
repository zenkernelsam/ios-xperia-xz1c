"""Secret redaction, canonical hashing, JSONL schema completeness."""

from __future__ import annotations

import json

import pytest

from clientbench.canonical import canonical, canonical_hash
from clientbench.models import Node
from clientbench.secrets import (Redactor, Secret, mask_host, rand_userpass,
                                 sha256_bytes, sha256_text)
from clientbench.subscription.decode import decode_body
from clientbench.subscription.normalize import finalize_nodes
from clientbench.subscription.parse import parse_decoded

from conftest import ss_uri


def _node(pw: str = "s3cret-token") -> Node:
    doc = parse_decoded(decode_body(ss_uri(password=pw).encode()))
    return finalize_nodes(doc.nodes, "sub-1", "uri-list")[0]


# ---------------------------------------------------------------- secrets
def test_secret_never_exposes_plaintext():
    s = Secret("topsecret")
    assert "topsecret" not in repr(s)
    assert "topsecret" not in str(s)
    assert s.reveal() == "topsecret"
    assert s.digest() != "topsecret"
    with pytest.raises(TypeError):
        json.dumps({"p": s})   # Secret is not JSON-serializable by design


def test_redactor_scrubs_obj():
    r = Redactor()
    r.register("hunter2")
    out = r.redact_obj({"argv": ["app", "--pw", "hunter2"],
                        "note": "hunter2 here"})
    dumped = json.dumps(out)
    assert "hunter2" not in dumped
    assert out["argv"][2].startswith("***")


def test_redactor_nested_and_url():
    r = Redactor()
    r.register("tok-abc")
    t = {"a": {"b": ["x https://api.example/sub?token=tok-abc y"]}}
    assert "tok-abc" not in json.dumps(r.redact_obj(t))


def test_redactor_short_secrets_ignored():
    r = Redactor()
    r.register("abc")          # <4 chars would over-redact; ignored by design
    assert r.redact("abc abc") == "abc abc"


def test_rand_userpass():
    u, p = rand_userpass()
    assert u and p and (u, p) != rand_userpass()


def test_mask_host():
    assert mask_host("proxy.internal.example.com") == "***.example.com"
    assert mask_host("1.2.3.4") == "<ip>"
    assert mask_host("") == ""


def test_sha256_helpers():
    assert sha256_bytes(b"abc") == sha256_text("abc")


# -------------------------------------------------------------- canonical
def test_canonical_deterministic_and_sorted():
    a = {"x": 1, "y": [3, 2, {"k": "v"}]}
    b = {"y": [3, 2, {"k": "v"}], "x": 1}
    assert canonical(a) == canonical(b)
    assert canonical_hash(a) == canonical_hash(b)


def test_canonical_ignores_display_name():
    n1 = _node()
    n2 = _node()
    n2.name = "totally different name"
    n2.finalize()
    assert n1.canonical_hash == n2.canonical_hash
    assert n1.node_id == n2.node_id       # dedup must catch this pair


def test_canonical_changes_with_secret():
    assert _node("pw-a").canonical_hash != _node("pw-b").canonical_hash


def test_canonical_changes_with_transport():
    n1 = _node()
    n2 = _node()
    n2.transport.network = "ws"
    n2.finalize()
    assert n1.canonical_hash != n2.canonical_hash


def test_canonical_secret_is_one_way():
    """Plaintext never enters the canonical form; digests feed the hash."""
    n = _node("leak-me-not")
    text = canonical(n._canonical_obj())
    assert "leak-me-not" not in text
    assert "***" in text
    # yet the hash still distinguishes secrets
    assert n.canonical_hash != _node("other").canonical_hash


def test_node_id_stable_format():
    n = _node()
    assert n.node_id.startswith("ss-")
    assert len(n.node_id.split("-", 1)[1]) == 14


# ------------------------------------------------------------ cell schema
def test_empty_cell_schema_keys():
    from clientbench.models import empty_cell
    c = empty_cell()
    required = ["run_id", "subscription_id", "node_id", "core", "test",
                "direction", "concurrency", "attempt", "warmup",
                "started_at", "duration_ms", "bytes", "ttfb_ms",
                "throughput_mbps", "latency_ms", "jitter_ms", "packet_loss",
                "cpu_ms", "rss_bytes", "peak_rss_bytes", "handles",
                "connections", "status", "error_class", "exit_code",
                "config_hash", "log_path",
                "root_pid", "descendant_pids", "core_version", "node_hash",
                "endpoint", "startup_ms", "socks_ready_ms", "teardown_ms",
                "user_cpu_ms", "kernel_cpu_ms", "total_cpu_ms",
                "cpu_seconds_per_gib", "idle_rss_bytes", "steady_rss_bytes",
                "peak_private_bytes", "thread_count", "handle_count",
                "connection_count", "reconnect_count",
                "orphan_process_count", "all_descendants_exited",
                "measurement_limitation", "comparison_class"]
    for k in required:
        assert k in c, f"missing key {k}"
    json.dumps(c)   # every default value must be JSON-serializable
