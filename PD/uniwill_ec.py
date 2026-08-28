#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
uniwill_ec.py - 机械革命(Uniwill平台) EC 寄存器读写工具
=========================================================
通道: root/wmi AcpiTest_MULong.GetSetULong (需管理员权限)
协议: (Linux 内核 uniwill-laptop 驱动文档)
  Data 参数打包 (小端):
    [0:16]   寄存器地址
    [16:32]  数据 (读时填0)
    [32:48]  操作: 0x0100=读  0x0000=写
    [48:64]  保留=0
  Return: 低8位有效; 0xFEFEFEFE=EC通信失败

用法(管理员PowerShell/CMD):
    python uniwill_ec.py status              # 一次性状态快照
    python uniwill_ec.py monitor             # 1Hz 监控, CSV 记录 (抓断充!)
    python uniwill_ec.py read 0x07B9         # 读单个寄存器
    python uniwill_ec.py threshold 80        # 设置充电阈值 80% (写EC!)
    python uniwill_ec.py profile standard|balanced|stationary
    python uniwill_ec.py prio charging|performance

安全提示:
  写操作仅限本文件中列出的、经 Linux 内核驱动验证过的寄存器。
  其他地址请勿写入。threshold=100 表示"不限制"。
"""

import argparse
import ctypes
import csv
import sys
import time
import datetime

# ---------------- WMI 通道 ----------------
# 现实检查: 纯 ctypes 走 WMI COM 太繁琐。两条务实路线:
#   A) 无 pywin32: 通过管理员 powershell 子进程执行单条命令 (慢但稳)
#   B) 有 pywin32: 原生 COM 直连 (快)
# 检测到 pywin32 自动切换 B。

HAVE_WIN32 = False
try:
    import win32com.client
    import pythoncom
    HAVE_WIN32 = True
except ImportError:
    pass


class EcChannel:
    """AcpiTest_MULong.GetSetULong 的 EC 读写通道。"""

    def __init__(self):
        self.instance = None
        self.ps_base = None
        if HAVE_WIN32:
            self.reconnect()

    def reconnect(self):
        """(重)建立WMI COM连接, 线程内须自行调用。"""
        import pythoncom
        pythoncom.CoInitialize()
        wmi = win32com.client.GetObject("winmgmts:\\\\.\\root\\wmi")
        self.instance = None
        for it in wmi.InstancesOf("AcpiTest_MULong"):
            self.instance = it
            break
        if self.instance is None:
            sys.exit("AcpiTest_MULong 不存在(权限不足或非Uniwill平台)")

    # ---- 路线B: 原生COM ----
    def _exec_native(self, data):
        r = self.instance.ExecMethod_("GetSetULong", self._make_params(data))
        return int(r.Properties_("Return").Value)

    def _make_params(self, data):
        inp = self.instance.Methods_("GetSetULong").InParameters.SpawnInstance_()
        inp.Properties_("Data").Value = data
        return inp

    # ---- 路线A: powershell 子进程 ----
    PS_SNIPPET = r"""
$obj = Get-CimInstance -Namespace root/wmi -ClassName AcpiTest_MULong | Select-Object -First 1
$r = Invoke-CimMethod -InputObject $obj -MethodName GetSetULong -Arguments @{Data = __DATA__}
Write-Output $r.Return
"""

    def _exec_ps(self, data):
        import subprocess
        cmd = ("powershell -NoProfile -Command \"" +
               self.PS_SNIPPET.replace("__DATA__", str(data)).replace("\n", "; ") +
               "\"")
        out = subprocess.run(cmd, capture_output=True, text=True, timeout=20)
        try:
            return int(out.stdout.strip())
        except ValueError:
            raise RuntimeError(f"WMI调用失败: {out.stderr[:200]}")

    # ---- 对外 ----
    def call(self, addr: int, value: int, op_read: bool) -> int:
        data = (addr & 0xFFFF) \
             | ((value & 0xFFFF) << 16) \
             | ((0x0100 if op_read else 0x0000) << 32)
        ret = self._exec_native(data) if HAVE_WIN32 else self._exec_ps(data)
        return ret

    def read_reg(self, addr: int):
        """返回低8位寄存器值; EC失败返回None。"""
        ret = self.call(addr, 0, True)
        if ret == 0xFEFEFEFE:
            return None
        return ret & 0xFF

    def write_reg(self, addr: int, value: int):
        ret = self.call(addr, value & 0xFFFF, False)
        if ret == 0xFEFEFEFE:
            return False
        return True

    def read16(self, addr_lo: int, addr_hi: int, signed=False):
        lo = self.read_reg(addr_lo); hi = self.read_reg(addr_hi)
        if lo is None or hi is None:
            return None
        v = (hi << 8) | lo
        if signed and v > 32767:
            v -= 65536
        return v


# ---------------- 寄存器定义 (来自 linux/drivers/platform/x86/uniwill) ----------------

R_PROJECT_ID       = 0x0740
R_AP_OEM           = 0x0741   # bit0 = ENABLE_MANUAL_CTRL
R_SYSTEM_ID        = 0x0456
R_BAT_STATUS       = 0x0432
R_BAT_CUR_LO, R_BAT_CUR_HI = 0x0434, 0x0435
R_BAT_VOL_LO, R_BAT_VOL_HI = 0x0438, 0x0439
R_CPU_TEMP         = 0x043E
R_GPU_TEMP         = 0x044F
R_BAT_ALERT        = 0x0494   # 非0 = 充电异常!
R_FAN_CTRL         = 0x078E   # bit3 = CHARGING_PROFILE 支持
R_OEM_4            = 0x07A6   # bits5:4 = 充电策略 0=HighCap 1=Balanced 2=Stationary
R_CHARGE_CTRL      = 0x07B9   # bits6:0 = 充电阈值%, bit7 = 已达阈值
R_USB_C_PRIO       = 0x07CC   # bit7 = 1:性能优先 0:充电优先

PROFILE_BITS = {"standard": 0b00, "balanced": 0b01, "stationary": 0b10}
PROFILE_NAMES = {0b00: "standard(HighCapacity)", 0b01: "balanced(LongLife)",
                 0b10: "stationary(Trickle)"}


def enable_manual_ctrl(ec: EcChannel, on=True):
    """写敏感寄存器前先开手动控制位 (与内核驱动/OEM软件一致)。"""
    v = ec.read_reg(R_AP_OEM)
    if v is None:
        raise RuntimeError("无法读取 AP_OEM")
    nv = (v | 0x01) if on else (v & ~0x01)
    if nv != v:
        ec.write_reg(R_AP_OEM, nv)


# ---------------- 命令实现 ----------------

def cmd_status(ec):
    pid = ec.read_reg(R_PROJECT_ID)
    print(f"Project ID      : 0x{pid:X}" if pid is not None else "Project ID      : EC读取失败")
    alert = ec.read_reg(R_BAT_ALERT)
    print(f"BAT_ALERT       : {alert}  {'<< 充电异常!' if alert else '(正常)'}")
    thr_raw = ec.read_reg(R_CHARGE_CTRL)
    if thr_raw is not None:
        thr = thr_raw & 0x7F
        reached = bool(thr_raw & 0x80)
        eff = 100 if thr == 0 else thr
        print(f"充电阈值        : {eff}%  (原始={thr_raw:#04x}, 达标位={reached})")
    prof_raw = ec.read_reg(R_OEM_4)
    if prof_raw is not None:
        bits = (prof_raw >> 4) & 0b11
        name = PROFILE_NAMES.get(bits, f"未知({bits:02b})")
        print(f"充电策略        : {name}")
    prio_raw = ec.read_reg(R_USB_C_PRIO)
    if prio_raw is not None:
        mode = "performance(性能优先)" if prio_raw & 0x80 else "charging(充电优先)"
        print(f"USB-C 电源优先级: {mode}")
    cur = ec.read16(R_BAT_CUR_LO, R_BAT_CUR_HI, signed=True)
    vol = ec.read16(R_BAT_VOL_LO, R_BAT_VOL_HI)
    cpu = ec.read_reg(R_CPU_TEMP)
    gpu = ec.read_reg(R_GPU_TEMP)
    if cur is not None:
        state = "充电中 +" if cur > 0 else "放电中 "
        print(f"电池电流        : {state}{abs(cur)} mA")
    if vol is not None:
        print(f"电池电压        : {vol} mV ({vol/1000:.2f} V)")
    if cpu is not None:
        print(f"CPU 温度        : {cpu} C")
    if gpu is not None:
        print(f"GPU 温度        : {gpu} C")


def cmd_monitor(ec, interval, logfile, minutes=0):
    print(f"[monitor] 每{interval}s采样 -> {logfile}  "
          f"(Ctrl+C停止{', 或'+str(minutes)+'分钟后自动退出' if minutes else ''})")
    fh = open(logfile, "a", newline="", encoding="utf-8")
    wr = csv.writer(fh)
    if fh.tell() == 0:
        wr.writerow(["time", "alert", "cur_mA", "volt_mV", "cpu_C", "gpu_C",
                     "charge_thr_raw", "profile_bits", "usbc_prio_bit"])
    t_end = time.time() + minutes * 60 if minutes else None
    try:
        while True:
            alert = ec.read_reg(R_BAT_ALERT) or 0
            cur = ec.read16(R_BAT_CUR_LO, R_BAT_CUR_HI, signed=True)
            vol = ec.read16(R_BAT_VOL_LO, R_BAT_VOL_HI)
            cpu = ec.read_reg(R_CPU_TEMP)
            gpu = ec.read_reg(R_GPU_TEMP)
            thr = ec.read_reg(R_CHARGE_CTRL)
            prof = ec.read_reg(R_OEM_4)
            prio = ec.read_reg(R_USB_C_PRIO)
            ts = datetime.datetime.now().isoformat(timespec="seconds")
            wr.writerow([ts, alert, cur, vol, cpu, gpu, thr,
                         (prof >> 4) & 3 if prof is not None else "",
                         (prio >> 7) & 1 if prio is not None else ""])
            fh.flush()
            mark = " <<< ALERT!" if alert else ""
            cur_s = f"{cur:+6d}" if cur is not None else "  ???"
            vol_s = f"{vol:5d}" if vol is not None else "????"
            print(f"{ts}  I={cur_s}mA  V={vol_s}mV  T={cpu}/{gpu}C  "
                  f"thr={thr:#04x} alert={alert}{mark}", flush=True)
            time.sleep(interval)
            if t_end and time.time() >= t_end:
                print("[monitor] 到达设定时长, 自动退出")
                break
    except KeyboardInterrupt:
        pass
    finally:
        fh.close()


def cmd_threshold(ec, pct):
    if not 0 <= pct <= 100:
        sys.exit("阈值范围 0-100 (0/100=不限制)")
    enable_manual_ctrl(ec)
    ok = ec.write_reg(R_CHARGE_CTRL, max(pct, 1))
    print("写入成功" if ok else "写入失败(0xFEFEFEFE)")
    print(f"验证回读: {ec.read_reg(R_CHARGE_CTRL):#04x}")


def cmd_profile(ec, name):
    bits = PROFILE_BITS[name]
    enable_manual_ctrl(ec)
    cur = ec.read_reg(R_OEM_4)
    nv = (cur & ~(0b11 << 4)) | (bits << 4)
    ok = ec.write_reg(R_OEM_4, nv)
    print("写入成功" if ok else "写入失败(0xFEFEFEFE)")


def cmd_priority(ec, mode):
    enable_manual_ctrl(ec)
    cur = ec.read_reg(R_USB_C_PRIO)
    nv = (cur | 0x80) if mode == "performance" else (cur & ~0x80)
    ok = ec.write_reg(R_USB_C_PRIO, nv)
    print("写入成功" if ok else "写入失败(0xFEFEFEFE)")
    print("注意: 内核文档提到 DC 接入事件可能触发固件恢复默认优先级")


def cmd_read(ec, addr):
    v = ec.read_reg(addr)
    print(f"0x{addr:04X} -> " + (f"{v:#04x}" if v is not None else "EC通信失败"))


def main():
    ap = argparse.ArgumentParser(description="Uniwill EC tool (Mechrevo etc.)")
    ap.add_argument("cmd", choices=["status", "monitor", "read",
                                    "threshold", "profile", "priority"])
    ap.add_argument("arg", nargs="?", help="read: 地址; threshold: 百分比; "
                                           "profile: standard/balanced/stationary; "
                                           "priority: charging/performance")
    ap.add_argument("--interval", type=float, default=1.0)
    ap.add_argument("--minutes", type=float, default=0,
                    help="monitor模式: 运行N分钟后自动退出 (0=不限)")
    ap.add_argument("--log", default="ec_monitor.csv")
    args = ap.parse_args()

    ec = EcChannel()

    if args.cmd == "status":
        cmd_status(ec)
    elif args.cmd == "monitor":
        cmd_monitor(ec, args.interval, args.log, args.minutes)
    elif args.cmd == "read":
        cmd_read(ec, int(args.arg, 16))
    elif args.cmd == "threshold":
        cmd_threshold(ec, int(args.arg))
    elif args.cmd == "profile":
        cmd_profile(ec, args.arg)
    elif args.cmd == "priority":
        cmd_priority(ec, args.arg)


if __name__ == "__main__":
    main()
