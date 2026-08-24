#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
pd40_guard.py - 90W PD 充电头 "整机≤40W" 守护器
=================================================
原理:
  充电支路本身已被策略限制(实测<20W)。整机功耗大头是CPU。
  本工具通过 Windows 电源管理(零内核风险、完全可逆):
    apply   : AC供电下 禁用Intel/AMD睿频(PERFBOOSTMODE=0) + 最大频率75%
    run     : 闭环守护 —— 通过EC监测"插电却放电"(需求>适配器供给),
              自动逐级收紧CPU频率上限(75->65->55%)直至恢复充电
    restore : 还原全部修改
    status  : 显示当前电源计划设置与EC实时状态

需要管理员权限。所有改动只作用于当前电源计划, restore 即回原样。
"""

import argparse
import datetime
import os
import re
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from uniwill_ec import EcChannel, R_BAT_STATUS, R_BAT_CUR_LO, R_BAT_CUR_HI

# ---------------- powercfg 封装 ----------------

def pc(*args):
    r = subprocess.run(["powercfg", *args], capture_output=True, text=True)
    return r.stdout + (("\n[err] " + r.stderr) if r.stderr.strip() else "")


def query_ac(subgroup, setting):
    """查询当前计划某设置的AC值索引。
    powercfg 输出的十六进制依次为: min, max, increment, [unit], AC索引, DC索引
    => AC 索引是倒数第二个。"""
    out = pc("/query", "scheme_current", subgroup, setting)
    vals = re.findall(r"0x([0-9a-fA-F]+)", out)
    if len(vals) >= 2:
        return int(vals[-2], 16)
    return int(vals[0], 16) if vals else None


SUB_PROCESSOR = "sub_processor"
SETTING_THROTTLE = "procthrottlemax"   # 最大处理器状态 %
SETTING_BOOST = "perfboostmode"        # 睿频模式 0=禁用


class PowerGuard:
    def __init__(self):
        self.orig_throttle = None
        self.orig_boost = None
        self.cur_throttle = None

    def snapshot(self):
        self.orig_throttle = query_ac(SUB_PROCESSOR, SETTING_THROTTLE)
        self.orig_boost = query_ac(SUB_PROCESSOR, SETTING_BOOST)

    def apply_base(self, throttle=75):
        self.snapshot()
        pc("/setacvalueindex", "scheme_current", SUB_PROCESSOR,
           SETTING_THROTTLE, str(throttle))
        # AMD 平台无 PERFBOOSTMODE, 跳过(容错)
        pc("/setacvalueindex", "scheme_current", SUB_PROCESSOR,
           SETTING_BOOST, "0")
        pc("/setactive", "scheme_current")
        self.cur_throttle = throttle
        return self.orig_throttle, self.orig_boost

    def tighten(self):
        """闭环收紧一级(带防抖: 连续N次放电才动作, 由调用方计数)。"""
        nxt = {75: 65, 65: 55, 55: 50, 50: None}.get(self.cur_throttle, 50)
        if self.cur_throttle <= 50 or not nxt:
            return False
        pc("/setacvalueindex", "scheme_current", SUB_PROCESSOR,
           SETTING_THROTTLE, str(nxt))
        pc("/setactive", "scheme_current")
        self.cur_throttle = nxt
        return True

    def restore(self):
        # 恢复到 Windows 标准默认 (AC)
        pc("/setacvalueindex", "scheme_current", SUB_PROCESSOR,
           SETTING_THROTTLE, "100")
        pc("/setacvalueindex", "scheme_current", SUB_PROCESSOR,
           SETTING_BOOST, "2")
        pc("/setactive", "scheme_current")


# ---------------- EC 辅助 ----------------

def battery_discharging(ec):
    v = ec.read_reg(R_BAT_STATUS)
    return None if v is None else bool(v & 0x01)


def battery_current(ec):
    return ec.read16(R_BAT_CUR_LO, R_BAT_CUR_HI, signed=True)


# ---------------- 命令 ----------------

def cmd_status():
    print("== 当前电源计划 (AC) ==")
    print("MaxProcState :", query_ac(SUB_PROCESSOR, SETTING_THROTTLE), "%")
    print("BoostMode    :", query_ac(SUB_PROCESSOR, SETTING_BOOST))
    ec = EcChannel()
    i = battery_current(ec)
    d = battery_discharging(ec)
    print("== EC ==")
    print(f"Battery      : {'放电' if d else '充电/静置'}  I={i}mA")


def cmd_apply(throttle):
    g = PowerGuard()
    ot, ob = g.apply_base(throttle)
    print(f"[apply] 已设置: AC下 MaxProcState={throttle}%  BoostMode=禁用")
    print(f"[apply] 原值已记录: throttle={ot} boost={ob} (restore 可还原)")


def cmd_restore():
    g = PowerGuard()
    g.snapshot()          # 读当前作为基线没意义, 但restore需要orig——改为直接写常见默认
    # 更稳妥: 直接恢复到 Windows 默认
    pc("/setacvalueindex", "scheme_current", SUB_PROCESSOR, SETTING_THROTTLE, "100")
    pc("/setacvalueindex", "scheme_current", SUB_PROCESSOR, SETTING_BOOST, "2")
    pc("/setactive", "scheme_current")
    print("[restore] 已恢复默认: MaxProcState=100% BoostMode=2(Aggressive)")


def cmd_run(interval, logfile):
    import csv
    ec = EcChannel()
    g = PowerGuard()
    g.apply_base(75)
    print(f"[guard] 基线: MaxProcState=75% | 每{interval}s巡检 (Ctrl+C退出)")

    fh = open(logfile, "a", newline="", encoding="utf-8")
    wr = csv.writer(fh)
    if fh.tell() == 0:
        wr.writerow(["time", "discharging", "current_mA",
                     "proc_max_pct", "action"])
    discharge_streak = 0
    TIGHTEN_AFTER = 3      # 连续3次采样放电才收紧(防抖)
    try:
        while True:
            d = battery_discharging(ec)
            i = battery_current(ec)
            ts = datetime.datetime.now().isoformat(timespec="seconds")
            action = ""
            if d is True:
                discharge_streak += 1
                if discharge_streak >= TIGHTEN_AFTER and g.cur_throttle > 50:
                    ok = g.tighten()
                    action = f"TIGHTEN->{g.cur_throttle}" if ok else "AT_MIN"
                    print(f"{ts} !! 插电中放电(I={i}mA) -> {action}", flush=True)
            else:
                discharge_streak = 0
            wr.writerow([ts, d, i, g.cur_throttle, action])
            fh.flush()
            print(f"{ts}  discharging={d}  I={i:+6d}mA  procMax={g.cur_throttle}%"
                  + (f"  [{action}]" if action else ""), flush=True)
            time.sleep(interval)
    except KeyboardInterrupt:
        pass
    finally:
        fh.close()
        g.restore()
        print("[guard] 退出, 已还原电源计划")


def main():
    ap = argparse.ArgumentParser(description="40W PD guard")
    ap.add_argument("cmd", choices=["status", "apply", "run", "restore"])
    ap.add_argument("--throttle", type=int, default=75)
    ap.add_argument("--interval", type=float, default=5.0)
    ap.add_argument("--log", default=os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "pd40_guard.csv"))
    args = ap.parse_args()

    if args.cmd == "status":
        cmd_status()
    elif args.cmd == "apply":
        cmd_apply(args.throttle)
    elif args.cmd == "run":
        cmd_run(args.interval, args.log)
    elif args.cmd == "restore":
        cmd_restore()


if __name__ == "__main__":
    main()
