#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
winring0_mem2.py - WinRing0 物理内存读取 (修正IOCTL)
IOCTL_OLS_READ_MEMORY = CTL_CODE(40000, 0x841, METHOD_BUFFERED, FILE_READ_ACCESS)
  METHOD_BUFFERED: 输入输出共用SystemBuffer
  输入: 开头 {uint64 addr, uint32 size}
  输出: 紧跟在结构后 (需预留空间)
"""
import ctypes
import ctypes.wintypes as wt
import sys

kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
DEV = r"\\.\WinRing0_1_2_0"


def CTL_CODE(dev, func, method, access):
    return (dev << 16) | (access << 14) | (func << 2) | method


IOCTL_READ_MEMORY = CTL_CODE(40000, 0x841, 0, 1)   # METHOD_BUFFERED=0, READ=1
IOCTL_GET_VER = CTL_CODE(40000, 0x800, 0, 0)

MAX_SIZE = 512


def read_mem(addr, size):
    # 输入结构: address(8) + size(4) + 输出预留
    buf = ctypes.create_string_buffer(size + 16)
    # 写输入结构到缓冲区开头 (结构体布局)
    (ctypes.c_uint64 * 1).from_buffer(buf)[0] = addr
    (ctypes.c_uint32 * 1).from_buffer(buf, 8)[0] = size

    h = kernel32.CreateFileW(DEV, 0xC0000000, 0, None, 3, 0, None)
    if h == -1:
        raise OSError(f"CreateFile failed: {ctypes.get_last_error()}")

    ret = wt.DWORD()
    try:
        ok = kernel32.DeviceIoControl(
            h, IOCTL_READ_MEMORY,
            ctypes.byref(buf), size + 16,      # 输入含结构+预留
            ctypes.byref(buf), size + 16,      # 输出同一个buf
            ctypes.byref(ret), None)
        if not ok:
            raise OSError(f"IOCTL read failed: {ctypes.get_last_error()}")
        # 数据在偏移16处
        return bytes(buf.raw[16:16 + size])
    finally:
        kernel32.CloseHandle(h)


if __name__ == "__main__":
    base = 0xFED50000
    print("[*] WinRing0 physical mem read (IOCTL 0x841)")
    try:
        # 先验证驱动版本
        verbuf = ctypes.create_string_buffer(4)
        h = kernel32.CreateFileW(DEV, 0xC0000000, 0, None, 3, 0, None)
        rr = wt.DWORD()
        ok = kernel32.DeviceIoControl(h, IOCTL_GET_VER, ctypes.byref(verbuf), 4,
                                      ctypes.byref(verbuf), 4, ctypes.byref(rr), None)
        kernel32.CloseHandle(h)
        if ok:
            v = int.from_bytes(verbuf.raw[:4], "little")
            print(f"    driver version: {v >> 24}.{v >> 16 & 0xFF}.{v >> 8 & 0xFF}.{v & 0xFF}")
        else:
            print(f"    version query failed: {ctypes.get_last_error()}")

        # WinRing0 READ_MEMORY 可能要求页对齐 => 读整页 0xFED50000 (4KB)
        page = read_mem(0xFED50000, 4096)
        nz_total = sum(1 for b in page if b)
        print(f"    page@0xFED50000 非零字节: {nz_total}/4096")
        # 页内偏移: CCI@0xEA4, CTL@0xEA8, MGO@0xEC0
        off_cci = 0xEA4
        cci = page[off_cci:off_cci+4]
        v = int.from_bytes(cci, "little")
        print(f"    CCI  @+0x{off_cci:X} = {cci.hex(' ')}  (0x{v:08X})")
        print(f"        len={v >> 8 & 0xFF} CMD_CMPL={bool(v & 0x80000000)} "
              f"ACK_CMPL={bool(v & 0x20000000)}")
        ctl = page[0xEA8:0xEA8+8]
        print(f"    CTL  @+0xEA8 = {ctl.hex(' ')}")
        mgo = page[0xEC0:0xEC0+64]
        nz = sum(1 for b in mgo if b)
        print(f"    MGO  @+0xEC0 = {mgo.hex(' ')} (nonzero={nz}/64)")
        if nz_total > 0:
            print("[OK] 物理内存页读取成功! 含UCSI区")
        else:
            print("[WARN] 页面全零 - 地址可能不对")
    except OSError as e:
        print(f"[FAIL] {e}")
        sys.exit(1)
