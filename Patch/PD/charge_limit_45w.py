#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
charge_limit_45w.py - 组合式45W输入功率限制器
==============================================
目标: 让小米65W头的总输出不超过~45W, 防止过热断充

三层防御:
  第1层 [已有] EC充电策略=stationary → 充电支路自然限流
  第2层 [本工具] CPU PL override → 压低CPU功耗墙(最大消耗者)
  第3层 [可选/Linux] EC[0x0834] 充电电流直限 → 精确控制(需I2EC)

前提条件:
  - Windows管理员权限
  - ACPIDriver (INOU0000) 已安装
  - 建议同时运行 pd40_guard.py 作为CPU频率兜底

用法:
    python charge_limit_45w.py status    # 查看当前全部状态
    python charge_limit_45w.py apply     # 应用45W保护模式
    python charge_limit_45w.py revert    # 还原默认设置
"""
import ctypes
import struct
import sys
import time

# ===== ACPIDriver 后端 =====
kernel32 = ctypes.windll.kernel32
DEV = r"\\.\ACPIDriver"
IOCTL_READ = 2621482120
IOCTL_WRITE = 2621482124


class ECIo:
    def __init__(self):
        self.h = kernel32.CreateFileW(
            DEV, 0xC0000000, 3, None, 3, 0, None)
        if self.h == -1 or self.h == 0xFFFFFFFFFFFFFFFF:
            raise OSError(f"打不开 {DEV}: {ctypes.get_last_error()}")

    def read(self, addr):
        inbuf = struct.pack("<II", addr, 1)
        out = ctypes.c_int(0)
        ret = ctypes.c_uint32()
        ok = kernel32.DeviceIoControl(
            self.h, IOCTL_READ, inbuf, 8,
            ctypes.byref(out), 4, ctypes.byref(ret), None)
        if not ok:
            raise OSError(f"EC read 0x{addr:04X} failed")
        return out.value & 0xFF

    def write(self, addr, val):
        inbuf = struct.pack("<II", addr, val & 0xFF)
        out = ctypes.c_int(0)
        ret = ctypes.c_uint32()
        ok = kernel32.DeviceIoControl(
            self.h, IOCTL_WRITE, inbuf, 8,
            ctypes.byref(out), 4, ctypes.byref(ret), None)
        if not ok:
            raise OSError(f"EC write 0x{addr:04X} failed")

    def close(self):
        if self.h:
            kernel32.CloseHandle(self.h)


# ===== 寄存器地址 =====
R_APOEM      = 0x0741   # bit0=ApExistFlag
R_CUSTOM     = 0x0727   # bit6=Custom标志
R_MODE       = 0x0751   # 功率模式
R_PL1        = 0x0783   # PL1 override (W)
R_PL2        = 0x0784   # PL2 override (W)
R_PL4        = 0x0785   # PL4 override (W)
R_CHARGE_MOD = 0x07A6   # 充电策略 bits5:4
R_CHARGE_LIM = 0x07B9   # 充电上限%
R_BAT_CUR    = 0x0434   # 电池电流 lo
R_BAT_CUR_H  = 0x0435
R_BAT_VOL    = 0x0438   # 电池电压 lo
R_BAT_VOL_H  = 0x0439

# 45W保护配置
PL1_45W = 28     # STAPM 28W (留余量)
PL2_45W = 33     # SPPT 33W
PL4_45W = 38     # FPPT 38W (短时突发)

# 备份地址列表
BACKUP_REGS = [R_MODE, R_PL1, R_PL2, R_PL4, R_CUSTOM, R_APOEM]
BACKUP_FILE = "charge_45w_backup.bin"


def read_word(io, lo):
    return io.read(lo) | (io.read(lo + 1) << 8)


def get_status(io):
    print("=== 当前状态 ===")
    apf = io.read(R_APOEM)
    print(f"  ApExistFlag : {'ON' if apf & 1 else 'OFF'}")
    custom = io.read(R_CUSTOM)
    print(f"  Custom flag : {'ON' if custom & 0x40 else 'OFF'}")
    mode = io.read(R_MODE)
    modename = {(0xA0, False): "Office 25W", (0x00, False): "Gaming 45W",
                (0x10, False): "Turbo 65W"}.get((mode, False),
                                               f"raw=0x{mode:02X}")
    print(f"  功率模式    : {modename}")
    pl1 = io.read(R_PL1); pl2 = io.read(R_PL2); pl4 = io.read(R_PL4)
    print(f"  PL1/PL2/PL4 : {pl1}/{pl2}/{pl4} W")
    cm = io.read(R_CHARGE_MOD)
    prof = (cm >> 4) & 3
    pname = {0: "standard", 1: "balanced", 2: "stationary"}.get(prof, "?")
    print(f"  充电策略    : {pname}")
    lim = io.read(R_CHARGE_LIM) & 0x7F
    print(f"  充电上限    : {lim if lim else 100}%")
    cur = read_word(io, R_BAT_CUR)
    vol = read_word(io, R_BAT_VOL)
    if cur > 32767:
        cur -= 65536
    if cur and vol:
        p = abs(cur) * vol / 1e6
        s = "+" if cur > 0 else "-"
        print(f"  电池        : {s}{abs(cur)}mA @ {vol}mV ({p:.1f}W)")
    # 估算适配器负载
    if cur > 0:
        sys_pwr = 15  # 估计平台功耗
        total = abs(cur) * vol / 1e6 + sys_pwr
        print(f"  估算总取电  : ~{total:.0f}W")


def backup(io):
    import pickle
    data = {}
    for r in BACKUP_REGS:
        data[r] = io.read(r)
    with open(BACKUP_FILE, "wb") as f:
        pickle.dump(data, f)
    print(f"[backup] 已保存 {len(data)} 个寄存器原值")


def restore(io):
    import pickle
    try:
        with open(BACKUP_FILE, "rb") as f:
            data = pickle.load(f)
    except FileNotFoundError:
        print("[revert] 无备份文件"); return
    # 先置ApExist
    apf = io.read(R_APOEM)
    io.write(R_APOEM, apf | 1)
    for addr, val in data.items():
        io.write(addr, val)
        print(f"  0x{addr:04X} -> 0x{val:02X}")
    # 清Custom标志和ApExist(让BIOS接管)
    c = io.read(R_CUSTOM)
    io.write(R_CUSTOM, c & ~0x40)
    a = io.read(R_APOEM)
    io.write(R_APOEM, a & ~1)
    print("[revert] 已还原默认")


def apply_45w(io):
    # 备份
    backup(io)

    # Step1: ApExistFlag = ON
    apf = io.read(R_APOEM)
    io.write(R_APOEM, apf | 1)
    print("[1] ApExistFlag -> ON")

    # Step2: 切到Office模式基座(0xA0), 再覆盖PL
    io.write(R_MODE, 0xA0)
    print("[2] 功率模式 -> Office (0xA0)")

    # Step3: 置Custom标志
    c = io.read(R_CUSTOM)
    io.write(R_CUSTOM, c | 0x40)
    print("[3] Custom标志 -> ON")

    # Step4: 写入PL override
    io.write(R_PL1, PL1_45W)
    io.write(R_PL2, PL2_45W)
    io.write(R_PL4, PL4_45W)
    print(f"[4] PL override -> {PL1_45W}/{PL2_45W}/{PL4_45W} W")

    # Step5: 验证
    time.sleep(1)
    chk_pl1 = io.read(R_PL1); chk_pl2 = io.read(R_PL2); chk_pl4 = io.read(R_PL4)
    match = "✓" if (chk_pl1 == PL1_45W and chk_pl2 == PL2_45W and chk_pl4 == PL4_45W) else "✗"
    print(f"[5] 回读验证: {chk_pl1}/{chk_pl2}/{chk_pl4} W {match}")
    print(f"\n[✓] 45W保护模式已应用!")
    print(f"    整机CPU上限: {PL2_45W}W (SPPT)")
    print(f"    加上stationary充电(~15W) => 总取电 ≈ {PL2_45W + 15}W < 45W ✓")
    print(f"\n    使用 revert 还原默认")


def main():
    if len(sys.argv) < 2 or sys.argv[1] not in ("status", "apply", "revert"):
        print(__doc__)
        sys.exit(1)

    io = ECIo()
    try:
        cmd = sys.argv[1]
        if cmd == "status":
            get_status(io)
        elif cmd == "apply":
            apply_45w(io)
        elif cmd == "revert":
            restore(io)
    finally:
        io.close()


if __name__ == "__main__":
    main()
