"""Capability-matrix tests — offline, FakeAdapter-driven."""

from __future__ import annotations

import json

from clientbench.artifacts import RunArtifacts
from clientbench.models import (PROTO_DIRECT, PROTO_SS, PROTO_TROJAN,
                                PROTO_VLESS, PROTO_VMESS)
from clientbench.protomatrix import (MATRIX_PROTOCOLS, fixture_node,
                                     run_matrix, write_matrix_artifacts)
from clientbench.secrets import Redactor

from conftest import FakeAdapter


class _BrokenBuild(FakeAdapter):
    """Adapter that claims support but cannot build — maps to the
    unsupported (not fail) outcome."""
    def supports(self, node):
        return True, ""

    def build(self, node, socks_port, socks_user, socks_pass, redactor):
        raise ValueError("no mapping for this node shape")


def test_fixture_nodes_finalize():
    for proto in MATRIX_PROTOCOLS:
        n = fixture_node(proto)
        assert n.node_id and n.canonical_hash


def test_matrix_statuses(tmp_path):
    art = RunArtifacts(tmp_path, "cap-test", Redactor())
    rows = run_matrix({"fakecore": FakeAdapter()}, {}, art)
    write_matrix_artifacts(art, rows, {"fakecore": FakeAdapter()})
    art.finalize()
    by_proto = {r["protocol"]: r["status"] for r in rows}
    assert by_proto[PROTO_DIRECT] == "pass"          # no peer needed
    for p in (PROTO_SS, PROTO_VMESS, PROTO_VLESS, PROTO_TROJAN):
        assert by_proto[p] == "unavailable"          # no peer declared
        r = next(r for r in rows if r["protocol"] == p)
        assert r["error_class"] == "no_peer_configured"
    cells = [json.loads(l) for l in
             (art.dir / "cells.jsonl").read_text().splitlines()]
    assert len(cells) == len(MATRIX_PROTOCOLS)
    assert all(c["measurement_class"] == "socks_core" for c in cells)
    s = json.loads((art.dir / "summary.json").read_text())
    assert s["status_counts"]["unavailable"] == 4
    assert s["status_counts"]["pass"] == 1


def test_peer_declaration_flips_to_pass(tmp_path):
    art = RunArtifacts(tmp_path, "cap-test2", Redactor())
    rows = run_matrix({"fakecore": FakeAdapter()},
                      {PROTO_SS: "127.0.0.1:8388",
                       PROTO_VLESS: "127.0.0.1:10443"}, art)
    by_proto = {r["protocol"]: r["status"] for r in rows}
    assert by_proto[PROTO_SS] == "pass"
    assert by_proto[PROTO_VLESS] == "pass"
    assert by_proto[PROTO_TROJAN] == "unavailable"


def test_matrix_rejection_is_unsupported(tmp_path):
    art = RunArtifacts(tmp_path, "cap-test3", Redactor())
    rows = run_matrix({"fakecore": _BrokenBuild()}, {}, art)
    # build raised → unsupported, NOT fail (harness can express the config)
    assert all(r["status"] == "unsupported" or r["protocol"] == "x"
               for r in rows)
    s = json.loads((art.dir / "summary.json").read_text()) \
        if (art.dir / "summary.json").exists() else None
    art.finalize()


def test_capability_matrix_artifact_written(tmp_path):
    art = RunArtifacts(tmp_path, "cap-test4", Redactor())
    rows = run_matrix({"fakecore": FakeAdapter()}, {}, art)
    write_matrix_artifacts(art, rows, {"fakecore": FakeAdapter()})
    m = json.loads((art.dir / "capability_matrix.json").read_text())
    assert m["cores"] == ["fakecore"]
    assert set(m["protocols"]) == set(MATRIX_PROTOCOLS)
    assert m["by_core"]["fakecore"]["direct"] == "pass"
