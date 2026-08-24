# -*- coding: utf-8 -*-
import ctypes, ctypes.wintypes as wt
kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
DEV = r"\\.\WinRing0_1_2_0"
def CTL_CODE(dev, func, method, access):
    return (dev << 16) | (access << 14) | (func << 2) | method
IOCTL_READ_MEMORY = CTL_CODE(40000, 0x841, 0, 1)
IOCTL_GET_VER = CTL_CODE(40000, 0x800, 0, 0)
h = kernel32.CreateFileW(DEV, 0xC0000000, 0, None, 3, 0, None)
if h == -1:
    print("open fail", ctypes.get_last_error())
    raise SystemExit(1)
verbuf = ctypes.create_string_buffer(4)
ret = wt.DWORD()
ok = kernel32.DeviceIoControl(h, IOCTL_GET_VER, ctypes.byref(verbuf), 4, ctypes.byref(verbuf), 4, ctypes.byref(ret), None)
print("ver ok", ok, "err", ctypes.get_last_error() if not ok else 0)
if ok:
    v = int.from_bytes(verbuf.raw[:4], "little")
    print("version", f"{v>>24}.{v>>16&0xFF}.{v>>8&0xFF}.{v&0xFF}")
ADDR = 0xFED50000
SIZE = 4096
buf = ctypes.create_string_buffer(SIZE)
(ctypes.c_uint64 * 1).from_buffer(buf)[0] = ADDR
(ctypes.c_uint32 * 1).from_buffer(buf, 8)[0] = 1
(ctypes.c_uint32 * 1).from_buffer(buf, 12)[0] = SIZE
ok = kernel32.DeviceIoControl(h, IOCTL_READ_MEMORY, ctypes.byref(buf), 16, ctypes.byref(buf), SIZE, ctypes.byref(ret), None)
err = ctypes.get_last_error() if not ok else 0
print("read mem ok", ok, "err", err, "ret", ret.value)
if ok:
    data = buf.raw[:SIZE]
    nz = sum(1 for b in data if b)
    print("nonzero", nz, "/", SIZE)
    print("UVER", data[0x0EA0:0x0EA2].hex(' '))
    print("CCI", data[0x0EA4:0x0EA8].hex(' '))
    print("CTL", data[0x0EA8:0x0EB0].hex(' '))
    print("MGO", data[0x0EC0:0x0EE0].hex(' '))
kernel32.CloseHandle(h)
