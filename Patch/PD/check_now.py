import sys
import time
import struct
import ctypes

sys.path.insert(0, r'D:\Desktop\Patch\Patch\PD')

kernel32 = ctypes.windll.kernel32

def CTL_CODE(d, f, m, a):
    return (d << 16) | (a << 14) | (f << 2) | m

IOCTL_R = CTL_CODE(40000, 0x833, 0, 1)
IOCTL_W = CTL_CODE(40000, 0x836, 0, 2)
MIN_INTERVAL = 0.25
_last = [0.0]

def throttle():
    w = MIN_INTERVAL - (time.time() - _last[0])
    if w > 0:
        time.sleep(w)
    _last[0] = time.time()

class I2EC:
    def __init__(self):
        self.h = kernel32.CreateFileW(r"\\.\WinRing0_1_2_0", 0xC0000000, 0, None, 3, 0, None)
        if self.h in (-1, 0xFFFFFFFFFFFFFFFF):
            raise OSError("WinRing0 unavailable")

    def pr(self, port):
        throttle()
        ib = struct.pack("<IH", port, 0)
        ob = ctypes.c_uint32()
        r = ctypes.c_uint32()
        if not kernel32.DeviceIoControl(self.h, IOCTL_R, ib, len(ib),
                                        ctypes.byref(ob), 4, ctypes.byref(r), None):
            raise OSError(f"port read fail {port:#x}")
        return ob.value & 0xFF

    def pw(self, port, val):
        throttle()
        ib = struct.pack("<IB", port, val & 0xFF)
        ob = ctypes.c_uint32()
        r = ctypes.c_uint32()
        if not kernel32.DeviceIoControl(self.h, IOCTL_W, ib, len(ib),
                                        ctypes.byref(ob), 4, ctypes.byref(r), None):
            raise OSError(f"port write fail {port:#x}")

    def read_reg(self, addr):
        self.pw(0x681, (addr >> 8) & 0xFF)
        self.pw(0x682, addr & 0xFF)
        return self.pr(0x683)

ec = I2EC()

def rd16(addr_lo):
    lo = ec.read_reg(addr_lo)
    hi = ec.read_reg(addr_lo + 1)
    if lo is None or hi is None:
        return None
    v = lo | (hi << 8)
    if v > 32767:
        v -= 65536
    return v

rsoc = ec.read_reg(0x04AB)
cur = rd16(0x0434)
vol = rd16(0x0438)
alert = ec.read_reg(0x0494)
b9 = ec.read_reg(0x07B9)
g = ec.read_reg(0x0742)
des = rd16(0x0522)
que = rd16(0x0836)
p0490 = ec.read_reg(0x0490)

direction = "?"
if cur is not None:
    if cur > 0:
        direction = "charging"
    elif cur < 0:
        direction = "discharging"
    else:
        direction = "idle"

print(f'RSOC          = {rsoc}%')
print(f'Current       = {cur} mA ({direction})')
print(f'Voltage       = {vol} mV')
print(f'BAT_ALERT     = {alert}')
if b9 is not None:
    print(f'0x07B9 pub    = low7={b9 & 0x7F}, bit7(stop)={b9 >> 7}')
print(f'0x0742.bit2   = {bool(g & 4) if g is not None else "?"}')
print(f'0x0522 desired= {des} mV')
print(f'0x0836 queued = {que} mV')
if p0490 is not None:
    print(f'0x0490        = 0x{p0490:02X}')

if cur is not None:
    if cur == 0:
        print('=> current=0mA: battery idle (this is expected when stopped)')
    elif cur > 0:
        print(f'=> current=+{cur}mA: STILL CHARGING! guard did not block it')
    else:
        print(f'=> current={cur}mA: discharging')
