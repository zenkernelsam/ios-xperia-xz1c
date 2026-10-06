"""L4 speedtest-go arm — proxy confirmation is tested, not assumed."""

from __future__ import annotations

import pytest

from clientbench import errors
from clientbench.probes.l4_speedtest import (l4_run, l4_runner_direct,
                                             l4_verify_proxy_honored)

from conftest import SPEEDTEST_BIN  # noqa: F401

pytestmark = pytest.mark.skipif(not SPEEDTEST_BIN.exists(),
                                reason="speedtest-go binary absent")


class _P:
    socks_user = ""
    socks_pass = ""

    def __init__(self, host, port):
        self.socks_host, self.socks_port = host, port


def test_mock_server_routes(st_server):
    """Mock contract: latency.txt / upload.php HEAD+POST / randomNxN.jpg."""
    import urllib.request
    base = st_server.url() + "speedtest/"
    assert urllib.request.urlopen(base + "latency.txt").status == 200
    req = urllib.request.Request(base + "upload.php", method="HEAD")
    assert urllib.request.urlopen(req).status == 200
    body = b"x" * 4096
    req = urllib.request.Request(base + "upload.php", data=body)
    assert urllib.request.urlopen(req).status == 200
    req = urllib.request.Request(base + "random350x350.jpg")
    assert len(urllib.request.urlopen(req).read()) == 350 * 350
    assert st_server.hit_count() >= 4


def test_speedtest_direct_runner(speedtest_bin, st_server):
    r = l4_runner_direct(speedtest_bin, st_server.url(), timeout=120)
    assert r["ok"], r.get("stderr_tail")
    assert r["dl_mbps"] and r["dl_mbps"] > 0
    assert st_server.hit_count() > 0


def test_speedtest_dead_proxy_blocks_all(speedtest_bin, st_server):
    """--proxy at a dead port must produce ZERO hits — the mechanical
    proof the flag is honored."""
    v = l4_verify_proxy_honored(speedtest_bin, st_server.url(),
                                st_server.hit_count, timeout=60)
    assert v["proxy_honored"], v


def test_speedtest_through_socks(speedtest_bin, st_server, fake_socks):
    """Data path through a real SOCKS5 listener — hits prove arrival."""
    p = _P(fake_socks[0], fake_socks[1])
    before = st_server.hit_count()
    r = l4_run(speedtest_bin, p, st_server.url(), st_server.hit_count,
               timeout=120)
    assert r["ok"], r
    assert r["endpoint_hits"] > 0
    assert r["proxy_confirmation"] == "hits_counted_through_socks5"
    assert st_server.hit_count() > before
    assert "packet_loss_unavailable" in r["measurement_limitation"]
