#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
apply_charge_targets.py — 应用『长期充电目标』双保险设置并回读校验
==================================================================
1. Native 层: 直写 StoredLimit(0x087F)= 目标% (EXP已证明写入被接受且稳定保持;
   是否真正门控停充待 SOC 窗口期验证, 作为硬件级第二道防线先用上)
2. 发布层:   RMW 写 0x07B9 低7位 = 目标% (保留bit7), 保持发布值一致
3. 完成后退出, 把 I2EC 让给即将启动的守护进程(I2EC 单实例铁律)

用法: python apply_charge_targets.py [target_percent]   # 默认 75
输出: APPLY PASS / APPLY FAIL 与关键读数
"""
import ctypes
import ctypes.wintypes as wt
import os
import struct
import sys
import time

MIN_INTERVAL = 0.25
_last = [0.0]


def throttle():
    w = MIN_INTERVAL - (time.time() - _last[0])
    if w > 0:
        time.sleep(w)
    _last[0] = time.time()


kernel32 = ctypes.windll.kernel32

DEV_ACPIDRIVER = r"\\.\ACPIDriver"
IOCTL_EC_READ = 2621482120


class AcpiRead:
    def __init__(self):
        self.h = kernel32.CreateFileW(
            DEV_ACPIDRIVER, 0xC0000000, 3, None, 3, 0, None)
        if self.h in (-1, 0xFFFFFFFFFFFFFFFF):
            raise OSError("ACPIDriver unavailable")

    def read(self, addr):
        throttle()
        ib = struct.pack("<II", addr, 1)
        out = ctypes.c_int(0)
        r = ctypes.c_uint32()
        ok = kernel32.DeviceIoControl(self.h, IOCTL_EC_READ, ib, len(ib),
                                      ctypes.byref(out), 4, ctypes.byref(r), None)
        return (out.value & 0xFF) if ok else None

    def close(self):
        kernel32.CloseHandle(self.h)


def CTL_CODE(d, f, m, a):
    return (d << 16) | (a << 14) | (f << 2) | m


IOCTL_R = CTL_CODE(40000, 0x833, 0, 1)
IOCTL_W = CTL_CODE(40000, 0x836, 0, 2)


class I2EC:
    def __init__(self):
        self.h = kernel32.CreateFileW(r"\\.\WinRing0_1_2_0", 0xC0000000, 0,
                                      None, 3, 0, None)
        if self.h in (-1, 0xFFFFFFFFFFFFFFFF):
            raise OSError(f"WinRing0 unavailable err={ctypes.get_last_error()}")

    def pr(self, port):
        throttle()
        ib = struct.pack("<IH", port, 0)
        ob = ctypes.c_uint32(); rr = ctypes.c_uint32()
        if not kernel32.DeviceIoControl(self.h, IOCTL_R, ib, len(ib),
                                        ctypes.byref(ob), 4, ctypes.byref(rr), None):
            raise OSError("port read fail")
        return ob.value & 0xFF

    def pw(self, port, v):
        throttle()
        ib = struct.pack("<IB", port, v & 0xFF)
        ob = ctypes.c_uint32(); rr = ctypes.c_uint32()
        if not kernel32.DeviceIoControl(self.h, IOCTL_W, ib, len(ib),
                                        ctypes.byref(ob), 4, ctypes.byref(rr), None):
            raise OSError("port write fail")

    def read(self, a):
        self.pw(0x681, a >> 8); self.pw(0x682, a & 0xFF)
        return self.pr(0x683)

    def write(self, a, v):
        self.pw(0x681, a >> 8); self.pw(0x682, a & 0xFF)
        self.pw(0x683, v & 0xFF)
    def close(self):
        kernel32.CloseHandle(self.h)


def main():
    target = int(sys.argv[1]) if len(sys.argv) > 1 else 75
    if not (1 <= target <= 100):
        print("APPLY FAIL: target out of range")
        sys.exit(2)

    acpi = AcpiRead()
    ec = I2EC()

    # 自校验(并发者此时应已清场): 数据对拍
    sp = ec.read_raw_check() if hasattr(ec, "read_raw_check") else None
    s0 = ec.read(0x200D)
    rs_i2ec = ec.read(0x04AB)
    rs_acpi = acpi.read(0x04AB)
    print(f"[check] SPCTRL1=0x{s0:02X} (历史健康态=0xCB)")
    print(f"[check] RSOC 对拍: I2EC={rs_i2ec} vs ACPI={rs_acpi}")
    if (s0 & 3) != 3 or rs_i2ec != rs_acpi:
        print("APPLY FAIL: I2EC self-validation failed (concurrent EC client? driver half-loaded?)")
        ec.close(); acpi.close(); sys.exit(3)

    orig_w = (ec.read(0x087F) or 0) | ((ec.read(0x0880) or 0) << 8)
    orig_stored, orig_flag = orig_w & 0x7F, orig_w >> 7
    b9 = acpi.read(0x07B9)
    print(f"[before] StoredLimit={orig_stored}% (bit7={orig_flag}) | 0x07B9={(b9 or 0)&0x7F if b9 is not None else '?'}%")

    new_word = (orig_flag << 7) | target
    ec.write(0x087F, new_word & 0xFF)
    ec.write(0x0880, (new_word >> 8) & 0xFF)
    time.sleep(MIN_INTERVAL)

    # 发布层: 保留bit7只改低7位 (经 I2EC 写 0x07B9; ACPI 写通道未在本会话建立, 统一走 I2EC 更稳)
    cur_b9 = ec.read(0x07B9)
    if cur_b9 is None:
        cur_b9 = 0
    ec.write(0x07B9, (cur_b9 & 0x80) | target)
    time.sleep(1.5)

    chk_w = (ec.read(0x087F) or 0) | ((ec.read(0x0880) or 0) << 8)
    chk_b9 = acpi.read(0x07B9)
    stored_ok = (chk_w & 0x7F) == target
    pub_ok = chk_b9 is not None and (chk_b9 & 0x7F) == target
    gate = acpi.read(0x0742)
    print(f"[after ] StoredLimit={chk_w & 0x7F}% ({'OK' if stored_ok else 'MISMATCH'})"
          f" | 0x07B9发布={(chk_b9 & 0x7F) if chk_b9 is not None else '?'}%"
          f" ({'OK' if pub_ok else 'MISMATCH'})"
          f" | gate0x0742.bit2={'ON' if gate is not None and gate & 4 else 'off'}")
    print(f"[note ] RSOC 当前 {rs_acpi}% — 高于目标时本应停充;"
          f" 若仍在充说明 Native 门控未接管(预期内的待验证项), 由守护兜底")

    ec.close(); acpi.close()

    if stored_ok and pub_ok:
        print("APPLY PASS")
        sys.exit(0)
    print("APPLY PARTIAL/FAIL")
    sys.exit(1)


if __name__ == "__main__":
    main()
