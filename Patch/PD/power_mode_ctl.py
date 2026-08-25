#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
power_mode_ctl.py - 通过 ACPIDriver 控制 EC 功率模式
=====================================================
基于 mech-forza-control 社区逆向成果:
  0x0751 功率模式: 0x00=Gaming 45W, 0xA0=Office 25W, 0x10=Turbo 65W
  0x0741 bit0     = ApExistFlag (写入前置1)

用法(管理员):
    python power_mode_ctl.py status          # 读当前状态
    python power_mode_ctl.py set 45          # 切到 45W 模式
    python power_mode_ctl.py set 25          # 切到 25W 模式(最保守)
    python power_mode_ctl.py set 65          # 切到 65W 模式
"""
import ctypes
import struct
import sys

GENERIC_READ = 0x80000000
GENERIC_WRITE = 0x40000000
OPEN_EXISTING = 3
IOCTL_EC_READ = 2621482120
IOCTL_EC_WRITE = 2621482124
DEV = r"\\.\ACPIDriver"

kernel32 = ctypes.windll.kernel32

# 寄存器地址(来自 mech-forza-control ec-register-map.md)
REG_AP_OEM      = 0x0741   # bit0 = ApExistFlag
REG_MODE_CTRL   = 0x0751   # 功率模式字节
REG_PL1         = 0x0783   # 当前 PL1 (读)
REG_PL2         = 0x0784   # 当前 PL2 (读)
REG_PL4         = 0x0785   # 当前 PL4 (读)
REG_CHARGE_MODE = 0x07A6   # 充电策略 bits5:4
REG_CHARGE_LIM  = 0x07B9   # 充电上限 %
REG_BAT_CUR_LO  = 0x0434
REG_BAT_CUR_HI  = 0x0435
REG_BAT_VOL_LO  = 0x0438
REG_BAT_VOL_HI  = 0x0439

MODE_MAP = {
    25: 0xA0,
    45: 0x00,
    65: 0x10,
}
MODE_NAME = {25: "Office 25W", 45: "Gaming 45W", 65: "Turbo 65W"}
MODE_REV = {v: k for k, v in MODE_MAP.items()}


class ACPIDriver:
    def __init__(self):
        self.h = None

    def open(self):
        h = kernel32.CreateFileW(
            DEV, GENERIC_READ | GENERIC_WRITE, 3, None, OPEN_EXISTING, 0, None)
        if h == -1 or h == 0xFFFFFFFFFFFFFFFF:
            raise OSError(f"打不开 {DEV}: error={ctypes.get_last_error()} "
                          "(需管理员权限, 且 INOU0000 驱动已安装)")
        self.h = h

    def close(self):
        if self.h:
            kernel32.CloseHandle(self.h)
            self.h = None

    def _ioctl(self, code, addr, val=None):
        if self.h is None:
            self.open()
        inbuf = struct.pack("<II", addr, val if val is not None else 1)
        out = ctypes.c_int(0)
        ret = ctypes.wintypes.DWORD()
        ok = kernel32.DeviceIoControl(
            self.h, code, inbuf, len(inbuf),
            ctypes.byref(out), ctypes.sizeof(out),
            ctypes.byref(ret), None)
        if not ok:
            raise OSError(f"DeviceIoControl 失败 @0x{addr:04X}: "
                          f"{ctypes.get_last_error()}")
        return out.value & 0xFF

    def read(self, addr):
        return self._ioctl(IOCTL_EC_READ, addr)

    def write(self, addr, val):
        return self._ioctl(IOCTL_EC_WRITE, addr, val)


def read_word(drv, lo):
    b = drv.read(lo)
    h = drv.read(lo + 1)
    return b | (h << 8)


def read_word_signed(ec, lo):
    v = read_word(ec, lo)
    if v > 32767:
        v -= 65536
    return v


def cmd_status(drv):
    apf = drv.read(REG_AP_OEM)
    print(f"ApExistFlag     : {'ON' if apf & 1 else 'OFF'} (0x{apf:02X})")
    mode_raw = drv.read(REG_MODE_CTRL)
    # 解码: 需结合 1830 bit7 但简化为查表
    known = MODE_REV.get(mode_raw)
    if known:
        print(f"功率模式        : {MODE_NAME[known]} (raw=0x{mode_raw:02X})")
    elif mode_raw & 0x80:
        print(f"功率模式        : Custom (base=0x{mode_raw & 0x30:02X})")
    else:
        print(f"功率模式        : 未知 (raw=0x{mode_raw:02X})")
    pl1 = drv.read(REG_PL1); pl2 = drv.read(REG_PL2); pl4 = drv.read(REG_PL4)
    print(f"PL1/PL2/PL4     : {pl1}W / {pl2}W / {pl4}W")
    cm = drv.read(REG_CHARGE_MODE)
    prof = (cm >> 4) & 3
    pname = {0: "standard", 1: "balanced", 2: "stationary"}.get(prof, "?")
    print(f"充电策略        : {pname}")
    lim = drv.read(REG_CHARGE_LIM) & 0x7F
    print(f"充电上限        : {lim if lim else 100}%")
    cur = read_word_signed(drv, REG_BAT_CUR_LO)
    vol = read_word(drv, REG_BAT_VOL_LO)
    if cur is not None and vol:
        p = abs(cur) * vol / 1e6
        state = "充" if cur > 0 else "放"
        print(f"电池            : {state}{abs(cur)}mA @ {vol}mV ({p:.1f}W)")


def cmd_set(watts):
    if watts not in MODE_MAP:
        print("支持: 25 / 45 / 65")
        sys.exit(1)
    drv = ACPIDriver()
    drv.open()
    try:
        # 1. 置 ApExistFlag
        old = drv.read(REG_AP_OEM)
        if not old & 1:
            drv.write(REG_AP_OEM, old | 1)
            print(f"[+] ApExistFlag 已置位")
        # 2. 读旧值并写新模式
        old_mode = drv.read(REG_MODE_CTRL)
        new_mode = MODE_MAP[watts]
        drv.write(REG_MODE_CTRL, new_mode)
        print(f"[+] 功率模式: 0x{old_mode:02X} -> 0x{new_mode:02X} ({MODE_NAME[watts]})")
        # 3. 回读验证
        chk = drv.read(REG_MODE_CTRL)
        print(f"[+] 回读: 0x{chk:02X} {'✓' if chk == new_mode else '✗ 不匹配!'}")
        print(f"\n提示: EC 现在会把整机功耗限制在约 {watts}W 内,")
        print(f"      小米头(65W)将不再过载过热。重启后会恢复默认。")
    finally:
        drv.close()


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)
    cmd = sys.argv[1]
    drv = ACPIDriver()
    drv.open()
    try:
        if cmd == "status":
            cmd_status(drv)
        elif cmd == "set":
            cmd_set(int(sys.argv[2]))
        else:
            print(f"未知命令 {cmd}, 用 status 或 set")
    finally:
        drv.close()


if __name__ == "__main__":
    main()
