"""Probe-level tests for L2/L3/L5/L6/L7 — all offline via fake_core."""

from __future__ import annotations

import struct

import pytest

from clientbench import errors
from clientbench.probes import dns_wire
from clientbench.probes.l2_dns import (l2_dns_tcp_socks, l2_dns_udp_socks,
                                     l2_local_resolve, l2_nxdomain,
                                     l2_timeout_retry)
from clientbench.probes.l3_http import L3_BATTERY, l3_get_big
from clientbench.probes.l5_throughput import l5_run, l5_series, summarize_series
from clientbench.probes.l6_udp import l6_quic_unavailable, l6_udp_burst, \
    l6_udp_echo
from clientbench.probes.l7_soak import l7_soak


class _P:
    """Minimal PreparedCore stand-in bound to a fixture socks server."""
    socks_user = ""
    socks_pass = ""

    def __init__(self, host: str, port: int):
        self.socks_host, self.socks_port = host, port


@pytest.fixture
def p(fake_socks):
    return _P(fake_socks[0], fake_socks[1])


# ---------------------------------------------------------------- dns wire
def test_dns_wire_roundtrip(dns_server):
    rep, ms = dns_wire.udp_query(("127.0.0.1", dns_server.port), "a.test")
    assert rep.rcode == 0 and rep.answers[0].rdata == "127.0.0.9"
    assert ms > 0


def test_dns_wire_nxdomain(dns_server):
    rep, _ = dns_wire.udp_query(("127.0.0.1", dns_server.port), "nx.test")
    assert rep.rcode == 3 and not rep.answers


def test_dns_wire_drop(dns_server):
    with pytest.raises(Exception):
        dns_wire.udp_query(("127.0.0.1", dns_server.port), "drop.test",
                           timeout=0.5)


def test_dns_wire_tcp(dns_server):
    rep, _ = dns_wire.tcp_query(("127.0.0.1", dns_server.port), "a.test")
    assert rep.rcode == 0


def test_dns_wire_aaaa(dns_server):
    rep, _ = dns_wire.udp_query(("127.0.0.1", dns_server.port), "v6.test",
                               dns_wire.QTYPE_AAAA)
    assert rep.answers[0].rdata == "::1"


# ------------------------------------------------------------------- l2
def test_l2_udp_via_socks(p, dns_server):
    r = l2_dns_udp_socks(p, ("127.0.0.1", dns_server.port), "a.test")
    assert r["ok"] and r["rcode"] == 0 and "127.0.0.9" in r["answers"]
    assert r["assoc_ms"] >= 0


def test_l2_tcp_via_socks(p, dns_server):
    r = l2_dns_tcp_socks(p, ("127.0.0.1", dns_server.port), "a.test")
    assert r["ok"] and r["rcode"] == 0


def test_l2_nxdomain(p, dns_server):
    r = l2_nxdomain(p, ("127.0.0.1", dns_server.port), "nx.test")
    assert r["ok"] and r["rcode"] == 3


def test_l2_timeout_retry(p, dns_server):
    r = l2_timeout_retry(p, ("127.0.0.1", dns_server.port), "drop.test",
                         timeout=0.5, retries=2)
    assert r["ok"] and len(r["attempts"]) == 2


def test_l2_local_resolve_localhost():
    r = l2_local_resolve("localhost")
    assert r["ok"] and r["answers"]


# ------------------------------------------------------------------- l3
def test_l3_battery_all_pass(p, origin):
    url = f"http://127.0.0.1:{origin.port}"
    for name, fn in L3_BATTERY:
        r = fn(p, url)
        assert r["ok"], f"{name}: {r}"


def test_l3_get_big_checksum(p, origin):
    url = f"http://127.0.0.1:{origin.port}"
    r = l3_get_big(p, url, size=1 << 20)
    assert r["ok"] and r["bytes"] == (1 << 20)
    import hashlib
    from clientbench.probes.l3_http import expected_body
    assert r["body_sha256"] == hashlib.sha256(
        expected_body(1 << 20)).hexdigest()


# ------------------------------------------------------------------- l5
def test_l5_down_series(p, origin):
    url = f"http://127.0.0.1:{origin.port}"
    s = l5_series(p, url, "down", 64 * 1024, 2, warmup=1, runs=3)
    assert len(s) == 4
    assert s[0]["warmup"] and not any(x["warmup"] for x in s[1:])
    assert all(x["ok"] for x in s)
    agg = summarize_series(s)
    assert agg["n"] == 3 and agg["median_mbps"] > 0


def test_l5_up_and_duplex(p, origin):
    url = f"http://127.0.0.1:{origin.port}"
    up = l5_run(p, url, "up", 64 * 1024, 2)
    assert up["ok"] and up["bytes"] == 2 * 64 * 1024
    dx = l5_run(p, url, "duplex", 64 * 1024, 4)
    assert dx["ok"] and dx["total_connections"] == 4


# ------------------------------------------------------------------- l6
def test_l6_udp_echo_sizes(p, udp_echo):
    for size in (64, 512, 1400):
        r = l6_udp_echo(p, ("127.0.0.1", udp_echo.port), size=size)
        assert r["ok"], f"size={size}: {r}"
        assert r["received"] == size and r["rtt_ms"] >= 0


def test_l6_udp_burst_counts(p, udp_echo):
    r = l6_udp_burst(p, ("127.0.0.1", udp_echo.port), n=12, size=96)
    assert r["ok"] and r["sent"] == 12 and r["received"] == 12
    assert r["loss"] == 0 and r["duplicates"] == 0


def test_l6_udp_burst_loss(p, udp_echo_loss):
    r = l6_udp_burst(p, ("127.0.0.1", udp_echo_loss.port), n=8, size=64)
    assert r["sent"] == 8 and r["loss"] > 0 and not r["ok"]


def test_l6_quic_honest():
    r = l6_quic_unavailable()
    assert r["status"] == errors.UNSUPPORTED


# ------------------------------------------------------------------- l7
def test_l7_soak_short(p, origin):
    url = f"http://127.0.0.1:{origin.port}"
    r = l7_soak(p, url, duration_s=1.5, concurrency=2,
                small_interval_ms=80)
    assert r["ok"] and r["requests"] > 4 and r["bytes"] > 0
    assert r["reconnect_count"] == 0


# ------------------------------------------------- impaired echo fixture
@pytest.fixture
def udp_echo_loss():
    from clientbench.mock.udp_echo import UdpEcho
    srv = UdpEcho(drop_every=4).start()
    yield srv
    srv.stop()
