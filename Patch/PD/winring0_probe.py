#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
winring0_probe.py - 批量测试 WinRing0 READ_MEMORY 的各种输入布局
目标: 找到能让 IOCTL 0x841 返回成功的输入缓冲结构
"""
import ctypes
import ctypes.wintypes as wt

kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
DEV = r"\\.\WinRing0_1_2_0"
ADDR = 0xFED50000   # 页对齐
REQ_SIZE = 256


def CTL_CODE(dev, func, method, access):
    return (dev << 16) | (access << 14) | (func << 2) | method


IOCTL_READ = CTL_CODE(40000, 0x841, 0, 1)

LAYOUTS = {
    "A: u64addr+u32size(hdr12)": lambda b: None,
    "B: u32lo+u32hi+u32size(12)": lambda b: None,
    "C: u32addr+u32size(8)": lambda b: None,
    "D: u64addr+u32size+pad(16)": lambda b: None,
    "E: u32addr+u32size+pad(8)": lambda b: None,
}


def build(layout, total):
    b = bytearray(total)
    if layout == "A":
        b[0:8] = ADDR.to_bytes(8, "little")
        b[8:12] = REQ_SIZE.to_bytes(4, "little")
    elif layout == "B":
        b[0:4] = (ADDR & 0xFFFFFFFF).to_bytes(4, "little")
        b[4:8] = (ADDR >> 32).to_bytes(4, "little")
        b[8:12] = REQ_SIZE.to_bytes(4, "little")
    elif layout == "C":
        b[0:4] = (ADDR & 0xFFFFFFFF).to_bytes(4, "little")
        b[4:8] = REQ_SIZE.to_bytes(4, "little")
    elif layout == "D":
        b[0:8] = ADDR.to_bytes(8, "little")
        b[8:12] = REQ_SIZE.to_bytes(4, "little")
        # 头部16字节, 数据从16开始
        b[12:16] = (0).to_bytes(4, "little")
    elif layout == "E":
        b[0:4] = (ADDR & 0xFFFFFFFF).to_bytes(4, "little")
        b[4:8] = REQ_SIZE.to_bytes(4, "little")
        # 头部8字节, 数据从8开始
    return bytes(b)


def try_read(layout, in_len, out_len):
    buf = ctypes.create_string_buffer(max(in_len, out_len) + 16)
    buf.raw = build(layout, max(in_len, out_len) + 16)
    h = kernel32.CreateFileW(DEV, 0xC0000000, 0, None, 3, 0, None)
    if h == -1:
        return f"CreateFile fail {ctypes.get_last_error()}"
    ret = wt.DWORD()
    ok = kernel32.DeviceIoControl(
        h, IOCTL_READ,
        ctypes.byref(buf), in_len,
        ctypes.byref(buf), out_len,
        ctypes.byref(ret), None)
    err = ctypes.get_last_error() if not ok else 0
    kernel32.CloseHandle(h)
    if ok:
        data = buf.raw[0:out_len]
        nz = sum(1 for b in data if b)
        return f"OK! ret={ret.value} nz={nz} data={data[:32].hex(' ')}"
    return f"fail({err})"


# 头长度 -> 数据起点
hdr_map = {"A": 12, "B": 12, "C": 8, "D": 16, "E": 8}

for layout in LAYOUTS:
    hdr = hdr_map[layout[0]]
    for count in (REQ_SIZE, 4096):   # 试页大小
        in_len = hdr + count
        out_len = hdr + count
        r = try_read(layout, in_len, out_len)
        if r.startswith("OK"):
            print(f"[{layout}] count={count} -> {r}")
            break
    else:
        print(f"[{layout}] count={count} -> {r}")
