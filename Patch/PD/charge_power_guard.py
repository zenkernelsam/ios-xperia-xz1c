#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
charge_power_guard.py — 总功率估算充电守护（不碰 CPU）
======================================================
目标: 让充电头总输出不超过 --limit-watts（默认 45W），防止小米头过热断充。

原理: 充电头输出 = 系统功耗 + 电池充电功率。
  - 充电功率 = 电池电流 × 电池电压（sysfs 精确可测）
  - 系统功耗 = idle-watts + scale-watts × CPU使用率（线性估算，可用 Type-C 功率计校准）
  - 估算总功率 > 上限  → 把充电电压压到包电压以下 → 充电电流归零 → 总功率≈系统功耗
  - 估算总功率 < 上限-滞回 → 恢复充电电压 → 充电恢复

杠杆: EC[0x0522/0x0836] 充电电压（经 IT5571 I2EC 端口 0x680 访问，i2ec_rw.py）。
      已验证: 压电压到包电压以下可干净停充(电流→~0)，恢复即重新充电。

用法(需 root):
    sudo python3 charge_power_guard.py --dry-run        # 只监控不写 EC
    sudo python3 charge_power_guard.py                  # 实际守护
    sudo python3 charge_power_guard.py --limit-watts 50 # 自定义上限

校准: 用功率计实测后调 --idle-watts / --scale-watts。
    idle-watts = 空闲时系统功耗(默认20W)
    scale-watts = CPU满载相对空闲的功耗增量(默认25W)
"""
import argparse
import os
import signal
import sys
import time

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
I2EC_TOOLS = os.path.join(SCRIPT_DIR, "src", "ec_reverse", "tools")
sys.path.insert(0, I2EC_TOOLS)

try:
    from i2ec_rw import open_i2ec
except ImportError:
    print("错误: 找不到 i2ec_rw.py，请先 clone ec_reverse（见 HANDOVER_LINUX.md）",
          file=sys.stderr)
    sys.exit(1)

SYSFS = "/sys/class/power_supply/BAT0"
DESIRED_LO, DESIRED_HI = 0x0522, 0x0523
QUEUED_LO, QUEUED_HI = 0x0836, 0x0837
PENDING = 0x0832
STOP_MARGIN_MV = 1000  # 停充目标 = 包电压 - 1000mV（一定低于包电压）


def sysfs_int(path):
    try:
        return int(open(path).read().strip())
    except Exception:
        return 0


def battery_current_ma():
    return sysfs_int(f"{SYSFS}/current_now") // 1000


def battery_voltage_mv():
    return sysfs_int(f"{SYSFS}/voltage_now") // 1000


class CpuUtil:
    """CPU 使用率 (0..1)，/proc/stat 增量法。idle+iowait 视为低功耗。"""

    def __init__(self):
        self.prev = None

    def sample(self):
        try:
            parts = open("/proc/stat").readline().split()
        except Exception:
            return 0.0
        vals = [int(x) for x in parts[1:9]]  # user nice system idle iowait irq softirq steal
        total = sum(vals)
        idle = vals[3] + vals[4]
        if self.prev is None:
            self.prev = (total, idle)
            return 0.0
        d_total = total - self.prev[0]
        d_idle = idle - self.prev[1]
        self.prev = (total, idle)
        if d_total <= 0:
            return 0.0
        return max(0.0, min(1.0, 1.0 - d_idle / d_total))


def le(i2ec, lo, hi):
    return i2ec.read(lo) | (i2ec.read(hi) << 8)


def write_voltage(i2ec, mv):
    i2ec.write(DESIRED_LO, mv & 0xFF)
    i2ec.write(DESIRED_HI, mv >> 8)
    i2ec.write(QUEUED_LO, mv & 0xFF)
    i2ec.write(QUEUED_HI, mv >> 8)
    i2ec.write(PENDING, i2ec.read(PENDING) | 0x02)


def force_voltage(i2ec, mv):
    """仅在 desired/queued 偏离目标时才写，避免无谓的 SMBus 重发。"""
    if le(i2ec, DESIRED_LO, DESIRED_HI) != mv or le(i2ec, QUEUED_LO, QUEUED_HI) != mv:
        write_voltage(i2ec, mv)
        return True
    return False


def main():
    ap = argparse.ArgumentParser(description="总功率估算充电守护（不碰CPU）")
    ap.add_argument("--limit-watts", type=float, default=45.0)
    ap.add_argument("--hysteresis", type=float, default=5.0)
    ap.add_argument("--idle-watts", type=float, default=20.0,
                    help="系统空闲基线功耗，可用功率计校准")
    ap.add_argument("--scale-watts", type=float, default=25.0,
                    help="CPU满载相对空闲的功耗增量，可用功率计校准")
    ap.add_argument("--interval", type=float, default=0.5)
    ap.add_argument("--dry-run", action="store_true", help="只监控不写EC")
    ap.add_argument("--base-port", type=lambda v: int(v, 0), default=0x680)
    ap.add_argument("--device", default="/dev/port")
    args = ap.parse_args()

    if not args.dry_run and os.geteuid() != 0:
        print("需要 root 权限", file=sys.stderr)
        sys.exit(1)

    stop_flag = {"value": False}

    def on_signal(signum, frame):
        stop_flag["value"] = True

    signal.signal(signal.SIGINT, on_signal)
    signal.signal(signal.SIGTERM, on_signal)

    cpu = CpuUtil()
    state = "CHARGING"
    normal_mv = 16600
    last_charge_w = 0.0

    ctx = None
    i2ec = None
    if not args.dry_run:
        ctx = open_i2ec(args.base_port, args.device)
        i2ec = ctx.__enter__()
        ctrl = i2ec.read(0x200D)
        if ctrl & 3 != 3:
            print(f"错误: I2EC 不可写 (0x200D=0x{ctrl:02X})", file=sys.stderr)
            ctx.__exit__(None, None, None)
            sys.exit(1)
        normal_mv = le(i2ec, DESIRED_LO, DESIRED_HI)
        print(f"I2EC 读写正常，正常充电电压 = {normal_mv} mV")

    print(f"守护启动: 上限={args.limit_watts:.0f}W 滞回={args.hysteresis:.0f}W "
          f"模型={args.idle_watts:.0f}W+{args.scale_watts:.0f}W*CPU% "
          f"间隔={args.interval}s" + ("  [DRY-RUN 不写EC]" if args.dry_run else ""))

    next_status = 0.0
    try:
        while not stop_flag["value"]:
            now = time.monotonic()
            cpu_util = cpu.sample()
            charge_ma = battery_current_ma()
            volt_mv = battery_voltage_mv()
            charge_w = (charge_ma * volt_mv / 1_000_000.0) if charge_ma > 0 else 0.0
            system_w = args.idle_watts + args.scale_watts * cpu_util
            total_w = system_w + charge_w

            if state == "CHARGING":
                if total_w > args.limit_watts:
                    last_charge_w = charge_w
                    state = "STOPPED"
                    if not args.dry_run and volt_mv >= 8000:
                        force_voltage(i2ec, volt_mv - STOP_MARGIN_MV)
                    print(f"[{time.strftime('%H:%M:%S')}] STOP  总={total_w:.1f}W "
                          f"(系统={system_w:.1f} CPU={cpu_util*100:.0f}% + 充电={charge_w:.1f})")
            else:  # STOPPED
                if not args.dry_run and volt_mv >= 8000:
                    # 持续压制电压，对抗固件 ~1s 重算
                    force_voltage(i2ec, volt_mv - STOP_MARGIN_MV)
                if system_w + last_charge_w < args.limit_watts - args.hysteresis:
                    state = "CHARGING"
                    if not args.dry_run:
                        force_voltage(i2ec, normal_mv)
                    print(f"[{time.strftime('%H:%M:%S')}] RESUME 系统={system_w:.1f}W "
                          f"+ 上次充电={last_charge_w:.1f}W < {args.limit_watts-args.hysteresis:.0f}W")

            if now >= next_status:
                tag = "充" if state == "CHARGING" else "停"
                print(f"[{time.strftime('%H:%M:%S')}] {tag} 总={total_w:.1f}W "
                      f"(系统={system_w:.1f} CPU={cpu_util*100:.0f}% 充电={charge_w:.1f}W "
                      f"电池={charge_ma}mA@{volt_mv}mV)", flush=True)
                next_status = now + 5.0

            time.sleep(args.interval)
    finally:
        if i2ec is not None:
            force_voltage(i2ec, normal_mv)
            ctx.__exit__(None, None, None)
            print("已恢复充电电压并退出")


if __name__ == "__main__":
    main()
