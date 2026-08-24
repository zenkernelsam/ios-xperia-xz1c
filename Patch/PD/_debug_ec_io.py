import ctypes, ctypes.wintypes as wt, time
k32 = ctypes.WinDLL("kernel32", use_last_error=True)
DEV = r"\\.\WinRing0_1_2_0"
def CTL_CODE(dev, func, method, access): return (dev<<16)|(access<<14)|(func<<2)|method
IOCTL_READ_PORT_BYTE = CTL_CODE(40000, 0x833, 0, 1)
IOCTL_WRITE_PORT_BYTE = CTL_CODE(40000, 0x836, 0, 2)
h = k32.CreateFileW(DEV,0xC0000000,0,None,3,0,None)
def read_port(p):
    inp=(ctypes.c_uint32*1)(p); out=ctypes.create_string_buffer(4); ret=wt.DWORD()
    ok=k32.DeviceIoControl(h,IOCTL_READ_PORT_BYTE,ctypes.byref(inp),4,ctypes.byref(out),4,ctypes.byref(ret),None)
    if not ok: raise OSError(ctypes.get_last_error())
    return out.raw[0]
def write_port(p,v):
    buf=ctypes.create_string_buffer(8); (ctypes.c_uint32*1).from_buffer(buf)[0]=p; (ctypes.c_uint8*1).from_buffer(buf,4)[0]=v
    ret=wt.DWORD(); ok=k32.DeviceIoControl(h,IOCTL_WRITE_PORT_BYTE,ctypes.byref(buf),8,ctypes.byref(buf),8,ctypes.byref(ret),None)
    if not ok: raise OSError(ctypes.get_last_error())
print("initial status", hex(read_port(0x66)))
write_port(0x66, 0x80)
print("after cmd 0x80 status", hex(read_port(0x66)))
time.sleep(0.05)
print("after 50ms status", hex(read_port(0x66)))
write_port(0x62, 0x0EA0 & 0xFF)
print("after addr status", hex(read_port(0x66)))
time.sleep(0.05)
print("after 50ms status", hex(read_port(0x66)))
# try read data anyway
print("data", hex(read_port(0x62)))
print("status after data", hex(read_port(0x66)))
k32.CloseHandle(h)
