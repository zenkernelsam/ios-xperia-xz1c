#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
winring0_mem.py - 通过 WinRing0 驱动读物理内存 (UCSI邮箱直读)
==============================================================
WinRing0 提供 IOCTL 接口读物理内存:
  IOCTL: 0x9C40203C (MAP) / 0x9C402044 (READ) 等
  但更简单: LHM 用 IRP_MJ_DEVICE_CONTROL, 我们直接调驱动入口

实际上最可靠路径: 直接用 DeviceIoControl 的 WinRing0 标准接口
  ============ WinRing0 官方 IOCTL ============
  #define IOCTL_READ_PHYS_MEM 0x9C402020
  输入: {uint64 addr, uint32 size}  输出: 数据
"""
import ctypes
import ctypes.wintypes as wt
import struct
import sys

kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)

SVC_NAME = r"\\.\WinRing0_1_2_0"

# WinRing0 (OpenLibSys) IOCTL codes
IOCTL_READ_PHYS_MEM = 0x9C402020
IOCTL_WRITE_PHYS_MEM = 0x9C402024
IOCTL_GET_PHYS_MEM_SIZE = 0x9C402028


class SPT(ctypes.Structure):
    _fields_ = [("address", ctypes.c_uint64),
                ("size", ctypes.c_uint32),
                ("data", ctypes.c_uint8 * 1)]


def open_driver():
    h = kernel32.CreateFileW(SVC_NAME, 0xC0000000, 0, None, 3, 0, None)
    if h == -1:
        raise OSError(f"CreateFile failed: {ctypes.get_last_error()}")
    return h


def read_phys(addr, size):
    h = open_driver()
    try:
        inp = SPT()
        inp.address = addr
        inp.size = size
        outbuf = (ctypes.c_uint8 * size)()
        ret = wt.DWORD()
        ok = kernel32.DeviceIoControl(
            h, IOCTL_READ_PHYS_MEM,
            ctypes.byref(inp), ctypes.sizeof(inp),
            ctypes.byref(outbuf), size,
            ctypes.byref(ret), None)
        if not ok:
            err = ctypes.get_last_error()
            raise OSError(f"DeviceIoControl read failed: {err}")
        return bytes(outbuf[:ret.value]) if ret.value else bytes(outbuf)
    finally:
        kernel32.CloseHandle(h)


if __name__ == "__main__":
    # UCSI 邮箱物理地址 (EC MMIO 0xFED50000 + 偏移)
    # CCI @ 0x0EA4, MGO @ 0x0EC0
    base = 0xFED50000
    print(f"[*] 直读物理内存 via WinRing0")
    try:
        # 读 CCI (4 bytes) @ 0xFED50EA4
        cci = read_phys(0xFED50EA4, 4)
        v = int.from_bytes(cci, "little")
        print(f"    CCI  @0xFED50EA4 = {cci.hex(' ')}  (0x{v:08X})")
        print(f"        len字段={v>>8 & 0xFF} CMD_CMPL={bool(v&0x80000000)} "
              f"ACK_CMPL={bool(v&0x20000000)}")
        # 读 CTL (8 bytes) @ 0xFED50EA8
        ctl = read_phys(0xFED50EA8, 8)
        print(f"    CTL  @0xFED50EA8 = {ctl.hex(' ')}")
        # 读 MGO 前32字节 @ 0xFED50EC0
        mgo = read_phys(0xFED50EC0, 32)
        print(f"    MGO  @0xFED50EC0 = {mgo.hex(' ')}")
        nz = sum(1 for b in mgo if b)
        print(f"        MGO非零字节: {nz}/32")
        print("[OK] 物理内存直读成功! 延迟远低于WMI")
    except OSError as e:
        print(f"[FAIL] {e}")
        sys.exit(1)
