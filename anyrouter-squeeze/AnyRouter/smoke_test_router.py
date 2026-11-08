#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""model 分流冒烟测试（自包含，不碰真实中转站）

做法：
  1) 起两个 mock 上游，分别自称 ANYSIDE / AGENTSIDE（内容写进 SSE，用来判断打到了谁）
  2) 用环境变量把 ANYROUTER_BASE_URL / AGENTROUTER_BASE_URL 指到这两个 mock
  3) 起代理 --router true，发不同 model 的请求，看落到哪个上游
  4) 再起一个不带 --router 的代理，确认全部走默认 provider

用法：
    python smoke_test_router.py
退出码 0 = 全部通过。
"""
import json
import os
import socket
import subprocess
import sys
import tempfile
import time
from urllib import request as urlreq

HERE = os.path.dirname(os.path.abspath(__file__))
PY = sys.executable
PORT_ANY = 18230
PORT_AGENT = 18231
PORT_PROXY_ROUTED = 18195
PORT_PROXY_PLAIN = 18196


def wait_port(port, timeout=20.0):
    """等端口 listen（最多 timeout 秒）。"""
    end = time.time() + timeout
    while time.time() < end:
        try:
            with socket.create_connection(("127.0.0.1", port), timeout=0.5):
                return True
        except OSError:
            time.sleep(0.2)
    return False


def post_responses(port, model, timeout=40):
    """向本地代理发一条流式请求，返回响应正文。"""
    body = json.dumps({"model": model, "stream": True, "input": "hi"}).encode("utf-8")
    req = urlreq.Request(
        f"http://127.0.0.1:{port}/v1/responses",
        data=body,
        headers={"Content-Type": "application/json"},
        method="POST",
    )
    with urlreq.urlopen(req, timeout=timeout) as resp:
        return resp.read().decode("utf-8", "replace")


def which_side(text):
    for name in ("ANYSIDE", "AGENTSIDE"):
        if name in text:
            return name
    return "???"


def start(cmd, env=None, logfile=None):
    """起一个子进程；logfile 给了就把它的 stdout 写进去（用于断言用了哪张 Key）。"""
    out = open(logfile, "w", encoding="utf-8") if logfile else subprocess.DEVNULL
    return subprocess.Popen(cmd, cwd=HERE, env=env,
                            stdout=out, stderr=subprocess.STDOUT)


def main():
    env = os.environ.copy()
    env.update({
        "ANYROUTER_BASE_URL": f"http://127.0.0.1:{PORT_ANY}/v1",
        "AGENTROUTER_BASE_URL": f"http://127.0.0.1:{PORT_AGENT}/v1",
        # any：一次性 Key 在前（--redeem-key any），agent：只用常驻 Key
        "ANYROUTER_KEYS": "any-personal-key-long",
        "ANYROUTER_REDEEM_KEYS": '["any-buy-key-long"]',
        "AGENTROUTER_KEYS": "agent-big-key-long,agent-small-key-long",
        "AGENTROUTER_REDEEM_KEYS": "[]",
    })

    log_any = os.path.join(tempfile.gettempdir(), "smoke_anyside.log")
    log_agent = os.path.join(tempfile.gettempdir(), "smoke_agentside.log")
    procs, ok = [], True

    def check(name, cond, detail=""):
        nonlocal ok
        ok = ok and cond
        print(f"[{'PASS' if cond else 'FAIL'}] {name}" + (f": {detail}" if detail else ""))

    try:
        procs.append(start([PY, "mock_upstream.py", str(PORT_ANY), "0", "ANYSIDE"], env, log_any))
        procs.append(start([PY, "mock_upstream.py", str(PORT_AGENT), "0", "AGENTSIDE"], env, log_agent))
        check("两个 mock 上游已启动", wait_port(PORT_ANY) and wait_port(PORT_AGENT))

        # ---- 分流开启 ----
        procs.append(start([PY, "anyroute_squeeze.py", "--mode", "proxy",
                            "--port", str(PORT_PROXY_ROUTED),
                            "--provider", "any", "--redeem-key", "any",
                            "--router", "true", "--buffer-stream",
                            "--interval", "0.3", "--jitter", "0.1"], env))
        check("代理（--router true）已启动", wait_port(PORT_PROXY_ROUTED))

        cases = [
            ("gpt-6.1-sol", "ANYSIDE", "映射 gpt-6.1-sol=any"),
            ("gpt-6-astra", "AGENTSIDE", "映射 gpt-6-astra=agent"),
            ("some-unmapped-model", "ANYSIDE", "未配映射 → 回落默认 --provider any"),
        ]
        for model, want, why in cases:
            got = which_side(post_responses(PORT_PROXY_ROUTED, model))
            check(f"分流: model={model}", got == want, f"→ {got}（期望 {want}，{why}）")

        # ---- Key 归属（必须在启动"无分流代理"之前读日志，否则会混入个人 Key 记录）----
        time.sleep(0.5)
        any_log = open(log_any, encoding="utf-8", errors="replace").read() if os.path.exists(log_any) else ""
        agent_log = open(log_agent, encoding="utf-8", errors="replace").read() if os.path.exists(log_agent) else ""
        check("AnyRouter 实际用的是【一次性】Key",
              "any-buy...long" in any_log and "any-per...long" not in any_log, "mock 日志里的 key")
        check("AgentRouter 实际用的是【个人】Key（不碰一次性）",
              "agent-b...long" in agent_log and "any-buy...long" not in agent_log, "mock 日志里的 key")

        # ---- 分流关闭：即使 model 有映射，也一律走默认 provider ----
        procs.append(start([PY, "anyroute_squeeze.py", "--mode", "proxy",
                            "--port", str(PORT_PROXY_PLAIN),
                            "--buffer-stream", "--interval", "1", "--jitter", "0"], env))
        check("代理（默认 --router false）已启动", wait_port(PORT_PROXY_PLAIN))
        got = which_side(post_responses(PORT_PROXY_PLAIN, "gpt-6-astra"))
        check("关闭分流: model=gpt-6-astra", got == "ANYSIDE",
              f"→ {got}（期望 ANYSIDE，说明映射被忽略）")
    finally:
        for p in procs:
            try:
                p.terminate()
                p.wait(timeout=5)
            except Exception:
                try:
                    p.kill()
                except Exception:
                    pass

    print("\nOVERALL:", "PASS" if ok else "FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
