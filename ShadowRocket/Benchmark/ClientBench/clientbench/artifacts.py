"""Run artifact layout + writers.

    artifacts/<run_id>/
      manifest.json          run metadata (no secrets)
      subscriptions.json     fetch provenance per subscription
      nodes.json             normalized node inventory (secrets as digests)
      cells.jsonl            one record per probe attempt
      summary.csv            flat spreadsheet view
      summary.json           grouped aggregates + per-core status split
      failures.json          NON-PASS digest: every non-pass cell
                             (fail/timeout/unsupported/unavailable/
                             not_proxy_confirmed) grouped by key — the
                             file name is historical; `status` inside
                             each bucket is authoritative, not the name
      configs-redacted/      generated configs with secrets masked
      logs/<cell>-{stdout,stderr}.log   core output, secret-scrubbed
      processes/<cell>.json  spawn/tree/teardown record
      work/                  per-cell scratch, deleted after each cell
"""

from __future__ import annotations

import csv
import json
import shutil
from pathlib import Path

from . import SCHEMA_VERSION, __version__
from .canonical import json_hash
from .secrets import Redactor
from .util import JsonlWriter, atomic_write_text, json_dumps, utc_iso

CSV_COLUMNS = [
    "run_id", "node_id", "node_protocol", "core", "test", "attempt",
    "status", "error_class", "http_status", "connect_ms", "tls_ms",
    "ttfb_ms", "duration_ms", "bytes", "throughput_mbps",
    "spawn_ms", "startup_ms", "socks_ready_ms", "teardown_ms",
    "total_cpu_ms", "peak_rss_bytes", "steady_rss_bytes", "idle_rss_bytes",
    "thread_count", "handle_count", "connection_count",
    "orphan_process_count", "all_descendants_exited",
    "socks_method", "socks_reply", "exit_code", "comparison_class",
    "measurement_limitation", "detail",
]


class RunArtifacts:
    def __init__(self, root: Path, run_id: str, redactor: Redactor):
        self.run_id = run_id
        self.redactor = redactor
        self.dir = Path(root) / run_id
        for sub in ("configs-redacted", "logs", "processes", "work"):
            (self.dir / sub).mkdir(parents=True, exist_ok=True)
        self.cells = JsonlWriter(self.dir / "cells.jsonl")
        self._failures: dict[str, dict] = {}
        self._cell_rows: list[dict] = []

    # --------------------------------------------------------------
    def write_manifest(self, manifest: dict) -> None:
        manifest["schema_version"] = SCHEMA_VERSION
        manifest["tool_version"] = __version__
        atomic_write_text(self.dir / "manifest.json",
                          json.dumps(self.redactor.redact_obj(manifest),
                                     ensure_ascii=False, indent=2))

    def write_subscriptions(self, subs: list[dict]) -> None:
        atomic_write_text(self.dir / "subscriptions.json",
                          json.dumps(self.redactor.redact_obj(subs),
                                     ensure_ascii=False, indent=2))

    def write_nodes(self, nodes: list[dict]) -> None:
        atomic_write_text(self.dir / "nodes.json",
                          json.dumps(self.redactor.redact_obj(nodes),
                                     ensure_ascii=False, indent=2))

    # --------------------------------------------------------------
    def write_redacted_config(self, cell_id: str, obj) -> None:
        atomic_write_text(self.dir / "configs-redacted" / f"{cell_id}.json",
                          json.dumps(obj, ensure_ascii=False, indent=2))

    def write_process_record(self, cell_id: str, rec: dict) -> None:
        atomic_write_text(self.dir / "processes" / f"{cell_id}.json",
                          json.dumps(rec, ensure_ascii=False, indent=2))

    def save_logs(self, cell_id: str, workdir: Path) -> dict:
        """Copy stdout/stderr out of a workdir, scrubbing secrets."""
        out: dict = {}
        for name in ("stdout.log", "stderr.log"):
            src = workdir / name
            if not src.exists():
                continue
            text = src.read_text(encoding="utf-8", errors="replace")
            text = self.redactor.redact(text)
            dest = self.dir / "logs" / f"{cell_id}-{name}"
            dest.write_text(text, encoding="utf-8")
            out[name.split(".")[0]] = f"logs/{cell_id}-{name}"
        return out

    def cell_dir(self, cell_id: str) -> Path:
        return self.dir / "work" / cell_id

    # --------------------------------------------------------------
    def emit(self, cell: dict) -> None:
        """Append one cells.jsonl row and feed the aggregations."""
        cell = self.redactor.redact_obj(cell)
        self.cells.write(cell)
        self._cell_rows.append(cell)
        if cell.get("status") not in ("pass", None):
            key = "|".join(str(cell.get(k)) for k in
                           ("core", "node_id", "test", "status", "error_class"))
            bucket = self._failures.setdefault(key, {
                "core": cell.get("core"), "node_id": cell.get("node_id"),
                "node_protocol": cell.get("node_protocol"),
                "test": cell.get("test"), "status": cell.get("status"),
                "error_class": cell.get("error_class"), "count": 0,
                "examples": []})
            bucket["count"] += 1
            if len(bucket["examples"]) < 3:
                bucket["examples"].append({
                    "attempt": cell.get("attempt"),
                    "detail": cell.get("detail"),
                    "started_at": cell.get("started_at")})

    # --------------------------------------------------------------
    def finalize(self, extra_summary: dict | None = None) -> None:
        self.cells.close()
        # summary.csv
        with open(self.dir / "summary.csv", "w", newline="",
                  encoding="utf-8") as f:
            w = csv.DictWriter(f, fieldnames=CSV_COLUMNS,
                               extrasaction="ignore")
            w.writeheader()
            for row in self._cell_rows:
                w.writerow({k: _csv_val(row.get(k)) for k in CSV_COLUMNS})
        # summary.json — grouped per (core, protocol, test)
        _STATUSES = ("pass", "fail", "timeout", "unsupported",
                     "unavailable", "not_proxy_confirmed")
        groups: dict[str, dict] = {}
        per_core: dict[str, dict] = {}
        for c in self._cell_rows:
            key = f"{c.get('core')}|{c.get('node_protocol')}|{c.get('test')}"
            g = groups.setdefault(key, {
                "core": c.get("core"), "node_protocol": c.get("node_protocol"),
                "test": c.get("test"), "cells": 0,
                **{s: 0 for s in _STATUSES},
                "connect_ms": [], "ttfb_ms": [], "total_cpu_ms": [],
                "peak_rss_bytes": []})
            g["cells"] += 1
            st = c.get("status")
            if st in _STATUSES:
                g[st] += 1
            core_key = str(c.get("core"))
            pc = per_core.setdefault(core_key, {s: 0 for s in _STATUSES})
            if st in pc:
                pc[st] += 1
            for src, dst in (("connect_ms", "connect_ms"),
                             ("ttfb_ms", "ttfb_ms"),
                             ("total_cpu_ms", "total_cpu_ms"),
                             ("peak_rss_bytes", "peak_rss_bytes")):
                if isinstance(c.get(src), (int, float)):
                    g[dst].append(c[src])
        for g in groups.values():
            for k in ("connect_ms", "ttfb_ms", "total_cpu_ms", "peak_rss_bytes"):
                vals = sorted(g.pop(k))
                if vals:
                    g[k + "_median"] = vals[len(vals) // 2]
                    g[k + "_p95"] = vals[min(len(vals) - 1,
                                             int(len(vals) * 0.95 + 0.999) - 1)]
                    g[k + "_min"] = vals[0]
                    g[k + "_max"] = vals[-1]
                    g[k + "_n"] = len(vals)
        status_counts = {"pass": 0, "fail": 0, "timeout": 0,
                         "unsupported": 0, "unavailable": 0,
                         "not_proxy_confirmed": 0, "other": 0}
        for c in self._cell_rows:
            status_counts[c.get("status") if c.get("status") in status_counts
                          else "other"] += 1
        summary = {
            "run_id": self.run_id,
            "generated_at": utc_iso(),
            "cell_count": len(self._cell_rows),
            "status_counts": status_counts,
            # per-core status separation — pass/fail/unsupported/
            # unavailable/not_proxy_confirmed never merged across cores
            "per_core_status": per_core,
            "groups": sorted(groups.values(),
                             key=lambda g: (str(g["core"]), str(g["test"]),
                                            str(g["node_protocol"]))),
        }
        if extra_summary:
            summary.update(extra_summary)
        atomic_write_text(self.dir / "summary.json",
                          json.dumps(summary, ensure_ascii=False, indent=2))
        atomic_write_text(self.dir / "failures.json",
                          json.dumps(sorted(self._failures.values(),
                                            key=lambda b: -b["count"]),
                                     ensure_ascii=False, indent=2))

    # --------------------------------------------------------------
    def scan_for_leaks(self) -> list[str]:
        """Final sweep: every text artifact must be free of secrets."""
        leaks: list[str] = []
        for path in self.dir.rglob("*"):
            if not path.is_file() or "work" in path.parts:
                continue
            try:
                text = path.read_text(encoding="utf-8", errors="replace")
            except OSError:
                continue
            scrubbed = self.redactor.redact(text)
            if scrubbed != text:
                leaks.append(str(path.relative_to(self.dir)))
        return leaks


def _csv_val(v):
    if v is None or isinstance(v, bool):
        return "" if v is None else int(v)
    if isinstance(v, float):
        return f"{v:.3f}"
    if isinstance(v, (list, dict)):
        return json_dumps(v)
    return v
