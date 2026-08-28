#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""force_charge_stop.py - 强制停止充电(通过0x07C3触发limit_enabled)"""
import sys, os, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wujie14x_battery_tool import ECIo, R_STATE_1, R_CHARGE_LIM

ec = ECIo()
old = ec.read(R_STATE_1)
print(f"原始 0x07C3 = 0x{old:02X}")
print("写 0x07C3 = 0x04 (limit_enabled=true)...")
ec.write(R_STATE_1, 0x04)

# 等EC下一个周期(~1s)
time.sleep(2)

cur = ec.read(0x0434) | (ec.read(0x0435) << 8)
lim = ec.read(R_CHARGE_LIM) & 0x7F
gate = ec.read(0x0742)
print(f"2秒后: I={cur}mA limit={lim}% gate=0x{gate:02X} ({'ON' if gate&4 else 'OFF'})")

# 保持0x07C3=0x04不恢复 => EC持续执行限充逻辑
print("[OK] 0x07C3 保持为 0x04 — EC 将持续执行充电上限")
print(f"     当前RSOC > {lim}% → 应该已停止充电")
