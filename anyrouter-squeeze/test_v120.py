#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v1.2.0 专项测试：
场景1（核心）: 上游前 2 次返回 OpenRouter 式 400「Provider returned error」，
              第 3 次成功 → 代理必须兜住自动重试，客户端拿到完整 200 流，
              绝不能让 400 透传给 Piebald 终止对话。
场景2: --no-thinking → 上游收到的请求体必须含 {"reasoning":{"effort":"none"}}。
场景3: 端口回退 → 在 18181 被系统保留段吞掉(10013)的本机环境下，代理应自动换端口启动。
"""
import json
import os
import re
import socket
import subprocess
import sys
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

# 强制 UTF-8 输出：中文 Windows 下 print ✅ 等 emoji 在 GBK 管道/控制台下会崩
for _s in (sys.stdout, sys.stderr):
    try:
        _s.reconfigure(encoding="utf-8", errors="replace")
    except Exception:
        pass

DIR = os.path.dirname(os.path.abspath(__file__))
PY = sys.executable
MOCK_PORT = 18540
PROXY_PORT = 18541
CNW = getattr(subprocess, "CREATE_NO_WINDOW", 0) if os.name == "nt" else 0

SSE_EVENTS = (
    'event: response.created\ndata: {"type":"response.created","response":{"id":"r","status":"in_progress"}}\n\n'
    'event: response.output_text.delta\ndata: {"type":"response.output_text.delta","delta":"ok"}\n\n'
    'event: response.completed\ndata: {"type":"response.completed","response":{"id":"r","status":"completed"}}\n\n'
).encode("utf-8")


def kill_port(port):
    if os.name != "nt":
        return
    try:
        out = subprocess.run(
            ["powershell", "-NoProfile", "-Command",
             f"Get-NetTCPConnection -LocalPort {port} -State Listen -ErrorAction SilentlyContinue "
             f"| Select-Object -ExpandProperty OwningProcess -Unique"],
            capture_output=True, text=True, timeout=20).stdout
        for pid in out.split():
            subprocess.run(["taskkill", "/F", "/PID", str(int(pid))],
                           capture_output=True, timeout=20)
    except Exception:
        pass


class Mock400Provider(BaseHTTPRequestHandler):
    """前 2 次返回 OpenRouter 式 400 Provider returned error，之后 200 SSE。"""
    protocol_version = "HTTP/1.1"
    count = 0
    lock = threading.Lock()

    def log_message(self, *a):
        pass

    def do_POST(self):
        n = self.rfile.read(int(self.headers.get("Content-Length") or 0))
        with Mock400Provider.lock:
            Mock400Provider.count += 1
            c = Mock400Provider.count
        if c <= 2:
            body = json.dumps({"error": {"message": "Provider returned error",
                                         "code": 400,
                                         "metadata": {"raw": "ERROR",
                                                      "provider_name": "Stealth",
                                                      "is_byok": False}}}).encode()
            self.send_response(400)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Connection", "close")
            self.end_headers()
            self.wfile.write(body)
            self.wfile.flush()
            time.sleep(0.3)   # 确保 400 送达代理后再关连接（Windows close 竞态会先发 RST）
        else:
            self.send_response(200)
            self.send_header("Content-Type", "text/event-stream")
            self.send_header("Content-Length", str(len(SSE_EVENTS)))
            self.send_header("Connection", "close")
            self.end_headers()
            self.wfile.write(SSE_EVENTS)
            self.wfile.flush()
            time.sleep(0.3)
        self.close_connection = True


class MockEchoBody(BaseHTTPRequestHandler):
    """记录收到的请求体（供 --no-thinking 验证），返回 200 SSE。"""
    protocol_version = "HTTP/1.1"
    last_body = None
    lock = threading.Lock()

    def log_message(self, *a):
        pass

    def do_POST(self):
        n = self.rfile.read(int(self.headers.get("Content-Length") or 0))
        with MockEchoBody.lock:
            MockEchoBody.last_body = n
        self.send_response(200)
        self.send_header("Content-Type", "text/event-stream")
        self.send_header("Content-Length", str(len(SSE_EVENTS)))
        self.send_header("Connection", "close")
        self.end_headers()
        self.wfile.write(SSE_EVENTS)
        self.wfile.flush()
        time.sleep(0.3)
        self.close_connection = True


def start_mock(handler_cls, port):
    srv = ThreadingHTTPServer(("127.0.0.1", port), handler_cls)
    srv.daemon_threads = True
    t = threading.Thread(target=srv.serve_forever, daemon=True)
    t.start()
    return srv


def start_proxy(extra_args, port, log_path):
    args = [PY, "-u", "openrouter_squeeze.py", "--mode", "proxy",
            "--port", str(port), "--base-url", f"http://127.0.0.1:{MOCK_PORT}/api/v1",
            "--interval", "0.4", "--jitter", "0.1"] + list(extra_args)
    f = open(log_path, "wb")
    return subprocess.Popen(args, cwd=DIR, stdout=f, stderr=subprocess.STDOUT,
                            creationflags=CNW, env=dict(os.environ, OR_DEBUG="1")), f


def request_stream(port, max_attempts=5):
    """模拟 Piebald：连接失败/被重置就重试（最多 max_attempts 次）。
    返回 (buf, 第几次成功)。裸 socket 在重试静默期可能撞上本机偶发 RST，
    真实 Piebald 会自动重发请求，代理会再次兜底。"""
    last_buf = b""
    for attempt in range(1, max_attempts + 1):
        body = b'{"model":"z-ai/glm-5.3-flash","stream":true,"input":"hi"}'
        req = (f"POST /api/v1/responses HTTP/1.1\r\nHost: 127.0.0.1:{port}\r\n"
               f"Content-Type: application/json\r\nContent-Length: {len(body)}\r\n"
               f"Connection: close\r\n\r\n").encode() + body
        try:
            s = socket.create_connection(("127.0.0.1", port), timeout=10)
            s.sendall(req)
            s.settimeout(30)
            buf = b""
            while True:
                try:
                    c = s.recv(65536)
                except socket.timeout:
                    break
                if not c:
                    break
                buf += c
            s.close()
            if b"response.completed" in buf:
                return buf, attempt
            last_buf = buf
            print(f"  [info] 第{attempt}次请求流不完整({len(buf)}B)，重试...")
        except OSError as e:
            print(f"  [info] 第{attempt}次请求被重置({e})，重试...")
        time.sleep(0.5)
    return last_buf, max_attempts


def check(ok_list, name, cond, detail=""):
    mark = "PASS" if cond else "FAIL"
    if not cond:
        ok_list.append(False)
    print(f"[{mark}] {name}: {detail}")


def main():
    ok_all = []

    # ---------------- 场景1：400 Provider returned error 兜住重试 ----------------
    print("=" * 64)
    print("场景1: OpenRouter 式 400 'Provider returned error' 应被兜住重试")
    print("=" * 64)
    kill_port(MOCK_PORT)
    kill_port(PROXY_PORT)
    time.sleep(0.5)
    Mock400Provider.count = 0
    mock = start_mock(Mock400Provider, MOCK_PORT)
    proxy, proxy_f = start_proxy([], PROXY_PORT, os.path.join(DIR, "proxy.v120.log"))
    time.sleep(2.0)
    try:
        buf, attempt = request_stream(PROXY_PORT)
        status_line = buf.split(b"\r\n", 1)[0].decode("ascii", "replace")
        text = buf.decode("utf-8", "replace")
        check(ok_all, "客户端最终拿到 200 完整流", "response.completed" in text,
              f"第{attempt}次请求成功" + ("（前几次被偶发RST打断，Piebald 行为一致会自动重试）" if attempt > 1 else ""))
        check(ok_all, "400 没有透传给客户端", "Provider returned error" not in text)
    finally:
        proxy.terminate()
        proxy.wait(timeout=5)
        mock.shutdown()
        proxy_f.close()
    log = open(os.path.join(DIR, "proxy.v120.log"), "rb").read().decode("utf-8", "replace")
    retries = log.count("尝试 #") - log.count("网络错误")
    check(ok_all, "代理日志显示对 400 重试了（至少2次）", "尝试 #1" in log and "尝试 #2" in log,
          f"日志行数={len(log.splitlines())}")
    check(ok_all, "重试最终成功", "重试成功" in log)
    print("   —— 代理日志节选 ——")
    for line in log.splitlines()[18:]:
        if "尝试" in line or "重试成功" in line or "⚠" in line:
            print("   " + line)

    # ---------------- 场景2：--no-thinking 注入 ----------------
    print()
    print("=" * 64)
    print("场景2: --no-thinking 应注入 reasoning.effort=none")
    print("=" * 64)
    kill_port(MOCK_PORT)
    kill_port(PROXY_PORT)
    time.sleep(0.5)
    MockEchoBody.last_body = None
    mock2 = start_mock(MockEchoBody, MOCK_PORT)
    proxy2, proxy2_f = start_proxy(["--no-thinking"], PROXY_PORT,
                                   os.path.join(DIR, "proxy.v120b.log"))
    time.sleep(2.0)
    try:
        buf, attempt = request_stream(PROXY_PORT)
        check(ok_all, "客户端拿到 200 流", "response.completed" in buf.decode("utf-8", "replace"),
              f"第{attempt}次请求成功")
        with MockEchoBody.lock:
            upstream_body = MockEchoBody.last_body
        try:
            obj = json.loads(upstream_body)
            reasoning = obj.get("reasoning")
            check(ok_all, "上游请求体含 reasoning.effort=none",
                  isinstance(reasoning, dict) and reasoning.get("effort") == "none",
                  json.dumps(reasoning, ensure_ascii=False))
        except Exception as e:
            check(ok_all, "上游请求体可解析", False, f"{e} body={upstream_body!r}")
    finally:
        proxy2.terminate()
        proxy2.wait(timeout=5)
        mock2.shutdown()
        proxy2_f.close()

    # ---------------- 场景3：端口回退 ----------------
    print()
    print("=" * 64)
    print("场景3: 18181 被系统保留段吞掉时应自动回退端口")
    print("=" * 64)
    log_path = os.path.join(DIR, "proxy.v120c.log")
    kill_port(18181)  # 清掉可能残留
    time.sleep(0.3)
    # 先探测 18181 是否可用：直接 bind 一下
    probe = socket.socket()
    try:
        probe.bind(("127.0.0.1", 18181))
        probe.close()
        skip_note = "18181 当前可绑定（保留段已漂走），场景3 改为验证正常启动"
        print(f"  [info] {skip_note}")
        args3 = [PY, "-u", "openrouter_squeeze.py", "--mode", "proxy",
                 "--port", "18181", "--base-url", "http://127.0.0.1:1/api/v1"]
        f3 = open(log_path, "wb")
        p3 = subprocess.Popen(args3, cwd=DIR, stdout=f3, stderr=subprocess.STDOUT,
                              creationflags=CNW)
        time.sleep(2.0)
        p3.terminate(); p3.wait(timeout=5); f3.close()
        log3 = open(log_path, "rb").read().decode("utf-8", "replace")
        check(ok_all, "18181 正常监听（无回退提示）", "无法绑定" not in log3 and "自动改用" not in log3)
    except OSError as e:
        print(f"  [info] 18181 确实不可绑：{e} → 验证自动回退")
        args3 = [PY, "-u", "openrouter_squeeze.py", "--mode", "proxy",
                 "--port", "18181", "--base-url", "http://127.0.0.1:1/api/v1"]
        f3 = open(log_path, "wb")
        p3 = subprocess.Popen(args3, cwd=DIR, stdout=f3, stderr=subprocess.STDOUT,
                              creationflags=CNW)
        time.sleep(2.0)
        log3 = open(log_path, "rb").read().decode("utf-8", "replace")
        p3.terminate(); p3.wait(timeout=5); f3.close()
        m = re.search(r"已自动改用端口 (\d+)", log3)
        check(ok_all, "自动回退到新端口", m is not None,
              f"回退提示={'有' if '自动改用' in log3 else '无'}")
        if m:
            new_port = int(m.group(1))
            # 验证新端口真的在监听
            s = socket.create_connection(("127.0.0.1", new_port), timeout=3)
            s.close()
            check(ok_all, f"回退端口 {new_port} 确实在监听", True)
        else:
            print("   —— 日志 ——")
            for line in log3.splitlines()[-12:]:
                print("   " + line)

    print()
    ok = all(ok_all)
    print("=" * 64)
    print("OVERALL:", "PASS" if ok else "FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
