import sys, time, struct, ctypes
sys.path.insert(0, r'D:\Desktop\Patch\Patch\PD')
from charge_power_guard_win2 import I2EC

ec = I2EC()

print("=== 0x0432 差异值写入测试: 0x02 → 0x01 → 观察 ===")
# 基线
orig = ec.read(0x0432)
rsoc = ec.read(0x04AB)
cur = ec.read_word(0x0434)
vol = ec.read_word(0x0438)
print(f"  原值: 0x{orig:02X} | RSOC={rsoc}% | I={cur}mA | V={vol}mV")

if orig == 0x02:
    target = 0x01   # 0x01 = 非停充状态(可能被解读为"允许充电")
    label = "0x01 (非停充)"
else:
    target = 0x02
    label = "0x02 (停充)"

print(f"  写入 {label} → 观察30s是否被固件改回")

ec.write(0x0432, target)
held = 0
for i in range(10):
    time.sleep(3)
    v = ec.read(0x0432)
    c = ec.read_word(0x0434)
    ok = (v == target)
    if ok: held += 1
    cur_s = f"{c}mA" if c is not None else "?"
    print(f"  [{(i+1)*3:2d}s] 0x0432=0x{v:02X} ({'HELD' if ok else 'CHANGED'})  I={cur_s}")

print(f"\n=== RESULT: {held}/10 保持 ===")
if held == 10:
    print("  → host 完全控制此位, 固件不会主动覆写")
    print("  → 含义: 如果原值是 0x02(停充), 写 0x01 可能会让固件认为'在充电' → 触发重启充电!")
elif held == 0:
    print("  → 固件立即夺回, host 写入无效")
else:
    print(f"  → 部分保持({held}/10), 固件间歇性覆写")

# 还原
print(f"\n[*] 还原为 0x{orig:02X}...")
ec.write(0x0432, orig)
time.sleep(1)
final = ec.read(0x0432)
print(f"  最终: 0x{final:02X} ({'✓ 与原值一致' if final == orig else '✗ 不一致!'})")

# 最终状态
rsoc_f = ec.read(0x04AB)
cur_f = ec.read_word(0x0434)
vol_f = ec.read_word(0x0438)
print(f"\n最终状态: RSOC={rsoc_f}%  I={cur_f}mA  V={vol_f}mV")
