#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
wujie14x_battery_tool.py - 无界14X 8845HS 电池/功率一体化工具
==============================================================
基于社区逆向成果 (mech-forza-control + w568w + LongSang01)。

功能:
  1. 充电上限 % (0x07B9 + 0x07D0, 直接写, 不需要 w568 的 0x07C3 hack)
  2. CPU 功率墙 override (0x0783/84/85, 需 Custom 模式)
  3. 功率模式切换 (0x0751: Office/Gaming/Turbo)
  4. 充电策略 (0x07A6 bits5:4)
  5. USB-C 电源优先级 (0x07CC bit7)
  6. 状态查看

后端: \\.\ACPIDriver (INOU0000), 需管理员权限

用法:
    python wujie14x_battery_tool.py status
    python wujie14x_battery_tool.py charge --up 80           # 充到80%停
    python wujie14x_battery_tool.py charge --up 60 --down 40 # 60-80%窗口
    python wujie14x_battery_tool.py charge --full            # 取消限制,充到100%
    python wujie14x_battery_tool.py pl --pl1 25 --pl2 30 --pl4 35
    python wujie14x_battery_tool.py mode office|gaming|turbo
    python wujie14x_battery_tool.py charge-mode standard|balanced|stationary
    python wujie14x_battery_tool.py usbc-prio charging|performance

⚠️ 首次使用充电上限时:
   如果写 0x07B9 后不生效(充电仍到100%),
   需要先运行一次 w568w 的触发序列(见 --enable-limit 选项)。
   之后 0x07B9 直接写入即可生效。
"""
import argparse
import ctypes
import struct
import sys
import time

# ===== ACPIDriver 后端 =====
kernel32 = ctypes.windll.kernel32
DEV = r"\\.\ACPIDriver"
IOCTL_EC_READ = 2621482120
IOCTL_EC_WRITE = 2621482124


class ECIo:
    def __init__(self):
        self.h = kernel32.CreateFileW(
            DEV, 0xC0000000, 3, None, 3, 0, None)
        if self.h == -1 or self.h == 0xFFFFFFFFFFFFFFFF:
            raise OSError(f"打不开 {DEV}: {ctypes.get_last_error()} "
                          "(需管理员权限)")

    def read(self, addr):
        inbuf = struct.pack("<II", addr, 1)
        out = ctypes.c_int(0)
        ret = ctypes.c_uint32()
        ok = kernel32.DeviceIoControl(
            self.h, IOCTL_EC_READ, inbuf, len(inbuf),
            ctypes.byref(out), 4, ctypes.byref(ret), None)
        if not ok:
            raise OSError(f"EC read 0x{addr:04X} failed")
        return out.value & 0xFF

    def write(self, addr, val):
        inbuf = struct.pack("<II", addr, val & 0xFF)
        out = ctypes.c_int(0)
        ret = ctypes.c_uint32()
        ok = kernel32.DeviceIoControl(
            self.h, IOCTL_EC_WRITE, inbuf, len(inbuf),
            ctypes.byref(out), 4, ctypes.byref(ret), None)
        if not ok:
            raise OSError(f"EC write 0x{addr:04X} failed")

    def read_word(self, addr):
        return self.read(addr) | (self.read(addr + 1) << 8)

    def close(self):
        if self.h:
            kernel32.CloseHandle(self.h)


# ===== 寄存器地址 =====
R_APOEM       = 0x0741   # bit0 = ApExistFlag
R_MODE        = 0x0751   # 功率模式字节
R_PL1         = 0x0783
R_PL2         = 0x0784
R_PL4         = 0x0785
R_CHARGE_MOD  = 0x07A6   # bits5:4 充电策略
R_CHARGE_LIM  = 0x07B9   # 充电上限 %
R_CHARGE_LOW  = 0x07D0   # 充电下限 %
R_USBC_PRIO   = 0x07CC   # bit7 USB-C优先级
R_BAT_CUR     = 0x0434
R_BAT_VOL     = 0x0438
R_BAT_RSOC    = 0x04AB
R_CUSTOM      = 0x0727   # bit6 = Custom标志
R_STATE_1     = 0x07C3   # 状态值(limit_enabled 触发用)
R_GATE        = 0x0742   # bit2 = 充电门控已启用

MODE_MAP = {"office": 0xA0, "gaming": 0x00, "turbo": 0x10}
CHARGE_PROFILE = {"standard": 0b00, "balanced": 0b01, "stationary": 0b10}
PROFILE_NAME = {0: "standard", 1: "balanced", 2: "stationary"}
MODE_NAME = {0xA0: "Office 25W", 0x00: "Gaming 45W", 0x10: "Turbo 65W"}


def ensure_ap(ec):
    v = ec.read(R_APOEM)
    if not v & 1:
        ec.write(R_APOEM, v | 1)
        print(f"  ApExistFlag 已置位")


def cmd_status(ec):
    print("=== 无界14X 电池/功率状态 ===")
    apf = ec.read(R_APOEM)
    print(f"ApExistFlag     : {'ON' if apf & 1 else 'OFF'}")

    mode_raw = ec.read(R_MODE)
    mname = MODE_NAME.get(mode_raw, f"Custom/raw=0x{mode_raw:02X}")
    print(f"功率模式        : {mname}")

    pl1, pl2, pl4 = ec.read(R_PL1), ec.read(R_PL2), ec.read(R_PL4)
    if pl1 or pl2 or pl4:
        print(f"PL override     : {pl1}/{pl2}/{pl4} W")
    else:
        print(f"PL override     : 未设置(跟随模式)")

    cm = ec.read(R_CHARGE_MOD)
    prof = (cm >> 4) & 3
    pname = PROFILE_NAME.get(prof, "?")
    print(f"充电策略        : {pname}")

    lim_up = ec.read(R_CHARGE_LIM) & 0x7F
    lim_low = ec.read(R_CHARGE_LOW) & 0x7F
    stop_bit = bool(ec.read(R_CHARGE_LIM) & 0x80)
    gate = ec.read(R_GATE)
    gate_on = bool(gate & 4)
    if lim_up == 0:
        print(f"充电上限        : 100% (未限制)")
    else:
        print(f"充电上限        : {lim_up}% {'[已停止]' if stop_bit else ''}")
    if lim_low:
        print(f"充电下限        : {lim_low}%")
    print(f"充电门控        : {'已生效' if gate_on else '未生效'}")

    prio_raw = ec.read(R_USBC_PRIO)
    prio = "performance" if prio_raw & 0x80 else "charging"
    print(f"USB-C优先级     : {prio}")

    cur = ec.read_word(R_BAT_CUR)
    vol = ec.read_word(R_BAT_VOL)
    rsoc = ec.read(R_BAT_RSOC)
    if cur > 32767: cur -= 65536
    state = "充" if cur > 0 else ("放" if cur < 0 else "静")
    p = abs(cur) * vol / 1e6
    print(f"电池            : {rsoc}% | {state}{abs(cur)}mA @ {vol}mV ({p:.1f}W)")


def cmd_charge(ec, up=None, down=None, full=False, enable_limit=False):
    ensure_ap(ec)

    if enable_limit:
        """w568w 触发序列: 让 EC 接受 0x07B9 写入"""
        old_state = ec.read(R_STATE_1)
        print(f"[enable] 原始状态 0x07C3 = 0x{old_state:02X}")
        if old_state in (4, 5):
            print("[enable] limit_enabled 已为 true, 跳过")
            return
        ec.write(R_CHARGE_LIM, max(up or 80, 1))
        ec.write(R_STATE_1, 0x04)
        print("[enable] 0x07C3 -> 0x04, 等2秒让EC store_limit()...")
        time.sleep(2)
        ec.write(R_STATE_1, old_state)
        print(f"[enable] 0x07C3 -> 0x{old_state:02X} (恢复)")
        time.sleep(2)
        gate = ec.read(R_GATE)
        gate_txt = "OK" if gate & 4 else "NOT SET"
        print(f"[enable] gate: {gate_txt}")
        return

    if full:
        ec.write(R_CHARGE_LIM, 0)
        ec.write(R_CHARGE_LOW, 0)
        print("充电限制已清除, 将充到100%")
        return

    if up is None:
        print("需要 --up 或 --full"); return

    rsoc = ec.read(R_BAT_RSOC)
    stopped = rsoc >= up
    high_raw = up | (0x80 if stopped else 0)

    low_raw = 0
    if down is not None:
        if down >= up:
            print("下限必须小于上限"); return
        active = rsoc <= down
        low_raw = down | (0x80 if active else 0)

    ec.write(R_CHARGE_LOW, low_raw)
    ec.write(R_CHARGE_LIM, high_raw)
    new_high = ec.read(R_CHARGE_LIM) & 0x7F
    ok = "OK" if new_high == up else "MISMATCH"
    print(f"charge limit: {new_high}% (readback {ok})")
    if down is not None:
        new_low = ec.read(R_CHARGE_LOW) & 0x7F
        print(f"充电下限: {new_low}% (回读{'✓' if new_low == down else '✗'})")
    if stopped:
        print(f"当前RSOC({rsoc}%) ≥ 上限({up}%), 充电已停止")


def cmd_pl(ec, pl1, pl2, pl4):
    ensure_ap(ec)
    # 需要 Custom 模式才生效
    c = ec.read(R_CUSTOM)
    if not c & 0x40:
        ec.write(R_CUSTOM, c | 0x40)
        print("[+] Custom标志已置位")
    # 切到 Custom 对应的 base mode (保持当前 base)
    if pl1: ec.write(R_PL1, pl1); print(f"  PL1 -> {pl1}W")
    if pl2: ec.write(R_PL2, pl2); print(f"  PL2 -> {pl2}W")
    if pl4: ec.write(R_PL4, pl4); print(f"  PL4 -> {pl4}W")
    time.sleep(1)
    r1, r2, r4 = ec.read(R_PL1), ec.read(R_PL2), ec.read(R_PL4)
    print(f"  回读: {r1}/{r2}/{r4} W")


def cmd_mode(ec, name):
    ensure_ap(ec)
    val = MODE_MAP[name]
    old = ec.read(R_MODE)
    ec.write(R_MODE, val)
    chk = ec.read(R_MODE)
    print(f"功率模式: 0x{old:02X} -> 0x{chk:02X} ({name}) "
          f"{'✓' if chk == val else '✗'}")


def cmd_charge_mode(ec, name):
    ensure_ap(ec)
    bits = CHARGE_PROFILE[name] << 4
    cur = ec.read(R_CHARGE_MOD)
    nv = (cur & ~0x30) | bits
    ec.write(R_CHARGE_MOD, nv)
    chk = (ec.read(R_CHARGE_MOD) >> 4) & 3
    pname = PROFILE_NAME.get(chk, "?")
    print(f"充电策略: {pname} {'✓' if chk == CHARGE_PROFILE[name] else '✗'}")


def cmd_prio(ec, mode):
    ensure_ap(ec)
    cur = ec.read(R_USBC_PRIO)
    nv = (cur | 0x80) if mode == "performance" else (cur & ~0x80)
    ec.write(R_USBC_PRIO, nv)
    chk = ec.read(R_USBC_PRIO)
    actual = "performance" if chk & 0x80 else "charging"
    print(f"USB-C优先级: {actual} {'✓' if (chk >> 7) == (('nv' == 'performance') and 1 or 0) else ''}")


def main():
    parser = argparse.ArgumentParser(
        description="无界14X 电池/功率工具",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
示例:
  %(prog)s status                        # 查看全部状态
  %(prog)s charge --up 80                # 充到80%%停止
  %(prog)s charge --up 60 --down 40      # 40-80%%充电窗口
  %(prog)s charge --full                 # 取消限制
  %(prog)s charge --enable-limit --up 80 # 首次使用需先enable
  %(prog)s pl --pl1 22 --pl2 25 --pl4 28 # 自定义CPU功耗墙
  %(prog)s mode office                   # 切Office 25W
  %(prog)s charge-mode stationary        # 慢充策略
""")
    sub = parser.add_subparsers(dest="cmd")

    sub.add_parser("status", help="查看全部状态")

    bat = sub.add_parser("charge", help="充电上限控制")
    bat.add_argument("--up", type=int, help="充电上限 %% (1-99)")
    bat.add_argument("--down", type=int, help="充电下限 %% (可选)")
    bat.add_argument("--full", action="store_true", help="取消限制充到100%%")
    bat.add_argument("--enable-limit", action="store_true",
                     help="首次使用: 触发EC接受充电上限写入(w568w方案)")

    pl = sub.add_parser("pl", help="CPU功耗墙 override (需Custom模式)")
    pl.add_argument("--pl1", type=int, help="STAPM/SPL (W)")
    pl.add_argument("--pl2", type=int, help="SPPT (W)")
    pl.add_argument("--pl4", type=int, help="FPPT (W)")

    mode = sub.add_parser("mode", help="功率模式切换")
    mode.add_argument("name", choices=["office", "gaming", "turbo"])

    cmode = sub.add_parser("charge-mode", help="充电策略")
    cmode.add_argument("name", choices=["standard", "balanced", "stationary"])

    prio = sub.add_parser("usbc-prio", help="USB-C电源优先级")
    prio.add_argument("mode", choices=["charging", "performance"])

    args = parser.parse_args()

    ec = ECIo()
    try:
        if args.cmd == "status":
            cmd_status(ec)
        elif args.cmd == "charge":
            cmd_charge(ec, getattr(args, "up", None),
                       getattr(args, "down", None),
                       getattr(args, "full", False),
                       getattr(args, "enable_limit", False))
        elif args.cmd == "pl":
            cmd_pl(ec, args.pl1, args.pl2, args.pl4)
        elif args.cmd == "mode":
            cmd_mode(ec, args.name)
        elif args.cmd == "charge-mode":
            cmd_charge_mode(ec, args.name)
        elif args.cmd == "usbc-prio":
            cmd_prio(ec, args.mode)
        else:
            parser.print_help()
    finally:
        ec.close()


if __name__ == "__main__":
    main()
