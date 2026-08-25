#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
lever_load_test.py — 受控实验：应用 EC 杠杆 + 自动 CPU 负载循环，记录充电行为
================================================================================
用途: 在受控 CPU 负载下对比各 EC 杠杆对充电行为的影响，排除「负载导致振荡」的干扰。

时间线: idle(Ns) -> load(Ns, CPU 满载) -> recover(Ns)，每秒采样一次。
记录列: t, phase, cpu%, 电池电流(mA), 电池电压(mV), 充电功率(W), 0x0834, 0x0836, 0x07B9

用法(需 root):
    sudo python3 lever_load_test.py --mode none       # 基线（无杠杆，观察固件自然功率平衡）
    sudo python3 lever_load_test.py --mode current    # 0x0834 电流直写(hold 1200mA)
    sudo python3 lever_load_test.py --mode stop       # 0x07B9 停充
    sudo python3 lever_load_test.py --mode voltage    # 0x0522/0x0836 压电压停充
    sudo python3 lever_load_test.py --mode voltage --workers 16 --load-sec 15   # 自定义负载

2026-08-25 实测结论（真机 WUJIE14XA）:
  - none    : 负载一上来，充电电流自动降(476→~300mA)，但 0x0834 一直停 2048 ——
              功率平衡发生在充电 IC 层面，不经过 0x0834。
  - current : 写 0x0834(即便 1200 > 自然电流) → 电流归零并锁死。恒流段(低电量)则振荡。
              SOC 相关，非负载相关；根因是固件 ~1s 重算(0→2048)。不可用。
  - stop    : 0x07B9 写 0x01 无任何效果。死杠杆。
  - voltage : 压电压到包电压以下 → 电流 34mA→0mA 且全程稳，负载无关。唯一可用杠杆。
"""
import argparse
import multiprocessing
import os
import sys
import time

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(SCRIPT_DIR, "src", "ec_reverse", "tools"))

from i2ec_rw import open_i2ec

SYSFS = "/sys/class/power_supply/BAT0"
DESIRED_LO, DESIRED_HI = 0x0522, 0x0523
QUEUED_LO, QUEUED_HI = 0x0836, 0x0837
CUR_LO, CUR_HI = 0x0834, 0x0835
PENDING = 0x0832
STOP_REG = 0x07B9
CUR_TARGET_MA = 1200
STOP_MARGIN_MV = 1000


def sysfs_int(p):
    try:
        return int(open(p).read().strip())
    except Exception:
        return 0


def cur_ma():
    return sysfs_int(f"{SYSFS}/current_now") // 1000


def volt_mv():
    return sysfs_int(f"{SYSFS}/voltage_now") // 1000


def le(i2ec, lo, hi):
    return i2ec.read(lo) | (i2ec.read(hi) << 8)


class CpuUtil:
    def __init__(self):
        self.prev = None

    def sample(self):
        try:
            parts = open("/proc/stat").readline().split()
        except Exception:
            return 0.0
        vals = [int(x) for x in parts[1:9]]
        total = sum(vals)
        idle = vals[3] + vals[4]
        if self.prev is None:
            self.prev = (total, idle)
            return 0.0
        dt = total - self.prev[0]
        di = idle - self.prev[1]
        self.prev = (total, idle)
        if dt <= 0:
            return 0.0
        return max(0.0, min(1.0, 1.0 - di / dt))


def busy_worker():
    x = 0
    while True:
        x = (x + 1) & 0xFFFFFF


def apply_lever(i2ec, mode, vmv):
    if mode == "current":
        if le(i2ec, CUR_LO, CUR_HI) != CUR_TARGET_MA:
            i2ec.write(CUR_LO, CUR_TARGET_MA & 0xFF)
            i2ec.write(CUR_HI, CUR_TARGET_MA >> 8)
            i2ec.write(PENDING, i2ec.read(PENDING) | 0x01)
    elif mode == "stop":
        if i2ec.read(STOP_REG) != 0x01:
            i2ec.write(STOP_REG, 0x01)
    elif mode == "voltage":
        stop_mv = vmv - STOP_MARGIN_MV
        if le(i2ec, DESIRED_LO, DESIRED_HI) != stop_mv or le(i2ec, QUEUED_LO, QUEUED_HI) != stop_mv:
            i2ec.write(DESIRED_LO, stop_mv & 0xFF)
            i2ec.write(DESIRED_HI, stop_mv >> 8)
            i2ec.write(QUEUED_LO, stop_mv & 0xFF)
            i2ec.write(QUEUED_HI, stop_mv >> 8)
            i2ec.write(PENDING, i2ec.read(PENDING) | 0x02)


def restore(i2ec, normal_mv):
    if i2ec.read(STOP_REG) != 0x00:
        i2ec.write(STOP_REG, 0x00)
    if le(i2ec, DESIRED_LO, DESIRED_HI) != normal_mv or le(i2ec, QUEUED_LO, QUEUED_HI) != normal_mv:
        i2ec.write(DESIRED_LO, normal_mv & 0xFF)
        i2ec.write(DESIRED_HI, normal_mv >> 8)
        i2ec.write(QUEUED_LO, normal_mv & 0xFF)
        i2ec.write(QUEUED_HI, normal_mv >> 8)
        i2ec.write(PENDING, i2ec.read(PENDING) | 0x02)
    # 0x0834 由固件 ~1s 自动恢复


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--mode", choices=["none", "current", "stop", "voltage"], default="none")
    ap.add_argument("--idle-sec", type=float, default=6.0)
    ap.add_argument("--load-sec", type=float, default=10.0)
    ap.add_argument("--recover-sec", type=float, default=6.0)
    ap.add_argument("--workers", type=int, default=None)
    ap.add_argument("--base-port", type=lambda v: int(v, 0), default=0x680)
    ap.add_argument("--device", default="/dev/port")
    args = ap.parse_args()

    workers = args.workers or max(1, (os.cpu_count() or 4) // 2)
    cpu = CpuUtil()
    procs = []

    ctx = open_i2ec(args.base_port, args.device)
    i2ec = ctx.__enter__()
    assert i2ec.read(0x200D) & 3 == 3, "I2EC 不可写"
    normal_mv = le(i2ec, DESIRED_LO, DESIRED_HI)

    def start_load():
        nonlocal procs
        procs = [multiprocessing.Process(target=busy_worker) for _ in range(workers)]
        for p in procs:
            p.start()

    def stop_load():
        nonlocal procs
        for p in procs:
            p.terminate()
        for p in procs:
            p.join()
        procs = []

    print(f"# mode={args.mode} workers={workers} normal_mv={normal_mv} "
          f"idle={args.idle_sec}s load={args.load_sec}s recover={args.recover_sec}s")
    print("# t phase cpu% cur_mA volt_mV charge_W 0x0834 0x0836 0x07B9")

    t0 = time.monotonic()

    def log(phase):
        t = time.monotonic() - t0
        c = cpu.sample()
        cma = cur_ma()
        vmv = volt_mv()
        cw = cma * vmv / 1e6 if cma > 0 else 0.0
        print(f"{t:5.1f} {phase:8s} {c*100:5.1f} {cma:6d} {vmv:5d} {cw:6.1f} "
              f"0x{le(i2ec, CUR_LO, CUR_HI):04X} 0x{le(i2ec, QUEUED_LO, QUEUED_HI):04X} "
              f"0x{i2ec.read(STOP_REG):02X}", flush=True)

    def run_phase(phase, seconds, hold):
        end = time.monotonic() + seconds
        while time.monotonic() < end:
            if hold:
                apply_lever(i2ec, args.mode, volt_mv())
            log(phase)
            time.sleep(1)

    try:
        run_phase("idle", args.idle_sec, hold=(args.mode != "none"))
        start_load()
        run_phase("load", args.load_sec, hold=(args.mode != "none"))
        stop_load()
        run_phase("recover", args.recover_sec, hold=(args.mode != "none"))
    finally:
        stop_load()
        restore(i2ec, normal_mv)
        ctx.__exit__(None, None, None)
        print("# restored")


if __name__ == "__main__":
    main()
