"""Schema tests for the socks_core_throughput importer (merge contract §4).

Covers: valid rows, missing engine identity, nonzero exit, explicit
unsupported/unavailable rows, secret redaction, cross-class exclusion in
summaries, and out-of-scope measurement classes.
"""

from __future__ import annotations

import csv
import json
from pathlib import Path

import pytest

from clientbench.artifacts import RunArtifacts
from clientbench.external import (import_jsonl, row_to_cell, validate_row,
                                  THROUGHPUT_CLASS)
from clientbench.secrets import Redactor


def _row(**kw) -> dict:
    r = {
        "cell_id": "tp-0001",
        "platform": "macos",
        "measurement_class": THROUGHPUT_CLASS,
        "comparison_class": "macos-socks-core-throughput",
        "harness": {"name": "sbench", "rev": "abc1234"},
        "engine": {"name": "xray", "version": "26.3.27",
                   "sha256": "15c2d007954ac53b"},
        "path": {"client_edge": "socks5", "tunnel": "shadowsocks",
                 "cipher": "aes-256-gcm", "outbound_directness": "tunnel"},
        "params": {"payload_bytes": 67108864, "runs": 5, "warmup": 1,
                   "concurrency": [1, 8]},
        "results": [
            {"concurrency": 1, "median_bytes_per_s": 640600000,
             "cpu_s_per_gib": 11.54, "spread_pct": 6.2},
            {"concurrency": 8, "median_bytes_per_s": 580000000,
             "cpu_s_per_gib": 16.97, "spread_pct": 9.1}],
        "window": {"loadavg_1m": 11.3,
                   "direct_baseline_bytes_per_s": 1815700000},
        "exit_code": 0,
    }
    r.update(kw)
    return r


def _artifacts(tmp_path) -> RunArtifacts:
    return RunArtifacts(tmp_path, "import-test", Redactor())


def _write(tmp_path, rows) -> Path:
    f = tmp_path / "rows.jsonl"
    f.write_text("\n".join(json.dumps(r) for r in rows) + "\n",
                 encoding="utf-8")
    return f


def test_valid_row_imports_as_pass(tmp_path):
    art = _artifacts(tmp_path)
    f = _write(tmp_path, [_row()])
    ok, rej = import_jsonl(f, art)
    art.finalize()
    assert ok == 1 and rej == []
    cell = json.loads(
        (art.dir / "cells.jsonl").read_text().splitlines()[0])
    assert cell["status"] == "pass"
    assert cell["measurement_class"] == THROUGHPUT_CLASS
    assert cell["platform"] == "macos"
    assert cell["comparison_class"] == "macos-socks-core-throughput"
    # identity preserved verbatim
    assert cell["engine"]["sha256"] == "15c2d007954ac53b"
    assert cell["engine"]["version"] == "26.3.27"
    assert cell["engine_sha256"] == "15c2d007954ac53b"
    assert cell["path"]["tunnel"] == "shadowsocks"
    assert cell["window"]["direct_baseline_bytes_per_s"] == 1815700000
    assert cell["exit_code"] == 0
    assert cell["harness"]["name"] == "sbench"
    assert cell["results"][0]["median_bytes_per_s"] == 640600000
    # derived flat metrics
    assert cell["throughput_mbps"] == pytest.approx(5124.8, abs=0.1)
    assert cell["concurrency"] == 8
    assert cell["cpu_seconds_per_gib"] == 11.54
    assert cell["direct_baseline_mbps"] == pytest.approx(14525.6, abs=0.1)


def test_missing_engine_identity_rejected(tmp_path):
    art = _artifacts(tmp_path)
    bad = _row(engine={"name": "xray"})            # no sha256/version/…
    bad2 = _row() ; del bad2["engine"]["sha256"]
    bad2["engine"]["version"] = "26.3.27"
    f = _write(tmp_path, [bad, bad2])
    ok, rej = import_jsonl(f, art)
    assert ok == 0 and len(rej) == 2
    assert any("missing_identity:engine.sha256" in e
               for e in rej[0]["errors"])
    assert not (art.dir / "cells.jsonl").exists() \
        or not (art.dir / "cells.jsonl").read_text().strip()


def test_nonzero_exit_imports_as_fail(tmp_path):
    art = _artifacts(tmp_path)
    r = _row(exit_code=3, results=[],
             detail="engine_spawn_failed")
    f = _write(tmp_path, [r])
    ok, rej = import_jsonl(f, art)
    assert ok == 1 and rej == []
    cell = json.loads(
        (art.dir / "cells.jsonl").read_text().splitlines()[0])
    assert cell["status"] == "fail"
    assert cell["exit_code"] == 3


def test_pass_with_nonzero_exit_rejected(tmp_path):
    art = _artifacts(tmp_path)
    f = _write(tmp_path, [_row(exit_code=1, status="pass")])
    ok, rej = import_jsonl(f, art)
    assert ok == 0 and rej
    assert any("conflict:pass_status_with_nonzero_exit" in e
               for e in rej[0]["errors"])


def test_unsupported_unavailable_passthrough(tmp_path):
    art = _artifacts(tmp_path)
    rows = [
        _row(status="unsupported", results=[], exit_code=None if False else 0,
             reason="engine_lacks_protocol", window=None),
        _row(status="unavailable", exit_code=0, results=[],
             reason="amfi_blocked"),
    ]
    rows[0].pop("window")          # unsupported rows need no window
    rows[1]["window"] = {}         # unavailable rows need no baseline
    f = _write(tmp_path, rows)
    ok, rej = import_jsonl(f, art)
    assert ok == 2 and rej == []
    st = [json.loads(l)["status"]
          for l in (art.dir / "cells.jsonl").read_text().splitlines()]
    assert st == ["unsupported", "unavailable"]


def test_unsupported_without_reason_rejected(tmp_path):
    art = _artifacts(tmp_path)
    r = _row(status="unavailable")
    r.pop("detail", None)
    f = _write(tmp_path, [r])
    ok, rej = import_jsonl(f, art)
    assert ok == 0
    assert any("missing:reason_for_status" in e for e in rej[0]["errors"])


def test_other_measurement_classes_rejected(tmp_path):
    art = _artifacts(tmp_path)
    f = _write(tmp_path, [_row(measurement_class="native_utun"),
                          _row(measurement_class="function_replay")])
    ok, rej = import_jsonl(f, art)
    assert ok == 0 and len(rej) == 2
    assert all("measurement_class_out_of_scope" in ",".join(r["errors"])
               for r in rej)


def test_secret_redaction_on_import(tmp_path):
    red = Redactor()
    red.register("s3cr3t-tp-token")
    art = RunArtifacts(tmp_path, "import-red", red)
    f = _write(tmp_path, [_row(detail="auth=s3cr3t-tp-token ok")])
    ok, rej = import_jsonl(f, art)
    art.finalize()
    assert ok == 1
    blob = (art.dir / "cells.jsonl").read_text()
    assert "s3cr3t-tp-token" not in blob


def test_cross_class_never_aggregated(tmp_path):
    """A native_utun-style functional cell and a throughput row must never
    share an aggregation group or a per-class status bucket."""
    art = _artifacts(tmp_path)
    # local functional cell (defaults to socks_core)
    from clientbench.models import empty_cell
    c = empty_cell()
    c.update(run_id=art.run_id, core="xray", test="l3_fetch",
             node_protocol="ss", status="pass")
    art.emit(c)
    f = _write(tmp_path, [_row()])
    import_jsonl(f, art)
    art.finalize()
    s = json.loads((art.dir / "summary.json").read_text())
    assert set(s["per_measurement_class"]) == {"socks_core",
                                             THROUGHPUT_CLASS}
    assert s["per_measurement_class"]["socks_core"]["pass"] == 1
    assert s["per_measurement_class"][THROUGHPUT_CLASS]["pass"] == 1
    # groups are keyed by measurement_class first — no mixed group exists
    for g in s["groups"]:
        assert g["measurement_class"] in ("socks_core", THROUGHPUT_CLASS)


def test_summary_csv_has_measurement_class_column(tmp_path):
    art = _artifacts(tmp_path)
    f = _write(tmp_path, [_row()])
    import_jsonl(f, art)
    art.finalize()
    with open(art.dir / "summary.csv", encoding="utf-8") as fh:
        rows = list(csv.DictReader(fh))
    assert rows[0]["measurement_class"] == THROUGHPUT_CLASS
    assert rows[0]["platform"] == "macos"
    assert rows[0]["engine_sha256"] == "15c2d007954ac53b"


def test_attach_append_regenerates_summary(tmp_path):
    """--into mode: pre-existing rows are kept, summary covers the union."""
    art = _artifacts(tmp_path)
    f = _write(tmp_path, [_row()])
    import_jsonl(f, art)
    art.finalize()
    # reopen and append a second row
    art2 = RunArtifacts.attach(art.dir, Redactor())
    f2 = _write(tmp_path, [_row(cell_id="tp-0002",
                                engine={"name": "sing-box",
                                        "sha256": "b838de45bd0b2e6d"})])
    ok, rej = import_jsonl(f2, art2)
    art2.finalize()
    assert ok == 1
    cells = [json.loads(l) for l in
             (art.dir / "cells.jsonl").read_text().splitlines()]
    assert len(cells) == 2
    s = json.loads((art.dir / "summary.json").read_text())
    assert s["cell_count"] == 2
    assert s["per_measurement_class"][THROUGHPUT_CLASS]["pass"] == 2
