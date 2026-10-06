"""L7 — long-connection / stability soak.

Drives `concurrency` worker loops for `duration_s` seconds. Each worker
issues a small GET every `small_interval_ms`; every `large_every`
iterations it does a bigger GET. A failed request closes the socket and
reconnects — reconnect_count + error_count are first-class outputs, so
a core that silently wedges is visible.

Resource peaks come from the session sampler (shared cell fields); this
probe reports request stats + reconnects + bytes + latency p50/p95.
"""

from __future__ import annotations

import threading
import time
from urllib.parse import urlparse

from .. import errors
from .http_raw import RawHttp
from .l3_http import _base, _proxy


def l7_soak(prepared, origin_url: str, duration_s: float = 60.0,
            concurrency: int = 1, small_interval_ms: float = 250.0,
            large_every: int = 20, large_path: str = "/bytes/262144",
            timeout: float = 10.0) -> dict:
    host, port, https = _base(origin_url)
    deadline = time.perf_counter() + duration_s
    stats = {"requests": 0, "errors": 0, "bytes": 0,
             "reconnects": 0, "rtts": []}
    lock = threading.Lock()

    def worker():
        c: RawHttp | None = None
        it = 0
        while time.perf_counter() < deadline:
            if c is None:
                try:
                    c = RawHttp(host, port, _proxy(prepared), https,
                                timeout).open()
                except Exception:
                    with lock:
                        stats["errors"] += 1
                        stats["reconnects"] += 1
                    time.sleep(0.2)
                    continue
            it += 1
            path = large_path if (it % max(1, large_every) == 0) else "/ok"
            r = c.request("GET", path)
            with lock:
                stats["requests"] += 1
                if r.error_class is not None or r.status != 200:
                    stats["errors"] += 1
                    c.close()
                    c = None
                    stats["reconnects"] += 1
                else:
                    stats["bytes"] += len(r.body)
                    if r.ttfb_ms is not None:
                        stats["rtts"].append(r.ttfb_ms)
            left = deadline - time.perf_counter()
            if left <= 0:
                break
            time.sleep(min(small_interval_ms / 1000.0, left))
        if c is not None:
            c.close()

    t0 = time.perf_counter()
    threads = [threading.Thread(target=worker, daemon=True)
               for _ in range(concurrency)]
    for t in threads:
        t.start()
    for t in threads:
        t.join(timeout=duration_s + 10)
    wall = (time.perf_counter() - t0) * 1000.0
    rtts = sorted(stats["rtts"])
    n = len(rtts)
    med = rtts[n // 2] if n else None
    p95 = rtts[min(n - 1, int(n * 0.95))] if n else None
    return {
        "ok": stats["requests"] > 0 and stats["errors"] == 0,
        "duration_ms": wall, "requests": stats["requests"],
        "error_count": stats["errors"], "reconnect_count":
            stats["reconnects"], "bytes": stats["bytes"],
        "latency_ms": med, "p95_latency_ms": p95,
        "concurrency": concurrency,
        "error_class": None if stats["errors"] == 0 else errors.SOAK_ERRORS,
        "detail": f"req={stats['requests']} err={stats['errors']} "
                  f"reconn={stats['reconnects']}",
    }
