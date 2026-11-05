#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""anyroute v1.5.4 逻辑单测（不经过网络，绕开本机 TUN 层 RST 干扰）：
1) classify: 400 渠道异常 → retry/capacity（不再 fatal）
2) classify: 401/402/403/404 仍是 fatal
3) retry_delay: 任何可重试错误都**不会**被放弃（否则 Codex retry +1），
   且等待一律 ≤5s（抢位置优先），只有 429 的 Retry-After 例外
"""
import sys
import importlib.util

sys.stdout.reconfigure(encoding="utf-8", errors="replace")

# 直接 import 模块（不执行 main）
spec = importlib.util.spec_from_file_location("ar", "anyroute_squeeze.py")
ar = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ar)

ok = []
def check(name, cond, detail=""):
    print(f"[{'PASS' if cond else 'FAIL'}] {name}: {detail}")
    if not cond:
        ok.append(False)

# ---- classify ----
check("400 渠道异常 → 可重试",
      ar.classify(400, '{"error":{"code":"channel_error","message":"渠道异常"}}') in ("retry", "capacity"))
check("400 渠道异常 → capacity",
      ar.classify(400, '{"error":{"code":"channel_error"}}') == "capacity")
check("400 负载上限 → capacity",
      ar.classify(400, '{"error":{"message":"当前模型 负载已经达到上限"}}') == "capacity")
check("400 空错误体 → 可重试", ar.classify(400, "") in ("retry", "capacity"))
check("401 → fatal", ar.classify(401, "token") == "fatal")
check("402 → fatal", ar.classify(402, "balance") == "fatal")
check("403 → fatal", ar.classify(403, "forbidden") == "fatal")
check("404 → fatal", ar.classify(404, "not found") == "fatal")
check("500 get_channel_failed → capacity",
      ar.classify(500, '{"error":{"code":"get_channel_failed"}}') == "capacity")
check("500 无特征体 → retry", ar.classify(500, '{"error":{"message":"boom"}}') == "retry")
check("200 → success", ar.classify(200, "") == "success")

# ---- retry_delay：核心回归 ----
def new_handler():
    hh = ar.ProxyHandler.__new__(ar.ProxyHandler)
    hh._consec_err_key = None
    hh._consec_err_count = 0
    return hh

ar.PROXY["interval"] = 5.0
ar.PROXY["jitter"] = 2.0

h = new_handler()
body500 = '{"error":{"code":"get_channel_failed","message":"当前模型 负载已经达到上限"}}'
delays = [h.retry_delay(500, None, body500) for _ in range(40)]

check("500 负载上限：40 次全部给得出等待时间（永不放弃）", len(delays) == 40 and all(d > 0 for d in delays))
check("500 负载上限：每次等待都 ≤ RETRY_MAX_WAIT(5s) —— 抢位置优先",
      all(d <= ar.RETRY_MAX_WAIT + 0.001 for d in delays), f"max={max(delays):.1f}s")
check("500 负载上限：连续 8 次以上也不会变慢（仍是 ≤5s）",
      all(d <= ar.RETRY_MAX_WAIT + 0.001 for d in delays[8:]), f"{max(delays[8:]):.1f}s")

h2 = new_handler()
body400bad = '{"error":{"message":"invalid request body"}}'
d400 = [h2.retry_delay(400, None, body400bad) for _ in range(40)]
check("确定性 400 也永不放弃，共 40 次", len(d400) == 40 and all(d > 0 for d in d400))

h3 = new_handler()
d429 = [h3.retry_delay(429, None, '{"error":{"message":"too many requests"}}') for _ in range(20)]
check("429 永不放弃", len(d429) == 20 and all(d > 0 for d in d429))

h3b = new_handler()
d429ra = [h3b.retry_delay(429, {"Retry-After": "30"}, "rate limited") for _ in range(3)]
check("429 带 Retry-After 仍尊重服务端（不受 5s 上限约束）",
      all(d == 30.0 for d in d429ra), f"{d429ra}")

h4 = new_handler()
d408 = [h4.retry_delay(408, None, "timeout") for _ in range(20)]
check("408 永不放弃", len(d408) == 20 and all(d > 0 for d in d408))

h5 = new_handler()
dnet = [h5.retry_delay(0, None, "connection reset") for _ in range(20)]
check("网络错误 永不放弃", len(dnet) == 20 and all(d > 0 for d in dnet))

h6 = new_handler()
h6.retry_delay(500, None, "A")
h6.retry_delay(500, None, "A")
check("同一错误计数累加", h6._consec_err_count == 2, f"{h6._consec_err_count}")
h6.retry_delay(500, None, "B")
check("错误体一变 → 计数重置为 1", h6._consec_err_count == 1, f"{h6._consec_err_count}")

# ---- 关键回归：旧版"连续 8 次就原样返回 500"的代码必须已消失 ----
check("源码中已不存在“连续 N 次就返回给 Codex”的放弃逻辑",
      "_should_stop_retrying" not in open("anyroute_squeeze.py", encoding="utf-8").read()
      and "判定为确定性失败" not in open("anyroute_squeeze.py", encoding="utf-8").read())

print("\nOVERALL:", "PASS" if not ok else "FAIL")
sys.exit(1 if ok else 0)
