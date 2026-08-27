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

    def write_word(self, addr, val):
        self.write_reg(addr, val & 0xFF)
        self.write_reg(addr + 1, (val >> 8) & 0xFF)

    def snapshot(self, label):
        rsoc = self.read_reg(0x04AB)
        cur = self.read_word(0x0434)
        vol = self.read_word(0x0438)
        b0432 = self.read_reg(0x0432)
        des = self.read_word(0x0522)
        que = self.read_word(0x0836)
        b9 = self.read_reg(0x07B9)
        st87f = self.read_word(0x087F)
        g = self.read_reg(0x0742)
        p0490 = self.read_reg(0x0490)
        alert = self.read_reg(0x0494)

        dt = "?"
        if cur is not None:
            if cur > 0: dt = "charging"
            elif cur < 0: dt = "discharging"
            else: dt = "idle"

        print(f"  [{label}]")
        print(f"    RSOC={rsoc}%  I={cur}mA({dt})  V={vol}mV  ALERT={alert}")
        print(f"    0x0432=0x{b0432:02X}  0x07B9={b9 & 0x7F if b9 is not None else '?'}%")
        print(f"    desired={des}mV  queued={que}mV")
        print(f"    0x087F={st87f & 0x7F if st87f is not None else '?'}%  gate={bool(g & 4) if g is not None else '?'}  0x0490=0x{p0490:02X}")
        return dict(rsoc=rsoc, cur=cur, vol=vol, des=des, que=que, b0432=b0432, b9=b9, st87f=st87f)

ec = I2EC()

print("=" * 60)
print("  插拔全周期观测: 记录充电器断开→重连的每个状态变化")
print("  目的: 看插拔后 EC 状态位/充电电压/0x087F 有什么自动重置")
print("=" * 60)

print("\n--- Phase 0 · 当前基线(插电中) ---")
s0 = ec.snapshot("T=0 插电基线")

# 写入目标上限，让后续观察有"被保持/被重置"的分辨点
print(f"\n[*] 写入 0x087F=75, 0x07B9=75 (建立分辨标记)")
ec.write_word(0x087F, 75)
b9_cur = ec.read_reg(0x07B9)
ec.write_reg(0x07B9, (b9_cur & 0x80) | 75)
time.sleep(1)
s1 = ec.snapshot("T+1s 写入后")

print("\n" + "=" * 60)
input("\n>>> 现在请拔掉充电器, 然后按 Enter <<<")
print("[*] 已拔, 开始连续监测 30 秒...")

for i in range(6):
    time.sleep(5)
    ec.snapshot(f"拔出后 T+{(i+1)*5}s")

input("\n>>> 现在请插回充电器, 然后按 Enter <<<")
print("[*] 已插回, 连续监测 60 秒 (每5秒一次)...")

for i in range(12):
    time.sleep(5)
    ec.snapshot(f"插回后 T+{(i+1)*5}s")

print("\n" + "=" * 60)
print("  完整观测结束, 请把上面全部输出复制回给 AI 分析")
print("=" * 60)
ec.close()
