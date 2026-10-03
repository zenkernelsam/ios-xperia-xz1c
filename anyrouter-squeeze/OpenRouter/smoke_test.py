#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""冒烟测试（Python 裸 socket 版）：验证 openrouter_squeeze.py 代理行为。
场景：mock 上游前 2 次返回 500 负载上限，第 3 次成功返回完整 SSE 流。
两种模式：
  default（先发响应头+静默重试）:
    1) 响应头在重试期间就立即发出（TTFB 毫秒级，远小于重试成功时刻 ~1s）；
    2) chunked 流转发完整（含 response.completed 与 output_text.delta）；
    3) 代理日志显示 3 次尝试（2 次 500 + 第 3 次成功）。
  buffer-stream（完整缓冲后一次发）:
    1) Content-Length 响应，body 完整（含 completed 与 delta）；
    2) TTFB ≈ 完成时刻（重试期间零字节）。
"""
import os
import re
import socket
import subprocess
import sys
import time

DIR = os.path.dirname(os.path.abspath(__file__))
MOCK_PORT = 18530
PROXY_PORT = 18531
PY = sys.executable
CREATE_NO_WINDOW = getattr(subprocess, "CREATE_NO_WINDOW", 0) if os.name == "nt" else 0


def kill_port(port):
    """杀掉占用指定端口的残留进程（仅限本测试端口，绝不碰 18181）。"""
    if os.name != "nt":
        return
    try:
        out = subprocess.run(
            ["powershell", "-NoProfile", "-Command",
             f"Get-NetTCPConnection -LocalPort {port} -State Listen -ErrorAction SilentlyContinue "
             f"| Select-Object -ExpandProperty OwningProcess -Unique"],
            capture_output=True, text=True, timeout=20).stdout
        for pid in out.split():
            pid = int(pid)
            if pid != os.getpid():
                print(f"[cleanup] kill leftover pid={pid} on port {port}")
                subprocess.run(["taskkill", "/F", "/PID", str(pid)],
                               capture_output=True, timeout=20)
    except Exception as e:
        print(f"[cleanup] {e}")


def recv_all(sock, deadline):
    sock.settimeout(max(0.05, deadline - time.time()))
    buf = b""
    ttfb = None
    reason = "deadline"
    while time.time() < deadline:
        try:
            chunk = sock.recv(65536)
        except socket.timeout:
            continue
        except OSError as e:
            reason = f"OSError {type(e).__name__}: {e}"
            break
        if not chunk:
            reason = "EOF"
            break
        if ttfb is None:
            ttfb = time.time()
        buf += chunk
    return buf, ttfb, reason


def decode_chunked(raw_body):
    chunks = []
    pos = 0
    while True:
        m = re.match(rb"([0-9a-fA-F]+)\r\n", raw_body[pos:])
        if not m:
            break
        size = int(m.group(1), 16)
        pos += m.end()
        if size == 0:
            break
        chunks.append(raw_body[pos:pos + size])
        pos += size + 2
    return b"".join(chunks), raw_body.endswith(b"0\r\n\r\n") or b"0\r\n\r\n" in raw_body[-16:]


def send_request():
    body = b'{"model":"test/model","stream":true,"input":"hi"}'
    req = (f"POST /api/v1/responses HTTP/1.1\r\n"
           f"Host: 127.0.0.1:{PROXY_PORT}\r\n"
           f"Content-Type: application/json\r\n"
           f"Content-Length: {len(body)}\r\n"
           f"Connection: close\r\n\r\n").encode("ascii") + body
    s = socket.create_connection(("127.0.0.1", PROXY_PORT), timeout=10)
    t0 = time.time()
    s.sendall(req)
    buf, ttfb, end_reason = recv_all(s, t0 + 60)
    s.close()
    return buf, ttfb, end_reason, t0


def run_scenario(mode, proxy_extra_args):
    print(f"\n{'=' * 60}\n场景: {mode}\n{'=' * 60}")
    kill_port(MOCK_PORT)
    kill_port(PROXY_PORT)
    time.sleep(0.5)

    logs = {}
    procs = {}
    mock_log = os.path.join(DIR, "mock.smoke2.out.log")
    proxy_log = os.path.join(DIR, "proxy.smoke2.out.log")
    with open(mock_log, "wb") as f:
        procs["mock"] = subprocess.Popen(
            [PY, "-u", "mock_upstream.py", str(MOCK_PORT), "2"],
            cwd=DIR, stdout=f, stderr=subprocess.STDOUT,
            creationflags=CREATE_NO_WINDOW)
    with open(proxy_log, "wb") as f:
        env = dict(os.environ, OR_DEBUG="1")
        procs["proxy"] = subprocess.Popen(
            [PY, "-u", "openrouter_squeeze.py", "--mode", "proxy",
             "--port", str(PROXY_PORT), "--base-url",
             f"http://127.0.0.1:{MOCK_PORT}/api/v1",
             "--interval", "0.5", "--jitter", "0.1"] + list(proxy_extra_args),
            cwd=DIR, stdout=f, stderr=subprocess.STDOUT,
            creationflags=CREATE_NO_WINDOW, env=env)
    time.sleep(2.0)

    ok = True

    def check(name, cond, detail=""):
        nonlocal ok
        mark = "PASS" if cond else "FAIL"
        if not cond:
            ok = False
        print(f"[{mark}] {name}: {detail}")

    buf, ttfb, end_reason, t0 = send_request()
    total = time.time() - t0
    ttfb_s = (ttfb - t0) if ttfb else None
    print(f"      [info] recv end reason = {end_reason}, total={total:.3f}s")

    head, _, raw_body = buf.partition(b"\r\n\r\n")
    status_line = head.split(b"\r\n", 1)[0].decode("ascii", "replace")
    headers = head.decode("ascii", "replace")
    check("HTTP 状态为 200", "200" in status_line, status_line)

    if mode == "default":
        check("响应头在重试期间即发出 (TTFB<0.5s)",
              ttfb_s is not None and ttfb_s < 0.5,
              f"TTFB={ttfb_s:.3f}s" if ttfb_s is not None else "TTFB=None")
        sse, terminated = decode_chunked(raw_body)
        text = sse.decode("utf-8", "replace")
        print(f"      [info] raw_body len={len(raw_body)}, sse len={len(sse)}")
        check("流包含 response.completed", "response.completed" in text)
        check("流包含 output_text.delta", text.count("output_text.delta") >= 1,
              f"{text.count('output_text.delta')} 个 delta")
        check("流以 chunked 终结块结束", terminated)
    else:  # buffer-stream
        check("响应头在完成前不发 (TTFB>0.6s)",
              ttfb_s is not None and ttfb_s > 0.6,
              f"TTFB={ttfb_s:.3f}s" if ttfb_s is not None else "TTFB=None")
        check("响应为 Content-Length 完整缓冲", "content-length" in headers.lower())
        text = raw_body.decode("utf-8", "replace")
        check("流包含 response.completed", "response.completed" in text)
        check("流包含 output_text.delta", text.count("output_text.delta") >= 1,
              f"{text.count('output_text.delta')} 个 delta")

    with open(proxy_log, "rb") as f:
        log = f.read().decode("utf-8", "replace")
    check("代理日志含 2 次限流重试 + 成功",
          "尝试 #1" in log and "尝试 #2" in log and "重试成功" in log)

    for name, p in procs.items():
        p.terminate()
        try:
            p.wait(timeout=5)
        except Exception:
            p.kill()

    if not ok:
        print(f"\n===== proxy 日志（失败诊断） =====")
        with open(proxy_log, "rb") as f:
            log = f.read().decode("utf-8", "replace")
        for line in log.splitlines()[18:]:
            print(line)
        print(f"===== mock 日志 =====")
        with open(mock_log, "rb") as f:
            print(f.read().decode("utf-8", "replace"))

    print(f"\n[{mode}] RESULT:", "PASS" if ok else "FAIL")
    return ok


def main():
    ok1 = run_scenario("default", [])
    ok2 = run_scenario("buffer-stream", ["--buffer-stream"])
    print("\nOVERALL:", "PASS" if (ok1 and ok2) else "FAIL")
    return 0 if (ok1 and ok2) else 1


if __name__ == "__main__":
    sys.exit(main())
