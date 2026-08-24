import ctypes, ctypes.wintypes as wt
k32 = ctypes.WinDLL("kernel32", use_last_error=True)
DEV = r"\\.\WinRing0_1_2_0"
def CTL_CODE(dev, func, method, access): return (dev<<16)|(access<<14)|(func<<2)|method
IOREAD = CTL_CODE(40000,0x841,0,1)
h = k32.CreateFileW(DEV,0xC0000000,0,None,3,0,None)
if h == -1: raise SystemExit(1)
for addr,size in [(0xFED50000,4096),(0xC0000,256),(0xF0000,256),(0x0,256),(0xE0000,256)]:
    buf = ctypes.create_string_buffer(max(size,16))
    (ctypes.c_uint64*1).from_buffer(buf)[0]=addr
    (ctypes.c_uint32*1).from_buffer(buf,8)[0]=1
    (ctypes.c_uint32*1).from_buffer(buf,12)[0]=size
    ret=wt.DWORD()
    ok=k32.DeviceIoControl(h,IOREAD,ctypes.byref(buf),16,ctypes.byref(buf),size,ctypes.byref(ret),None)
    err=ctypes.get_last_error() if not ok else 0
    nz=sum(1 for b in buf.raw[:size] if b) if ok else -1
    print(f"addr=0x{addr:08X} size={size} ok={ok} err={err} nz={nz} ret={ret.value}")
k32.CloseHandle(h)
