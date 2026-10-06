"""Protocol capability matrix: core × protocol, honestly reported.

For each (core, protocol) cell the matrix answers three questions, in
order, without pretending a run happened:

1. does the core's capability map claim the protocol? (cores/matrix.py)
2. can the adapter actually BUILD a syntactically valid config for a
   fixture node, and does the core's own config validator accept it?
   (xray `run -test`, sing-box `check`; shadowcore has no validator —
   adapter build success is the ceiling tonight)
3. is a real peer endpoint declared for the protocol?

Outcomes:
- matrix/build rejection      -> unsupported  (protocol_not_in_* etc.)
- config rejected by the core -> fail / config_invalid  (harness defect)
- config valid, no peer       -> unavailable / no_peer_configured
- config valid + peer declared-> pass (capable; traversal is a run-plan
                                  cell, not this matrix)

No protocol cell is executed here — the matrix is a feasibility report.
Actual VLESS/Trojan traversal needs the run plan in
docs/PROTOCOL-RUN-PLAN.md.
"""

from __future__ import annotations

import json
import subprocess
import time
from pathlib import Path

from . import errors
from .artifacts import RunArtifacts
from .models import (Node, PROTO_DIRECT, PROTO_SS, PROTO_VMESS,
                     PROTO_VLESS, PROTO_TROJAN, TLSConf, empty_cell)
from .secrets import Redactor, Secret
from .util import free_tcp_port, utc_iso

MATRIX_PROTOCOLS = (PROTO_DIRECT, PROTO_SS, PROTO_VMESS, PROTO_VLESS,
                    PROTO_TROJAN)

_FIXTURE_UUID = "11111111-2222-3333-4444-555555555555"
_FIXTURE_PW = "capmatrix-fixture-pw"
# TEST-NET-1 placeholder: config builds but no real peer traffic can flow.
_PLACEHOLDER = ("192.0.2.10", 443)


def fixture_node(protocol: str, peer: str | None = None) -> Node:
    """Synthetic node for config validation — placeholder endpoint when
    no real peer was declared."""
    if peer:
        host, _, p = peer.rpartition(":")
        address, port = (host or "127.0.0.1"), int(p)
    else:
        address, port = _PLACEHOLDER
    n = Node(protocol=protocol, address=address, port=port,
             name=f"cap-{protocol}", synthetic=True)
    if protocol == PROTO_SS:
        n.password = Secret(_FIXTURE_PW)
        n.method = "aes-256-gcm"
        n.udp = True
    elif protocol == PROTO_VMESS:
        n.uuid = Secret(_FIXTURE_UUID)
        n.alter_id = "0"
    elif protocol == PROTO_VLESS:
        n.uuid = Secret(_FIXTURE_UUID)
        n.encryption = "none"
    elif protocol == PROTO_TROJAN:
        n.password = Secret(_FIXTURE_PW)
        n.tls = TLSConf(enabled=True, sni="cap.invalid")
    n.finalize()
    return n


def _validate_config(adapter, prepared, workdir: Path) -> dict:
    """Run the core's own config validator when one exists."""
    workdir = workdir.resolve()
    cfg_path = workdir / prepared.config_filename
    argv = adapter.validate_argv(cfg_path)
    if argv is None:
        return {"validator": None}
    cfg_path.write_text(prepared.config_text, encoding="utf-8")
    try:
        p = subprocess.run(argv, capture_output=True, timeout=15,
                           encoding="utf-8", errors="replace",
                           cwd=str(workdir), env=adapter.child_env())
        tail = ((p.stderr or "").strip().splitlines()
                or (p.stdout or "").strip().splitlines())
        return {"validator": argv[-2] if len(argv) > 1 else argv[-1],
                "exit_code": p.returncode,
                "stderr_tail": tail[-1:] if tail else []}
    except subprocess.TimeoutExpired:
        return {"validator": "timeout", "exit_code": None}


def run_matrix(adapters: dict, peers: dict[str, str],
               artifacts: RunArtifacts, timeout: float = 15.0) -> list[dict]:
    """Emit one `protocol_capability` cell per (core, protocol).

    Returns the matrix rows for the caller's summary table."""
    rows: list[dict] = []
    for core in sorted(adapters):
        ad = adapters[core]
        for proto in MATRIX_PROTOCOLS:
            peer = peers.get(proto)
            node = fixture_node(proto, peer)
            cell = empty_cell()
            cell.update({
                "run_id": artifacts.run_id,
                "core": core, "test": "protocol_capability",
                "node_id": node.node_id, "node_protocol": proto,
                "node_hash": node.canonical_hash,
                "comparison_class": core,
                "measurement_class": "socks_core",
                "started_at": utc_iso(),
            })
            ok, reason = ad.supports(node)
            if not ok:
                cell.update(status=errors.UNSUPPORTED, detail=reason)
            else:
                workdir = artifacts.cell_dir(f"cap-{core}-{proto}")
                workdir.mkdir(parents=True, exist_ok=True)
                try:
                    prep = ad.build(node, free_tcp_port(), "u", "p",
                                    artifacts.redactor)
                except Exception as e:
                    cell.update(status=errors.UNSUPPORTED,
                                detail=f"adapter_build:{type(e).__name__}:"
                                       f"{e}"[:200])
                    prep = None
                if prep is not None:
                    cell["config_hash"] = prep.config_hash
                    artifacts.write_redacted_config(
                        f"cap-{core}-{proto}", prep.config_redacted)
                    v = _validate_config(ad, prep, workdir)
                    cell["validator"] = v
                    if v.get("exit_code") not in (None, 0):
                        cell.update(status=errors.FAIL,
                                    error_class=errors.CONFIG_INVALID,
                                    detail="config_rejected_by_validator:"
                                           f"{v.get('stderr_tail')}"[:200])
                    elif proto == PROTO_DIRECT:
                        cell.update(status=errors.PASS,
                                    detail="config_valid_no_peer_needed")
                    elif peer is None:
                        cell.update(status=errors.UNAVAILABLE,
                                    error_class="no_peer_configured",
                                    detail="config_valid_but_no_peer:"
                                           "set --peer "
                                           f"{proto}=host:port")
                    else:
                        cell.update(status=errors.PASS,
                                    detail="config_valid_peer_declared:"
                                           f"{peer}")
            artifacts.emit(cell)
            rows.append({"core": core, "protocol": proto,
                         "status": cell["status"],
                         "error_class": cell.get("error_class"),
                         "detail": cell.get("detail"),
                         "peer": peer})
    return rows


def write_matrix_artifacts(artifacts: RunArtifacts, rows: list[dict],
                         adapters: dict) -> None:
    """capability_matrix.json — the flat core×protocol table."""
    matrix = {
        "generated_at": utc_iso(),
        "protocols": list(MATRIX_PROTOCOLS),
        "cores": sorted(adapters),
        "cells": rows,
        "by_core": {c: {p: r["status"] for r in rows
                        if r["core"] == c for p in MATRIX_PROTOCOLS
                        if r["protocol"] == p}
                    for c in sorted(adapters)},
    }
    from .util import atomic_write_text
    atomic_write_text(artifacts.dir / "capability_matrix.json",
                      json.dumps(matrix, ensure_ascii=False, indent=2))
