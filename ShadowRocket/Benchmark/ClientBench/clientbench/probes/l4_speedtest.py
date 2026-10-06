"""L4 — speedtest-go arm through each core's SOCKS5.

speedtest-go v1.8.3's --proxy sets http.Transport.Proxy only; with
-p http (default) the data path goes through the proxy, while
--ping-mode=tcp/icmp and -p tcp bypass it. We therefore always run
--ping-mode=http -p http.

Proxy CONFIRMATION is mechanical, not assumed:
  1. a negative-control run points --proxy at a dead port — if the mock
     server still records hits, the proxy flag was bypassed and every
     core cell is marked not_proxy_confirmed;
  2. the real run's hits are counted — zero hits on a "success" is a
     contradiction and the cell is failed as suspect.

With --custom-url every request lands on the local mock server — no
traffic ever leaves the machine.
"""

from __future__ import annotations

import json
import subprocess
import time
from pathlib import Path

from .. import errors
from ..util import free_tcp_port


def _run_speedtest(bin_path: Path, proxy_url: str | None,
                   custom_url: str, timeout: float,
                   extra: list[str] | None = None) -> dict:
    argv = [str(bin_path), "--jsonl", "--ping-mode=http",
            "--custom-url", custom_url]
    if proxy_url:
        argv += ["--proxy", proxy_url]
    argv += extra or []
    t0 = time.perf_counter()
    try:
        p = subprocess.run(argv, capture_output=True, encoding="utf-8",
                           errors="replace", timeout=timeout)
    except subprocess.TimeoutExpired:
        return {"ok": False, "error_class": errors.TIMEOUT,
                "detail": "speedtest_timeout"}
    except OSError as e:
        return {"ok": False, "error_class": errors.SPAWN_FAILED,
                "detail": type(e).__name__}
    out = {"ok": p.returncode == 0, "exit_code": p.returncode,
           "duration_ms": (time.perf_counter() - t0) * 1000.0,
           "stderr_tail": (p.stderr or "")[-500:]}
    for line in (p.stdout or "").splitlines():
        line = line.strip()
        if not line.startswith("{"):
            continue
        try:
            obj = json.loads(line)
        except json.JSONDecodeError:
            continue
        srv = obj.get("server") or obj
        # speeds are bytes/sec; latency/jitter are nanoseconds
        def _bps2mbps(v):
            return round(v * 8 / 1e6, 3) if isinstance(v, (int, float)) \
                else None
        out["server_url"] = srv.get("url")
        out["server_id"] = srv.get("id")
        out["latency_ms"] = round(srv["latency"] / 1e6, 3) \
            if isinstance(srv.get("latency"), (int, float)) else None
        out["jitter_ms"] = round(srv["jitter"] / 1e6, 3) \
            if isinstance(srv.get("jitter"), (int, float)) else None
        out["dl_mbps"] = _bps2mbps(srv.get("dl_speed"))
        out["ul_mbps"] = _bps2mbps(srv.get("ul_speed"))
        dur = srv.get("test_duration") or {}
        out["test_duration_ms"] = {k: round(v / 1e6, 1) for k, v in
                                   dur.items()
                                   if isinstance(v, (int, float))}
        pl = srv.get("packet_loss") or {}
        if pl.get("sent"):
            out["packet_loss"] = (pl.get("dup", 0) + (pl.get("max") or 0)) \
                / pl["sent"]
    return out


def l4_verify_proxy_honored(bin_path: Path, custom_url: str,
                            hits_fn, timeout: float = 30.0) -> dict:
    """Negative control: --proxy points at a dead loopback port.
    If the mock still records hits, the flag is not honored."""
    dead = free_tcp_port()            # bound then released = dead listener
    before = hits_fn()
    r = _run_speedtest(bin_path, f"socks5://127.0.0.1:{dead}",
                       custom_url, timeout,
                       extra=["--no-download", "--no-upload"])
    delta = hits_fn() - before
    honored = delta == 0
    return {"proxy_honored": honored,
            "hits_with_dead_proxy": delta,
            "exit_code": r.get("exit_code"),
            "detail": "dead_proxy_blocked_all_traffic" if honored
            else "traffic_reached_endpoint_despite_dead_proxy"}


def l4_run(bin_path: Path, prepared, custom_url: str,
           hits_fn, timeout: float = 60.0) -> dict:
    """Real run through the core's SOCKS5 inbound."""
    proxy = (f"socks5://{prepared.socks_user}:{prepared.socks_pass}"
             f"@{prepared.socks_host}:{prepared.socks_port}")
    before = hits_fn()
    r = _run_speedtest(bin_path, proxy, custom_url, timeout)
    hits = hits_fn() - before
    r["endpoint_hits"] = hits
    if r["ok"]:
        if hits == 0:
            r["ok"] = False
            r["error_class"] = errors.PROXY_NOT_CONFIRMED
            r["detail"] = "speedtest_succeeded_but_zero_endpoint_hits"
            r["status_override"] = errors.NOT_PROXY_CONFIRMED
        else:
            r["proxy_confirmation"] = "hits_counted_through_socks5"
    elif r["error_class"] is None:
        r["error_class"] = errors.HTTP_ERROR
        r["detail"] = f"exit_{r.get('exit_code')}:{r['stderr_tail'][:120]}"
    r["measurement_limitation"] = (
        "packet_loss_unavailable_through_proxy;http_ping_only;"
        "tcp_mode_and_icmp_bypass_proxy_flag")
    return r


def l4_runner_direct(bin_path: Path, custom_url: str,
                     timeout: float = 60.0) -> dict:
    """No proxy at all — the speedtest arm's runner-control baseline."""
    return _run_speedtest(bin_path, None, custom_url, timeout)
