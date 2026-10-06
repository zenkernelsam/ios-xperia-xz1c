"""Deterministic local HTTP origin for tests and offline runs.

Routes:
  /ok            200 'SHADOWCORE_OK'
  /ip            200 JSON {"origin": client_ip}  — exit-identity probe
  /bytes/N       200 deterministic repeating pattern of N bytes
  /status/NNN    NNN response
  /redirect      302 -> /ok ; /redirect/N -> N-1 chain then /ok
  /chunked       chunked response body
  /drip?n=N&ms=M chunked response, M ms between chunks (streaming test)
  /slow?ms=N     delayed response (timeout tests)
  /close         closes the connection mid-body
  /upload        POST any body -> JSON {"bytes": N, "sha256": ...}
  /keepalive     200 tiny body, Connection: keep-alive (reuse tests)
"""

from __future__ import annotations

import hashlib
import json
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse, parse_qs

OK_BODY = b"SHADOWCORE_OK"
_PATTERN = bytes(range(256)) * 16


class _Handler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def log_message(self, *a):  # quiet
        pass

    def _send(self, code: int, body: bytes, headers: dict | None = None,
              chunked: bool = False):
        self.send_response(code)
        if chunked:
            self.send_header("Transfer-Encoding", "chunked")
        else:
            self.send_header("Content-Length", str(len(body)))
        for k, v in (headers or {}).items():
            self.send_header(k, v)
        self.end_headers()
        if chunked:
            for i in range(0, len(body), 7):
                part = body[i:i + 7]
                self.wfile.write(f"{len(part):x}\r\n".encode() + part + b"\r\n")
            self.wfile.write(b"0\r\n\r\n")
        else:
            self.wfile.write(body)

    def do_GET(self):
        u = urlparse(self.path)
        path = u.path
        q = parse_qs(u.query)
        if path == "/ok":
            self._send(200, OK_BODY)
        elif path == "/ip":
            body = json.dumps({"origin": self.client_address[0]}).encode()
            self._send(200, body, {"Content-Type": "application/json",
                                   "X-Exit-Ip": self.client_address[0]})
        elif path.startswith("/bytes/"):
            try:
                n = int(path.split("/")[-1])
            except ValueError:
                self._send(400, b"bad n")
                return
            n = min(n, 64 * 1024 * 1024)
            body = (_PATTERN * (n // len(_PATTERN) + 1))[:n]
            self._send(200, body)
        elif path.startswith("/status/"):
            try:
                code = int(path.split("/")[-1])
            except ValueError:
                code = 500
            self._send(code, b"status")
        elif path.startswith("/redirect"):
            parts = path.split("/")
            if len(parts) > 2 and parts[2].isdigit() and int(parts[2]) > 1:
                self._send(302, b"", {"Location": f"/redirect/{int(parts[2]) - 1}"})
            else:
                self._send(302, b"", {"Location": "/ok"})
        elif path == "/chunked":
            self._send(200, b"chunked-" + OK_BODY, chunked=True)
        elif path == "/drip":
            n = min(int((q.get("n") or ["1024"])[0]), 8 * 1024 * 1024)
            ms = int((q.get("ms") or ["50"])[0])
            body = (_PATTERN * (n // len(_PATTERN) + 1))[:n]
            self.send_response(200)
            self.send_header("Transfer-Encoding", "chunked")
            self.end_headers()
            try:
                for i in range(0, len(body), 1024):
                    part = body[i:i + 1024]
                    self.wfile.write(f"{len(part):x}\r\n".encode()
                                     + part + b"\r\n")
                    self.wfile.flush()
                    time.sleep(ms / 1000.0)
                self.wfile.write(b"0\r\n\r\n")
            except (BrokenPipeError, ConnectionResetError):
                pass
        elif path == "/keepalive":
            self._send(200, b"ka", {"Connection": "keep-alive"})
        elif path == "/slow":
            ms = int((q.get("ms") or ["1000"])[0])
            time.sleep(ms / 1000.0)
            self._send(200, OK_BODY)
        elif path == "/close":
            self.send_response(200)
            self.send_header("Content-Length", "999999")
            self.end_headers()
            self.wfile.write(b"partial")
            self.connection.close()
        else:
            self._send(404, b"not_found")

    def do_POST(self):
        u = urlparse(self.path)
        if u.path == "/upload":
            n = int(self.headers.get("Content-Length") or 0)
            h = hashlib.sha256()
            left = n
            while left > 0:
                d = self.rfile.read(min(65536, left))
                if not d:
                    break
                h.update(d)
                left -= len(d)
            body = json.dumps({"bytes": n - left,
                               "sha256": h.hexdigest()}).encode()
            self._send(200, body, {"Content-Type": "application/json"})
        else:
            self._send(404, b"not_found")

    do_HEAD = do_GET


class _OriginServer(ThreadingHTTPServer):
    def handle_error(self, request, client_address):
        pass                       # keep aborted connections quiet


class HttpOrigin:
    def __init__(self, host: str = "127.0.0.1", port: int = 0):
        self.server = _OriginServer((host, port), _Handler)
        self.host, self.port = self.server.server_address[:2]
        self._thread: threading.Thread | None = None

    def start(self) -> "HttpOrigin":
        self._thread = threading.Thread(target=self.server.serve_forever,
                                        daemon=True, name="http-origin")
        self._thread.start()
        return self

    def url(self, path: str = "/ok") -> str:
        return f"http://127.0.0.1:{self.port}{path}"

    def stop(self) -> None:
        self.server.shutdown()
        self.server.server_close()
