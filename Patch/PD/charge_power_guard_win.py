#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
charge_power_guard_win.py — Windows 侧：充电电压杠杆 probe / 测试 / 守护
========================================================================
通过 ACPIDriver(INOU0000, \\\\.\\ACPIDriver) 读写 EC，复现 Linux 已验证的
「充电电压杠杆」：0x0522/0x0836 压到包电压以下 → 干净停充/恢复。

⚠️ 本脚本未经 Windows 实测。第一步务必先跑 --probe 验证 ACPIDriver 能否访问 0x0800+。

用法(管理员 PowerShell/CMD):
    python charge_power_guard_win.py --probe            # 探路：验证 0x0800+ 可读写
    python charge_power_guard_win.py --lever-test 10    # 压电压停充 10 秒再恢复
    python charge_power_guard_win.py --guard            # 守护循环
    python charge_power_guard_win.py --guard --limit-watts 50 --idle-watts 20 --scale-watts 25

寄存器(见 HANDOVER_WINDOWS.md):
    0x0522-23 desired 充电电压(LE mV), 0x0836-37 queued 充电电压(LE mV)
    0x0832 bit1 = 电压 pending(触发下发)
    0x0438-39 电池包电压(LE mV), 0x050A-0B 有符号电池电流(LE mA, +充电/-放电)
"""
import argparse
import ctypes
import struct
import sys
import time

kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
DEV = r"\\.\ACPIDriver"
IOCTL_EC_READ = 2621482120    # 0x9C406108
IOCTL_EC_WRITE = 2621482124   # 0x9C40610C
GENERIC_READ = 0x80000000
GENERIC_WRITE = 0x40000000
OPEN_EXISTING = 3

DESIRED_LO, DESIRED_HI = 0x0522, 0x0523
QUEUED_LO, QUEUED_HI = 0x0836, 0x0837
PENDING = 0x0832
PACK_LO, PACK_HI = 0x0438, 0x0439
CUR_LO, CUR_HI = 0x050A, 0x050B
RSOC = 0x04AB
STOP_MARGIN_MV = 1000


class ACPIDriver:
    def __init__(self):
        self.h = None

    def open(self):
        self.h = kernel32.CreateFileW(
            DEV, GENERIC_READ | GENERIC_WRITE, 3, None, OPEN_EXISTING, 0, None)
        if self.h == -1 or self.h == 0xFFFFFFFFFFFFFFFF:
            raise OSError(f"打不开 {DEV}: error={ctypes.get_last_error()} "
                          "(需管理员权限, 且 INOU0000/ACPIDriver 已安装)")

    def close(self):
        if self.h:
            kernel32.CloseHandle(self.h)
            self.h = None

    def _ioctl(self, code, addr, val=None):
        inbuf = struct.pack("<II", addr, val if val is not None else 1)
        inbuf_ct = ctypes.create_string_buffer(inbuf, len(inbuf))
        out = ctypes.c_int(0)
        ret = ctypes.c_uint32()          # 用 c_uint32，避免 ctypes.wintypes 未导入 bug
        ok = kernel32.DeviceIoControl(
            self.h, code, inbuf_ct, len(inbuf),
            ctypes.byref(out), ctypes.sizeof(out),
            ctypes.byref(ret), None)
        if not ok:
            raise OSError(f"DeviceIoControl 失败 @0x{addr:04X}: {ctypes.get_last_error()}")
        return out.value & 0xFF

    def read(self, addr):
        return self._ioctl(IOCTL_EC_READ, addr)

    def write(self, addr, val):
        self._ioctl(IOCTL_EC_WRITE, addr, val & 0xFF)


def read_le(drv, lo, hi):
    return drv.read(lo) | (drv.read(hi) << 8)


def write_le(drv, lo, hi, val):
    drv.write(lo, val & 0xFF)
    drv.write(hi, val >> 8)


def set_voltage(drv, mv):
    """同时写 desired + queued 并置 pending bit1，触发下发。"""
    write_le(drv, DESIRED_LO, DESIRED_HI, mv)
    write_le(drv, QUEUED_LO, QUEUED_HI, mv)
    drv.write(PENDING, drv.read(PENDING) | 0x02)


def force_voltage(drv, mv):
    """仅在 desired/queued 偏离目标时才写，避免无谓下发。"""
    if read_le(drv, DESIRED_LO, DESIRED_HI) != mv or read_le(drv, QUEUED_LO, QUEUED_HI) != mv:
        set_voltage(drv, mv)
        return True
    return False


class CpuUtil:
    """CPU 使用率(0..1)，GetSystemTimes 增量法。"""
    class FILETIME(ctypes.Structure):
        _fields_ = [("lo", ctypes.c_uint32), ("hi", ctypes.c_uint32)]

    def __init__(self):
        self.prev = None

    def _times(self):
        idle = self.FILETIME()
        kern = self.FILETIME()
        user = self.FILETIME()
        kernel32.GetSystemTimes(ctypes.byref(idle), ctypes.byref(kern), ctypes.byref(user))
        u = lambda f: (f.hi << 32) | f.lo
        return u(idle), u(kern), u(user)

    def sample(self):
        idle, kern, user = self._times()
        total = kern + user
        if self.prev is None:
            self.prev = (idle, total)
            return 0.0
        dt = total - self.prev[1]
        di = idle - self.prev[0]
        self.prev = (idle, total)
        if dt <= 0:
            return 0.0
        return max(0.0, min(1.0, 1.0 - di / dt))


def cmd_probe(drv):
    print("=== probe: 读关键寄存器 ===")
    desired = read_le(drv, DESIRED_LO, DESIRED_HI)
    queued = read_le(drv, QUEUED_LO, QUEUED_HI)
    pack = read_le(drv, PACK_LO, PACK_HI)
    cur = read_le(drv, CUR_LO, CUR_HI)
    if cur > 32767:
        cur -= 65536
    rsoc = drv.read(RSOC)
    print(f"desired(0x0522) = {desired} mV")
    print(f"queued (0x0836) = {queued} mV")
    print(f"pack   (0x0438) = {pack} mV")
    print(f"current(0x050A) = {cur:+d} mA")
    print(f"rsoc   (0x04AB) = {rsoc}%")

    print("=== probe: 测试写 0x0836（写回原值，验证 0x0800+ 写路径）===")
    qlo, qhi = drv.read(QUEUED_LO), drv.read(QUEUED_HI)
    drv.write(QUEUED_LO, qlo)     # 原值写回，无副作用
    drv.write(QUEUED_HI, qhi)
    back_lo, back_hi = drv.read(QUEUED_LO), drv.read(QUEUED_HI)
    if (back_lo, back_hi) == (qlo, qhi):
        print(f"✓ 0x0836/0x0837 可写可读 (0x{back_lo:02X} 0x{back_hi:02X}) → ACPIDriver 支持 0x0800+")
        print("  电压杠杆可在 Windows 复现，继续用 --lever-test / --guard")
    else:
        print(f"✗ 写回后不一致 ({qlo:02X},{qhi:02X}) -> ({back_lo:02X},{back_hi:02X})")
        print("  ACPIDriver 可能不支持 0x0800+，改用 WinRing0/inpout 的 I/O 端口 0x681-683 移植 i2ec_rw.py")


def cmd_lever_test(drv, seconds, interval):
    normal_mv = read_le(drv, DESIRED_LO, DESIRED_HI)
    pack = read_le(drv, PACK_LO, PACK_HI)
    stop_mv = pack - STOP_MARGIN_MV
    print(f"normal_mv={normal_mv} pack={pack} stop_mv={stop_mv} 持续{seconds}s")
    try:
        t0 = time.monotonic()
        while time.monotonic() - t0 < seconds:
            pack = read_le(drv, PACK_LO, PACK_HI)
            force_voltage(drv, pack - STOP_MARGIN_MV)
            cur = read_le(drv, CUR_LO, CUR_HI)
            if cur > 32767:
                cur -= 65536
            print(f"t={time.monotonic()-t0:.0f}s 电流={cur:+d}mA pack={pack}mV", flush=True)
            time.sleep(interval)
    finally:
        set_voltage(drv, normal_mv)
        print(f"已恢复电压 {normal_mv}mV")


def cmd_guard(drv, limit, hysteresis, idle_watts, scale_watts, interval):
    normal_mv = read_le(drv, DESIRED_LO, DESIRED_HI)
    cpu = CpuUtil()
    state = "CHARGING"
    last_charge_w = 0.0
    print(f"守护启动: 上限={limit}W 滞回={hysteresis}W 模型={idle_watts}W+{scale_watts}W*CPU% "
          f"normal_mv={normal_mv} 间隔={interval}s")
    next_status = 0.0
    try:
        while True:
            now = time.monotonic()
            cpu_util = cpu.sample()
            cur = read_le(drv, CUR_LO, CUR_HI)
            if cur > 32767:
                cur -= 65536
            pack = read_le(drv, PACK_LO, PACK_HI)
            charge_w = cur * pack / 1e6 if cur > 0 else 0.0
            system_w = idle_watts + scale_watts * cpu_util
            total_w = system_w + charge_w

            if state == "CHARGING":
                if total_w > limit:
                    last_charge_w = charge_w
                    state = "STOPPED"
                    if pack >= 8000:
                        force_voltage(drv, pack - STOP_MARGIN_MV)
                    print(f"[STOP ] 总={total_w:.1f}W (系统={system_w:.1f} CPU={cpu_util*100:.0f}% + 充电={charge_w:.1f})")
            else:
                if pack >= 8000:
                    force_voltage(drv, pack - STOP_MARGIN_MV)
                if system_w + last_charge_w < limit - hysteresis:
                    state = "CHARGING"
                    set_voltage(drv, normal_mv)
                    print(f"[RESUME] 系统={system_w:.1f}W + 上次充电={last_charge_w:.1f}W < {limit-hysteresis:.0f}W")

            if now >= next_status:
                tag = "充" if state == "CHARGING" else "停"
                print(f"[{tag}] 总={total_w:.1f}W (系统={system_w:.1f} CPU={cpu_util*100:.0f}% "
                      f"充电={charge_w:.1f}W 电池={cur:+d}mA@{pack}mV)", flush=True)
                next_status = now + 5.0
            time.sleep(interval)
    finally:
        set_voltage(drv, normal_mv)
        print(f"已恢复电压 {normal_mv}mV 并退出")


def main():
    ap = argparse.ArgumentParser(description="Windows 充电电压杠杆 probe/测试/守护")
    ap.add_argument("--probe", action="store_true", help="探路：验证 ACPIDriver 0x0800+ 可读写")
    ap.add_argument("--lever-test", type=float, metavar="SECONDS", help="压电压停充 N 秒再恢复")
    ap.add_argument("--guard", action="store_true", help="守护循环")
    ap.add_argument("--limit-watts", type=float, default=45.0)
    ap.add_argument("--hysteresis", type=float, default=5.0)
    ap.add_argument("--idle-watts", type=float, default=20.0)
    ap.add_argument("--scale-watts", type=float, default=25.0)
    ap.add_argument("--interval", type=float, default=0.5)
    args = ap.parse_args()

    drv = ACPIDriver()
    drv.open()
    try:
        if args.probe:
            cmd_probe(drv)
        elif args.lever_test:
            cmd_lever_test(drv, args.lever_test, max(args.interval, 1.0))
        elif args.guard:
            cmd_guard(drv, args.limit_watts, args.hysteresis,
                      args.idle_watts, args.scale_watts, args.interval)
        else:
            ap.print_help()
    finally:
        drv.close()


if __name__ == "__main__":
    main()
