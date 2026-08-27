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
        ob = ctypes.c_uint32(); r = ctypes.c_uint32()
        if not kernel32.DeviceIoControl(self.h, IOCTL_R, ib, len(ib),
                                        ctypes.byref(ob), 4, ctypes.byref(r), None):
            raise OSError(f"port read fail {port:#x}")
        return ob.value & 0xFF

    def pw(self, port, val):
        throttle()
        ib = struct.pack("<IB", port, val & 0xFF)
        ob = ctypes.c_uint32(); r = ctypes.c_uint32()
        if not kernel32.DeviceIoControl(self.h, IOCTL_W, ib, len(ib),
                                        ctypes.byref(ob), 4, ctypes.byref(r), None):
            raise OSError(f"port write fail {port:#x}")

    def read_reg(self, addr):
        self.pw(0x681, (addr >> 8) & 0xFF)
        self.pw(0x682, addr & 0xFF)
        return self.pr(0x683)

    def write_reg(self, addr, val):
        self.pw(0x681, (addr >> 8) & 0xFF)
        self.pw(0x682, addr & 0xFF)
        self.pw(0x683, val & 0xFF)

    def read_word(self, addr):
        lo = self.read_reg(addr)
        hi = self.read_reg(addr + 1)
        if None in (lo, hi):
            return None
        v = lo | (hi << 8)
        if v > 32767:
            v -= 65536
        return v

ec = I2EC()

print("=== 稳定状态基线 (插电后等待已稳定) ===")
rsoc = ec.read_reg(0x04AB)
cur = ec.read_word(0x0434)
vol = ec.read_word(0x0438)
b0432 = ec.read_reg(0x0432)
des = ec.read_word(0x0522)
que = ec.read_word(0x0836)
alert = ec.read_reg(0x0494)
b9 = ec.read_reg(0x07B9)

dir_txt = "?"
if cur is not None:
    if cur > 0: dir_txt = "charging"
    elif cur < 0: dir_txt = "discharging"
    else: dir_txt = "idle"

print(f"  RSOC       = {rsoc}%")
print(f"  Current    = {cur} mA ({dir_txt})")
print(f"  Voltage    = {vol} mV")
print(f"  BAT_ALERT  = {alert}")
print(f"  0x0432     = 0x{b0432:02X}")
print(f"  desired    = {des} mV")
print(f"  queued     = {que} mV")
print(f"  0x07B9     = low7={b9 & 0x7F if b9 is not None else '?'}%")

if vol is not None and vol > 15000 and cur is not None and cur > 0:
    print("\n[状态] 正常充电中 → 可以做稳定 0x0432 测试")
elif vol is not None and vol > 15000:
    print("\n[状态] 已满/停充, 但电压正常")
elif vol is not None and vol < 5000:
    print("\n[!] 读数异常 — 可能还没稳定, 等10秒重跑")
else:
    print("\n[状态] 正常")

ec.close()
