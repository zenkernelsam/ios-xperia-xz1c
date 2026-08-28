import ctypes, struct, time

k = ctypes.windll.kernel32
h = k.CreateFileW(r"\\.\ACPIDriver", 0xC0000000, 3, None, 3, 0, None)

def rd(a):
    ib = struct.pack("<II", a, 1)
    o = ctypes.c_int(0)
    r = ctypes.c_uint32()
    k.DeviceIoControl(h, 2621482120, ib, 8, ctypes.byref(o), 4, ctypes.byref(r), None)
    return o.value & 0xFF

def wr(a, v):
    ib = struct.pack("<II", a, v & 0xFF)
    o = ctypes.c_int(0)
    r = ctypes.c_uint32()
    k.DeviceIoControl(h, 2621482124, ib, 8, ctypes.byref(o), 4, ctypes.byref(r), None)

print("=== 强制启用充电上限 ===")

# Step1: 确保 ApExist
apf = rd(0x0741)
wr(0x0741, apf | 0x01)
print("[1] ApExist ON")

# Step2: 写充电上限 75 + stop_bit(因为当前RSOC=84% > 75%)
rsoc = rd(0x04AB)
if rsoc >= 75:
    val = 75 | 0x80  # 设置stop_bit=1
else:
    val = 75          # 未达上限，不设stop_bit
wr(0x07B9, val)
print(f"[2] 0x07B9 -> 0x{val:02X} (limit=75%, stop_bit={bool(val & 0x80)})")

# Step3: 触发 limit_enabled (0x07C3=0x04)
old_state = rd(0x07C3)
wr(0x07C3, 0x04)
print(f"[3] 0x07C3 -> 0x04 (触发limit_enabled)")
time.sleep(2)  # 等 EC store_limit()

# Step4: 恢复 0x07C3 到正常状态但保留门控效果
wr(0x07C3, old_state)
print(f"[4] 0x07C3 -> 0x{old_state:02X} (恢复)")

# Step5: 设置门控 bit2
gate = rd(0x0742)
wr(0x0742, gate | 0x04)
print(f"[5] 0x0742 -> {rd(0x0742):02X} (gate bit2 已置位)")

time.sleep(1)

# 验证
cur = rd(0x0434) | (rd(0x0435) << 8)
if cur > 32767: cur -= 65536
vol = rd(0x0438) | (rd(0x0439) << 8)
new_gate = rd(0x0742)
new_lim = rd(0x07B9)
rsoc_now = rd(0x04AB)
alert = rd(0x0494)

print(f"\n=== 验证 ===")
print(f"limit={new_lim & 0x7F}% stop_bit={bool(new_lim & 0x80)}")
print(f"gate=0x{new_gate:02X} bit2={'ON' if new_gate & 4 else 'OFF'}")
print(f"I={cur}mA V={vol}mV RSOC={rsoc_now}% alert={alert}")

if cur < 500:
    print("\n✓ 充电电流已下降到<500mA — 上限生效!")
elif cur == 0:
    print("\n✓ 充电已完全停止!")
else:
    print(f"\n⚠ 充电电流仍为{cur}mA, 可能需要等几个EC周期")
