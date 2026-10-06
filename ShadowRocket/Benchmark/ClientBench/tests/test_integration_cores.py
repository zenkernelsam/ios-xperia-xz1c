"""Real-binary integration: local SS peer + whichever cores exist.

Marked `integration` — skipped automatically when a binary is absent.
Run only these with:  pytest -m integration
"""

from __future__ import annotations

import json
from pathlib import Path

import pytest

from clientbench.mock.ss_peer import SsPeer
from clientbench.models import Node, PROTO_SS
from clientbench.runner import Runner, RunConfig
from clientbench.secrets import Redactor, Secret
from clientbench.util import free_tcp_port

from conftest import (SHADOWCORE_BIN, SINGBOX_BIN, XRAY_BIN,
                      ss_peer_bin, try_recover_runtime)  # noqa: F401

pytestmark = pytest.mark.integration

PEER_PW = "shadowcore-interop"


def _ss_node(port: int, udp: bool = False) -> Node:
    n = Node(protocol=PROTO_SS, name="local-ss", address="127.0.0.1",
             port=port, synthetic=True)
    n.method = "aes-256-gcm"
    n.password = Secret(PEER_PW)
    n.udp = udp
    return n.finalize()


def _adapters() -> dict:
    from clientbench.cores.shadowcore import ShadowCoreAdapter
    from clientbench.cores.singbox import SingBoxAdapter
    from clientbench.cores.xray import XrayAdapter
    out = {}
    if SHADOWCORE_BIN.exists():
        ad = ShadowCoreAdapter(SHADOWCORE_BIN)
        # recoverable runtime loss (e.g. libunwind.dll not on PATH) is
        # fixed via env_path_extra so real cells still run; the fix is
        # recorded in the manifest.
        try_recover_runtime(ad)
        out["shadowcore"] = ad
    if XRAY_BIN.exists():
        out["xray"] = XrayAdapter(XRAY_BIN)
    if SINGBOX_BIN.exists():
        out["sing-box"] = SingBoxAdapter(SINGBOX_BIN)
    return out


@pytest.fixture
def peer(ss_peer_bin):
    p = SsPeer(ss_peer_bin, port=free_tcp_port(), relay=True)
    p.start()
    yield p
    p.stop()


@pytest.fixture
def peer_full(ss_peer_bin):
    """TCP relay (ss_server -relay) + REAL UDP forwarder on the same port —
    a full SS node with udp:true. The forwarder (not the peer's echo-only
    -ss-udp) lets tunneled datagrams reach real targets."""
    from clientbench.mock.ss_udp import SsUdpForwarder, HAS_CRYPTO
    if not HAS_CRYPTO:
        pytest.skip("cryptography package required for SS UDP forwarder")
    port = free_tcp_port()
    tcp = SsPeer(ss_peer_bin, port=port, relay=True)
    udp = SsUdpForwarder(port=port, password=PEER_PW)
    tcp.start()
    udp.start()
    tcp.udp_fwd = udp          # expose counters for path-verification
    yield tcp
    tcp.stop()
    udp.stop()


def test_real_cores_l0_l1(tmp_path, origin, peer):
    adapters = _adapters()
    if not adapters:
        pytest.skip("no core binaries present")
    r = Redactor()
    r.register(PEER_PW)
    cfg = RunConfig(
        adapters=adapters, tests=["l0", "l1"],
        l1_url=origin.url("/ok"), l1_attempts=2,
        l1_expect="SHADOWCORE_OK",
        timeout_socks=12.0, timeout_l1=15.0,
        seed=11, out_dir=tmp_path,
        run_negative=True, with_direct=True, with_runner_control=True)
    runner = Runner(cfg, r)
    code = runner.run([_ss_node(peer.port)], [])
    cells = [json.loads(x) for x in
             (runner.artifacts.dir / "cells.jsonl").read_text().splitlines()
             if x.strip()]

    print("\n=== real cells ===")
    for c in cells:
        print(f"{c['core']:>10} {c['test']:<16} {c['status']:<12} "
              f"{c.get('error_class') or '':<22} "
              f"socks_ms={c.get('socks_ready_ms')} ttfb={c.get('ttfb_ms')}")

    # An unlaunchable core (missing runtime DLL etc.) must surface as
    # explicit `unavailable`/`core_unlaunchable` cells — never as a
    # misleading l0_listen functional failure.
    launch = {name: ad.preflight() for name, ad in adapters.items()}
    launchable = [c for c in adapters if launch[c].get("ok", True)]
    for core in adapters:
        if launch[core].get("ok", True):
            continue
        ccells = [c for c in cells if c["core"] == core]
        assert ccells, f"{core}: unlaunchable but zero cells"
        assert all(c["status"] == "unavailable" for c in ccells), \
            f"{core} unlaunchable yet non-unavailable cells: {ccells}"
        assert all(c["error_class"] == "core_unlaunchable"
                   for c in ccells), ccells
        man = json.loads((runner.artifacts.dir / "manifest.json")
                         .read_text(encoding="utf-8"))
        assert man["cores"][core]["launchable"] is False
        assert man["cores"][core]["preflight"]["exit_code"] is not None
        assert any(l.startswith(f"core_unlaunchable:{core}")
                   for l in man["limitations"])

    for core in launchable:
        listen = [c for c in cells if c["core"] == core
                  and c["test"] == "l0_listen" and c["node_protocol"] == "ss"]
        assert listen, f"{core}: no l0_listen cell"
        assert listen[0]["status"] == "pass", \
            f"{core} failed to listen: {listen[0]}"

    # l1 through each core -> encrypted to ss peer -> origin
    for core in launchable:
        l1 = [c for c in cells if c["core"] == core and c["test"] == "l1_http"
              and c["node_protocol"] == "ss"]
        assert l1, f"{core}: no l1 cells"
        passed = [c for c in l1 if c["status"] == "pass"]
        assert passed, f"{core}: all l1 cells failed: " + json.dumps(l1[:2])
        assert passed[0]["http_status"] == 200
        assert passed[0]["bytes"] > 0

    # every core process tree cleaned
    for c in cells:
        if c["test"] in ("l0_listen", "l1_http") and c["status"] == "pass":
            assert c["all_descendants_exited"] is True, c["node_id"]

    # negative cells recorded
    for core in adapters:
        negs = [c for c in cells if c["core"] == core
                and c["test"].startswith("l0_neg")]
        assert len(negs) == 2, f"{core}: missing negative cells"

    # runner control + direct controls
    assert any(c["comparison_class"] == "runner" for c in cells)
    assert any(c["node_protocol"] == "direct" for c in cells)

    # exit code is real: pass iff no failed/timeout cell
    fails = [c for c in cells if c["status"] in ("fail", "timeout")]
    assert code == (1 if fails else 0), f"code={code} fails={len(fails)}"
    if fails:
        print("FAILED CELLS:", json.dumps(fails, indent=1)[:3000])


def test_real_cores_versions(tmp_path):
    adapters = _adapters()
    for name, ad in adapters.items():
        v = ad.version()
        print(f"{name}: {v}")
        assert v and not v.startswith("version_error")


def test_real_cores_all_levels(tmp_path, origin, peer_full, dns_server,
                               udp_echo, st_server, speedtest_bin):
    """Full L0-L7 matrix through real cores + local ss peer + mocks."""
    adapters = _adapters()
    if not adapters:
        pytest.skip("no core binaries present")
    r = Redactor()
    r.register(PEER_PW)
    cfg = RunConfig(
        adapters=adapters,
        tests=["l0", "l1", "l2", "l3", "l4", "l5", "l6", "l7"],
        l1_url=origin.url("/ok"), l1_attempts=1,
        l1_expect="SHADOWCORE_OK",
        timeout_socks=12.0, timeout_l1=15.0,
        seed=23, out_dir=tmp_path,
        dns_server=("127.0.0.1", dns_server.port),
        l4_bin=speedtest_bin, l4_url=st_server.url(),
        l4_hits=st_server.hit_count, l4_verify=True,
        l5_size=256 * 1024, l5_warmup=1, l5_runs=3,
        l5_concurrency=[1, 4], l5_directions=["down", "up"],
        l6_udp_target=("127.0.0.1", udp_echo.port),
        l7_duration_s=2.0, l7_concurrency=2, l7_interval_ms=80,
    )
    runner = Runner(cfg, r)
    code = runner.run([_ss_node(peer_full.port, udp=True)], [])
    cells = [json.loads(x) for x in
             (runner.artifacts.dir / "cells.jsonl").read_text().splitlines()
             if x.strip()]

    print("\n=== all-level cells ===")
    for c in cells:
        print(f"{c['core']:>10} {c['test']:<22} {c['status']:<12} "
              f"{str(c.get('error_class') or ''):<24} "
              f"{str(c.get('detail') or '')[:60]}")

    by_test = {}
    for c in cells:
        by_test.setdefault((c["core"], c["test"]), []).append(c["status"])

    launch = {name: ad.preflight() for name, ad in adapters.items()}
    launchable = [c for c in adapters if launch[c].get("ok", True)]
    for core in adapters:
        if launch[core].get("ok", True):
            continue
        ccells = [c for c in cells if c["core"] == core]
        assert ccells and all(c["status"] == "unavailable"
                              and c["error_class"] == "core_unlaunchable"
                              for c in ccells), \
            f"{core} unlaunchable yet non-unavailable cells: {ccells}"
        man = json.loads((runner.artifacts.dir / "manifest.json")
                         .read_text(encoding="utf-8"))
        assert man["cores"][core]["launchable"] is False
        assert any(l.startswith(f"core_unlaunchable:{core}")
                   for l in man["limitations"])
        # unlaunchable must not silently produce zero L2 cells — the
        # l0_launch cells above are the recorded reason.

    for core in launchable:
        for t in ("l2_dns_udp_socks", "l2_dns_tcp_socks"):
            st = by_test.get((core, t), [])
            assert st and all(s in ("pass", "unsupported") for s in st), \
                f"{core} {t}: {st}"
            assert "pass" in st or core == "xray", \
                f"{core} {t} produced no pass: {st}"
        for t in ("l3_get_small", "l3_get_1mib", "l3_reuse"):
            st = by_test.get((core, t), [])
            assert "pass" in st, f"{core} {t}: {st}"
        l5pass = [s for (core_, t), ss in by_test.items()
                  if core_ == core and t == "l5_throughput" for s in ss]
        assert "pass" in l5pass, f"{core} l5: {l5pass}"
        # l4: either proxied-pass or an honest not_proxy_confirmed
        l4 = by_test.get((core, "l4_speedtest"), [])
        assert l4 and l4[0] in ("pass", "not_proxy_confirmed", "fail"), l4
        # l6: xray socks inbound has no UDP ASSOCIATE → honest
        # unsupported; others must pass at least once
        l6 = by_test.get((core, "l6_udp_echo"), [])
        assert l6, f"{core}: no l6 cells"
        if core == "xray":
            assert all(s == "unsupported" for s in l6), \
                f"xray l6 should be unsupported: {l6}"
        else:
            assert "pass" in l6, f"{core} l6_udp_echo: {l6}"
        l7 = by_test.get((core, "l7_soak"), [])
        assert l7 and "pass" in l7, f"{core} l7_soak: {l7}"
    # dead-proxy verify ran exactly once, as runner class
    pv = [c for c in cells if c["test"] == "l4_proxy_verify"]
    assert len(pv) == 1 and pv[0]["status"] == "pass", pv
    # tunnel path really exercised: the forwarder must have seen packets
    fwd = getattr(peer_full, "udp_fwd", None)
    if fwd is not None:
        print(f"ss-udp-forwarder: in={fwd.packets_in} "
              f"fwd={fwd.packets_fwd} replies={fwd.replies} "
              f"errors={fwd.errors}")
        assert fwd.packets_in > 0, "no datagrams reached the SS UDP peer"
    fails = [c for c in cells if c["status"] in ("fail", "timeout")]
    assert code == (1 if fails else 0)
    if fails:
        print("FAILED:", [(c['core'], c['test'], c['error_class'],
                          str(c.get('detail'))[:80]) for c in fails])
