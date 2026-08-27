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

print("=== 0x0432 Refresh Test (guard-free window) ===")
print("[pre-check] confirm no guard is running...")
b0432 = ec.read_reg(0x0432)
rsoc = ec.read_reg(0x04AB)
cur = ec.read_word(0x0434)
vol = ec.read_word(0x0438)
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
print(f"  0x07B9     = low7={b9 & 0x7F if b9 is not None else '?'}, bit7={b9 >> 7 if b9 is not None else '?'}")

print("\n=== TEST: write 0x0432 = 0x02, observe 30s ===")
print("[*] writing 0x0432 = 0x02...")
ec.write_reg(0x0432, 0x02)

samples = []
for i in range(10):
    time.sleep(3)
    b = ec.read_reg(0x0432)
    c = ec.read_word(0x0434)
    r = ec.read_reg(0x04AB)
    a = ec.read_reg(0x0494)
    d = f"{c}mA" if c is not None else "?"
    holds = (b == 0x02)
    mark = "HELD" if holds else "overwritten"
    print(f"  [{(i+1)*3:2d}s] 0x0432=0x{b:02X} ({mark})  I={d}  RSOC={r}%  ALERT={a}")
    samples.append(holds)

if all(samples):
    print("\n[RESULT] 0x0432=0x02 HELD for 30s → 固件没有立即覆盖")
    print("  → 检查 Windows 是否显示'已接通电源'?")
    print("  → 若显示正确, 说明 0x0432 是可写的状态刷新开关, GUI 停充时应同步写它")
elif any(samples):
    n_held = sum(samples)
    print(f"\n[RESULT] PARTIAL: held {n_held}/10 samples → 可能被固件周期性改写, 需要更长观察")
else:
    print("\n[RESULT] 0x0432 = 0x02 was immediately overwritten by firmware")
    print("  → 0x0432 是 EC 自有的状态缓存, host 写入无效 → 放弃此路线")
    print("  → GUI 用文案解释'显示延迟'即可")

ec.close()
