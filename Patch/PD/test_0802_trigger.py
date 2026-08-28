import sys, time, struct, ctypes
sys.path.insert(0, r'D:\Desktop\Patch\Patch\PD')
from charge_power_guard_win2 import I2EC

ec = I2EC()

def snap(label):
    r = {}
    r['rsoc'] = ec.read(0x04AB)
    r['cur'] = ec.read_word(0x0434)
    r['vol'] = ec.read_word(0x0438)
    r['b9'] = ec.read(0x07B9)
    r['st87f'] = ec.read_word(0x087F)
    r['d802'] = ec.read_word(0x0802)
    r['a47'] = ec.read(0x0A47)
    r['a48'] = ec.read(0x0A48)
    r['g'] = ec.read(0x0742)
    r['b0432'] = ec.read(0x0432)
    r['des'] = ec.read_word(0x0522)

    dt = "?"
    if r['cur'] is not None:
        if r['cur'] > 0: dt = "charging"
        elif r['cur'] < 0: dt = "discharging"
        else: dt = "idle"

    st87f_s = f"{r['st87f'] & 0x7F}%" if r['st87f'] is not None else "?"
    d802_s = f"0x{r['d802']:04X}" if r['d802'] is not None else "?"
    a47_s = f"0x{r['a47']:02X}" if r['a47'] is not None else "?"
    a48_s = f"0x{r['a48']:02X}" if r['a48'] is not None else "?"
    b9_s = f"{r['b9'] & 0x7F}%" if r['b9'] is not None else "?"

    print(f"  [{label}]")
    print(f"    RSOC={r['rsoc']}%  I={r['cur']}mA({dt})  V={r['vol']}mV")
    print(f"    0x07B9={b9_s}  0x087F={st87f_s}  gate={bool(r['g'] & 4) if r['g'] else '?'}")
    print(f"    0x0802={d802_s}  0x0A47={a47_s}  0x0A48={a48_s}")
    print(f"    desired={r['des']}mV  0x0432=0x{r['b0432']:02X}" if r['des'] is not None else "")
    return r

print("=" * 60)
print("  0x0802 倒计时触发实验: 强制走官方 NVRAM 提交链")
print("  断言: 写 0x0802=6 → 倒计时 → LCALL 0x1B88 → bank0:DB98 合并 0x087F→0x07B9")
print("=" * 60)

# ---- Phase 0: 基线 ----
print("\n--- Phase 0 · 基线快照 ---")
s0 = snap("baseline")

# 读取整条链上的所有寄存器原始值
print(f"\n  链路寄存器详读:")
for addr, name in [(0x087F, "StoredLimit"), (0x0802, "DelayCountdown"),
                   (0x0A47, "OEM47_shadow"), (0x0A48, "OEM48_shadow"),
                   (0x0770, "StatusReg2"), (0x0773, "FlexiSlot")]:
    v = ec.read(addr)
    print(f"    0x{addr:04X} ({name}) = 0x{v:02X}" if v is not None else f"    0x{addr:04X} ({name}) = read fail")

# ---- Phase 1: 确保 0x087F = 目标值(与 0x07B9 有差异才有效果) ----
print("\n--- Phase 1 · 确保 0x087F ≠ 0x07B9 (制造 D741 触发条件) ---")
b9 = ec.read(0x07B9)
cur_high = b9 & 0x7F if b9 is not None else 0
target = 85 if cur_high == 75 else 75
ec.write(0x087F, target)
ec.write(0x0880, 0x00)
time.sleep(0.5)
chk = ec.read_word(0x087F)
print(f"  写 0x087F={target}% → 回读 {(chk or 0) & 0x7F}% ({'OK' if (chk or 0) & 0x7F == target else 'FAIL'})")
print(f"  此时 0x07B9={cur_high}%, 0x087F={target}% → 差异={abs(target-cur_high)}%")

# ---- Phase 2: 关键实验! 手动写 0x0802=6 (触发延迟提交) ----
print("\n--- Phase 2 · 手动写 0x0802=6 (触发官方 NVRAM 提交链) ---")
orig_d802 = ec.read_word(0x0802)
print(f"  写前 0x0802 = {'0x%04X' % orig_d802 if orig_d802 is not None else '?'}")
ec.write(0x0802, 0x0006)
print(f"  写入 0x0802 = 0x0006")

# 立即密集观察 (倒计时可能很快走完)
print("\n  密集监测前 10 秒 (每0.5秒):")
for i in range(20):
    time.sleep(0.5)
    d802 = ec.read_word(0x0802)
    b9_now = ec.read(0x07B9)
    st87f_now = ec.read_word(0x087F)
    cur_now = ec.read_word(0x0434)
    d802_s = f"{d802}" if d802 is not None else "?"
    b9_s = f"{b9_now & 0x7F}" if b9_now is not None else "?"
    f87f_s = f"{(st87f_now or 0) & 0x7F}" if st87f_now is not None else "?"
    cur_s = f"{cur_now}" if cur_now is not None else "?"
    changed = " ←B9变了!" if b9_now is not None and (b9_now & 0x7F) != cur_high else ""
    print(f"    [{(i+1)*0.5:.1f}s] 0x0802={d802_s}  0x07B9={b9_s}%{changed}  0x087F={f87f_s}%  I={cur_s}mA")

# 慢速观察 20 秒
print("\n  慢速监测 20 秒 (每2秒):")
for i in range(10):
    time.sleep(2)
    b9_now = ec.read(0x07B9)
    st87f_now = ec.read_word(0x087F)
    b9_s = f"{b9_now & 0x7F}" if b9_now is not None else "?"
    f87f_s = f"{(st87f_now or 0) & 0x7F}" if st87f_now is not None else "?"
    changed = " ←B9变了!" if b9_now is not None and (b9_now & 0x7F) != cur_high else ""
    print(f"    [{10+(i+1)*2:.0f}s] 0x07B9={b9_s}%{changed}  0x087F={f87f_s}%")

# ---- Phase 3: 结果分析 ----
print("\n--- Phase 3 · 最终状态 ---")
s3 = snap("final")
b9_final = s3['b9'] & 0x7F if s3['b9'] is not None else 0

print(f"\n  判读:")
if b9_final == target:
    print(f"  ✅ 0x07B9 从 {cur_high} 变为 {target} → 0x0802=6 触发了合并!")
    print(f"     → 断言②的部分路径是真实存在的, 写 0x0802 是缺失的触发条件!")
elif b9_final == cur_high:
    print(f"  ⬜ 0x07B9 保持 {cur_high} 不变 → 0x0802=6 没有触发合并")
    print(f"     可能原因: a) 0x0802 需要配合其他条件 b) 断言①的路径解读有误 c) 单位/地址偏移")
    # 检查 0x087F 是否被覆盖回去了
    final_87f = ec.read_word(0x087F)
    if final_87f is not None and (final_87f & 0x7F) == cur_high:
        print(f"     → 且 0x087F 也被覆盖回 {cur_high}% → 断言②正确(固件同步0x087F←0x07B9), 只是需要充电中才走D741")
    elif final_87f is not None and (final_87f & 0x7F) == target:
        print(f"     → 但 0x087F 仍保持 {target}% → 0x087F 是独立的, 固件不覆盖也不合并")
else:
    print(f"  ? 0x07B9 = {b9_final} (既不是 {cur_high} 也不是 {target}), 异常")

print(f"\n--- Phase 4 · 还原 0x087F ---")
ec.write(0x087F, cur_high)
ec.write(0x0880, 0x00)
time.sleep(1)
final = ec.read_word(0x087F)
print(f"  还原 0x087F={cur_high}% → 回读 {(final or 0) & 0x7F}%")

ec.close()
