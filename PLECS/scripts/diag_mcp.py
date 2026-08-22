# -*- coding: utf-8 -*-
"""
诊断 ida-pro-mcp 服务器: 手动启动 + MCP initialize 握手
"""
import json
import subprocess
import sys
import threading
import time

sys.stdout.reconfigure(encoding="utf-8", errors="replace")

PY = r"C:\Users\Cisco He\AppData\Local\Programs\Python\Python312\python.exe"
SERVER = r"C:\Users\Cisco He\AppData\Local\Programs\Python\Python312\Lib\site-packages\ida_pro_mcp\server.py"

print("启动 server.py ...")
p = subprocess.Popen(
    [PY, SERVER],
    stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
)
time.sleep(3)
if p.poll() is not None:
    err = p.stderr.read().decode(errors="replace")
    print("!! 服务器立即退出, exit=%s" % p.returncode)
    print("stderr:", err[:3000])
    sys.exit(1)

req = {
    "jsonrpc": "2.0", "id": 1, "method": "initialize",
    "params": {
        "protocolVersion": "2024-11-05",
        "capabilities": {},
        "clientInfo": {"name": "diag", "version": "1.0"},
    },
}
try:
    p.stdin.write(json.dumps(req).encode("utf-8") + b"\n")
    p.stdin.flush()
except BrokenPipeError:
    print("!! BrokenPipe (服务器未读 stdin 即退出)")
    print("stderr:", p.stderr.read().decode(errors="replace")[:3000])
    sys.exit(1)

result = {}
deadline = time.time() + 20
while time.time() < deadline:
    def reader():
        try:
            result["line"] = p.stdout.readline()
        except Exception as ex:
            result["err"] = str(ex)
    t = threading.Thread(target=reader, daemon=True)
    t.start()
    t.join(timeout=5)
    if "line" in result:
        print("RESPONSE:", result["line"].decode(errors="replace")[:2000])
        break
    print("... 等待响应中 (5s)")
if "line" not in result:
    print("!! 20 秒内无响应")
    print("stderr:", p.stderr.read().decode(errors="replace")[:3000])
p.kill()
