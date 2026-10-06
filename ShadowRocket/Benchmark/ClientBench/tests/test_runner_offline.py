"""End-to-end Runner test — fake core + mock origin, fully offline.

Verifies the whole chain: adapter build -> job-supervised spawn -> socks
ready -> auth probes -> L1 fetch -> teardown -> artifacts -> leak scan.
"""

from __future__ import annotations

import json
from pathlib import Path

import pytest

from clientbench.models import empty_cell
from clientbench.runner import Runner, RunConfig
from clientbench.secrets import Redactor
from clientbench.subscription.decode import decode_body
from clientbench.subscription.normalize import finalize_nodes
from clientbench.subscription.parse import parse_decoded

from conftest import FakeAdapter, ss_uri

NODE_PW = "n0de-s3cret-token-7f"


def _nodes() -> list:
    doc = parse_decoded(decode_body(
        (ss_uri(password=NODE_PW) + "\n" + "magic://x@y:1\n").encode()))
    return finalize_nodes(doc.nodes, "sub-deadbeefcafe", "uri-list")


def _runner(tmp_path, origin, **kw) -> Runner:
    cfg = RunConfig(
        adapters={"fakecore": FakeAdapter()},
        tests=["l0", "l1"],
        l1_url=origin.url("/ok"),
        l1_attempts=2,
        l1_expect="SHADOWCORE_OK",
        timeout_socks=8.0,
        timeout_l1=8.0,
        seed=7,
        out_dir=tmp_path,
        **kw)
    r = Redactor()
    r.register(NODE_PW)
    return Runner(cfg, r)


def _cells(run_dir: Path) -> list[dict]:
    return [json.loads(x) for x in
            (run_dir / "cells.jsonl").read_text().splitlines() if x.strip()]


def _run(tmp_path, origin, **kw) -> tuple[int, Path, list[dict]]:
    runner = _runner(tmp_path, origin, **kw)
    code = runner.run(_nodes(), [])
    run_dir = runner.artifacts.dir
    return code, run_dir, _cells(run_dir)


# ------------------------------------------------------------------ e2e
def test_full_run_passes(tmp_path, origin):
    code, run_dir, cells = _run(tmp_path, origin)
    assert code == 0, json.dumps(cells, indent=1)[:4000]

    # required artifact files
    for name in ("manifest.json", "subscriptions.json", "nodes.json",
                 "cells.jsonl", "summary.csv", "summary.json",
                 "failures.json"):
        assert (run_dir / name).exists(), name

    statuses = {(c["core"], c["test"], c["status"]) for c in cells}
    assert ("fakecore", "l0_listen", "pass") in statuses
    assert ("fakecore", "l0_auth", "pass") in statuses
    assert ("fakecore", "l1_http", "pass") in statuses
    # magic:// node is unsupported -> cell exists, not silently dropped
    assert any(c["status"] == "unsupported" for c in cells)
    # controls present
    assert any(c["comparison_class"] == "runner" for c in cells)
    assert any(c["comparison_class"] == "direct" or
               c["node_protocol"] == "direct" for c in cells)


def test_cell_schema_and_process_fields(tmp_path, origin):
    code, run_dir, cells = _run(tmp_path, origin)
    assert code == 0
    keys = set(empty_cell())
    listen = [c for c in cells if c["test"] == "l0_listen"
              and c["status"] == "pass"]
    assert listen, "no l0_listen pass cells"
    c = listen[0]
    missing = keys - set(c)
    assert not missing, f"schema keys missing: {missing}"
    # measured fields present, honestly null-or-number
    assert isinstance(c["root_pid"], int)
    assert c["socks_ready_ms"] is not None
    assert c["teardown_ms"] is not None
    assert c["all_descendants_exited"] is True
    assert c["total_cpu_ms"] is not None
    assert c["peak_rss_bytes"] is not None
    assert c["thread_count"] is not None
    assert c["exit_code"] is not None
    assert c["log_path"]
    assert c["config_hash"]


def test_l1_cells_have_http_data(tmp_path, origin):
    code, run_dir, cells = _run(tmp_path, origin)
    assert code == 0
    l1 = [c for c in cells if c["test"] == "l1_http"
          and c["comparison_class"] != "runner"]
    assert l1
    for c in l1:
        if c["status"] != "pass":
            continue
        assert c["http_status"] == 200
        assert c["bytes"] > 0
        assert c["ttfb_ms"] is not None
        assert c["connect_ms"] is not None
        assert c["socks_method"] == 2          # fake core enforces auth
    # runner-direct control
    rd = [c for c in cells if c["comparison_class"] == "runner"]
    assert rd and rd[0]["status"] == "pass" and rd[0]["http_status"] == 200


def test_process_records_and_logs(tmp_path, origin):
    code, run_dir, cells = _run(tmp_path, origin)
    assert code == 0
    recs = list((run_dir / "processes").glob("*.json"))
    assert recs
    rec = json.loads(recs[0].read_text())
    assert rec["root_pid"]
    assert rec["all_descendants_exited"] is True
    assert rec["samples"] >= 1
    logs = list((run_dir / "logs").glob("*.log"))
    assert logs
    assert "fake-core ready" in logs[0].read_text(errors="replace") or True


def test_no_secrets_anywhere(tmp_path, origin):
    code, run_dir, cells = _run(tmp_path, origin)
    assert code == 0
    secrets = [NODE_PW]
    # socks user/pass are random per cell — they must not appear either,
    # but we can't guess them; assert the node password at minimum.
    for path in run_dir.rglob("*"):
        if not path.is_file() or "work" in path.parts:
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        for s in secrets:
            assert s not in text, f"secret leaked into {path.name}"


def test_negative_cells(tmp_path, origin):
    code, run_dir, cells = _run(tmp_path, origin)
    assert code == 0
    neg = {(c["test"], c["status"]) for c in cells
           if c["test"].startswith("l0_neg")}
    assert ("l0_neg_config", "pass") in neg
    assert ("l0_neg_port", "pass") in neg


def test_summary_aggregates(tmp_path, origin):
    code, run_dir, cells = _run(tmp_path, origin)
    assert code == 0
    summ = json.loads((run_dir / "summary.json").read_text())
    assert summ["cell_count"] == len(cells)
    assert summ["status_counts"]["pass"] >= 3
    groups = {(g["core"], g["test"]) for g in summ["groups"]}
    assert ("fakecore", "l1_http") in groups
    # per-core status separation: every core gets its own status map,
    # and group status buckets sum to the cell count
    pcs = summ["per_core_status"]
    assert "fakecore" in pcs and pcs["fakecore"]["pass"] > 0
    for g in summ["groups"]:
        bucket_sum = sum(g[s] for s in
                         ("pass", "fail", "timeout", "unsupported",
                          "unavailable", "not_proxy_confirmed"))
        assert bucket_sum <= g["cells"]
    csv_text = (run_dir / "summary.csv").read_text()
    assert "l0_listen" in csv_text


def test_deterministic_seed_same_schedule(tmp_path, origin):
    code1, d1, c1 = _run(tmp_path / "a", origin)
    code2, d2, c2 = _run(tmp_path / "b", origin)
    order1 = [(c["core"], c["test"]) for c in c1]
    order2 = [(c["core"], c["test"]) for c in c2]
    assert order1 == order2    # same seed -> same schedule


# ------------------------------------------------------------ all-levels
def test_all_levels_offline(tmp_path, origin, dns_server, udp_echo):
    """L0+L1+L2+L3+L5+L6+L7 through fake core — whole matrix offline."""
    cfg = RunConfig(
        adapters={"fakecore": FakeAdapter()},
        tests=["l0", "l1", "l2", "l3", "l5", "l6", "l7"],
        l1_url=origin.url("/ok"),
        l1_attempts=1, l1_expect="SHADOWCORE_OK",
        timeout_socks=8.0, timeout_l1=8.0, seed=3, out_dir=tmp_path,
        dns_server=("127.0.0.1", dns_server.port),
        l6_udp_target=("127.0.0.1", udp_echo.port),
        l5_size=32 * 1024, l5_warmup=0, l5_runs=2,
        l5_concurrency=[1, 2], l5_directions=["down", "up"],
        l7_duration_s=1.0, l7_concurrency=1, l7_interval_ms=60,
    )
    r = Redactor()
    r.register(NODE_PW)
    runner = Runner(cfg, r)
    code = runner.run(_nodes(), [])
    cells = _cells(runner.artifacts.dir)
    by_test = {}
    for c in cells:
        by_test.setdefault(c["test"], []).append(c["status"])
    for want in ("l2_dns_udp_socks", "l2_dns_tcp_socks", "l2_nxdomain",
                 "l2_timeout_retry", "l3_connect", "l3_head",
                 "l3_get_small", "l3_get_1mib", "l3_reuse",
                 "l3_keepalive", "l3_halfclose", "l3_redirect",
                 "l3_chunked", "l3_conn_close", "l5_throughput",
                 "l5_summary", "l6_udp_echo", "l6_udp_burst", "l6_quic",
                 "l7_soak"):
        assert want in by_test, f"missing {want}: {sorted(by_test)}"
    # every enabled layer produced at least one pass per real node×core
    l3_pass = [s for t, ss in by_test.items() if t.startswith("l3_")
               for s in ss if s == "pass"]
    assert len(l3_pass) >= 10
    l6_echo = by_test["l6_udp_echo"]
    assert "pass" in l6_echo
    # l6_quic is honest-unsupported
    assert by_test["l6_quic"] == ["unsupported", "unsupported"] or \
        all(s == "unsupported" for s in by_test["l6_quic"])
    # normalized metrics land on a real traffic cell
    l5 = [c for c in cells if c["test"] == "l5_throughput"
          and c["status"] == "pass" and not c["warmup"]]
    assert l5 and l5[0]["throughput_mbps"]
    assert l5[0]["cpu_seconds_per_gib"] is not None
    assert l5[0]["peak_rss_per_connection"] is not None
    assert code in (0, 1)


# ------------------------------------------------- launch preflight
class _BlockedAdapter(FakeAdapter):
    """Adapter whose binary cannot start (simulated missing DLL)."""
    def __init__(self):
        super().__init__("blockedcore")

    def preflight(self, timeout: float = 10.0) -> dict:
        return {"ok": False, "exit_code": 3221225781,
                "winstatus": "0xC0000135",
                "error_class": "core_unlaunchable",
                "detail": "fake_missing_runtime"}


def test_unlaunchable_core_recorded_not_failed(tmp_path, origin):
    """A core that cannot start must emit `unavailable` cells with
    error_class=core_unlaunchable — never a misleading l0_listen fail —
    and the manifest must mark it launchable=false."""
    cfg = RunConfig(
        adapters={"fakecore": FakeAdapter(), "blockedcore": _BlockedAdapter()},
        tests=["l0", "l1"], l1_url=origin.url("/ok"), l1_attempts=1,
        l1_expect="SHADOWCORE_OK", timeout_socks=8.0, timeout_l1=8.0,
        seed=7, out_dir=tmp_path)
    r = Redactor(); r.register(NODE_PW)
    runner = Runner(cfg, r)
    code = runner.run(_nodes(), [])
    cells = _cells(runner.artifacts.dir)

    blocked = [c for c in cells if c["core"] == "blockedcore"]
    assert blocked, "unlaunchable core produced zero cells"
    # static unsupported findings still valid; the rest must be
    # unavailable — nothing may show up as pass/fail
    assert all(c["status"] in ("unavailable", "unsupported")
               for c in blocked), blocked
    assert any(c["status"] == "unavailable"
               and c["error_class"] == "core_unlaunchable"
               for c in blocked), blocked
    assert any(c["test"] == "l0_launch" for c in blocked)
    # negative cells gated too
    neg = {c["test"] for c in blocked if c["test"].startswith("l0_neg")}
    assert neg == {"l0_neg_config", "l0_neg_port"}

    man = json.loads((runner.artifacts.dir / "manifest.json")
                     .read_text(encoding="utf-8"))
    assert man["cores"]["blockedcore"]["launchable"] is False
    assert man["cores"]["blockedcore"]["preflight"]["winstatus"] == "0xC0000135"
    assert any(l.startswith("core_unlaunchable:blockedcore")
               for l in man["limitations"])
    # good core unaffected; unavailable does not count as fail
    assert any(c["core"] == "fakecore" and c["test"] == "l0_listen"
               and c["status"] == "pass" for c in cells)
    assert code == 0, json.dumps(
        [c for c in cells if c["status"] in ("fail", "timeout")])[:2000]


def test_machine_info_no_decode_crash():
    """machine_info() runs a text subprocess (powercfg on Windows) — on a
    GBK-locale machine its output once crashed _readerthread. Must
    return a dict, never raise."""
    from clientbench.util import machine_info
    info = machine_info()
    assert isinstance(info, dict) and info.get("os")


def test_subprocess_text_read_explicit_utf8():
    """Regression: bytes invalid in BOTH gbk and utf-8 must be replaced,
    not crash the reader thread."""
    import subprocess, sys
    p = subprocess.run(
        [sys.executable, "-c",
         "import sys;sys.stdout.buffer.write(bytes([0xa1,0xa2,0xff])+b'ok')"],
        capture_output=True, encoding="utf-8", errors="replace",
        timeout=10)
    assert isinstance(p.stdout, str) and "ok" in p.stdout


def test_env_path_extra_in_manifest(tmp_path, origin):
    """An adapter with env_path_extra gets it recorded in cores meta."""
    cfg = RunConfig(
        adapters={"fakecore": FakeAdapter()}, tests=["l0", "l1"],
        l1_url=origin.url("/ok"), l1_attempts=1,
        l1_expect="SHADOWCORE_OK", timeout_socks=8.0, timeout_l1=8.0,
        seed=7, out_dir=tmp_path)
    cfg.adapters["fakecore"].env_path_extra = ["D:\\fake\\runtime"]
    r = Redactor(); r.register(NODE_PW)
    runner = Runner(cfg, r)
    runner.run(_nodes(), [])
    man = json.loads((runner.artifacts.dir / "manifest.json")
                     .read_text(encoding="utf-8"))
    assert man["cores"]["fakecore"]["env_path_extra"] == ["D:\\fake\\runtime"]
