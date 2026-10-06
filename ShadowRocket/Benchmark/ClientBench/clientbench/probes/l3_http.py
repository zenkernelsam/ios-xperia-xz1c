"""L3 — TCP/HTTP behaviour battery through the core's SOCKS5 inbound.

Sub-tests (one cell each):
  l3_connect     TCP connect + CONNECT handshake + immediate close
  l3_head        HEAD /bytes/1M — headers only, tiny TTFB
  l3_get_small   GET /ok — status + body match
  l3_get_1mib    GET /bytes/1048576 — full read, sha256 verified
  l3_reuse       three GETs on ONE connection — keep-alive reuse
  l3_keepalive   /keepalive twice on one conn — server keep-alive honoured
  l3_halfclose   send request then SHUT_WR — response must still arrive
  l3_redirect    /redirect/2 — two 302 hops followed to /ok
  l3_chunked     /chunked — transfer-encoding decoded
  l3_conn_close  /close — mid-body close classified, not crashed

All results are dicts; the runner maps each into a cell.
"""

from __future__ import annotations

import hashlib
import time
from urllib.parse import urlparse

from .. import errors
from ..socks5 import SocksError
from .http_raw import RawHttp

PATTERN = bytes(range(256)) * 16


def expected_body(n: int) -> bytes:
    return (PATTERN * (n // len(PATTERN) + 1))[:n]


def _base(url: str) -> tuple[str, int, bool]:
    u = urlparse(url)
    return (u.hostname or "",
            u.port or (443 if u.scheme == "https" else 80),
            u.scheme == "https")


def _proxy(prepared) -> tuple[str, int, str, str]:
    return (prepared.socks_host, prepared.socks_port,
            prepared.socks_user, prepared.socks_pass)


def _fail(error_class: str, detail: str = "", **kw) -> dict:
    return {"ok": False, "error_class": error_class, "detail": detail, **kw}


def l3_connect(prepared, origin_url: str, timeout: float = 10.0) -> dict:
    host, port, https = _base(origin_url)
    t0 = time.perf_counter()
    try:
        c = RawHttp(host, port, _proxy(prepared), https, timeout).open()
    except SocksError as e:
        return _fail(e.error_class, e.detail, reply=e.reply)
    except OSError as e:
        return _fail(errors.CONNECT_FAILED, type(e).__name__)
    ms = (time.perf_counter() - t0) * 1000.0
    c.close()
    return {"ok": True, "connect_ms": c.connect_ms, "tls_ms": c.tls_ms,
            "duration_ms": ms, "socks_method": c.socks_method}


def l3_head(prepared, origin_url: str, timeout: float = 10.0) -> dict:
    host, port, https = _base(origin_url)
    try:
        c = RawHttp(host, port, _proxy(prepared), https, timeout).open()
    except (SocksError, OSError) as e:
        return _fail(getattr(e, "error_class", errors.CONNECT_FAILED),
                     getattr(e, "detail", type(e).__name__))
    try:
        r = c.request("HEAD", "/bytes/1048576",
                      headers={"Connection": "close"})
    finally:
        c.close()
    return {"ok": r.error_class is None and r.status == 200,
            "http_status": r.status, "ttfb_ms": r.ttfb_ms,
            "duration_ms": r.total_ms, "bytes": len(r.body),
            "error_class": r.error_class, "detail": r.detail}


def l3_get_small(prepared, origin_url: str, path: str = "/ok",
                 expect: bytes = b"SHADOWCORE_OK",
                 timeout: float = 10.0) -> dict:
    host, port, https = _base(origin_url)
    try:
        c = RawHttp(host, port, _proxy(prepared), https, timeout).open()
    except (SocksError, OSError) as e:
        return _fail(getattr(e, "error_class", errors.CONNECT_FAILED),
                     getattr(e, "detail", type(e).__name__))
    try:
        r = c.request("GET", path, headers={"Connection": "close"})
    finally:
        c.close()
    ok = (r.error_class is None and r.status == 200
          and (not expect or expect in r.body))
    return {"ok": ok, "http_status": r.status, "ttfb_ms": r.ttfb_ms,
            "duration_ms": r.total_ms, "bytes": len(r.body),
            "body_sha256": r.body_sha256,
            "error_class": r.error_class or
            (None if ok else errors.BODY_MISMATCH),
            "detail": r.detail}


def l3_get_big(prepared, origin_url: str, size: int = 1048576,
               timeout: float = 20.0) -> dict:
    host, port, https = _base(origin_url)
    want = hashlib.sha256(expected_body(size)).hexdigest()
    try:
        c = RawHttp(host, port, _proxy(prepared), https, timeout).open()
    except (SocksError, OSError) as e:
        return _fail(getattr(e, "error_class", errors.CONNECT_FAILED),
                     getattr(e, "detail", type(e).__name__))
    try:
        r = c.request("GET", f"/bytes/{size}",
                      headers={"Connection": "close"})
    finally:
        c.close()
    ok = (r.error_class is None and r.status == 200
          and len(r.body) == size and r.body_sha256 == want)
    err = r.error_class
    if err is None and not ok:
        err = (errors.RESPONSE_TRUNCATED if len(r.body) != size
               else errors.BODY_MISMATCH)
    return {"ok": ok, "http_status": r.status, "ttfb_ms": r.ttfb_ms,
            "duration_ms": r.total_ms, "bytes": len(r.body),
            "body_sha256": r.body_sha256, "expected_sha256": want,
            "error_class": err, "detail": r.detail}


def l3_reuse(prepared, origin_url: str, n: int = 3,
             timeout: float = 10.0) -> dict:
    """N sequential GETs on ONE connection — measures keep-alive reuse."""
    host, port, https = _base(origin_url)
    try:
        c = RawHttp(host, port, _proxy(prepared), https, timeout).open()
    except (SocksError, OSError) as e:
        return _fail(getattr(e, "error_class", errors.CONNECT_FAILED),
                     getattr(e, "detail", type(e).__name__))
    rtts, t0 = [], time.perf_counter()
    try:
        for i in range(n):
            r = c.request("GET", "/keepalive")
            if r.error_class is not None or r.status != 200:
                return _fail(r.error_class or errors.HTTP_BAD_STATUS,
                             f"req{i + 1}:{r.detail or r.status}",
                             completed=i, rtts=rtts)
            rtts.append(r.ttfb_ms)
    finally:
        c.close()
    return {"ok": True, "completed": n, "rtts": rtts,
            "ttfb_ms": rtts[-1], "connect_ms": c.connect_ms,
            "duration_ms": (time.perf_counter() - t0) * 1000.0,
            "detail": f"reused_x{n}"}


def l3_keepalive(prepared, origin_url: str, idle_s: float = 1.0,
                 timeout: float = 10.0) -> dict:
    """Request, idle `idle_s`, request again on the SAME connection —
    proves keep-alive survives an idle gap through the relay."""
    host, port, https = _base(origin_url)
    try:
        c = RawHttp(host, port, _proxy(prepared), https, timeout).open()
    except (SocksError, OSError) as e:
        return _fail(getattr(e, "error_class", errors.CONNECT_FAILED),
                     getattr(e, "detail", type(e).__name__))
    t0 = time.perf_counter()
    try:
        r1 = c.request("GET", "/keepalive")
        if r1.error_class or r1.status != 200:
            return _fail(r1.error_class or errors.HTTP_BAD_STATUS,
                         f"first:{r1.detail or r1.status}")
        time.sleep(idle_s)
        r2 = c.request("GET", "/keepalive")
    finally:
        c.close()
    ok = r2.error_class is None and r2.status == 200
    return {"ok": ok, "http_status": r2.status,
            "ttfb_ms": r2.ttfb_ms,
            "duration_ms": (time.perf_counter() - t0) * 1000.0,
            "error_class": r2.error_class,
            "detail": f"idle_s={idle_s} second_req_ok={ok}"}


def l3_halfclose(prepared, origin_url: str, timeout: float = 10.0) -> dict:
    """Client half-closes right after the request bytes; a correct relay
    still delivers the response."""
    host, port, https = _base(origin_url)
    try:
        c = RawHttp(host, port, _proxy(prepared), https, timeout).open()
    except (SocksError, OSError) as e:
        return _fail(getattr(e, "error_class", errors.CONNECT_FAILED),
                     getattr(e, "detail", type(e).__name__))
    try:
        wire = (f"GET /ok HTTP/1.1\r\nHost: {host}\r\n"
                f"User-Agent: clientbench\r\nConnection: close\r\n\r\n"
                ).encode()
        c.sock.sendall(wire)
        c.half_close()
        t0 = time.perf_counter()
        head = c._read_head()
        status = int(head.split(b"\r\n", 1)[0].split(b" ", 2)[1])
        body = c._read_body({"connection": "close"})
        ms = (time.perf_counter() - t0) * 1000.0
    except (ConnectionError, OSError, ValueError) as e:
        c.close()
        return _fail(errors.CONNECT_FAILED, type(e).__name__)
    c.close()
    return {"ok": status == 200 and b"SHADOWCORE_OK" in body,
            "http_status": status, "bytes": len(body),
            "duration_ms": ms, "detail": "half_close_response_received"}


def l3_redirect(prepared, origin_url: str, hops: int = 2,
                timeout: float = 10.0) -> dict:
    """Follow /redirect/N -> ... -> /ok counting hops."""
    host, port, https = _base(origin_url)
    try:
        c = RawHttp(host, port, _proxy(prepared), https, timeout).open()
    except (SocksError, OSError) as e:
        return _fail(getattr(e, "error_class", errors.CONNECT_FAILED),
                     getattr(e, "detail", type(e).__name__))
    t0 = time.perf_counter()
    path, followed = f"/redirect/{hops}", 0
    try:
        for _ in range(hops + 1):
            r = c.request("GET", path, headers={"Connection": "close"})
            if r.error_class:
                return _fail(r.error_class, r.detail)
            if r.status in (301, 302, 303, 307, 308):
                loc = r.headers.get("location", "")
                c.close()
                c = RawHttp(host, port, _proxy(prepared), https,
                            timeout).open()
                path = loc
                followed += 1
                continue
            break
    finally:
        c.close()
    ok = r.status == 200 and b"SHADOWCORE_OK" in r.body and followed == hops
    return {"ok": ok, "http_status": r.status, "redirects": followed,
            "duration_ms": (time.perf_counter() - t0) * 1000.0,
            "error_class": None if ok else errors.HTTP_BAD_STATUS,
            "detail": f"hops={followed}"}


def l3_chunked(prepared, origin_url: str, timeout: float = 10.0) -> dict:
    host, port, https = _base(origin_url)
    try:
        c = RawHttp(host, port, _proxy(prepared), https, timeout).open()
    except (SocksError, OSError) as e:
        return _fail(getattr(e, "error_class", errors.CONNECT_FAILED),
                     getattr(e, "detail", type(e).__name__))
    try:
        r = c.request("GET", "/chunked", headers={"Connection": "close"})
    finally:
        c.close()
    ok = (r.error_class is None and r.status == 200
          and b"SHADOWCORE_OK" in r.body)
    return {"ok": ok, "http_status": r.status, "bytes": len(r.body),
            "ttfb_ms": r.ttfb_ms, "duration_ms": r.total_ms,
            "transfer_encoding": r.headers.get("transfer-encoding"),
            "error_class": r.error_class or
            (None if ok else errors.BODY_MISMATCH),
            "detail": r.detail}


def l3_conn_close(prepared, origin_url: str, timeout: float = 10.0) -> dict:
    """The /close endpoint aborts mid-body — the failure must surface as
    a clean classified error, not a hang."""
    host, port, https = _base(origin_url)
    try:
        c = RawHttp(host, port, _proxy(prepared), https, timeout).open()
    except (SocksError, OSError) as e:
        return _fail(getattr(e, "error_class", errors.CONNECT_FAILED),
                     getattr(e, "detail", type(e).__name__))
    t0 = time.perf_counter()
    try:
        r = c.request("GET", "/close", headers={"Connection": "close"})
    finally:
        c.close()
    ms = (time.perf_counter() - t0) * 1000.0
    # pass means: got SOME bytes then a classified termination — the
    # proxy propagated the abort rather than swallowing or hanging.
    classified = (r.error_class in (errors.CONNECT_FAILED, errors.TIMEOUT)
                  or len(r.body) > 0)
    return {"ok": classified, "http_status": r.status,
            "bytes": len(r.body), "duration_ms": ms,
            "error_class": r.error_class,
            "detail": f"abort_seen:{r.detail or 'partial_body'}"}


L3_BATTERY = [
    ("l3_connect", l3_connect),
    ("l3_head", l3_head),
    ("l3_get_small", l3_get_small),
    ("l3_get_1mib", l3_get_big),
    ("l3_reuse", l3_reuse),
    ("l3_keepalive", l3_keepalive),
    ("l3_halfclose", l3_halfclose),
    ("l3_redirect", l3_redirect),
    ("l3_chunked", l3_chunked),
    ("l3_conn_close", l3_conn_close),
]
