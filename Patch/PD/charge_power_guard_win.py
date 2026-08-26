#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
charge_power_guard_win.py - Windows版总功率估算充电守护
=======================================================
基于 Linux charge_power_guard.py 的 Windows 移植。
后端: \\.\ACPIDriver (INOU0000) — 需管理员权限

原理:
  充电头输出 = 系统功耗 + 电池充电功率
  总功率 > 上限 → 把充电电压(0x0522+0x0836)压到包电压以下 → 停充
  总功率 < 上限-滞回 → 恢复正常电压 → 充电恢复

⚠️ 前提: ACPIDriver 必须支持读写 >0x7FF 的 EC 地址
   (先用 --probe 验证)

用法:
    python charge_power_guard_win.py --probe          # 测试0x0522是否可访问
    python charge_power_guard_win.py --dry-run        # 只监控不写EC
    python charge_power_guard_win.py                  # 实际守护 (默认45W)
    python charge_power_guard_win.py --limit-watts 40 # 自定义上限
"""
import argparse
import ctypes
import ctypes.wintypes as wt
import os
import struct
import sys
import time

kernel32 = ctypes.windll.kernel32
DEV = r"\\.\ACPIDriver"
IOCTL_EC_READ = 2621482120
IOCTL_EC_WRITE = 2621482124


class ECIo:
    def __init__(self):
        self.h = kernel32.CreateFileW(
            DEV, 0xC0000000, 3, None, 3, 0, None)
        if self.h == -1 or self.h == 0xFFFFFFFFFFFFFFFF:
            raise OSError(f"打不开 {DEV}: {ctypes.get_last_error()}")
        print(f"[EC] ACPIDriver 打开成功")

    def read(self, addr):
        inbuf = struct.pack("<II", addr, 1)
        out = ctypes.c_int(0)
        ret = ctypes.c_uint32()
        ok = kernel32.DeviceIoControl(
            self.h, IOCTL_EC_READ, inbuf, len(inbuf),
            ctypes.byref(out), 4, ctypes.byref(ret), None)
        if not ok:
            raise OSError(f"EC read 0x{addr:04X} failed: {ctypes.get_last_error()}")
        return out.value & 0xFF

    def write(self, addr, val):
        inbuf = struct.pack("<II", addr, val & 0xFF)
        out = ctypes.c_int(0)
        ret = ctypes.c_uint32()
        ok = kernel32.DeviceIoControl(
            self.h, IOCTL_EC_WRITE, inbuf, len(inbuf),
            ctypes.byref(out), 4, ctypes.byref(ret), None)
        if not ok:
            raise OSError(f"EC write 0x{addr:04X} failed: {ctypes.get_last_error()}")

    def close(self):
        if self.h:
            kernel32.CloseHandle(self.h)


def read_word(ec, lo):
    return ec.read(lo) | (ec.read(lo + 1) << 8)


def write_word(ec, lo, val):
    ec.write(lo, val & 0xFF)
    ec.write(lo + 1, (val >> 8) & 0xFF)


# ===== 寄存器 =====
R_DESIRED_LO = 0x0522   # 充电电压 desired (LE word, mV)
R_DESIRED_HI = 0x0523
R_QUEUED_LO  = 0x0836   # 充电电压 queued (LE word, mV)
R_QUEUED_HI  = 0x0837
R_PENDING    = 0x0832   # bit1=1 触发重发 ChargingVoltage
R_BAT_CUR_LO = 0x0434
R_BAT_CUR_HI = 0x0435
R_BAT_VOL_LO = 0x0438
R_BAT_VOL_HI = 0x0439
STOP_MARGIN_MV = 1000


def probe(ec):
    """测试 0x0522 和 0x0836 是否可通过 ACPIDriver 访问。"""
    print("=== 探测: ACPIDriver 能否访问 >0x7FF 的寄存器 ===")
    tests = [
        ("0x0522 DESIRED_LO", R_DESIRED_LO),
        ("0x0523 DESIRED_HI", R_DESIRED_HI),
        ("0x0836 QUEUED_LO",  R_QUEUED_LO),
        ("0x0837 QUEUED_HI",  R_QUEUED_HI),
        ("0x0832 PENDING",    R_PENDING),
        ("0x07B9 CHARGE_LIM", 0x07B9),  # <0x800 对照组
        ("0x0751 MODE_CTRL",  0x0751),  # <0x800 对照组
    ]
    results = {}
    all_ok = True
    for name, addr in tests:
        try:
            v = ec.read(addr)
            results[addr] = v
            tag = "OK" if addr >= 0x800 else "(ctrl)"
            print(f"  {name:<22} @0x{addr:04X} -> 0x{v:02X}  {tag}")
        except OSError as e:
            print(f"  {name:<22} @0x{addr:04X} -> FAIL: {e}")
            results[addr] = None
            if addr >= 0x800:
                all_ok = False
    print()
    if not all_ok:
        print("❌ 部分 >0x7FF 寄存器不可读 => ACPIDriver 不支持完整16位空间")
        print("   替代方案: WinRing0 IO端口写 或 Linux i2ec_rw.py")
    else:
        print("ALL OK - all registers readable, can continue")

    # 尝试读 word
    try:
        dv = read_word(ec, R_DESIRED_LO)
        qv = read_word(ec, R_QUEUED_LO)
        cur = read_word(ec, R_BAT_CUR_LO)
        vol = read_word(ec, R_BAT_VOL_LO)
        print(f"\n  充电电压 desired={dv}mV queued={qv}mV")
        print(f"  电池电流={cur}mA 电压={vol}mV")
        if cur > 32767: cur -= 65536
        p = abs(cur) * vol / 1e6 if cur and vol else 0
        print(f"  充电功率≈{p:.1f}W")
    except Exception as e:
        print(f"  word读失败: {e}")
    return all_ok


def get_cpu_util(prev):
    """简单 CPU 使用率估算 (GetSystemTimes)。"""
    class FT(ctypes.Structure):
        _fields_ = [("lo", wt.DWORD), ("hi", wt.DWORD)]
    idle, kernel, user = FT(), FT(), FT()
    ctypes.windll.kernel32.GetSystemTimes(
        ctypes.byref(idle), ctypes.byref(kernel), ctypes.byref(user))
    total = (user.lo + user.hi * 2**32 + kernel.lo + kernel.hi * 2**32)
    idl = idle.lo + idle.hi * 2**32
    return total, idl


def main():
    import ctypes.wintypes as wt
    ap = argparse.ArgumentParser(description="Windows 45W充电守护")
    ap.add_argument("--probe", action="store_true", help="测试寄存器可访问性")
    ap.add_argument("--limit-watts", type=float, default=45.0)
    ap.add_argument("--hysteresis", type=float, default=5.0)
    ap.add_argument("--idle-watts", type=float, default=20.0)
    ap.add_argument("--scale-watts", type=float, default=25.0)
    ap.add_argument("--interval", type=float, default=0.5)
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args()

    ec = ECIo()

    if args.probe:
        probe(ec)
        ec.close()
        return

    # 读当前状态
    normal_mv = read_word(ec, R_DESIRED_LO)
    print(f"[guard] 正常充电电压: {normal_mv} mV")
    print(f"[guard] 上限={args.limit_watts:.0f}W 滞回={args.hysteresis:.0f}W "
          f"模型={args.idle_watts:.0f}+{args.scale_watts}*CPU% 间隔={args.interval}s"
          + (" [DRY-RUN]" if args.dry_run else ""))

    state = "CHARGING"
    last_charge_w = 0.0
    prev_total = prev_idle = None
    t_end = time.time() + 3600  # 默认跑1小时
    next_status = 0.0

    try:
        while time.time() < t_end:
            now = time.time()
            # CPU使用率
            total_t, idle_t = get_cpu_util(None)
            if prev_total is None:
                prev_total, prev_idle = total_t, idle_t
                time.sleep(args.interval); continue
            d_total = total_t - prev_total
            d_idle = idle_t - prev_idle
            cpu_util = max(0.0, min(1.0, 1.0 - d_idle / d_total)) if d_total > 0 else 0
            prev_total, prev_idle = total_t, idle_t

            # 电池数据
            cur_lo = ec.read(R_BAT_CUR_LO); cur_hi = ec.read(R_BAT_CUR_HI)
            vol_lo = ec.read(R_BAT_VOL_LO); vol_hi = ec.read(R_BAT_VOL_HI)
            cur_ma = cur_lo | (cur_hi << 8)
            if cur_ma > 32767: cur_ma -= 65536
            vol_mv = vol_lo | (vol_hi << 8)
            charge_w = abs(cur_ma) * vol_mv / 1e6 if cur_ma > 0 else 0.0
            system_w = args.idle_watts + args.scale_watts * cpu_util
            total_w = system_w + charge_w

            ts = time.strftime("%H:%M:%S")

            if state == "CHARGING":
                if total_w > args.limit_watts:
                    last_charge_w = charge_w
                    state = "STOPPED"
                    if not args.dry_run and vol_mv >= 8000:
                        target = vol_mv - STOP_MARGIN_MV
                        write_word(ec, R_DESIRED_LO, target)
                        write_word(ec, R_QUEUED_LO, target)
                        pend = ec.read(R_PENDING)
                        ec.write(R_PENDING, pend | 0x02)
                    print(f"{ts} STOP  总={total_w:.1f}W (sys={system_w:.1f} CPU={cpu_util*100:.0f}% 充电={charge_w:.1f})")
            else:
                if not args.dry_run and vol_mv >= 8000:
                    target = vol_mv - STOP_MARGIN_MV
                    dv = read_word(ec, R_DESIRED_LO)
                    qv = read_word(ec, R_QUEUED_LO)
                    if dv != target or qv != target:
                        write_word(ec, R_DESIRED_LO, target)
                        write_word(ec, R_QUEUED_LO, target)
                        pend = ec.read(R_PENDING)
                        ec.write(R_PENDING, pend | 0x02)
                if system_w + last_charge_w < args.limit_watts - args.hysteresis:
                    state = "CHARGING"
                    if not args.dry_run:
                        write_word(ec, R_DESIRED_LO, normal_mv)
                        write_word(ec, R_QUEUED_LO, normal_mv)
                        pend = ec.read(R_PENDING)
                        ec.write(R_PENDING, pend | 0x02)
                    print(f"{ts} RESUME sys={system_w:.1f}W + last_chg={last_charge_w:.1f}W < {args.limit_watts - args.hysteresis:.0f}W")

            if now >= next_status:
                tag = "充" if state == "CHARGING" else "停"
                print(f"{ts} [{tag}] 总={total_w:.1f}W sys={system_w:.1f} CPU={cpu_util*100:.0f}% 充电={charge_w:.1f}W I={cur_ma}mA V={vol_mv}mV", flush=True)
                next_status = now + 5.0

            time.sleep(args.interval)
    except KeyboardInterrupt:
        pass
    finally:
        # 退出时恢复正常充电电压
        if not args.dry_run:
            write_word(ec, R_DESIRED_LO, normal_mv)
            write_word(ec, R_QUEUED_LO, normal_mv)
            pend = ec.read(R_PENDING)
            ec.write(R_PENDING, pend | 0x02)
            print("[done] 已恢复正常充电电压")
        ec.close()


if __name__ == "__main__":
    main()
