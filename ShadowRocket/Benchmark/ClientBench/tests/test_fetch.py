"""Subscription fetch safety — local HTTP servers only."""

from __future__ import annotations

import http.server
import threading

from clientbench.secrets import Secret
from clientbench.subscription.fetch import fetch
from clientbench.subscription.sources import Source
from clientbench.util import free_tcp_port


def _serve(handler_cls):
    srv = http.server.HTTPServer(("127.0.0.1", 0), handler_cls)
    t = threading.Thread(target=srv.serve_forever, daemon=True)
    t.start()
    return srv


def test_fetch_records_elapsed_and_masked_redirect():
    """A 302 to a different port must leave masked final-URL evidence."""
    class Final(http.server.BaseHTTPRequestHandler):
        def do_GET(self):
            body = b"ss://YWVzLTI1Ni1nY206cHc=@1.2.3.4:8388/\n"
            self.send_response(200)
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def log_message(self, *a):
            pass

    final = _serve(Final)
    target_port = final.server_address[1]

    class Redirect(http.server.BaseHTTPRequestHandler):
        def do_GET(self):
            self.send_response(302)
            self.send_header("Location",
                             f"http://127.0.0.1:{target_port}/final")
            self.end_headers()

        def log_message(self, *a):
            pass

    redir = _serve(Redirect)
    try:
        src = Source("url", Secret(
            f"http://127.0.0.1:{redir.server_address[1]}/sub"), "cli")
        src.finalize()
        r = fetch(src, timeout=5.0)
        assert r.ok and r.elapsed_ms is not None and r.elapsed_ms > 0
        # different port -> masked final URL differs -> recorded
        assert r.final_url_masked is not None
        assert f":{target_port}" in r.final_url_masked
        assert "127.0.0.1" not in r.final_url_masked  # host masked
    finally:
        redir.shutdown(); final.shutdown()


def test_fetch_no_redirect_no_final_url():
    class Plain(http.server.BaseHTTPRequestHandler):
        def do_GET(self):
            body = b"ss://YWVzLTI1Ni1nY206cHc=@1.2.3.4:8388/\n"
            self.send_response(200)
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def log_message(self, *a):
            pass

    srv = _serve(Plain)
    try:
        src = Source("url", Secret(
            f"http://127.0.0.1:{srv.server_address[1]}/sub"), "cli")
        src.finalize()
        r = fetch(src, timeout=5.0)
        assert r.ok and r.final_url_masked is None
    finally:
        srv.shutdown()


def test_fetch_http_error_has_status_and_elapsed():
    class Dead(http.server.BaseHTTPRequestHandler):
        def do_GET(self):
            self.send_error(503)

        def log_message(self, *a):
            pass

    srv = _serve(Dead)
    try:
        src = Source("url", Secret(
            f"http://127.0.0.1:{srv.server_address[1]}/sub"), "cli")
        src.finalize()
        r = fetch(src, timeout=5.0)
        assert not r.ok and r.http_status == 503
        assert r.error_class == "fetch_http_error"
        assert r.elapsed_ms is not None
    finally:
        srv.shutdown()
