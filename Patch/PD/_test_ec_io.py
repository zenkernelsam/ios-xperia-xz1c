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
    buf = ctypes.create_string_buffer(8)
    (ctypes.c_uint32 * 1).from_buffer(buf)[0] = port
    (ctypes.c_uint8 * 1).from_buffer(buf, 4)[0] = val
    ret = wt.DWORD()
    ok = k32.DeviceIoControl(h, IOCTL_WRITE_PORT_BYTE, ctypes.byref(buf), 8, ctypes.byref(buf), 8, ctypes.byref(ret), None)
    if not ok:
        raise OSError(f"write port {port:#x} failed {ctypes.get_last_error()}")

def wait_ibf_clear(timeout=0.2):
    t0 = time.time()
    while time.time() - t0 < timeout:
        if not (read_port(0x66) & 0x02):
            return True
        time.sleep(0.001)
    return False

def wait_obf_set(timeout=0.2):
    t0 = time.time()
    while time.time() - t0 < timeout:
        if read_port(0x66) & 0x01:
            return True
        time.sleep(0.001)
    return False

def ec_read(addr):
    if not wait_ibf_clear(): raise TimeoutError("IBF clear timeout")
    write_port(0x66, 0x80)  # READ command
    if not wait_ibf_clear(): raise TimeoutError("IBF clear after cmd")
    write_port(0x62, addr & 0xFF)
    if not wait_obf_set(): raise TimeoutError("OBF set timeout")
    return read_port(0x62)

# test known EC addresses
for addr in [0x0432, 0x0438, 0x0439, 0x0EA0, 0x0EA1, 0x0EA4, 0x0EA5, 0x0EA8, 0x0EA9, 0x0EC0, 0x0EC1]:
    try:
        v = ec_read(addr)
        print(f"EC[0x{addr:04X}] = 0x{v:02X}")
    except Exception as e:
        print(f"EC[0x{addr:04X}] error: {e}")
    time.sleep(0.02)
k32.CloseHandle(h)
