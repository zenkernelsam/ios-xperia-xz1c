import sys, time, struct, ctypes
sys.path.insert(0, r'D:\Desktop\Patch\Patch\PD')
from charge_power_guard_win2 import I2EC

ec = I2EC()

print("=" * 60)
print("  E2 停充观察: RSOC 接近 75% 时 EC 是否自动停充")
print("  (0x07C3=0x04 已写入, gate=True)")
print("=" * 60)
print(f"  {'时间':>8s} | {'RSOC':>4s} | {'电流':>8s} | {'电压':>8s} | {'gate':>5s} | 事件")
print("  " + "-" * 60)

event_happened = False
for i in range(120):  # 最多监控 60 分钟(30s × 120)
    rsoc = ec.read(0x04AB)
    cur = ec.read_word(0x0434)
    vol = ec.read_word(0x0438)
    g = ec.read(0x0742)
    gate_on = bool(g & 4) if g is not None else False
    ts = time.strftime("%H:%M:%S")

    event = ""
    if rsoc is not None and rsoc >= 74 and cur is not None:
        if cur == 0 and not event_happened:
            event = "★★★ RSOC≥74 且 I=0 → 停充触发! ★★★"
            event_happened = True
        elif cur > 0 and rsoc >= 75:
            event = "⚠ RSOC≥75 但仍在充!"
        elif cur > 0 and rsoc == 74:
            event = "接近目标..."

    gate_s = "ON" if gate_on else "off"
    cur_s = f"{cur}mA" if cur is not None else "?"
    print(f"  {ts} | {rsoc:3d}% | {cur_s:>8s} | {vol}mV | {gate_s:>5s} | {event}")

    if event_happened:
        # 连续确认 5 次(2.5分钟)
        confirm = 0
        for j in range(5):
            time.sleep(30)
            c2 = ec.read_word(0x0434)
            r2 = ec.read(0x04AB)
            g2 = ec.read(0x0742)
            if c2 == 0:
                confirm += 1
            print(f"  [确认{j+1}/5] RSOC={r2}%  I={c2}mA  gate={bool(g2 & 4) if g2 else '?'}")

        if confirm >= 3:
            print("\n" + "=" * 60)
            print("  ✅ E2 判决: 两步触发有效!")
            print("  → 0x07C3=0x04 + 0x07B9=75 确实激活了原生阈值停充")
            print("  → Windows 应显示'已接通电源'")
            print("  → 路线A正式可行!")
        else:
            print("\n  ⚠ 停充不稳定, 可能是暂时现象, 需要更长观察")
        break

    time.sleep(30)

if not event_happened:
    print("\n⌛ 监控结束(60分钟), RSOC 未达 74% 或未观察到停充")
    print("  → 可能充电太慢, 或者触发无效")

ec.close()
