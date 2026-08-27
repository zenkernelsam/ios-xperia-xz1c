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

    def write_reg(self, addr, val):
        self.pw(0x681, (addr >> 8) & 0xFF)
        self.pw(0x682, addr & 0xFF)
        self.pw(0x683, val & 0xFF)

    def read_word(self, addr):
        lo = self.read_reg(addr)
        hi = self.read_reg(addr + 1)
        if lo is None or hi is None:
            return None
        v = lo | (hi << 8)
        if v > 32767:
            v -= 65536
        return v

    def write_word(self, addr, val):
        self.write_reg(addr, val & 0xFF)
        self.write_reg(addr + 1, (val >> 8) & 0xFF)

ec = I2EC()

print("=== 强制恢复正常充电状态 ===")

# 1. 恢复 desired = 16600 mV (标准值)
ec.write_word(0x0522, 16600)
time.sleep(0.3)

# 2. 恢复 queued = 16600 mV
ec.write_word(0x0836, 16600)
time.sleep(0.3)

# 3. 触发 pending bit 让固件重新下发 SMBus 指令
pend = ec.read_reg(0x0832)
if pend is not None:
    ec.write_reg(0x0832, pend | 0x02)
print("[*] 已写 16600mV 到 desired/queued, pending 触发")

time.sleep(1.5)

# 4. 读回验证
des = ec.read_word(0x0522)
que = ec.read_word(0x0836)
cur = ec.read_word(0x0434)
vol = ec.read_word(0x0438)
rsoc = ec.read_reg(0x04AB)
b9 = ec.read_reg(0x07B9)

direction = "?"
if cur is not None:
    if cur > 0: direction = "charging"
    elif cur < 0: direction = "discharging"
    else: direction = "idle"

print(f'[after] RSOC={rsoc}%  cur={cur}mA({direction})  vol={vol}mV')
print(f'[after] desired={des}mV  queued={que}mV')
print(f'[after] 0x07B9 low7={b9 & 0x7F if b9 else "?"}%')

if des == 16600 and que == 16600:
    print("[OK] desired/queued 已恢复 16600mV")
elif des is not None and des < 20000:
    print(f"[!] desired={des}mV 但不是 16600 (可能固件立即覆盖了), 建议查另一个并发进程")
else:
    print("[!!] 恢复异常, 建议再跑一次或查并发进程")

# 注意: 不 close, 让用户手动 kill 进程后重新跑

