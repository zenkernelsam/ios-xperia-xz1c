"""Fetch subscription content. URL handling rules:

* urllib only, hard timeout, byte cap, no redirect credential forwarding.
* The error path never echoes the URL — only status/digest/host-mask.
* file:// and plain paths read local content (fixtures/tests).
"""

from __future__ import annotations

import time
import urllib.error
import urllib.request
from dataclasses import dataclass, field
from pathlib import Path
from urllib.parse import urlparse

from .. import errors
from ..secrets import sha256_bytes
from .sources import Source

MAX_BYTES = 16 * 1024 * 1024
DEFAULT_TIMEOUT = 20.0
UA = "clientbench/0.1 (+https://localhost)"


@dataclass
class FetchResult:
    ok: bool
    body: bytes = b""
    http_status: int | None = None
    fetched_at: str = ""
    content_sha256: str = ""
    error_class: str | None = None
    detail: str = ""
    elapsed_ms: float | None = None
    # masked final URL after redirects — different masked host proves a
    # cross-host redirect happened; the URL itself is never recorded.
    final_url_masked: str | None = None
    warnings: list[str] = field(default_factory=list)


def _now() -> str:
    from ..util import utc_iso
    return utc_iso()


def _strip_userinfo_url(url: str) -> str:
    """Remove credentials-in-URL before any handling/display."""
    p = urlparse(url)
    if p.username or p.password:
        host = p.hostname or ""
        if p.port:
            host += f":{p.port}"
        p = p._replace(netloc=host)
    return p.geturl()


def _masked_final(url: str) -> str:
    from ..secrets import mask_host
    p = urlparse(url)
    host = mask_host(p.hostname or "")
    if p.port:
        host += f":{p.port}"
    return f"{p.scheme}://{host}{p.path or '/'}"


def fetch(source: Source, timeout: float = DEFAULT_TIMEOUT,
          max_bytes: int = MAX_BYTES) -> FetchResult:
    from ..util import utc_iso
    if source.kind == "file":
        return _fetch_file(source)
    url = source.locator.reveal()
    clean = _strip_userinfo_url(url)
    req = urllib.request.Request(clean, headers={"User-Agent": UA})
    t0 = time.perf_counter()
    try:
        with urllib.request.urlopen(req, timeout=timeout) as resp:
            status = getattr(resp, "status", None) or resp.getcode()
            body = resp.read(max_bytes + 1)
            final = getattr(resp, "url", None) or resp.geturl()
        truncated = len(body) > max_bytes
        if truncated:
            body = body[:max_bytes]
        r = FetchResult(ok=True, body=body, http_status=status,
                        fetched_at=utc_iso(),
                        content_sha256=sha256_bytes(body),
                        elapsed_ms=(time.perf_counter() - t0) * 1000.0)
        if final and _masked_final(final) != _masked_final(clean):
            r.final_url_masked = _masked_final(final)
        if truncated:
            r.warnings.append(errors.FETCH_TOO_LARGE)
        return r
    except urllib.error.HTTPError as e:
        return FetchResult(ok=False, http_status=e.code, fetched_at=utc_iso(),
                           error_class=errors.FETCH_HTTP_ERROR,
                           detail=f"http_{e.code}",
                           elapsed_ms=(time.perf_counter() - t0) * 1000.0)
    except TimeoutError:
        return FetchResult(ok=False, fetched_at=utc_iso(),
                           error_class=errors.FETCH_TIMEOUT, detail="timeout",
                           elapsed_ms=(time.perf_counter() - t0) * 1000.0)
    except Exception as e:  # URLError and friends; never include url text
        detail = type(e).__name__
        reason = getattr(e, "reason", None)
        if reason is not None and "timed out" in str(reason).lower():
            return FetchResult(ok=False, fetched_at=utc_iso(),
                               error_class=errors.FETCH_TIMEOUT,
                               detail="timeout",
                               elapsed_ms=(time.perf_counter() - t0) * 1000.0)
        return FetchResult(ok=False, fetched_at=utc_iso(),
                           error_class=errors.FETCH_FAILED, detail=detail,
                           elapsed_ms=(time.perf_counter() - t0) * 1000.0)


def _fetch_file(source: Source) -> FetchResult:
    from ..util import utc_iso
    p = Path(source.locator.reveal())
    try:
        body = p.read_bytes()
    except OSError as e:
        return FetchResult(ok=False, fetched_at=utc_iso(),
                           error_class=errors.FETCH_FAILED,
                           detail=f"file_{type(e).__name__}")
    return FetchResult(ok=True, body=body, http_status=None,
                       fetched_at=utc_iso(), content_sha256=sha256_bytes(body))
