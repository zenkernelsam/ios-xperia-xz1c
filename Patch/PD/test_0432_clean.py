import sys, time, struct, ctypes
sys.path.insert(0, r'D:\Desktop\Patch\Patch\PD')
from charge_power_guard_win2 import I2EC

ec = I2EC()

# ==== Phase 0: 确认无守护并发 ====
print("=== 0x0432 写入控制权测试 (干净变量版) ===")
print("[!] 前提: 已手动关闭守护进程, 否则结果无效\n")

# ==== Phase 1: 全量基线 ====
print("--- Phase 1 · 基线快照 ---")
rsoc = ec.read(0x04AB)
cur = ec.read_word(0x0434)
vol = ec.read_word(0x0438)
b0432 = ec.read(0x0432)
des = ec.read_word(0x0522)
que = ec.read_word(0x0836)
b9 = ec.read(0x07B9)
g = ec.read(0x0742)

print(f"  RSOC={rsoc}%  I={cur}mA  V={vol}mV")
print(f"  0x0432=0x{b0432:02X}  desired={des}mV  queued={que}mV")
print(f"  0x07B9={b9 & 0x7F if b9 is not None else '?'}%  gate={bool(g & 4) if g is not None else '?'}")

# ==== Phase 2: 取消 Native 0x087F (写 0 = 无限制) ====
print("\n--- Phase 2 · 取消 0x087F Native 限制 ---")
orig_87f_lo = ec.read(0x087F)
orig_87f_hi = ec.read(0x0880)
orig_87f = orig_87f_lo | (orig_87f_hi << 8)
print(f"  原 0x087F = {orig_87f & 0x7F}% (bit7={orig_87f >> 7})")
ec.write(0x087F, 0x00)
ec.write(0x0880, 0x00)
time.sleep(1.5)
chk = ec.read_word(0x087F)
print(f"  写入 0 → 回读 {(chk or 0) & 0x7F}% ({'保持 ✓' if (chk or 0) & 0x7F == 0 else '被改回 ✗'})")

# ==== Phase 3: 差异写入 0x0432 ====
orig_0432 = ec.read(0x0432)
target = 0x01 if orig_0432 == 0x02 else 0x02
print(f"\n--- Phase 3 · 写 0x0432: 0x{orig_0432:02X} → 0x{target:02X} (守护已关) ---")
ec.write(0x0432, target)

for i in range(10):
    time.sleep(3)
    v = ec.read(0x0432)
    c = ec.read_word(0x0434)
    cur_s = f"{c}mA" if c is not None else "?"
    held = (v == target)
    mark = "HELD ✓" if held else "REVERTED ✗"
    print(f"  [{(i+1)*3:2d}s] 0x0432=0x{v:02X} ({mark})  I={cur_s}")

print(f"\n--- Phase 3 结果: {held_count if 'held_count' in dir() else '?'} ---")

# ==== Phase 4: 还原所有值 ====
print("\n--- Phase 4 · 还原 ---")
ec.write(0x0432, orig_0432)
ec.write(0x087F, orig_87f_lo)
ec.write(0x087F + 1, orig_87f_hi)
time.sleep(1)

f0432 = ec.read(0x0432)
f87f = ec.read_word(0x087F)
f_rsoc = ec.read(0x04AB)
f_cur = ec.read_word(0x0434)
f_vol = ec.read_word(0x0438)
print(f"  0x0432 = 0x{f0432:02X} (原 0x{orig_0432:02X})")
print(f"  0x087F = {(f87f or 0) & 0x7F}% (原 {(orig_87f) & 0x7F}%)")
print(f"  RSOC={f_rsoc}%  I={f_cur}mA  V={f_vol}mV")
print("\n[done] 全部还原完毕")
ec.close()
