"""Local speedtest.net-protocol endpoint for speedtest-go --custom-url.

Implements exactly what speedtest-go v1.8.3's custom-url mode touches:

  GET  /speedtest/latency.txt        -> small body (HTTPPing, 11 requests)
  HEAD /speedtest/upload.php         -> 200 (upload URL resolution)
  POST /speedtest/upload.php         -> 200 {"size": N} (drains the body)
  GET  /speedtest/random<N>x<M>.jpg  -> N*M deterministic bytes (download)

`hits` counts every request by route family — a dead-proxy negative
control must yield zero hits, which is the mechanical proxy
confirmation for L4.
"""

from __future__ import annotations

import re
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse

_PATTERN = bytes((i * 37 + 11) & 0xFF for i in range(4096))


class _StHandler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    server: "_StServer"

    def log_message(self, *a):
        pass

    def _hit(self, route: str) -> None:
        self.server.hits.append(
            {"route": route, "method": self.command, "ts": time.time(),
             "peer": f"{self.client_address[0]}:{self.client_address[1]}"})

    def _send(self, code: int, body: bytes = b"", ctype: str = "text/plain"):
        self.send_response(code)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Content-Type", ctype)
        self.end_headers()
        if self.command != "HEAD" and body:
            self.wfile.write(body)

    def do_HEAD(self):
        self._route()

    def do_GET(self):
        self._route()

    def do_POST(self):
        self._route()

    def _route(self):
        path = urlparse(self.path).path
        if path.endswith("latency.txt"):
            self._hit("latency")
            self._send(200, b"test=test\n")
        elif path.endswith("upload.php"):
            if self.command == "POST":
                n = int(self.headers.get("Content-Length") or 0)
                left = n
                while left > 0:
                    d = self.rfile.read(min(65536, left))
                    if not d:
                        break
                    left -= len(d)
                self._hit("upload")
                self.server.upload_bytes += n - left
                self._send(200, b'{"status":"ok"}', "application/json")
            else:
                self._hit("upload_head")
                self._send(200, b"")
        elif m := re.search(r"random(\d+)x(\d+)\.jpg$", path):
            self._hit("download")
            n = int(m.group(1)) * int(m.group(2))
            n = min(n, 64 * 1024 * 1024)
            self.send_response(200)
            self.send_header("Content-Length", str(n))
            self.send_header("Content-Type", "image/jpeg")
            self.end_headers()
            if self.command != "HEAD":
                sent = 0
                while sent < n:
                    chunk = _PATTERN[:min(len(_PATTERN), n - sent)]
                    try:
                        self.wfile.write(chunk)
                    except (BrokenPipeError, ConnectionResetError):
                        break
                    sent += len(chunk)
            self.server.download_bytes += n
        else:
            self._hit("other")
            self._send(404, b"nf")


class _StServer(ThreadingHTTPServer):
    daemon_threads = True

    def handle_error(self, request, client_address):
        pass                       # client aborts are normal, stay quiet

    def __init__(self, addr):
        super().__init__(addr, _StHandler)
        self.hits: list[dict] = []
        self.upload_bytes = 0
        self.download_bytes = 0


class SpeedtestServer:
    """Lifecycle wrapper mirroring HttpOrigin."""

    def __init__(self, host: str = "127.0.0.1", port: int = 0):
        self.server = _StServer((host, port))
        self.host, self.port = self.server.server_address[:2]
        self._thread: threading.Thread | None = None

    @property
    def hits(self) -> list[dict]:
        return self.server.hits

    def hit_count(self, route: str | None = None) -> int:
        if route is None:
            return len(self.server.hits)
        return sum(1 for h in self.server.hits if h["route"] == route)

    def start(self) -> "SpeedtestServer":
        self._thread = threading.Thread(target=self.server.serve_forever,
                                        daemon=True, name="st-server")
        self._thread.start()
        return self

    def url(self) -> str:
        return f"http://127.0.0.1:{self.port}/"

    def stop(self) -> None:
        self.server.shutdown()
        self.server.server_close()
