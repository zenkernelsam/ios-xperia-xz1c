# -*- coding: utf-8 -*-
import ctypes, ctypes.wintypes as wt, time
k32 = ctypes.WinDLL("kernel32", use_last_error=True)
DEV = r"\\.\WinRing0_1_2_0"

def CTL_CODE(dev, func, method, access):
    return (dev << 16) | (access << 14) | (func << 2) | method

IOCTL_READ_PORT_BYTE = CTL_CODE(40000, 0x833, 0, 1)
IOCTL_WRITE_PORT_BYTE = CTL_CODE(40000, 0x836, 0, 2)

h = k32.CreateFileW(DEV, 0xC0000000, 0, None, 3, 0, None)
if h == -1:
    print("open fail", ctypes.get_last_error()); raise SystemExit(1)

def read_port(port):
    inp = (ctypes.c_uint32 * 1)(port)
    out = ctypes.create_string_buffer(4)
    ret = wt.DWORD()
    ok = k32.DeviceIoControl(h, IOCTL_READ_PORT_BYTE, ctypes.byref(inp), 4, ctypes.byref(out), 4, ctypes.byref(ret), None)
    if not ok:
        raise OSError(f"read port {port:#x} failed {ctypes.get_last_error()}")
    return out.raw[0]

def write_port(port, val):
    # OLS_WRITE_IO_PORT_INPUT: ULONG PortNumber + union (4 bytes)
    buf = ctypes.create_string_buffer(8)
    (ctypes.c_uint32 * 1).from_buffer(buf)[0] = port
    (ctypes.c_uint8 * 1).from_buffer(buf, 4)[0] = val
    ret = wt.DWORD()
    ok = k32.DeviceIoControl(h, IOCTL_WRITE_PORT_BYTE, ctypes.byref(buf), 8, ctypes.byref(buf), 8, ctypes.byref(ret), None)
    if not ok:
        raise OSError(f"write port {port:#x} failed {ctypes.get_last_error()}")

# quick status test
for _ in range(3):
    st = read_port(0x66)
    print("EC status 0x66 =", hex(st))
    time.sleep(0.25)
k32.CloseHandle(h)
