#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
pd_watchdog.py - Windows 电源/PD 充电状态监控器（无需任何硬件）

功能:
  1. 每 N 秒轮询系统电源状态 (ACLineStatus / 电池电压 / 充放电速率)
  2. 检测 "充电中断" 事件（AC 掉线但用户没拔线的情况无法区分，
     但掉电瞬间的时间戳可以和充电器过热行为对上）
  3. 全程 CSV 日志，方便事后画曲线找规律
  4. 可选: 通过厂商 WMI 接口读取更详细信息（联想/戴尔等）

用法:
    python pd_watchdog.py                 # 默认 2 秒轮询，日志写到 pd_watch_log.csv
    python pd_watchdog.py --interval 1    # 1 秒轮询
"""

import argparse
import csv
import ctypes
import ctypes.wintypes as wt
import datetime
import sys
import time
from pathlib import Path

# ---------- Win32 API 封装 ----------

class SYSTEM_POWER_STATUS(ctypes.Structure):
    _fields_ = [
        ("ACLineStatus", wt.BYTE),        # 0=电池 1=AC 255=未知
        ("BatteryFlag", wt.BYTE),         # 1=高 2=低 4=临界 8=充电中 128=无电池 255=未知
        ("BatteryLifePercent", wt.BYTE),  # 0-100, 255=未知
        ("Reserved1", wt.BYTE),
        ("BatteryLifeTime", wt.DWORD),    # 剩余秒数
        ("BatteryFullLifeTime", wt.DWORD),
    ]


class PROCESSOR_POWER_INFORMATION(ctypes.Structure):
    _fields_ = [
        ("Number", wt.LONG),
        ("MaxMhz", wt.LONG),
        ("CurrentMhz", wt.LONG),
        ("MhzLimit", wt.LONG),
        ("MaxIdleState", wt.LONG),
        ("CurrentIdleState", wt.LONG),
    ]


def get_power_status():
    ps = SYSTEM_POWER_STATUS()
    ok = ctypes.windll.kernel32.GetSystemPowerStatus(ctypes.byref(ps))
    if not ok:
        raise OSError("GetSystemPowerStatus failed")
    return ps


def get_battery_voltage_and_rate():
    """尝试用 CallNtPowerInformation 拿电池电压/电流（不同系统导出位置不一，失败则静默降级）。"""
    for dll_name in ("powrprof", "ntdll"):
        try:
            dll = ctypes.WinDLL(dll_name)
            out = (wt.ULONG * 8)()
            # BatteryInformation = 4
            ok = dll.CallNtPowerInformation(4, None, 0, out, ctypes.sizeof(out))
            if ok == 0:
                return {"rate": out[0], "capacity": out[1], "voltage": out[2]}
        except (OSError, AttributeError):
            continue
    return {}

try:
    import wmi  # pip install wmi
    HAS_WMI = True
except ImportError:
    HAS_WMI = False


def try_wmi_battery():
    if not HAS_WMI:
        return {}
    try:
        c = wmi.WMI(namespace="root\\wmi")
        status = c.BatteryStaticData()[0]
        return {
            "design_capacity_mWh": status.DesignedCapacity,
            "chem": str(status.Chemistry),
        }
    except Exception:
        return {}


BATTERY_FLAG_MAP = {
    1: "high", 2: "low", 4: "critical",
    8: "charging", 16: "no_battery?", 32: "power_online?",
}

def main():
    ap = argparse.ArgumentParser(description="Windows PD charge watchdog")
    ap.add_argument("--interval", type=float, default=2.0)
    ap.add_argument("--log", default="pd_watch_log.csv")
    ap.add_argument("--max-samples", type=int, default=0,
                    help="采样 N 次后退出 (0=一直运行)")
    args = ap.parse_args()

    log_path = Path(args.log)
    new_file = not log_path.exists()
    fh = open(log_path, "a", newline="", encoding="utf-8")
    wr = csv.writer(fh)
    if new_file:
        wr.writerow([
            "timestamp", "ac_line", "battery_flag",
            "percent", "voltage_mV", "rate_mW",
            "event",
        ])

    prev_ac = None
    prev_flag = None
    n_samples = 0
    print(f"[pd_watchdog] logging to {log_path.resolve()}  (Ctrl+C stop)")
    static_info = try_wmi_battery()
    if static_info:
        print(f"[pd_watchdog] battery info: {static_info}")

    try:
        while True:
            ps = get_power_status()
            extra = get_battery_voltage_and_rate()
            ts = datetime.datetime.now().isoformat(timespec="seconds")

            ac = ps.ACLineStatus
            flag_desc = BATTERY_FLAG_MAP.get(ps.BatteryFlag, f"raw={ps.BatteryFlag}")
            pct = ps.BatteryLifePercent if ps.BatteryLifePercent != 255 else ""
            volt = extra.get("voltage", "")
            rate = extra.get("rate", "")

            event = ""
            if prev_ac is not None and ac != prev_ac:
                event += f"AC_CHANGE({prev_ac}->{ac}) "
            if prev_flag is not None and ps.BatteryFlag != prev_flag:
                event += f"BATTERY_STATE({flag_desc})"

            row = [ts, ac, flag_desc, pct, volt, rate, event.strip()]
            wr.writerow(row); fh.flush()

            mark = " *EVENT* " if event else " "
            print(f"{ts}{mark}AC={'ON ' if ac==1 else ('OFF' if ac==0 else '?')} "
                  f"state={flag_desc:<10} {pct:>3}%  v={volt}mV rate={rate}mW", flush=True)

            prev_ac, prev_flag = ac, ps.BatteryFlag
            time.sleep(args.interval)
            if args.max_samples and n_samples >= args.max_samples:
                break
            n_samples += 1
    except KeyboardInterrupt:
        pass
    finally:
        fh.close()
        print("\n[pd_watchdog] stopped.")

if __name__ == "__main__":
    main()
