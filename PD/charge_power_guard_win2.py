#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
charge_power_guard_win2.py - Windows版45W充电守护 (WinRing0 + I2EC后端)
======================================================================
v2: 用 WinRing0 IO端口实现 I2EC 协议(ITE 0x681-683),
    替代 ACPIDriver(其 >0x7FF 地址读写是假的, 已验证)。

原理(与Linux版相同, 已实测验证):
  总功率 > 45W → 写 0x0522+0x0836 = 包电压-1000mV → 充电IC停充
  总功率 < 40W → 恢复 16600mV → 充电恢复

用法(管理员):
    python charge_power_guard_win2.py --dry-run
    python charge_power_guard_win2.py --limit-watts 45
"""
import argparse
import ctypes
import ctypes.wintypes as wt
import struct
import sys
import time

kernel32 = ctypes.windll.kernel32
DEV = r"\\.\WinRing0_1_2_0"


def CTL_CODE(dev, func, method, access):
    return (dev << 16) | (access << 14) | (func << 2) | method


IOCTL_READ_PORT_BYTE = CTL_CODE(40000, 0x833, 0, 1)
IOCTL_WRITE_PORT_BYTE = CTL_CODE(40000, 0x836, 0, 2)

# I2EC 端口 (ITE 专用)
I2EC_AHI = 0x681   # 地址高字节
I2EC_ALO = 0x682   # 地址低字节
I2EC_DAT = 0x683   # 数据

# EC 寄存器
R_DESIRED_LO = 0x0522
R_QUEUED_LO = 0x0836
R_PENDING = 0x0832
R_CUR_LO = 0x0434
R_VOL_LO = 0x0438
R_RSOC_LO = 0x04AB      # v3 新增: SOC 目标判定
R_SPCTRL = 0x200D

NORMAL_VOLTAGE = 16600
STOP_MARGIN = 1000


class I2EC:
    def __init__(self):
        self.h = kernel32.CreateFileW(DEV, 0xC0000000, 0, None, 3, 0, None)
        if self.h == -1 or self.h == 0xFFFFFFFFFFFFFFFF:
            raise OSError(f"WinRing0 未加载: {ctypes.get_last_error()}")
        # 验证 I2EC 可写
        ctrl = self.read(R_SPCTRL)
        if (ctrl & 3) != 3:
            raise OSError(f"I2EC 不可写 (0x200D=0x{ctrl:02X})")
        print(f"[I2EC] WinRing0 OK, SPCTRL1=0x{ctrl:02X} (读-写)")

    def _port(self, port, val=None):
        if val is None:
            ib = struct.pack("<IH", port, 0)
            ob = ctypes.c_uint32()
            r = ctypes.c_uint32()
            ok = kernel32.DeviceIoControl(self.h, IOCTL_READ_PORT_BYTE,
                                          ib, len(ib), ctypes.byref(ob), 4,
                                          ctypes.byref(r), None)
            if not ok:
                raise OSError(f"port read 0x{port:X} failed")
            return ob.value & 0xFF
        else:
            ib = struct.pack("<IB", port, val & 0xFF)
            ob = ctypes.c_uint32()
            r = ctypes.c_uint32()
            ok = kernel32.DeviceIoControl(self.h, IOCTL_WRITE_PORT_BYTE,
                                          ib, len(ib), ctypes.byref(ob), 4,
                                          ctypes.byref(r), None)
            if not ok:
                raise OSError(f"port write 0x{port:X} failed")
            return True

    def read(self, addr):
        self._port(I2EC_AHI, addr >> 8)
        self._port(I2EC_ALO, addr & 0xFF)
        return self._port(I2EC_DAT)

    def write(self, addr, val):
        self._port(I2EC_AHI, addr >> 8)
        self._port(I2EC_ALO, addr & 0xFF)
        self._port(I2EC_DAT, val)

    def read_word(self, addr):
        return self.read(addr) | (self.read(addr + 1) << 8)

    def write_word(self, addr, val):
        self.write(addr, val & 0xFF)
        self.write(addr + 1, (val >> 8) & 0xFF)

    def close(self):
        if self.h:
            kernel32.CloseHandle(self.h)


def get_cpu_util():
    class FT(ctypes.Structure):
        _fields_ = [("lo", wt.DWORD), ("hi", wt.DWORD)]
    idle, kernel, user = FT(), FT(), FT()
    ctypes.windll.kernel32.GetSystemTimes(
        ctypes.byref(idle), ctypes.byref(kernel), ctypes.byref(user))
    total = user.lo + user.hi * 2**32 + kernel.lo + kernel.hi * 2**32
    idl = idle.lo + idle.hi * 2**32
    return total, idl


def force_voltage(i2ec, desired_lo, desired_hi, target):
    """写 desired+queued 双寄存器, 然后触发 pending bit1。"""
    i2ec.write_word(desired_lo, target)
    i2ec.write_word(desired_hi, target)
    pend = i2ec.read(R_PENDING)
    i2ec.write(R_PENDING, pend | 0x02)


def main():
    ap = argparse.ArgumentParser(description="45W充电守护 (WinRing0+I2EC)")
    ap.add_argument("--limit-watts", type=float, default=45.0)
    ap.add_argument("--hysteresis", type=float, default=5.0)
    ap.add_argument("--idle-watts", type=float, default=20.0)
    ap.add_argument("--scale-watts", type=float, default=25.0)
    ap.add_argument("--interval", type=float, default=0.5)
    ap.add_argument("--soc-limit", type=int, default=0,
                    help="SOC 上限%%: 达到该值即电压杠杆停充, 低于(值-5)%%恢复。"
                         "0=禁用(只做功率守护)。默认 0(纯功率模式)。"
                         "设 75 即『充到75%%停, 回落至70%%恢复』")
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args()

    i2ec = I2EC()
    # v3.2 FIX: 启动时读到的 desired 可能是上次守护残留的停充电压(<16000)。
    # 若读到压停值, 一律用已知正常值 16600 (NORMAL_VOLTAGE 常量)。
    # 不能用运行时读数当"正常值"——否则会把停充电压当正常电压写回去, 永远充不进。
    normal_mv = i2ec.read_word(R_DESIRED_LO)
    if normal_mv is None or normal_mv < 16000:
        print(f"[guard] desired={normal_mv} 是停充残留值, 采用 NORMAL_VOLTAGE={NORMAL_VOLTAGE}")
        normal_mv = NORMAL_VOLTAGE
    print(f"[guard] 正常充电电压: {normal_mv} mV")

    state = "CHARGING"
    last_charge_w = 0.0
    prev_total = prev_idle = None
    next_status = 0.0

    print(f"[guard] 上限={args.limit_watts:.0f}W 滞回={args.hysteresis:.0f}W "
          f"模型={args.idle_watts:.0f}+{args.scale_watts:.0f}*CPU%")

    try:
        while True:
            now = time.time()
            total_t, idle_t = get_cpu_util()
            if prev_total is None:
                prev_total, prev_idle = total_t, idle_t
                time.sleep(args.interval)
                continue
            d_total = total_t - prev_total
            d_idle = idle_t - prev_idle
            cpu_util = max(0.0, min(1.0, 1.0 - d_idle / d_total)) if d_total > 0 else 0
            prev_total, prev_idle = total_t, idle_t

            cur = i2ec.read_word(R_CUR_LO)
            if cur > 32767:
                cur -= 65536
            vol = i2ec.read_word(R_VOL_LO)
            charge_w = abs(cur) * vol / 1e6 if cur > 0 else 0.0
            system_w = args.idle_watts + args.scale_watts * cpu_util
            total_w = system_w + charge_w

            # ---- SOC 上限(v3 新增): RSOC >= 目标% 时停充, 回滞恢复 ----
            # I2EC 直读 RSOC(0x04AB, 与监控同源)
            rsoc = i2ec.read_word(R_RSOC_LO) if hasattr(i2ec, 'read_word') else None
            soc_stop = False
            if args.soc_limit and rsoc is not None:
                if rsoc >= args.soc_limit:
                    soc_stop = True
                # 恢复阈值 = soc_limit - 5 (固定滞回, 防抖)

            ts = time.strftime("%H:%M:%S")

            if state == "CHARGING":
                if total_w > args.limit_watts or soc_stop:
                    last_charge_w = charge_w
                    state = "STOPPED"
                    if not args.dry_run and vol >= 8000:
                        force_voltage(i2ec, R_DESIRED_LO, R_QUEUED_LO,
                                      vol - STOP_MARGIN)
                    reason = f"SOC≥{args.soc_limit:.0f}%" if soc_stop else f"总={total_w:.1f}W"
                    print(f"{ts} STOP 触发={reason} (sys={system_w:.1f} "
                          f"CPU={cpu_util*100:.0f}% 充电={charge_w:.1f})")
            else:
                # STOPPED 状态: 先维持停充电压(防固件夺回), 再判断恢复条件
                if not args.dry_run and vol >= 8000:
                    dv = i2ec.read_word(0x0522)
                    qv = i2ec.read_word(0x0836)
                    target = vol - 1000
                    if dv != target or qv != target:
                        i2ec.write_word(0x0522, target)
                        i2ec.write_word(0x0836, target)
                        pend = i2ec.read(0x0832)
                        i2ec.write(0x0832, (pend or 0) | 0x02)
                soc_resume = False
                if args.soc_limit and rsoc is not None:
                    soc_resume = rsoc < (args.soc_limit - 5)   # 回滞5%
                # v3.3 FIX: 恢复条件只用当前系统功耗(充电已停=0W)。
                # 之前用 last_charge_w(触发时峰值)导致 系统W+峰值W 永远 > 阈值-滞回,
                # 守护永远卡在 STOP 不恢复。
                power_ok = system_w < args.limit_watts - args.hysteresis
                if power_ok and (soc_resume or not args.soc_limit):
                    state = "CHARGING"
                    if not args.dry_run:
                        force_voltage(i2ec, R_DESIRED_LO, R_QUEUED_LO, normal_mv)
                    msg = f"{ts} RESUME sys={system_w:.1f}W"
                    if args.soc_limit and rsoc is not None:
                        msg += f" (SOC={rsoc}%<{args.soc_limit}%)"
                    print(msg)

            if now >= next_status:
                tag = "充" if state == "CHARGING" else "停"
                print(f"{ts} [{tag}] 总={total_w:.1f}W sys={system_w:.1f} "
                      f"CPU={cpu_util*100:.0f}% 充电={charge_w:.1f}W "
                      f"I={cur}mA V={vol}mV", flush=True)
                next_status = now + 5.0
            time.sleep(args.interval)
    except KeyboardInterrupt:
        pass
    finally:
        if not args.dry_run:
            force_voltage(i2ec, R_DESIRED_LO, R_QUEUED_LO, normal_mv)
            print("[done] 已恢复正常充电电压")
        i2ec.close()


if __name__ == "__main__":
    main()
