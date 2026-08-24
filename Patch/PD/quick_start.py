# -*- coding: utf-8 -*-
"""quick_start.py - 交接后新agent的第一个自检: 验证WinRing0并重算IOCTL"""
import ctypes
import ctypes.wintypes as wt

kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
DEV = r"\\.\WinRing0_1_2_0"


def CTL_CODE(dev, func, method, access):
    return (dev << 16) | (access << 14) | (func << 2) | method


# 正确计算 (重点核对!)
IOCTL_READ_MEMORY = CTL_CODE(40000, 0x841, 0, 1)
IOCTL_GET_VER = CTL_CODE(40000, 0x800, 0, 0)
print(f"IOCTL_READ_MEMORY = 0x{IOCTL_READ_MEMORY:08X}  (期望 0x9C4020D0?)")
print(f"IOCTL_GET_VER     = 0x{IOCTL_GET_VER:08X}")

# 1) 验证驱动
h = kernel32.CreateFileW(DEV, 0xC0000000, 0, None, 3, 0, None)
if h == -1:
    print(f"[FAIL] 驱动未加载: {ctypes.get_last_error()} (先跑 install_winring0.ps1)")
    raise SystemExit(1)

verbuf = ctypes.create_string_buffer(4)
ret = wt.DWORD()
ok = kernel32.DeviceIoControl(h, IOCTL_GET_VER, ctypes.byref(verbuf), 4,
                              ctypes.byref(verbuf), 4, ctypes.byref(ret), None)
print(f"driver version query: {'OK' if ok else 'FAIL '+str(ctypes.get_last_error())}")
if ok:
    v = int.from_bytes(verbuf.raw[:4], "little")
    print(f"  version: {v >> 24}.{v >> 16 & 0xFF}.{v >> 8 & 0xFF}.{v & 0xFF}")

# 2) 试读物理内存 (页对齐)
ADDR = 0xFED50000
SIZE = 4096
buf = ctypes.create_string_buffer(SIZE + 16)
# 布局: u64地址(8) + u32长度(4) + 数据区
(ctypes.c_uint64 * 1).from_buffer(buf)[0] = ADDR
(ctypes.c_uint32 * 1).from_buffer(buf, 8)[0] = SIZE

ok = kernel32.DeviceIoControl(h, IOCTL_READ_MEMORY,
                              ctypes.byref(buf), SIZE + 16,
                              ctypes.byref(buf), SIZE + 16,
                              ctypes.byref(ret), None)
if ok:
    data = buf.raw[16:16 + SIZE]
    nz = sum(1 for b in data if b)
    print(f"[OK] 读物理内存成功! ret={ret.value} 非零字节={nz}/4096")
    # UCSI 邮箱区 (页内偏移)
    print(f"  UVER: {data[0x0EA0:0x0EA2].hex(' ')}")
    print(f"  CCI : {data[0x0EA4:0x0EA8].hex(' ')}")
    print(f"  CTL : {data[0x0EA8:0x0EB0].hex(' ')}")
    print(f"  MGO : {data[0x0EC0:0x0EE0].hex(' ')}")
else:
    print(f"[FAIL] 读内存错误 {ctypes.get_last_error()} (87=参数无效)")
    print("  => 布局/IOCTL仍不对, 参考HANDOVER.md作战计划第3步")
    print("  => 备选: 试 inpoutx64.sys 读 IO 端口 62h/66h")

kernel32.CloseHandle(h)
