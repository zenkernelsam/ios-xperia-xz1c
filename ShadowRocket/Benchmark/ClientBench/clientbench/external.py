"""External measurement-row ingestion (merge contract with Archive/sbench).

`Benchmark/Archive/MERGE-with-ClientBench.md` §4 defines a line-oriented
JSON schema produced by `sbench --json`: one object per
(engine, protocol, cipher, concurrency) measurement. This module is the
narrow importer for `measurement_class == "socks_core_throughput"` rows —
other measurement classes have their own producers and are rejected here
with an explicit reason rather than silently reclassified.

Preserved verbatim on every accepted row: platform, measurement_class,
comparison_class, harness{name,rev}, engine{name,version,sha256,cdhash,
source_rev}, path{client_edge,tunnel,cipher,outbound_directness}, params,
results, window{loadavg_1m,direct_baseline_bytes_per_s}, exit_code.

Honesty rules (contract §5/§8):
- A row only imports as `pass` when it carries verifiable engine identity
  (engine.sha256), a window direct baseline, non-empty results, and
  exit_code == 0.
- `unsupported` / `unavailable` rows pass through with their status and a
  required reason — they are evidence, not failures of the importer.
- A nonzero exit_code without an explicit status imports as `fail`.
- Nothing is ranked or aggregated across measurement classes; that rule
  lives in artifacts.finalize(), not here.
"""

from __future__ import annotations

import json
from pathlib import Path
from typing import Any

from .models import empty_cell

# The six measurement classes the merge contract defines. Summary output
# must keep them in separate comparison groups — never mixed, never ranked
# against each other.
MEASUREMENT_CLASSES = (
    "socks_core",
    "socks_core_throughput",
    "native_utun",
    "native_utun_engine",
    "native_packet_tunnel",
    "function_replay",
)

THROUGHPUT_CLASS = "socks_core_throughput"

VALID_ROW_STATUSES = ("pass", "fail", "timeout", "unsupported",
                      "unavailable", "not_proxy_confirmed")


def validate_row(obj: Any) -> list[str]:
    """Return a list of schema violations; empty means importable."""
    errs: list[str] = []
    if not isinstance(obj, dict):
        return ["not_a_json_object"]
    mc = obj.get("measurement_class")
    if mc != THROUGHPUT_CLASS:
        errs.append(f"measurement_class_out_of_scope:{mc!r}")
    for k in ("platform", "comparison_class", "path", "params"):
        if obj.get(k) is None:
            errs.append(f"missing:{k}")
    h = obj.get("harness")
    if not isinstance(h, dict) or not h.get("name"):
        errs.append("missing:harness.name")
    e = obj.get("engine")
    if not isinstance(e, dict) or not e.get("name"):
        errs.append("missing:engine.name")
        e = {}
    p = obj.get("path")
    if isinstance(p, dict):
        if not p.get("tunnel"):
            errs.append("missing:path.tunnel")
        if not p.get("client_edge"):
            errs.append("missing:path.client_edge")
    status = obj.get("status")
    if status is not None and status not in VALID_ROW_STATUSES:
        errs.append(f"invalid_status:{status!r}")
    ec = obj.get("exit_code")
    if not isinstance(ec, int) or isinstance(ec, bool):
        errs.append("missing_or_nonint:exit_code")
        ec = None
    effective = status or ("pass" if ec == 0 else "fail")
    if effective == "pass":
        # pass requires verifiable identity + a usable window (contract §8)
        if not (e.get("sha256") or "").strip():
            errs.append("missing_identity:engine.sha256")
        if not any(e.get(k) for k in ("version", "cdhash", "source_rev",
                                      "sha256")):
            errs.append("missing_identity:engine")
        w = obj.get("window")
        if not isinstance(w, dict) \
                or not isinstance(w.get("direct_baseline_bytes_per_s"),
                                  (int, float)):
            errs.append("missing:window.direct_baseline_bytes_per_s")
        r = obj.get("results")
        if not isinstance(r, list) or not r:
            errs.append("missing:results")
        if ec != 0:
            errs.append("conflict:pass_status_with_nonzero_exit")
    elif effective in ("unsupported", "unavailable"):
        if not (obj.get("reason") or obj.get("detail")):
            errs.append("missing:reason_for_status")
    return errs


def row_to_cell(obj: dict, run_id: str, source: str,
                line_no: int) -> dict:
    """Normalize one accepted row into a cells.jsonl record.

    Contract fields are copied verbatim; harness fields (core/test/
    node_protocol/status/...) are derived from them."""
    engine = obj.get("engine") or {}
    path = obj.get("path") or {}
    ec = obj.get("exit_code")
    status = obj.get("status") or ("pass" if ec == 0 else "fail")
    c = empty_cell()
    c.update({
        "run_id": run_id,
        "core": engine.get("name"),
        "core_version": engine.get("version"),
        "test": obj.get("cell_id") or "throughput",
        "node_protocol": path.get("tunnel"),
        "status": status,
        "error_class": obj.get("error_class"),
        "exit_code": ec,
        "detail": obj.get("detail") or obj.get("reason"),
        "comparison_class": obj.get("comparison_class"),
        "measurement_class": obj.get("measurement_class"),
        "platform": obj.get("platform"),
        "engine_sha256": engine.get("sha256"),
        "imported": True,
        "imported_from": {"file": source, "line": line_no},
        # --- contract fields preserved verbatim ---
        "harness": obj.get("harness"),
        "engine": engine,
        "path": path,
        "params": obj.get("params"),
        "results": obj.get("results"),
        "window": obj.get("window"),
    })
    # best-effort scalar mirrors for the flat CSV view
    results = obj.get("results") or []
    if isinstance(results, list) and results:
        meds = [r.get("median_bytes_per_s") for r in results
                if isinstance(r, dict)
                and isinstance(r.get("median_bytes_per_s"), (int, float))]
        if meds:
            c["throughput_mbps"] = round(max(meds) * 8 / 1e6, 3)
        conc = [r.get("concurrency") for r in results
                if isinstance(r, dict)
                and isinstance(r.get("concurrency"), int)]
        if conc:
            c["concurrency"] = max(conc)
        cpu = [r.get("cpu_s_per_gib") for r in results
               if isinstance(r, dict)
               and isinstance(r.get("cpu_s_per_gib"), (int, float))]
        if cpu:
            c["cpu_seconds_per_gib"] = min(cpu)
    w = obj.get("window") or {}
    if isinstance(w.get("direct_baseline_bytes_per_s"), (int, float)):
        c["direct_baseline_mbps"] = round(
            w["direct_baseline_bytes_per_s"] * 8 / 1e6, 3)
    return c


def import_jsonl(path: Path, artifacts, source_name: str | None = None
                 ) -> tuple[int, list[dict]]:
    """Validate each line of `path`; emit accepted rows via `artifacts`.

    Returns (accepted_count, rejections). Rejections carry the line number
    and every schema violation — the raw file is never modified."""
    accepted = 0
    rejected: list[dict] = []
    name = source_name or path.name
    for n, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        if not line.strip():
            continue
        try:
            obj = json.loads(line)
        except json.JSONDecodeError as e:
            rejected.append({"line": n, "file": name,
                             "errors": [f"json_decode:{e.msg}"]})
            continue
        errs = validate_row(obj)
        if errs:
            rejected.append({"line": n, "file": name, "errors": errs})
            continue
        artifacts.emit(row_to_cell(obj, artifacts.run_id, name, n))
        accepted += 1
    return accepted, rejected
