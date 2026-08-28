import sys, os, struct, ctypes, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
kernel32 = ctypes.windll.kernel32
DEV = r"\\.\ACPIDriver"
IOCTL_R = 2621482120
IOCTL_W = 2621482124

h = kernel32.CreateFileW(DEV, 0xC0000000, 3, None, 3, 0, None)
def rd(a):
    ib = struct.pack("<II", a, 1)
    o = ctypes.c_int(0)
    r = ctypes.c_uint32()
    kernel32.DeviceIoControl(h, IOCTL_R, ib, 8, ctypes.byref(o), 4, ctypes.byref(r), None)
    return o.value & 0xFF

def wr(a, v):
    ib = struct.pack("<II", a, v & 0xFF)
    o = ctypes.c_int(0)
    r = ctypes.c_uint32()
    kernel32.DeviceIoControl(h, IOCTL_W, ib, 8, ctypes.byref(o), 4, ctypes.byref(r), None)

def rdw(a):
    return rd(a) | (rd(a+1) << 8)

def wrw(a, v):
    wr(a, v & 0xFF)
    wr(a+1, (v >> 8) & 0xFF)

def status(tag):
    cur = rdw(0x0434)
    if cur > 32767: cur -= 65536
    vol = rdw(0x0438)
    print(f"{tag} I={cur:+d}mA V={vol}mV")

print("=== EC 充电IC通信重置序列 ===")
status("BEFORE")

# 步骤1: 清除所有 SMBus 队列/工作/重试标志
wr(0x0832, 0x00)   # retry flags 清零
wr(0x0833, 0x00)   # active flags 清零
time.sleep(0.5)
print("[1] SMBus 队列标志已清零")

# 步骤2: 写入正确的目标值到 desired (触发EC内部重算)
wrw(0x0522, 17000)   # 恢复 base charging voltage (Normal模式无降额)
time.sleep(0.5)
print("[2] desired voltage -> 17000mV")

# 步骤3: 重新填入 queued 值（替换掉 0xFFFF 幽灵值）
wrw(0x0834, 2048)    # charge current 2048mA (EC 默认值)
wrw(0x0836, 17000)   # charge voltage 17000mV
time.sleep(0.5)
print("[3] queued current/voltage 已重写为默认值")

# 步骤4: 触发 SMBus 重发（同时发 Current + Voltage）
wr(0x0832, 0x03)
time.sleep(1.0)

# 步骤5: 确保 ApExistFlag 和模式
wr(0x0741, rd(0x0741) | 0x01)
print("[5] ApExistFlag 已确保 ON")

# 步骤6: 验证
for i in range(8):
    time.sleep(1)
    cur = rdw(0x0434)
    if cur > 32767: cur -= 65536
    vol = rdw(0x0438)
    dv = rdw(0x0522)
    qv = rdw(0x0836)
    pend = rd(0x0832)
    ts = time.strftime('%H:%M:%S')
    state = "CHARGING" if cur > 100 else ("trickle" if cur > 50 else "idle")
    print(f"{ts} [{state}] I={cur:+d}mA V={vol}mV desired={dv} queued={qv} pend=0x{pend:02X}")

kernel32.CloseHandle(h)
