"""Small raw HTTP/1.1 client over a socket — reused by L3/L5/L7 probes.

Keeps the socket alive across requests so connection-reuse and
keep-alive behaviour are measurable. All I/O is measured at the socket
level: this is deliberately NOT requests/urllib — the timing numbers
are the artifact.
"""

from __future__ import annotations

import hashlib
import socket
import ssl
import time
from dataclasses import dataclass, field

from .. import errors
from ..socks5 import SocksError, socks5_connect

_UA = "clientbench/0.1"


@dataclass
class RawResponse:
    status: int = 0
    headers: dict = field(default_factory=dict)
    body: bytes = b""
    ttfb_ms: float | None = None
    total_ms: float | None = None
    body_sha256: str = ""
    error_class: str | None = None
    detail: str = ""


class RawHttp:
    """One keep-alive connection (direct or through SOCKS5)."""

    def __init__(self, host: str, port: int,
                 proxy: tuple[str, int, str, str] | None = None,
                 https: bool = False, timeout: float = 15.0,
                 insecure_tls: bool = False):
        self.host, self.port, self.https = host, port, https
        self.proxy = proxy
        self.timeout = timeout
        self.insecure_tls = insecure_tls
        self.sock: socket.socket | None = None
        self.connect_ms: float | None = None
        self.tls_ms: float | None = None
        self.socks_method: int | None = None
        self._buf = b""

    # --------------------------------------------------------------
    def open(self) -> "RawHttp":
        t0 = time.perf_counter()
        if self.proxy is None:
            self.sock = socket.create_connection((self.host, self.port),
                                                 timeout=self.timeout)
            self.connect_ms = (time.perf_counter() - t0) * 1000.0
        else:
            r = socks5_connect(self.proxy[0], self.proxy[1],
                               self.host, self.port,
                               username=self.proxy[2], password=self.proxy[3],
                               timeout=self.timeout)
            self.sock = r.sock
            self.socks_method = r.method
            self.connect_ms = r.handshake_ms
        self.sock.settimeout(self.timeout)
        if self.https:
            ctx = ssl.create_default_context()
            if self.insecure_tls:
                ctx.check_hostname = False
                ctx.verify_mode = ssl.CERT_NONE
            t1 = time.perf_counter()
            self.sock = ctx.wrap_socket(self.sock, server_hostname=self.host)
            self.tls_ms = (time.perf_counter() - t1) * 1000.0
        return self

    def close(self) -> None:
        if self.sock is not None:
            try:
                self.sock.close()
            except OSError:
                pass
            self.sock = None

    def half_close(self) -> None:
        if self.sock is not None:
            try:
                self.sock.shutdown(socket.SHUT_WR)
            except OSError:
                pass

    # --------------------------------------------------------------
    def request(self, method: str, path: str, body: bytes = b"",
                headers: dict | None = None, read_body: bool = True,
                deadline_s: float | None = None) -> RawResponse:
        """Send one request on the open socket; read the full response."""
        r = RawResponse()
        if self.sock is None:
            r.error_class = errors.CONNECT_FAILED
            r.detail = "socket_closed"
            return r
        hdr = {"Host": self.host, "User-Agent": _UA,
               "Accept": "*/*", **(headers or {})}
        if body:
            hdr.setdefault("Content-Length", str(len(body)))
        wire = (f"{method} {path} HTTP/1.1\r\n"
                + "".join(f"{k}: {v}\r\n" for k, v in hdr.items())
                + "\r\n").encode() + body
        t0 = time.perf_counter()
        try:
            self.sock.sendall(wire)
            head = self._read_head()
            r.ttfb_ms = (time.perf_counter() - t0) * 1000.0
            parts = head.split(b"\r\n", 1)[0].split(b" ", 2)
            if len(parts) < 2 or not parts[1].isdigit():
                r.error_class = errors.HTTP_ERROR
                r.detail = "bad_status_line"
                return r
            r.status = int(parts[1])
            for line in head.split(b"\r\n")[1:]:
                if b":" in line:
                    k, v = line.split(b":", 1)
                    r.headers[k.decode("latin1").strip().lower()] = \
                        v.decode("latin1").strip()
            if read_body and method != "HEAD":
                r.body = self._read_body(r.headers)
            elif self._buf:
                # head-read overshoot belongs to the body we just skipped;
                # with Connection:close it is garbage anyway, with
                # keep-alive it would corrupt the next response — drop it.
                self._buf = b""
            r.body_sha256 = hashlib.sha256(r.body).hexdigest()
            r.total_ms = (time.perf_counter() - t0) * 1000.0
        except socket.timeout:
            r.error_class = errors.TIMEOUT
            r.detail = "read_timeout"
            r.total_ms = (time.perf_counter() - t0) * 1000.0
        except (ConnectionError, OSError) as e:
            r.error_class = errors.CONNECT_FAILED
            r.detail = type(e).__name__
            r.total_ms = (time.perf_counter() - t0) * 1000.0
        return r

    # --------------------------------------------------------------
    def _recv_some(self, n: int = 65536) -> bytes:
        d = self.sock.recv(n)
        if not d:
            raise ConnectionError("eof")
        return d

    def _read_head(self) -> bytes:
        while b"\r\n\r\n" not in self._buf:
            self._buf += self._recv_some(8192)
            if len(self._buf) > 65536:
                raise ConnectionError("head_too_large")
        head, _, self._buf = self._buf.partition(b"\r\n\r\n")
        return head

    def _read_exact(self, n: int) -> bytes:
        while len(self._buf) < n:
            self._buf += self._recv_some()
        out, self._buf = self._buf[:n], self._buf[n:]
        return out

    def _read_body(self, headers: dict) -> bytes:
        te = headers.get("transfer-encoding", "").lower()
        if "chunked" in te:
            out = b""
            while True:
                while b"\r\n" not in self._buf:
                    self._buf += self._recv_some(8192)
                i = self._buf.index(b"\r\n")
                size = int(self._buf[:i].split(b";")[0], 16)
                self._buf = self._buf[i + 2:]
                if size == 0:
                    # trailer lines until blank
                    while True:
                        while b"\r\n" not in self._buf:
                            self._buf += self._recv_some(8192)
                        j = self._buf.index(b"\r\n")
                        line = self._buf[:j]
                        self._buf = self._buf[j + 2:]
                        if not line:
                            return out
                out += self._read_exact(size)
                self._buf = self._buf[2:]    # trailing CRLF
        cl = headers.get("content-length")
        if cl is not None:
            return self._read_exact(int(cl))
        # connection-close delimited
        out = bytes(self._buf)
        self._buf = b""
        while True:
            try:
                out += self._recv_some()
            except (ConnectionError, socket.timeout):
                return out
