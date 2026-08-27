import sys, time, struct, ctypes
sys.path.insert(0, r'D:\Desktop\Patch\Patch\PD')
from charge_power_guard_win2 import I2EC

ec = I2EC()

# ==== 稳定基线（原版可信类）====
print("=== 稳定基线 ===")
rsoc = ec.read(0x04AB)
cur = ec.read_word(0x0434)
vol = ec.read_word(0x0438)
b0432 = ec.read(0x0432)
alert = ec.read(0x0494)
des = ec.read_word(0x0522)
que = ec.read_word(0x0836)
b9 = ec.read(0x07B9)

dir_txt = "?"
if cur is not None:
    if cur > 0: dir_txt = "charging"
    elif cur < 0: dir_txt = "discharging"
    else: dir_txt = "idle"

print(f"  RSOC = {rsoc}%")
print(f"  Current = {cur} mA ({dir_txt})")
print(f"  Voltage = {vol} mV")
print(f"  0x0432 = 0x{b0432:02X}")
print(f"  desired = {des} mV")
print(f"  queued = {que} mV")
print(f"  BAT_ALERT = {alert}")
print(f"  0x07B9 = {b9 & 0x7F if b9 is not None else '?'}%")

# ==== 0x0432 刷新测试 ====
orig = b0432
print(f"\n=== TEST: write 0x0432=0x02 (原值=0x{orig:02X}) → 观察30s ===")
ec.write(0x0432, 0x02)

held_count = 0
total = 10
for i in range(total):
    time.sleep(3)
    v = ec.read(0x0432)
    c = ec.read_word(0x0434)
    held = (v == 0x02)
    if held: held_count += 1
    mark = "HELD" if held else "overwritten"
    cur_s = f"{c}mA" if c is not None else "?"
    print(f"  [{(i+1)*3:2d}s] 0x0432=0x{v:02X} ({mark})  I={cur_s}")

print(f"\n=== RESULT ===")
print(f"  Held {held_count}/{total} samples")
if held_count == total:
    print("  → 0x0432=0x02 完全保持, host 可写此状态位")
    print("  → 检查 Windows 电池图标是否变为'已接通电源'")
elif held_count > 0:
    print("  → 部分保持, 固件有周期性干预, 需要更长观察")
else:
    print("  → 立即被覆写, 0x0432 是 EC 自有状态, host 写入无效")
    print("  → 恢复原值...")
    ec.write(0x0432, orig)
    print(f"  → 已还原为 0x{orig:02X}")

print(f"\n=== 恢复后基线 ===")
rsoc2 = ec.read(0x04AB)
cur2 = ec.read_word(0x0434)
vol2 = ec.read_word(0x0438)
b2 = ec.read(0x0432)
print(f"  RSOC={rsoc2}%  I={cur2}mA  V={vol2}mV  0x0432=0x{b2:02X}")

ec.close()
