import sys, time, struct, ctypes
sys.path.insert(0, r'D:\Desktop\Patch\Patch\PD')
from charge_power_guard_win2 import I2EC

ec = I2EC()

print("=== 密集监控: RSOC 接近75%时的停充判定 ===")
print(f"{'时间':>8s} | {'RSOC':>4s} | {'电流mA':>8s} | {'gate':>5s} | 事件")
print("-" * 55)

for i in range(60):  # 最多5分钟(5s x 60)
    rsoc = ec.read(0x04AB)
    cur = ec.read_word(0x0434)
    g = ec.read(0x0742)
    gate = bool(g & 4) if g is not None else False
    ts = time.strftime("%H:%M:%S")

    event = ""
    if rsoc is not None and cur is not None:
        if rsoc >= 75 and cur > 100:
            event = "!!! RSOC>=75 BUT STILL CHARGING - E2 FAIL !!!"
            print(f"  {ts} | {rsoc:3d}% | {cur:>8} | {'ON' if gate else 'off':>5s} | {event}")
            print("\n=== E2 判决: 失败 - RSOC突破75%仍在充 ===")
            ec.close()
            sys.exit(1)
        elif rsoc >= 74 and cur <= 50:
            event = "*** STOP DETECTED! ***"
            print(f"  {ts} | {rsoc:3d}% | {cur:>8} | {'ON' if gate else 'off':>5s} | {event}")
            # 确认3次
            confirm = 0
            for j in range(3):
                time.sleep(5)
                c2 = ec.read_word(0x0434)
                r2 = ec.read(0x04AB)
                g2 = ec.read(0x0742)
                if c2 is not None and c2 <= 50:
                    confirm += 1
                print(f"  [confirm {j+1}/3] RSOC={r2}%  I={c2}mA  gate={bool(g2 & 4) if g2 else '?'}")
            if confirm >= 2:
                print(f"\n{'='*55}")
                print(f"  E2 RESULT: SUCCESS - two-step trigger works!")
                print(f"  0x07B9=75 + 0x07C3=0x04 -> native threshold active!")
                print(f"{'='*55}")
            else:
                print(f"\n  UNSTABLE stop - needs longer observation")
            break
        elif rsoc == 74:
            event = "approaching target..."
        elif rsoc == 73:
            event = "close..."

    gate_s = "ON" if gate else "off"
    cur_s = str(cur) if cur is not None else "?"
    print(f"  {ts} | {rsoc:3d}% | {cur_s:>8s} | {gate_s:>5s} | {event}")
    time.sleep(5)

ec.close()
print("\nmonitoring complete")
