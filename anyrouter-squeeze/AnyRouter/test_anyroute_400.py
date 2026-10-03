#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""anyroute v1.5.2 逻辑单测（不经过网络，绕开本机 TUN 层 RST 干扰）：
1) classify: 400 渠道异常 → retry/capacity（不再 fatal）
2) classify: 401/402/403/404 仍是 fatal
3) _consecutive_error_check: 连续 8 次相同错误才返回 True，不同错误重置计数
"""
import sys
import types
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
check("400 负载上限 → capacity",
      ar.classify(400, '{"error":{"message":"当前模型 负载已经达到上限"}}') == "capacity")
check("400 空错误体 → 可重试", ar.classify(400, "") in ("retry", "capacity"))
check("401 → fatal", ar.classify(401, "token") == "fatal")
check("402 → fatal", ar.classify(402, "balance") == "fatal")
check("403 → fatal", ar.classify(403, "forbidden") == "fatal")
check("404 → fatal", ar.classify(404, "not found") == "fatal")
check("500 get_channel_failed → capacity",
      ar.classify(500, '{"error":{"code":"get_channel_failed"}}') == "capacity")
check("200 → success", ar.classify(200, "") == "success")

# ---- _consecutive_error_check ----
h = ar.ProxyHandler.__new__(ar.ProxyHandler)
h._consec_err_key = None
h._consec_err_count = 0
stops = [h._consecutive_error_check(400, "same") for _ in range(8)]
check("连续 8 次相同错误 → 第 8 次返回 True", stops == [False]*7 + [True], f"{stops}")
check("计数被重置", h._consec_err_count == 0)
stops2 = []
for i in range(3):
    stops2.append(h._consecutive_error_check(400, f"diff{i}"))
check("不同错误体不累积", stops2 == [False, False, False], f"{stops2}")
stops3 = [h._consecutive_error_check(400, "again") for _ in range(8)]
check("再次连续 8 次 → 再次触发", stops3[-1] is True)

print("\nOVERALL:", "PASS" if not ok else "FAIL")
sys.exit(1 if ok else 0)
