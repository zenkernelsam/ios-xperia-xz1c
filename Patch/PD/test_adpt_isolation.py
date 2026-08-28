import sys, time, struct, ctypes
sys.path.insert(0, r'D:\Desktop\Patch\Patch\PD')
from charge_power_guard_win2 import I2EC

ec = I2EC()

def snap(label):
    rsoc = ec.read(0x04AB)
    cur = ec.read_word(0x0434)
    vol = ec.read_word(0x0438)
    adpt = ec.read(0x049F)
    des = ec.read_word(0x0522)
    que = ec.read_word(0x0836)
    alert = ec.read_reg(0x0494) if hasattr(ec, 'read_reg') else ec.read(0x0494)
    b0490 = ec.read(0x0490)

    dt = "?"
    if cur is not None:
        if cur > 0: dt = "charging"
        elif cur < 0: dt = "discharging"
        else: dt = "idle"

    charge_w = abs(cur) * vol / 1e6 if cur and cur > 0 and vol else 0.0
    adpt_val = (adpt >> 3) & 0xF if adpt is not None else '?'
    print(f"  [{label}] RSOC={rsoc}%  I={cur}mA({dt})  V={vol}mV  "
          f"充电功率={charge_w:.1f}W  ADPT={adpt_val}  ALERT={alert}  0x0490=0x{b0490:02X}")
    return dict(rsoc=rsoc, cur=cur, vol=vol, adpt=adpt, des=des, que=que, alert=alert, b0490=b0490)

print("=" * 60)
print("  B5 · ADPT(0x049F) 矛盾消解实验")
print("  断言A(HANDOVER): 改低 ADPT 会降低充电电流")
print("  断言B(TRAPS):    ADPT 只碰 CPU 预算, 不碰充电支路")
print("  方法: 记录充电电流基线 → 改 ADPT 从当前值降到更低 → 观察充电电流是否变化")
print("=" * 60)

# Phase 0: 基线
print("\n--- Phase 0 · 基线(5秒 × 3次采样) ---")
for i in range(3):
    snap(f"baseline[{i}]")
    time.sleep(2)

# Phase 1: 读当前 ADPT 值
adpt_raw = ec.read(0x049F)
adpt_current = (adpt_raw >> 3) & 0xF
print(f"\n--- Phase 1 · 当前 ADPT = {adpt_current} (raw=0x{adpt_raw:02X}) ---")

if adpt_current <= 1:
    print("  当前已是最低等级, 无法再降 → 实验改为'升高再降回'")
    target_adpt = 3
else:
    target_adpt = adpt_current - 1

# Phase 2: 修改 ADPT
print(f"\n--- Phase 2 · 修改 ADPT: {adpt_current} → {target_adpt} ---")
orig_byte = adpt_raw
new_byte = (orig_byte & 0x87) | (target_adpt << 3)   # 保留 bits0-2 和 bit7
ec.write(0x049F, new_byte)
time.sleep(0.5)

chk = ec.read(0x049F)
chk_val = (chk >> 3) & 0xF
print(f"  写入 0x{new_byte:02X} → 回读 ADPT={chk_val} ({'OK' if chk_val == target_adpt else 'FAIL — 被覆写'})")

if chk_val != target_adpt:
    print("  → ADPT 被固件立即覆写! 本身就说明 host 无法控制此字段")
else:
    # Phase 3: 观察 30 秒
    print(f"\n--- Phase 3 · ADPT={target_adpt} 状态下观察 30 秒 ---")
    for i in range(10):
        time.sleep(3)
        snap(f"ADPT={target_adpt} T+{(i+1)*3}s")

    # Phase 4: 还原
    print(f"\n--- Phase 4 · 还原 ADPT → {adpt_current} ---")
    ec.write(0x049F, orig_byte)
    time.sleep(0.5)
    snap("restored")

# Phase 5: 结论空间
print("\n--- 判读要点 ---")
print("  1. 如果 ADPT 可写 且 充电电流变化 → 断言A 正确(B5 可作为功率限制手段)")
print("  2. 如果 ADPT 可写 但 充电电流不变 → 断言B 正确(只碰CPU, 不碰充电)")
print("  3. 如果 ADPT 被覆写 → host 无法控制, 两种断言都不完整")

ec.close()
