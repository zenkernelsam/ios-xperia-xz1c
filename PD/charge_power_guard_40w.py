import sys, time, struct, ctypes
sys.path.insert(0, r'D:\Desktop\Patch\PD')
from charge_power_guard_win2 import I2EC

ec = I2EC()

# ================= 40W 总输入功率守护 =================
# 原理: 估算总功率(系统+充电) > 40W → 压电压停充; 系统功耗 < 20W 时才恢复充电
# 与 45W 版(charge_power_guard_win2.py)相同逻辑, 仅阈值不同:
#   上限 40W, 恢复线 20W(保守, 避免 STOP/RESUME 高频振荡)
# 已知历史 bug(v3.1): STOPPED 态必须无条件维持停充电压, 否则固件 ~1s 覆盖后充电 IC 恢复
LIMIT = 40.0
HYSTERESIS = 2.0
INTERVAL = 0.25
STOP_MARGIN = 1000
RESUME_SYSTEM_MAX = 20.0  # 保守恢复线: 系统功耗低于此值才有足够余量充电(避免振荡)

def force_voltage(target_mv):
    ec.write_word(0x0522, target_mv)
    ec.write_word(0x0836, target_mv)
    pend = ec.read(0x0832)
    ec.write(0x0832, (pend or 0) | 0x02)

def get_cpu_util():
    class FT(ctypes.Structure):
        _fields_ = [("lo", ctypes.c_uint32), ("hi", ctypes.c_uint32)]
    idle = FT(); kern = FT(); user = FT()
    ctypes.windll.kernel32.GetSystemTimes(
        ctypes.byref(idle), ctypes.byref(kern), ctypes.byref(user))
    total = user.lo + user.hi * 2**32 + kern.lo + kern.hi * 2**32
    idl = idle.lo + idle.hi * 2**32
    return total, idl

print(f"[40W guard] 上限={LIMIT:.0f}W 滞回={HYSTERESIS:.0f}W 间隔={INTERVAL}s")
print("按 Ctrl+C 退出(自动恢复电压)")

normal_mv = ec.read_word(0x0522)
if normal_mv is None or normal_mv < 16000:
    normal_mv = 16600
print(f"[40W guard] 正常电压={normal_mv}mV")

state = "CHARGING"
prev_total = prev_idle = None
next_status = 0.0

try:
    while True:
        now = time.time()
        total_t, idle_t = get_cpu_util()
        if prev_total is None:
            prev_total, prev_idle = total_t, idle_t
            time.sleep(INTERVAL)
            continue
        d_total = total_t - prev_total
        d_idle = idle_t - prev_idle
        cpu_util = max(0.0, min(1.0, 1.0 - d_idle / d_total)) if d_total > 0 else 0
        prev_total, prev_idle = total_t, idle_t

        cur = ec.read_word(0x0434)
        if cur > 32767:
            cur -= 65536
        vol = ec.read_word(0x0438)
        charge_w = abs(cur) * vol / 1e6 if cur and cur > 0 and vol else 0.0
        system_w = 20.0 + 25.0 * cpu_util   # idle=20W + 25W*CPU%
        total_w = system_w + charge_w
        rsoc = ec.read(0x04AB)

        ts = time.strftime("%H:%M:%S")

        if state == "CHARGING":
            if total_w > LIMIT:
                state = "STOPPED"
                force_voltage((vol or 0) - STOP_MARGIN)
                print(f"{ts} STOP 总={total_w:.1f}W (sys={system_w:.1f} 充电={charge_w:.1f})")
        else:
            # STOPPED: 无条件维持停充电压
            dv = ec.read_word(0x0522)
            qv = ec.read_word(0x0836)
            target = (vol or 0) - STOP_MARGIN
            if dv != target or qv != target:
                force_voltage(target)
            # 保守恢复: 系统功耗必须低于 20W(留出 ~20W 充电余量), 避免 250ms 级振荡
            if system_w < RESUME_SYSTEM_MAX:
                state = "CHARGING"
                force_voltage(normal_mv)
                print(f"{ts} RESUME sys={system_w:.1f}W < {RESUME_SYSTEM_MAX:.0f}W (余量充足)")

        if now >= next_status:
            tag = "充" if state == "CHARGING" else "停"
            print(f"{ts} [{tag}] 总={total_w:.1f}W sys={system_w:.1f} "
                  f"CPU={cpu_util*100:.0f}% 充电={charge_w:.1f}W "
                  f"I={cur}mA V={vol}mV RSOC={rsoc}%", flush=True)
            next_status = now + 5.0
        time.sleep(INTERVAL)
except KeyboardInterrupt:
    pass
finally:
    force_voltage(normal_mv)
    print("[40W guard] 已恢复正常充电电压")
    ec.close()
