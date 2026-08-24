#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
profile_power_test.py - 三档充电策略的实际充电功率自动实测
============================================================
流程: 记录当前策略 -> 逐一切换 standard/balanced/stationary ->
      每档稳定5秒后采样12次电流电压 -> 计算功率统计 -> 还原原策略。
只动经内核驱动验证的策略位(0x07A6 bits5:4), 全程可逆。

输出: profile_power_result.txt (UTF-8)
"""

import datetime
import os
import statistics
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from uniwill_ec import (EcChannel, enable_manual_ctrl,
                        R_OEM_4, R_BAT_CUR_LO, R_BAT_CUR_HI,
                        R_BAT_VOL_LO, R_BAT_VOL_HI, R_CPU_TEMP)

OUT_FILE = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                        "profile_power_result.txt")

PROFILES = [("standard", 0b00), ("balanced", 0b01), ("stationary", 0b10)]

SETTLE_S = 5.0
SAMPLES = 12
SAMPLE_INTERVAL = 0.7


def read_instant(ec):
    """返回 (I_mA, V_mV, cpu_t) 或 None。"""
    i = ec.read16(R_BAT_CUR_LO, R_BAT_CUR_HI, signed=True)
    v = ec.read16(R_BAT_VOL_LO, R_BAT_VOL_HI)
    t = ec.read_reg(R_CPU_TEMP)
    if i is None or v is None:
        return None
    return i, v, t


def set_profile(ec, bits):
    cur = ec.read_reg(R_OEM_4)
    nv = (cur & ~(0b11 << 4)) | (bits << 4)
    return ec.write_reg(R_OEM_4, nv)


def main():
    lines = []
    ec = EcChannel()
    enable_manual_ctrl(ec)

    orig_raw = ec.read_reg(R_OEM_4)
    orig_bits = (orig_raw >> 4) & 0b11
    orig_name = {0b00: "standard", 0b01: "balanced", 0b10: "stationary"}.get(
        orig_bits, f"raw{orig_bits:02b}")
    lines.append(f"原始策略: {orig_name} (OEM_4={orig_raw:#04x})")
    lines.append(f"开始时间: {datetime.datetime.now().isoformat(timespec='seconds')}")
    print(lines[-2], flush=True)

    results = {}
    try:
        # 先测当前策略(不切换), 再测另外两档
        order = [(orig_name, orig_bits)] + [
            (n, b) for n, b in PROFILES if b != orig_bits]

        for name, bits in order:
            if (name, bits) != order[0]:
                ok = set_profile(ec, bits)
                print(f"切换到 {name}: {'ok' if ok else 'FAIL'}", flush=True)
                time.sleep(SETTLE_S)
            else:
                print(f"测量当前策略 {name} ...", flush=True)
                time.sleep(2.0)

            ps, ii, tt = [], [], []
            for k in range(SAMPLES):
                d = read_instant(ec)
                if d:
                    i, v, t = d
                    ps.append(i * v / 1e6)   # mA*mV -> W
                    ii.append(i)
                    tt.append(t)
                time.sleep(SAMPLE_INTERVAL)

            if ps:
                results[name] = {
                    "p_avg": statistics.mean(ps),
                    "p_max": max(ps),
                    "i_avg": statistics.mean(ii),
                    "i_max": max(ii),
                    "t_avg": statistics.mean(tt) if tt else 0,
                    "n": len(ps),
                }
                r = results[name]
                msg = (f"{name:<11}: 充电功率 avg={r['p_avg']:5.1f}W "
                       f"max={r['p_max']:5.1f}W | 电流 avg={r['i_avg']:6.0f}mA "
                       f"max={r['i_max']:6.0f}mA | CPU={r['t_avg']:.0f}C | n={r['n']}")
            else:
                msg = f"{name:<11}: 无有效样本(可能未在充电/电池已满)"
            lines.append(msg)
            print(msg, flush=True)
    finally:
        # 无论成败, 还原原始策略
        ok = set_profile(ec, orig_bits)
        lines.append(f"已还原原始策略 {orig_name}: {'ok' if ok else 'FAIL'}")
        print(lines[-1], flush=True)

        # 回读确认
        back = (ec.read_reg(R_OEM_4) >> 4) & 0b11
        lines.append(f"回读校验: bits={back:02b}")

    lines.append("")
    lines.append("结论参考: 40W目标线 | 90W适配器需给系统负载留余量")
    with open(OUT_FILE, "w", encoding="utf-8") as f:
        f.write("\n".join(lines))
    print(f"\n结果已写入 {OUT_FILE}", flush=True)


if __name__ == "__main__":
    main()
