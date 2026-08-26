#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
charge_power_guard_win2.py - Windows版45W充电守护 (WinRing0 + I2EC后端)
======================================================================
v2: 用 WinRing0 IO端口实现 I2EC 协议(ITE 0x681-683),
    替代 ACPIDriver(其 >0x7FF 地址读写是假的, 已验证)。

原理(与Linux版相同, 已实测验证):
  总功率 > 45W → 写 0x0522+0x0836 = 包电压-1000mV → 充电IC停充
  总功率 < 40W → 恢复 16600mV → 充电恢复

用法(管理员):
    python charge_power_guard_win2.py --dry-run
    python charge_power_guard_win2.py --limit-watts 45
"""
import argparse
import ctypes
import ctypes.wintypes as wt
import struct
import sys
import time

kernel32 = ctypes.windll.kernel32
DEV = r"\\.\WinRing0_1_2_0"


def CTL_CODE(dev, func, method, access):
    return (dev << 16) | (access << 14) | (func << 2) | method


IOCTL_READ_PORT_BYTE = CTL_CODE(40000, 0x833, 0, 1)
IOCTL_WRITE_PORT_BYTE = CTL_CODE(40000, 0x836, 0, 2)

# I2EC 端口 (ITE 专用)
I2EC_AHI = 0x681   # 地址高字节
I2EC_ALO = 0x682   # 地址低字节
I2EC_DAT = 0x683   # 数据

# EC 寄存器
R_DESIRED_LO = 0x0522
R_QUEUED_LO = 0x0836
R_PENDING = 0x0832
R_CUR_LO = 0x0434
R_VOL_LO = 0x0438
R_SPCTRL = 0x200D

NORMAL_VOLTAGE = 16600
STOP_MARGIN = 1000


class I2EC:
    def __init__(self):
        self.h = kernel32.CreateFileW(DEV, 0xC0000000, 0, None, 3, 0, None)
        if self.h == -1 or self.h == 0xFFFFFFFFFFFFFFFF:
            raise OSError(f"WinRing0 未加载: {ctypes.get_last_error()}")
        # 验证 I2EC 可写
        ctrl = self.read(R_SPCTRL)
        if (ctrl & 3) != 3:
            raise OSError(f"I2EC 不可写 (0x200D=0x{ctrl:02X})")
        print(f"[I2EC] WinRing0 OK, SPCTRL1=0x{ctrl:02X} (读-写)")

    def _port(self, port, val=None):
        if val is None:
            ib = struct.pack("<IH", port, 0)
            ob = ctypes.c_uint32()
            r = ctypes.c_uint32()
            ok = kernel32.DeviceIoControl(self.h, IOCTL_READ_PORT_BYTE,
                                          ib, len(ib), ctypes.byref(ob), 4,
                                          ctypes.byref(r), None)
            if not ok:
                raise OSError(f"port read 0x{port:X} failed")
            return ob.value & 0xFF
        else:
            ib = struct.pack("<IB", port, val & 0xFF)
            ob = ctypes.c_uint32()
            r = ctypes.c_uint32()
            ok = kernel32.DeviceIoControl(self.h, IOCTL_WRITE_PORT_BYTE,
                                          ib, len(ib), ctypes.byref(ob), 4,
                                          ctypes.byref(r), None)
            if not ok:
                raise OSError(f"port write 0x{port:X} failed")
            return True

    def read(self, addr):
        self._port(I2EC_AHI, addr >> 8)
        self._port(I2EC_ALO, addr & 0xFF)
        return self._port(I2EC_DAT)

    def write(self, addr, val):
        self._port(I2EC_AHI, addr >> 8)
        self._port(I2EC_ALO, addr & 0xFF)
        self._port(I2EC_DAT, val)

    def read_word(self, addr):
        return self.read(addr) | (self.read(addr + 1) << 8)

    def write_word(self, addr, val):
        self.write(addr, val & 0xFF)
        self.write(addr + 1, (val >> 8) & 0xFF)

    def close(self):
        if self.h:
            kernel32.CloseHandle(self.h)


def get_cpu_util():
    class FT(ctypes.Structure):
        _fields_ = [("lo", wt.DWORD), ("hi", wt.DWORD)]
    idle, kernel, user = FT(), FT(), FT()
    ctypes.windll.kernel32.GetSystemTimes(
        ctypes.byref(idle), ctypes.byref(kernel), ctypes.byref(user))
    total = user.lo + user.hi * 2**32 + kernel.lo + kernel.hi * 2**32
    idl = idle.lo + idle.hi * 2**32
    return total, idl


def force_voltage(i2ec, desired_lo, desired_hi, target):
    """写 desired+queued 双寄存器, 然后触发 pending bit1。"""
    i2ec.write_word(desired_lo, target)
    i2ec.write_word(desired_hi, target)
    pend = i2ec.read(R_PENDING)
    i2ec.write(R_PENDING, pend | 0x02)


def main():
    ap = argparse.ArgumentParser(description="45W充电守护 (WinRing0+I2EC)")
    ap.add_argument("--limit-watts", type=float, default=45.0)
    ap.add_argument("--hysteresis", type=float, default=5.0)
    ap.add_argument("--idle-watts", type=float, default=20.0)
    ap.add_argument("--scale-watts", type=float, default=25.0)
    ap.add_argument("--interval", type=float, default=0.5)
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args()

    i2ec = I2EC()
    normal_mv = i2ec.read_word(R_DESIRED_LO)
    print(f"[guard] 正常充电电压: {normal_mv} mV")

    state = "CHARGING"
    last_charge_w = 0.0
    prev_total = prev_idle = None
    next_status = 0.0

    print(f"[guard] 上限={args.limit_watts:.0f}W 滞回={args.hysteresis:.0f}W "
          f"模型={args.idle_watts:.0f}+{args.scale_watts:.0f}*CPU%")

    try:
        while True:
            now = time.time()
            total_t, idle_t = get_cpu_util()
            if prev_total is None:
                prev_total, prev_idle = total_t, idle_t
                time.sleep(args.interval)
                continue
            d_total = total_t - prev_total
            d_idle = idle_t - prev_idle
            cpu_util = max(0.0, min(1.0, 1.0 - d_idle / d_total)) if d_total > 0 else 0
            prev_total, prev_idle = total_t, idle_t

            cur = i2ec.read_word(R_CUR_LO)
            if cur > 32767:
                cur -= 65536
            vol = i2ec.read_word(R_VOL_LO)
            charge_w = abs(cur) * vol / 1e6 if cur > 0 else 0.0
            system_w = args.idle_watts + args.scale_watts * cpu_util
            total_w = system_w + charge_w

            ts = time.strftime("%H:%M:%S")

            if state == "CHARGING":
                if total_w > args.limit_watts:
                    last_charge_w = charge_w
                    state = "STOPPED"
                    if not args.dry_run and vol >= 8000:
                        force_voltage(i2ec, R_DESIRED_LO, R_QUEUED_LO,
                                      vol - STOP_MARGIN)
                    print(f"{ts} STOP 总={total_w:.1f}W (sys={system_w:.1f} "
                          f"CPU={cpu_util*100:.0f}% 充电={charge_w:.1f})")
            else:
                if not args.dry_run and vol >= 8000:
                    dv = i2ec.read_word(R_DESIRED_LO)
                    qv = i2ec.read_word(R_QUEUED_LO)
                    target = vol - STOP_MARGIN
                    if dv != target or qv != target:
                        force_voltage(i2ec, R_DESIRED_LO, R_QUEUED_LO, target)
                if system_w + last_charge_w < args.limit_watts - args.hysteresis:
                    state = "CHARGING"
                    if not args.dry_run:
                        force_voltage(i2ec, R_DESIRED_LO, R_QUEUED_LO, normal_mv)
                    print(f"{ts} RESUME sys={system_w:.1f}W + last={last_charge_w:.1f}W")

            if now >= next_status:
                tag = "充" if state == "CHARGING" else "停"
                print(f"{ts} [{tag}] 总={total_w:.1f}W sys={system_w:.1f} "
                      f"CPU={cpu_util*100:.0f}% 充电={charge_w:.1f}W "
                      f"I={cur}mA V={vol}mV", flush=True)
                next_status = now + 5.0
            time.sleep(args.interval)
    except KeyboardInterrupt:
        pass
    finally:
        if not args.dry_run:
            force_voltage(i2ec, R_DESIRED_LO, R_QUEUED_LO, normal_mv)
            print("[done] 已恢复正常充电电压")
        i2ec.close()


if __name__ == "__main__":
    main()
