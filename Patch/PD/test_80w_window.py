import sys, time, struct, ctypes
sys.stdout.reconfigure(encoding='utf-8', errors='replace')
sys.path.insert(0, r'D:\Desktop\Patch\Patch\PD')
from charge_power_guard_win2 import I2EC

ec = I2EC()

def full_snap(label):
    rsoc = ec.read(0x04AB)
    cur = ec.read_word(0x0434)
    vol = ec.read_word(0x0438)
    des = ec.read_word(0x0522)
    que = ec.read_word(0x0836)
    b9 = ec.read(0x07B9)
    g = ec.read(0x0742)
    adpt_raw = ec.read(0x049F)
    adpt = (adpt_raw >> 3) & 0xF
    alert = ec.read(0x0494)

    charge_w = abs(cur) * vol / 1e6 if cur and cur > 0 and vol else 0.0
    # 系统功耗估算: 守护模型 idle=20 + scale=25*CPU%，这里用固定近似
    # 充电头总输出 ≈ 充电功率 / 充电效率(0.9) + 系统功耗
    est_total = charge_w / 0.9 + 22  # 22W idle estimate

    dt = "?"
    if cur is not None:
        if cur > 0: dt = "charging"
        elif cur < 0: dt = "discharging"
        else: dt = "idle"

    over45 = "[!>45W!]" if est_total > 45 else "[OK<=45W]"
    print(f"  [{label}] RSOC={rsoc}%  I={cur}mA({dt})  V={vol}mV  "
          f"充电W={charge_w:.1f}  est总={est_total:.1f}W {over45}  "
          f"ADPT={adpt}  0x07B9={b9 & 0x7F if b9 is not None else '?'}%  gate={'ON' if g and g & 4 else 'off'}")
    return dict(rsoc=rsoc, cur=cur, vol=vol, charge_w=charge_w,
                est_total=est_total, adpt=adpt, b9=b9, adpt_raw=adpt_raw)

# ==== Phase 1: 基线（当前75%停充状态）====
print("=== Phase 1 · 当前状态(75%停充中) ===")
s0 = full_snap("before")

# ==== Phase 2: 提升上限到 80% ====
print("\n=== Phase 2 · 提升 0x07B9 到 80% (允许 75→80 充电) ===")
ec.write(0x07B9, 80)
time.sleep(2)
s1 = full_snap("after 0x07B9→80")

if s1['cur'] is not None and s1['cur'] > 0:
    print("  ✓ 充电已恢复! (电流>0)")
else:
    print("  ⚠ 电流仍为0, 等5秒再查...")
    time.sleep(5)
    s1 = full_snap("retry")

# ==== Phase 3: 观察充电功率 (75→80 期间, 每5秒 × 12次 = 60秒) ====
print("\n=== Phase 3 · 充电功率观察 (75→80%区间) ===")
print("  监控: 充电功率 + 估算总输出是否超45W")
max_est = 0.0
for i in range(12):
    time.sleep(5)
    s = full_snap(f"T+{(i+1)*5}s")
    if s['est_total'] and s['est_total'] > max_est:
        max_est = s['est_total']

print(f"\n  ★ 观察期间最高估算总输出 = {max_est:.1f}W "
      f"({'超了45W!' if max_est > 45 else '≤45W 守护有效'})")

# ==== Phase 4: E1 ADPT 测试 (在充电中!) ====
print(f"\n=== Phase 4 · E1: ADPT 矛盾消解 (充电中 I>0) ===")
adpt_raw = s1['adpt_raw']
adpt_cur = (adpt_raw >> 3) & 0xF
print(f"  当前 ADPT = {adpt_cur}")

# 基线电流
base_cur = ec.read_word(0x0434)
print(f"  基线电流 = {base_cur} mA")

# 改 ADPT
target_adpt = max(1, adpt_cur - 1)
new_raw = (adpt_raw & 0x87) | (target_adpt << 3)
ec.write(0x049F, new_raw)
time.sleep(0.5)
chk = ec.read(0x049F)
chk_adpt = (chk >> 3) & 0xF
print(f"  改 ADPT: {adpt_cur} → {target_adpt} (回读={chk_adpt})")

# 观察充电电流变化
print(f"\n  ADPT={target_adpt} 下观察 15 秒:")
for i in range(5):
    time.sleep(3)
    c = ec.read_word(0x0434)
    print(f"    [{(i+1)*3}s] I={c}mA")

after_cur = ec.read_word(0x0434)
print(f"\n  判读: 基线I={base_cur}mA → ADPT={target_adpt}后 I={after_cur}mA")
if after_cur is not None and base_cur is not None:
    delta = abs(after_cur - base_cur)
    if delta > 200:
        print(f"  → 电流变化 {delta}mA → ADPT 确实影响充电! 断言A正确")
    else:
        print(f"  → 电流变化 {delta}mA → 不显著, 断言B正确(只碰CPU)")
    # 还原 ADPT
    ec.write(0x049F, adpt_raw)
    print(f"  → ADPT 已还原为 {adpt_cur}")

# ==== Phase 5: 恢复上限到 75% ====
print(f"\n=== Phase 5 · 恢复 0x07B9 = 75% ===")
ec.write(0x07B9, 75)
time.sleep(2)
final = full_snap("final (75% restored)")
print("\n[done] 实验完成, 0x07B9 已恢复 75%")
