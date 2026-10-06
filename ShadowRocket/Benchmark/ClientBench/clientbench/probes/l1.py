"""L1 — HTTPS/HTTP endpoint fetch over the core's SOCKS5 inbound.

Measures: SOCKS connect (incl. proxy handshake), TLS handshake, TTFB,
total time, bytes, body sha256, HTTP status. Endpoint is fully
configurable — nothing is hardcoded to a public service. A direct
(no-proxy) variant exists for the runner-control baseline cell.
"""

from __future__ import annotations

import socket
import ssl
import time
from dataclasses import dataclass, field
from urllib.parse import urlparse

from .. import errors
from ..secrets import sha256_bytes
from ..socks5 import SocksError, socks5_connect

_UA = "clientbench/0.1"


@dataclass
class L1Result:
    ok: bool = False
    http_status: int | None = None
    connect_ms: float | None = None      # tcp(+socks handshake)+CONNECT
    tls_ms: float | None = None
    ttfb_ms: float | None = None
    total_ms: float | None = None
    bytes_body: int = 0
    body_sha256: str = ""
    socks_method: int | None = None
    socks_reply: int | None = None
    bind_addr: str = ""
    remote_ip: str = ""                  # server-reported exit ip, if any
    error_class: str | None = None
    detail: str = ""
    headers: dict = field(default_factory=dict)


def _read_head(sock: socket.socket, limit: int = 65536) -> tuple[bytes, bytes]:
    buf = b""
    while b"\r\n\r\n" not in buf:
        chunk = sock.recv(4096)
        if not chunk:
            break
        buf += chunk
        if len(buf) > limit:
            raise ValueError("head_too_large")
    head, _, rest = buf.partition(b"\r\n\r\n")
    return head, rest


def _read_body(sock: socket.socket, headers: dict, rest: bytes,
               deadline: float) -> bytes:
    body = rest
    te = headers.get("transfer-encoding", "").lower()
    cl = headers.get("content-length")
    if te == "chunked":
        out = b""
        buf = bytearray(body)
        while True:
            while b"\r\n" not in buf:
                if time.perf_counter() > deadline:
                    raise TimeoutError("chunk_deadline")
                chunk = sock.recv(8192)
                if not chunk:
                    raise ConnectionError("chunk_eof")
                buf += chunk
            line_end = buf.index(b"\r\n")
            size = int(bytes(buf[:line_end]).split(b";")[0], 16)
            del buf[:line_end + 2]
            while len(buf) < size + 2:
                if time.perf_counter() > deadline:
                    raise TimeoutError("chunk_deadline")
                chunk = sock.recv(8192)
                if not chunk:
                    raise ConnectionError("chunk_eof")
                buf += chunk
            out += bytes(buf[:size])
            del buf[:size + 2]
            if size == 0:
                return out
    if cl is not None:
        want = int(cl)
        while len(body) < want:
            if time.perf_counter() > deadline:
                raise TimeoutError("body_deadline")
            chunk = sock.recv(min(65536, want - len(body) + 1))
            if not chunk:
                raise ConnectionError("body_eof_early")
            body += chunk
        return body[:want]
    while True:
        if time.perf_counter() > deadline:
            raise TimeoutError("close_deadline")
        try:
            chunk = sock.recv(65536)
        except socket.timeout:
            raise TimeoutError("close_deadline")
        if not chunk:
            return body
        body += chunk


def _fetch_http(proxy: tuple[str, int, str, str] | None,
                host: str, port: int, url: str,
                timeout: float, insecure_endpoint: bool,
                expect_substring: bytes | None,
                max_bytes: int = 4 * 1024 * 1024) -> L1Result:
    r = L1Result()
    parsed = urlparse(url)
    scheme = parsed.scheme or "http"
    path = parsed.path or "/"
    if parsed.query:
        path += "?" + parsed.query
    t0 = time.perf_counter()
    deadline = t0 + timeout
    if proxy is None:
        try:
            sock = socket.create_connection((host, port), timeout=min(timeout, 10.0))
            r.connect_ms = (time.perf_counter() - t0) * 1000.0
        except ConnectionRefusedError:
            r.error_class = errors.CONNECT_REFUSED
            return r
        except socket.timeout:
            r.error_class = errors.CONNECT_TIMEOUT
            return r
        except OSError as e:
            r.error_class = errors.CONNECT_FAILED
            r.detail = type(e).__name__
            return r
    else:
        try:
            res = socks5_connect(proxy[0], proxy[1], host, port,
                                 username=proxy[2], password=proxy[3],
                                 timeout=min(timeout, 10.0))
        except SocksError as e:
            r.error_class = e.error_class
            r.detail = e.detail
            r.socks_reply = e.reply
            return r
        r.connect_ms = res.handshake_ms
        r.socks_method = res.method
        r.socks_reply = res.reply
        r.bind_addr = f"{res.bind_host}:{res.bind_port}"
        sock = res.sock
    try:
        if scheme == "https":
            ctx = ssl.create_default_context()
            if insecure_endpoint:
                ctx.check_hostname = False
                ctx.verify_mode = ssl.CERT_NONE
            t_tls = time.perf_counter()
            sock = ctx.wrap_socket(sock, server_hostname=host)
            r.tls_ms = (time.perf_counter() - t_tls) * 1000.0
        sock.settimeout(max(1.0, deadline - time.perf_counter()))
        req = (f"GET {path} HTTP/1.1\r\nHost: {host}\r\n"
               f"User-Agent: {_UA}\r\nAccept: */*\r\n"
               f"Connection: close\r\n\r\n").encode()
        t_send = time.perf_counter()
        sock.sendall(req)
        head, rest = _read_head(sock)
        r.ttfb_ms = (time.perf_counter() - t_send) * 1000.0
        line = head.split(b"\r\n", 1)[0].decode("latin1", "replace")
        parts = line.split(" ", 2)
        if len(parts) < 2 or not parts[1].isdigit():
            r.error_class = errors.HTTP_ERROR
            r.detail = "bad_status_line:" + line[:60]
            return r
        r.http_status = int(parts[1])
        headers: dict[str, str] = {}
        for hl in head.split(b"\r\n")[1:]:
            if b":" in hl:
                k, v = hl.split(b":", 1)
                headers[k.decode("latin1").strip().lower()] = v.decode("latin1").strip()
        r.headers = headers
        body = _read_body(sock, headers, rest, deadline)
        if len(body) > max_bytes:
            body = body[:max_bytes]
            r.detail = "body_truncated_at_cap"
        r.bytes_body = len(body)
        r.body_sha256 = sha256_bytes(body)
        r.total_ms = (time.perf_counter() - t0) * 1000.0
        r.remote_ip = headers.get("x-exit-ip", "") or _json_ip(body)
        if expect_substring is not None and expect_substring not in body:
            r.error_class = errors.BODY_MISMATCH
            r.detail = "substring_missing"
            return r
        r.ok = True
        return r
    except ssl.SSLError as e:
        r.error_class = errors.TLS_FAILED
        r.detail = type(e).__name__
        return r
    except TimeoutError:
        r.error_class = errors.TIMEOUT
        r.detail = "body_deadline"
        r.total_ms = (time.perf_counter() - t0) * 1000.0
        return r
    except socket.timeout:
        r.error_class = errors.TIMEOUT
        r.detail = "socket_timeout"
        r.total_ms = (time.perf_counter() - t0) * 1000.0
        return r
    except (ConnectionError, OSError) as e:
        r.error_class = errors.CONNECT_FAILED
        r.detail = type(e).__name__
        r.total_ms = (time.perf_counter() - t0) * 1000.0
        return r
    finally:
        try:
            sock.close()
        except Exception:
            pass


def l1_fetch(socks_host: str, socks_port: int, user: str, pw: str,
             url: str, timeout: float = 15.0,
             insecure_endpoint: bool = False,
             expect_substring: bytes | None = None) -> L1Result:
    parsed = urlparse(url)
    scheme = parsed.scheme or "http"
    host = parsed.hostname or ""
    port = parsed.port or (443 if scheme == "https" else 80)
    return _fetch_http((socks_host, socks_port, user, pw), host, port,
                       url, timeout, insecure_endpoint, expect_substring)


def l1_fetch_direct(url: str, timeout: float = 15.0,
                    insecure_endpoint: bool = False,
                    expect_substring: bytes | None = None) -> L1Result:
    """Direct fetch with no proxy — the runner-control baseline cell."""
    parsed = urlparse(url)
    scheme = parsed.scheme or "http"
    host = parsed.hostname or ""
    port = parsed.port or (443 if scheme == "https" else 80)
    return _fetch_http(None, host, port, url, timeout,
                       insecure_endpoint, expect_substring)


def _json_ip(body: bytes) -> str:
    """Best-effort exit-IP extraction from common {'origin': ip} bodies."""
    import json
    try:
        d = json.loads(body[:4096])
    except Exception:
        return ""
    for k in ("origin", "ip", "query", "exit_ip"):
        v = d.get(k)
        if isinstance(v, str) and v:
            return v.split(",")[0].strip()
    return ""
