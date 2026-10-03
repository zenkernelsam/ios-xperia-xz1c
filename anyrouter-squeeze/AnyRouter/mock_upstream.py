#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""测试用的模拟上游：前 N 次返回 500 负载上限，之后返回 200 SSE。"""
import json
import sys
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

PORT = int(sys.argv[1]) if len(sys.argv) > 1 else 18200
FAILS = int(sys.argv[2]) if len(sys.argv) > 2 else 2


class H(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    count = 0

    def log_message(self, *a):
        pass

    def do_POST(self):
        H.count += 1
        n = H.count
        self.rfile.read(int(self.headers.get("Content-Length") or 0))
        if n <= FAILS:
            data = json.dumps({
                "error": {
                    "message": "当前模型 gpt-5.6-sol 负载已经达到上限，请稍后重试",
                    "type": "new_api_error", "code": "get_channel_failed",
                }
            }).encode("utf-8")
            print(f"[mock] #{n} → HTTP 500 (capacity)", flush=True)
            self.send_response(500)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(data)))
            self.send_header("Connection", "close")
            self.end_headers()
            self.wfile.write(data)
            self.wfile.flush()
            time.sleep(0.3)
        else:
            print(f"[mock] #{n} → HTTP 200 SSE", flush=True)
            body_bytes = b"".join(e.encode("utf-8") for e in [
                'event: response.created\ndata: {"type":"response.created","response":{"id":"r_test","status":"in_progress"}}\n\n',
                'event: response.output_text.delta\ndata: {"type":"response.output_text.delta","delta":"hello from mock"}\n\n',
                'event: response.completed\ndata: {"type":"response.completed","response":{"id":"r_test","status":"completed"}}\n\n',
            ])
            self.send_response(200)
            self.send_header("Content-Type", "text/event-stream")
            self.send_header("Cache-Control", "no-cache")
            # 关键：带 Content-Length + Connection: close，客户端/代理按长度读完，
            # 不依赖"连接关闭"来定界 —— 避免 Windows 上 close 竞态先发 RST 丢数据
            self.send_header("Content-Length", str(len(body_bytes)))
            self.send_header("Connection", "close")
            self.end_headers()
            self.wfile.write(body_bytes)
            self.wfile.flush()
            time.sleep(0.3)  # 留出时间让数据送达对端后再关连接
        self.close_connection = True


ThreadingHTTPServer(("127.0.0.1", PORT), H).serve_forever()
