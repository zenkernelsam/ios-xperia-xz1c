"""L5 — controlled throughput against the deterministic origin.

Directions: down (GET /bytes/N), up (POST /upload N), duplex (half the
connections downloading, half uploading simultaneously). Each timed run
is one cell with warmup=False; warmup runs are separate cells with
warmup=True. Every run is raw data — the caller aggregates.

Concurrency c means c parallel HTTP connections, each transferring the
same `size` payload — so bytes_total = size * c per run.
"""

from __future__ import annotations

import hashlib
import threading
import time
from urllib.parse import urlparse

from .. import errors
from .http_raw import RawHttp
from .l3_http import _base, _proxy, expected_body


def _one_download(prepared, host: str, port: int, https: bool,
                  size: int, timeout: float) -> dict:
    try:
        c = RawHttp(host, port, _proxy(prepared), https, timeout).open()
    except Exception as e:
        return {"ok": False, "error_class":
                getattr(e, "error_class", errors.CONNECT_FAILED),
                "detail": getattr(e, "detail", type(e).__name__)}
    try:
        r = c.request("GET", f"/bytes/{size}",
                      headers={"Connection": "close"})
    finally:
        c.close()
    ok = (r.error_class is None and r.status == 200
          and len(r.body) == size
          and r.body_sha256 == hashlib.sha256(expected_body(size)).hexdigest())
    return {"ok": ok, "bytes": len(r.body), "ms": r.total_ms,
            "ttfb_ms": r.ttfb_ms, "error_class": r.error_class,
            "detail": r.detail}


def _one_upload(prepared, host: str, port: int, https: bool,
                size: int, timeout: float) -> dict:
    body = expected_body(size)
    want = hashlib.sha256(body).hexdigest()
    try:
        c = RawHttp(host, port, _proxy(prepared), https, timeout).open()
    except Exception as e:
        return {"ok": False, "error_class":
                getattr(e, "error_class", errors.CONNECT_FAILED),
                "detail": getattr(e, "detail", type(e).__name__)}
    t0 = time.perf_counter()
    try:
        r = c.request("POST", "/upload", body=body,
                      headers={"Content-Type": "application/octet-stream",
                               "Connection": "close"})
    finally:
        c.close()
    import json as _json
    ok, echoed = False, ""
    try:
        echoed = _json.loads(r.body).get("sha256", "")
    except Exception:
        pass
    ok = (r.error_class is None and r.status == 200 and echoed == want)
    return {"ok": ok, "bytes": size, "ms": (time.perf_counter() - t0) * 1000.0,
            "ttfb_ms": r.ttfb_ms, "error_class": r.error_class,
            "detail": r.detail, "echo_sha256_ok": echoed == want}


def l5_run(prepared, origin_url: str, direction: str, size: int,
           concurrency: int, timeout: float = 60.0) -> dict:
    """One timed run at `concurrency` parallel connections.
    Returns aggregate dict with per-connection samples."""
    host, port, https = _base(origin_url)
    if direction not in ("down", "up", "duplex"):
        return {"ok": False, "error_class": errors.BAD_DIRECTION,
                "detail": f"unknown_direction:{direction}",
                "direction": direction, "concurrency": concurrency,
                "bytes": 0}
    t0 = time.perf_counter()
    results: list[dict] = []
    lock = threading.Lock()

    def worker(kind: str):
        if kind == "down":
            r = _one_download(prepared, host, port, https, size, timeout)
        else:
            r = _one_upload(prepared, host, port, https, size, timeout)
        with lock:
            results.append(r)

    if direction == "duplex":
        kinds = (["down"] * (concurrency // 2)
                 + ["up"] * (concurrency - concurrency // 2))
    else:
        kinds = [direction] * concurrency
    threads = [threading.Thread(target=worker, args=(k,), daemon=True)
               for k in kinds]
    for t in threads:
        t.start()
    for t in threads:
        t.join(timeout + 5)
    wall_ms = (time.perf_counter() - t0) * 1000.0
    total_bytes = sum(r.get("bytes") or 0 for r in results if r["ok"])
    ok_n = sum(1 for r in results if r["ok"])
    first_err = next((r for r in results if not r["ok"]), {})
    return {
        "ok": ok_n == len(kinds), "concurrency": concurrency,
        "direction": direction, "bytes": total_bytes,
        "wall_ms": wall_ms,
        "throughput_mbps": round(total_bytes * 8 / (wall_ms / 1000.0) / 1e6, 3)
        if wall_ms > 0 else None,
        "ok_connections": ok_n, "total_connections": len(kinds),
        "error_class": None if ok_n == len(kinds) else
        first_err.get("error_class", errors.CONNECT_FAILED),
        "detail": first_err.get("detail", ""),
        "per_connection_ms": [r.get("ms") for r in results],
    }


def l5_series(prepared, origin_url: str, direction: str, size: int,
              concurrency: int, warmup: int = 1, runs: int = 7,
              timeout: float = 60.0) -> list[dict]:
    """warmup runs (unmarked) then `runs` timed samples."""
    out = []
    for _ in range(max(0, warmup)):
        r = l5_run(prepared, origin_url, direction, size, concurrency,
                   timeout)
        r["warmup"] = True
        out.append(r)
    for i in range(runs):
        r = l5_run(prepared, origin_url, direction, size, concurrency,
                   timeout)
        r["warmup"] = False
        r["attempt"] = i + 1
        out.append(r)
    return out


def summarize_series(samples: list[dict]) -> dict:
    """Median/p95 over the timed (non-warmup) samples."""
    timed = [s for s in samples if not s.get("warmup")]
    mbps = sorted(s["throughput_mbps"] for s in timed
                  if s.get("throughput_mbps") is not None)
    if not mbps:
        return {"n": len(timed), "failures": len(timed)}
    mid = len(mbps) // 2
    median = (mbps[mid] if len(mbps) % 2
              else (mbps[mid - 1] + mbps[mid]) / 2)
    # nearest-rank p95: ceil(0.95*n) — with small n this is just max
    p95i = min(len(mbps) - 1, max(0, int(len(mbps) * 0.95 + 0.5) - 1))
    return {
        "n": len(timed),
        "failures": sum(1 for s in timed if not s["ok"]),
        "median_mbps": round(median, 3),
        "p95_mbps": round(mbps[p95i], 3),
        "max_mbps": round(mbps[-1], 3),
        "min_mbps": round(mbps[0], 3),
    }
