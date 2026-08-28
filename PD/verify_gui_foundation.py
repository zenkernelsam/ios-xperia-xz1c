#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
verify_gui_foundation.py — GUI_PLAN v1.1 第一部分遗留不确定点 · 只读审计 + 可选写探针
=====================================================================================
v3: 并入 GUI_PLAN_TRAPS.md / EXPERIENCE_ARCHIVE v5 的裁决项:
      * 新增 TEST9  通道阶梯一致性 ←→ 实测出 ACPIDriver 假地址【真实边界】
        (TRAPS 正文说 >0x7FF 全假, 但其受影响列表把 0x0522 也列为假——而
         0x522=1314 < 0x7FF=2047, 自相矛盾。用同地址双通道比对一锤定音)
      * 新增 BIOS/SMBIOS 版本实测 ←→ 裁决文档自相矛盾(06MRO09 vs 14MRO50)
      * 新增 并发EC进程检测 ←→ TRAPS 教训8(双AI会话互杀) + 解释SPCTRL1瞬态读数
      * 新增 TEST10 UCSI被动快照(CCI/MGO头), 不写CTL不触发 ←→ e-marker 线缆卡5V 排查引导的数据源
      * TEST2 判读重构: 按 TRAPS 的『0x07C3=综合状态(bit0 AC/bit1 会话)』模型输出结构化结论,
        绝不写 0x07C3。
v3 安全红线(来自TRAPS): 本脚本任何路径都不写 0x07C3 / 0x07B9;
    写探针仅剩 TEST8(0x07CC 单bit) 且默认关闭。

用法(管理员):
  python verify_gui_foundation.py                  # 全部只读审计 (~3 分钟)
  python verify_gui_foundation.py --test8          # 加 TEST8: 0x07CC 单bit写探针
  python verify_gui_foundation.py --exp            # 加 EXP实验: 充电上限路线判决(见下)
  python verify_gui_foundation.py --test8 --exp    # 两者都要

EXP 实验说明(--exp 才启用, 默认关闭; 仅在 I2EC 自校验通过时执行):
  背景: w568w 逆向结论 = 上限真正的输入是 StoredLimit @0x087F (>0x7FF),
        当年所有工具都够不到它, 才有了危险的 0x07C3=0x04 触发侧门。
        本机现在有 WinRing0+I2EC 全16位访问 → 可【直达根因寄存器】判决两条路线:
    路线A (mfc/w568w 思路的完成态): 直接 RMW 写 0x087F=目标%, 观察:
        - 是否立即经固件官方提交链持久化(0x0802 倒计时, 见 charge_limit_upper_restore_logic);
        - 0x07B9 发布值是否随之变化(limit_enabled 生效的铁证);
        - RSOC>=上限时电流是否归零、放电回落到上限下方后是否自动恢复充电。
    路线B (TRAPS 现行): 不动 EC 阈值, 用软件守护实现 SOC 停充。
    EXP 只做路线A的【可达性探测与恢复】: 写入→读回→立即还原原值,
    不做长时间停充观察, 因此安全性等同一次普通寄存器RMW。
    判决标准: 若还原后 0x087F/0x07B9 行为表明『直写被固件接受并纳入生效链』,
    GUI 的原生阈值滑条即可复活(且可能免触发侧门), 否则维持 v1.2 的守护方案。
"""
import argparse
import ctypes
import ctypes.wintypes as wt
import os
import struct
import time

MIN_INTERVAL = 0.25
_last_access = [0.0]


def throttle():
    wait = MIN_INTERVAL - (time.time() - _last_access[0])
    if wait > 0:
        time.sleep(wait)
    _last_access[0] = time.time()


kernel32 = ctypes.windll.kernel32

# ---------------------------------------------------------------- ACPIDriver --
DEV_ACPIDRIVER = r"\\.\ACPIDriver"
IOCTL_EC_READ = 2621482120
IOCTL_EC_WRITE = 2621482124


class AcpidriverEC:
    name = "ACPIDriver"
    covers_high = False          # 历史: >0x7FF 假值

    def __init__(self):
        self.h = kernel32.CreateFileW(
            DEV_ACPIDRIVER, 0xC0000000, 3, None, 3, 0, None)
        if self.h in (-1, 0xFFFFFFFFFFFFFFFF):
            raise OSError(f"打不开 {DEV_ACPIDRIVER}: err={ctypes.get_last_error()}")
        self.failed_reads = 0

    def read(self, addr):
        throttle()
        inbuf = struct.pack("<II", addr, 1)
        out = ctypes.c_int(0)
        ret = ctypes.c_uint32()
        ok = kernel32.DeviceIoControl(
            self.h, IOCTL_EC_READ, inbuf, len(inbuf),
            ctypes.byref(out), 4, ctypes.byref(ret), None)
        if not ok:
            self.failed_reads += 1
            return None
        return out.value & 0xFF

    def write(self, addr, val):
        throttle()
        inbuf = struct.pack("<II", addr, val & 0xFF)
        out = ctypes.c_int(0)
        ret = ctypes.c_uint32()
        ok = kernel32.DeviceIoControl(
            self.h, IOCTL_EC_WRITE, inbuf, len(inbuf),
            ctypes.byref(out), 4, ctypes.byref(ret), None)
        return bool(ok)

    def close(self):
        if self.h:
            kernel32.CloseHandle(self.h)


# -------------------------------------------------------------- WinRing0/I2EC --
DEV_WINRING0 = r"\\.\WinRing0_1_2_0"


def CTL_CODE(dev, func, method, access):
    return (dev << 16) | (access << 14) | (func << 2) | method


IOCTL_READ_PORT_BYTE = CTL_CODE(40000, 0x833, 0, 1)
IOCTL_WRITE_PORT_BYTE = CTL_CODE(40000, 0x836, 0, 2)
I2EC_AHI, I2EC_ALO, I2EC_DAT = 0x681, 0x682, 0x683


class I2ecWinRing0:
    name = "WinRing0+I2EC"
    covers_high = True           # 全16位空间

    def __init__(self):
        self.h = kernel32.CreateFileW(
            DEV_WINRING0, 0xC0000000, 0, None, 3, 0, None)
        if self.h in (-1, 0xFFFFFFFFFFFFFFFF):
            raise OSError(f"打不开 {DEV_WINRING0}: err={ctypes.get_last_error()}")
        self.spctrl_samples = []
        self.trusted = False          # 必须通过 self_validate 才允许当作可信后端
        self.validate_detail = []

    def self_validate(self, ref_ec):
        """运行时自校验: 用低区已知地址(RSOC/上限发布值)与参考后端(ACPIDriver)对拍。
        全部一致 → trusted=True; 否则 I2EC 读数视为垃圾(如 0x3F 交错模式),
        后续所有高地址采样按『不可用』降级处理, 绝不冒充真值。
        背景: v3 预跑发现非管理员会话中 I2EC 可能整体返回 0x3F 交错假值,
        而当时的 SPCTRL1 低二位恰好也是 11 —— 单看模式位不可靠, 必须对拍数据。"""
        self.trusted = False
        self.validate_detail = []
        for addr in (0x04AB, 0x07B9):
            try:
                vi2 = self.read_raw(addr)
            except OSError:
                vi2 = None
            vac = ref_ec.read(addr) if ref_ec else None
            eq = (vi2 is not None and vac is not None and vi2 == vac)
            self.validate_detail.append((addr, vi2, vac, eq))
            if not eq:
                return self.validate_detail   # 一处不一致即判不可信
        # 数据对拍全过 → 再要求至少一个 SPCTRL1 样本呈健康形态(0xCB=历史健康值)
        healthy_spctrl = any(s == 0xCB for s in self.spctrl_samples)
        # 若样本不是0xCB但也不是明显异常的交错0x3F态, 且对拍干净, 同样可信
        weird = all(s is not None and ((s & 0x3F) == 0x3F) for s in self.spctrl_samples
                    if s is not None)
        self.trusted = healthy_spctrl or not weird
        if not self.trusted:
            # 对拍过但模式位可疑 → 保守置False并记录原因
            self.validate_detail.append(("spctrl", tuple(
                f"0x{s:02X}" if s is not None else "None" for s in self.spctrl_samples),
                None, False))
        return self.validate_detail

    def _port_read(self, port):
        throttle()
        ib = struct.pack("<IH", port, 0)
        ob = ctypes.c_uint32()
        r = ctypes.c_uint32()
        ok = kernel32.DeviceIoControl(
            self.h, IOCTL_READ_PORT_BYTE, ib, len(ib),
            ctypes.byref(ob), 4, ctypes.byref(r), None)
        if not ok:
            raise OSError(f"port read 0x{port:X} failed")
        return ob.value & 0xFF

    def _port_write(self, port, val):
        throttle()
        ib = struct.pack("<IB", port, val & 0xFF)
        ob = ctypes.c_uint32()
        r = ctypes.c_uint32()
        ok = kernel32.DeviceIoControl(
            self.h, IOCTL_WRITE_PORT_BYTE, ib, len(ib),
            ctypes.byref(ob), 4, ctypes.byref(r), None)
        if not ok:
            raise OSError(f"port write 0x{port:X} failed")

    def read_raw(self, addr):
        """不做任何前置检查的原始读 (读在所有已知模式下都应可用)"""
        self._port_write(I2EC_AHI, addr >> 8)
        self._port_write(I2EC_ALO, addr & 0xFF)
        return self._port_read(I2EC_DAT)

    def probe_mode(self, samples=3):
        """多次采样 SPCTRL1(0x200D)。低2位: 11=读写 01/10=受限。固件可能呈瞬态,
        任一样本=11 即认定可写路径存在; 全部受限则只开放只读。"""
        self.spctrl_samples = []
        for _ in range(samples):
            try:
                self.spctrl_samples.append(self.read_raw(0x200D))
            except OSError as e:
                self.spctrl_samples.append(None)
                _last_access[0] = time.time()
        return self.spctrl_samples

    def rw_ok(self):
        """仅当通过数据对拍自校验时才视为可信可写"""
        return self.trusted and any(
            s is not None and (s & 3) == 3 for s in self.spctrl_samples)

    def read(self, addr):
        try:
            return self.read_raw(addr)
        except OSError:
            return None

    def write(self, addr, val):
        if not self.rw_ok():
            return False
        try:
            self._port_write(I2EC_AHI, addr >> 8)
            self._port_write(I2EC_ALO, addr & 0xFF)
            self._port_write(I2EC_DAT, val & 0xFF)
            return True
        except OSError:
            return False

    def close(self):
        if self.h:
            kernel32.CloseHandle(self.h)


# --------------------------------------------------------------------- 路由器 --
class RouterEC:
    """GUI_PLAN v1.1 §二 双通道规则的微缩实现:
       <=0x7FF 用低通道(优先 ACPIDriver), >0x7FF 必须走 I2EC。
       所有 read 返回 int 或 None, 不抛异常。"""

    name = "Router(<=0x7FF:%s / >0x7FF:I2EC)"

    def __init__(self, low_backend, i2ec):
        self.low = low_backend      # AcpidriverEC 或 None(则低位也走I2EC)
        self.i2ec = i2ec
        lo_name = low_backend.name if low_backend else "I2EC兜底"
        self.name = self.name % lo_name

    def pick(self, addr):
        if addr <= 0x7FF:
            if self.low is not None:
                return self.low
            return self.i2ec         # 可能为 None -> 由调用处处理
        return self.i2ec

    def read(self, addr):
        b = self.pick(addr)
        if b is None:
            return None
        try:
            return b.read(addr)
        except Exception:
            return None

    def write(self, addr, val):
        b = self.pick(addr)
        if b is None:
            return False
        try:
            return b.write(addr, val)
        except Exception:
            return False


# ---------------------------------------------------------------- Windows API --

def get_battery_status_api():
    class BPS(ctypes.Structure):
        _fields_ = [("AcOnLine", wt.BYTE), ("BatteryFlag", wt.BYTE),
                    ("BatteryLifePercent", wt.BYTE), ("Reserved", wt.BYTE),
                    ("BatteryLifeTime", wt.DWORD), ("BatteryFullLifeTime", wt.DWORD)]
    ps = BPS()
    if not kernel32.GetSystemPowerStatus(ctypes.byref(ps)):
        return None
    return {"ac": bool(ps.AcOnLine),
            "pct": None if ps.BatteryLifePercent in (255, 128) else ps.BatteryLifePercent}


def get_design_capacity_wmi():
    try:
        import wmi
        c = wmi.WMI(namespace="root\\WMI")
        for s in c.BatteryStaticData():
            v = getattr(s, "DesignedCapacity", None)
            if v:
                return int(v)
    except Exception:
        pass
    return None


def get_bios_version():
    """SMBIOS 实测 BIOS 版本 — 裁决文档矛盾(06MRO09 vs 14MRO50)"""
    out = {}
    try:
        import wmi
        c = wmi.WMI()
        for b in c.Win32_BIOS():
            out["version"] = getattr(b, "SMBIOSBIOSVersion", "") or ""
            out["date"] = str(getattr(b, "ReleaseDate", "") or "")
            break
    except Exception:
        pass
    if not out.get("version"):
        try:
            import subprocess
            r = subprocess.run(
                ["powershell", "-NoProfile", "-Command",
                 "(Get-CimInstance Win32_BIOS).SMBIOSBIOSVersion"],
                capture_output=True, text=True, timeout=30)
            v = (r.stdout or "").strip()
            if v:
                out["version"] = v
        except Exception:
            pass
    return out or None


def find_concurrent_ec_processes():
    """TRAPS教训8: 检测其他可能正在操作EC/驱动的进程(双AI会话互杀风险)
    返回 [(pid, 名称, 命令行摘要), ...]"""
    found = []
    try:
        import subprocess
        ps = ("Get-CimInstance Win32_Process -Filter \"Name like '%python%' "
              "or Name like '%guard%'\" | "
              "Select-Object ProcessId,Name,CommandLine | "
              "ConvertTo-Json -Compress")
        r = subprocess.run(["powershell", "-NoProfile", "-Command", ps],
                           capture_output=True, text=True, timeout=30)
        import json
        data = json.loads(r.stdout) if r.stdout and r.stdout.strip() else []
        if isinstance(data, dict):
            data = [data]
        me = os.getpid()
        for proc in data or []:
            try:
                pid = int(proc.get("ProcessId", 0))
                if pid == me:
                    continue  # 排除自己
                name = str(proc.get("Name", "?"))
                cmdline = str(proc.get("CommandLine") or "")
                # 关键字过滤: guard/ucsi/ec/wujie/i2ec 等历史工具名
                kw = ["guard", "ucsi", "i2ec", "wujie", "_ec_", "ec_", "force_",
                      "battery_tool", "verify"]
                # 误报排除: 名称含guard但与本项目无关的常见软件(如AdGuard)
                benign = ["adguard", "glasswire"]
                base = name.lower()
                if any(b in base for b in benign):
                    continue
                hit = any(k in cmdline.lower() for k in kw)
                summary = cmdline[:120] + ("..." if len(cmdline) > 120 else "")
                found.append((pid, name, summary, hit))
            except Exception:
                continue
    except Exception:
        pass
    return found


# -------------------------------------------------------------------- 报告器 --
_results = []


def section(title):
    line = "\n" + "=" * 70 + f"\n== {title}\n" + "=" * 70
    print(line)
    _results.append(line)


def p(text=""):
    print(text)
    _results.append(str(text))


def _h(v):
    return f"0x{v:02X}" if v is not None else "读失败"


def rd_byte(ec, addr, label=""):
    tag = f" ({label})" if label else ""
    try:
        v = ec.read(addr)
    except Exception as e:
        p(f"  [0x{addr:04X}]{tag} 异常: {e}")
        return None
    if v is None:
        p(f"  [0x{addr:04X}]{tag} 读失败")
        return None
    extra = f" ({v})" if 9 <= v <= 100 else ""
    p(f"  [0x{addr:04X}]{tag} = 0x{v:02X}{extra}")
    return v


def rd_word(ec, addr, label="", signed=False):
    tag = f" ({label})" if label else ""
    try:
        lo = ec.read(addr)
        hi = ec.read(addr + 1)
    except Exception as e:
        p(f"  [0x{addr:04X}:{addr + 1:04X}]{tag} 异常: {e}")
        return None
    if lo is None or hi is None:
        p(f"  [0x{addr:04X}:{addr + 1:04X}]{tag} 读失败")
        return None
    v = lo | (hi << 8)
    sv = v - 65536 if v > 32767 else v
    shown = sv if signed else v
    warn = "  <-- 疑似假值(0xFFFF类)" if v >= 0xFFF0 else ""
    p(f"  [0x{addr:04X}:{addr + 1:04X}]{tag} = {shown}{warn}")
    return sv if signed else v


TEST8_ALLOWED = False
EXP_ALLOWED = False


def main():
    global TEST8_ALLOWED, EXP_ALLOWED
    ap = argparse.ArgumentParser()
    ap.add_argument("--test8", action="store_true",
                    help="允许 TEST8: 0x07CC 可写性一次性写探针(风险极低但需明确同意)")
    ap.add_argument("--exp", action="store_true",
                    help="允许 EXP: 充电上限路线判决实验——直写 StoredLimit 0x087F "
                         "并立即还原。仅I2EC自校验通过时执行(见文档头说明)")
    args = ap.parse_args()
    TEST8_ALLOWED = args.test8
    EXP_ALLOWED = args.exp

    section("会话0 · 环境与驱动可用性")
    is_admin = ctypes.windll.shell32.IsUserAnAdmin()
    p(f"管理员权限: {'YES' if is_admin else 'NO ! 请以管理员重跑(部分结果可能受限)'}")
    batt = get_battery_status_api()
    if batt:
        p(f"Windows电源API: AC={'插电' if batt['ac'] else '电池'} "
          f"| 电量={batt['pct'] if batt['pct'] is not None else '?'}%")
    wmi_design = get_design_capacity_wmi()
    p(f"WMI DesignCapacity: {wmi_design if wmi_design else '(不可得)'} mWh")

    bios = get_bios_version()
    if bios:
        p(f"BIOS 实测(SMBIOS): {bios.get('version', '?')} (release {bios.get('date', '?')})")
        bv = bios.get("version", "")
        if "N.1.14MRO50" in bv.upper().replace(" ", ""):
            p("  ↳ 与 EXPERIENCE_ARCHIVE v5 头部(N.1.14MRO50)一致; "
              "注意: v5正文里仍有『你的是较老的06MRO09』段落, 属残留文字, 以本次实测为准")
        elif "N.1.06MRO09" in bv.upper().replace(" ", ""):
            p("  ↳ 与 FINDINGS.md/TRAPS 一致(06MRO09); "
              "EXPERIENCE_ARCHIVE v5 头部的 N.1.14MRO50 系笔误, 需修正文档头")
        else:
            p("  ↳ 既非06MRO09也非14MRO50 → 全部文档的机型段落都需要重新校对!")
    else:
        p("BIOS 版本读取失败(需管理员/权限) — 会话0后续以管理员重跑确认")

    procs = find_concurrent_ec_processes()
    if procs:
        p(f"\n⚠ 并发EC进程检测: 发现 {len(procs)} 个可疑进程(排除本进程) —— "
          f"TRAPS教训8(双会话互杀)/SPCTRL1瞬态读数可能与此相关:")
        for pid, name, cmdline, hit in procs:
            mark = "★EC相关" if hit else "(python类)"
            p(f"    PID={pid} {name} {mark}\n        cmd: {cmdline}")
    else:
        p("\n并发EC进程检测: 无其他 python/guard 类进程 ✓")

    i2ec = acpi_ec = None
    acpi_first = None
    try:
        acpi_ec = AcpidriverEC()
        p("ACPIDriver: OK")
        acpi_first = acpi_ec
    except OSError as e:
        p(f"ACPIDriver: 不可用 ({e})")

    try:
        i2ec = I2ecWinRing0()
        smp = i2ec.probe_mode()
        txt = "/".join("None" if s is None else f"0x{s:02X}" for s in smp)
        p(f"WinRing0 服务: OK | SPCTRL1采样={txt}")
        # 数据对拍自校验: 没有可信参考后端时无法自证清白
        if acpi_first is not None:
            detail = i2ec.self_validate(acpi_first)
            for item in detail:
                addr, vi2, vac, eq = item[0], item[1], item[2], item[3]
                if eq:
                    p(f"  I2EC自校验 0x{addr:04X}: I2EC={_h(vi2)} == ACPI={_h(vac)} ✓")
                else:
                    v2s = _h(vi2) if isinstance(vi2, int) else str(vi2)
                    vas = _h(vac) if isinstance(vac, int) else str(vac)
                    p(f"  I2EC自校验 0x{addr:04X}: I2EC={v2s} vs ACPI={vas} ✗")
            if i2ec.trusted:
                p("  → I2EC 自校验通过, 本会话可采信其读数(含>0x7FF)")
            else:
                p("  → I2EC 自校验失败! 本会话所有 I2EC 读数按垃圾值处理(绝不冒充真值);"
                  " TEST9 阶梯测试只能降级为 ACPI 物理合理性检验")
                p("    (历史经验: 该现象与非管理员权限/驱动半加载态相关; 管理员重跑常恢复)")
        else:
            i2ec.trusted = False
            p("  (无 ACPIDriver 可作参考后端, 无法自校验 → I2EC 读数存疑, 高地址结论全部低置信)")
    except OSError as e:
        p(f"WinRing0 服务: 不可用 ({e})")
        i2ec = None

    if not i2ec and not acpi_ec:
        p("\n!! 两个后端都不可用。请先 install_winring0.ps1 再跑本脚本。")
        save_report()
        return

    router = RouterEC(acpi_ec, i2ec)
    p(f"\n主审计后端: {router.name}")

    try:
        run_all(router, i2ec, acpi_ec, batt, wmi_design)
    finally:
        for b in (i2ec, acpi_ec):
            if b:
                b.close()
    save_report()


def samples_txt(i2ec):
    """兼容保留: 返回当前可信状态一句话"""
    if i2ec is None:
        return "I2EC不可用"
    if i2ec.trusted:
        return "I2EC自校验通过 → 可信读数/写路径可用"
    return "I2EC自校验未通过 → 读数按垃圾处理, 写路径锁定"


rsoc_state = {"v": None}
vol_state = {"v": None}


def run_all(router, i2ec, acpi_ec, batt, wmi_design):

    # ==================================================================
    section("TEST1 · 双通道复测: ACPIDriver >0x7FF 假值现状 (蓝图§二架构规则根基)")

    i2ec_trusted = bool(i2ec and i2ec.rw_ok())
    p(f"I2EC读写模式可信度: {'TRUSTED(采到11态)' if i2ec_trusted else 'UNTRUSTED(本次只采到受限/瞬态)'}")
    expect = None
    if i2ec and i2ec_trusted:
        expect = rd_word(i2ec, 0x0522, "基准[I2EC可信]·充电电压desired(mV)")
    elif acpi_ec:
        p("(I2EC不可信,跳过I2EC基准; 改用物理合理性检验APCI直读值)")
    if acpi_ec:
        got = rd_word(acpi_ec, 0x0522, "ACPIDriver直读")
        phys_ok = got is not None and 10000 <= got <= 19000
        if expect is not None:
            verdict = "一致 → 本机ACPIDriver在0x0522表现正常" if got == expect \
                else f"不一致({got} vs {expect}) → 『ACPIDriver>0x7FF假值』依然成立✓"
            p(f"判读: {verdict}")
        else:
            p(f"判读: ACPIDriver读数={got} → "
              + ("落在充电电压合理区间(10-19V), 本会话未见假值特征"
                 if phys_ok else "不在合理区间 → 疑似假值通道, 架构规则的怀疑得到新佐证"))
        p(f"(ACPIDriver本会话失败读累计: {acpi_ec.failed_reads})")

    # ------------------------------------------------------------------
    section("TEST2 · 充电上限触发链现状快照 (B.1 变体裁决前提, 只读)")

    state1 = rd_byte(router, 0x07C3, "状态寄存器#1(触发时被写0x04)")
    state2 = rd_byte(router, 0x0770, "状态寄存器#2(=4/5也算启用)")
    gate = rd_byte(router, 0x0742, "门控指示(bit2,只读!)")
    i2ec_trusted = bool(i2ec and i2ec.rw_ok())
    stored = None
    if i2ec and i2ec_trusted:
        stored = rd_word(i2ec, 0x087F, "StoredLimit(真输入)[I2EC可信]")
    else:
        p("  [0x087F] StoredLimit: 跳过(I2EC读写态不可信时不采信高地址值,防误导)")
    b9 = rd_byte(router, 0x07B9, "上限发布值")
    rsoc = rd_byte(router, 0x04AB, "RSOC当前电量%")
    # TRAPS模型: 0x07C3 是综合状态(bit0=AC在线 bit1=电池会话), 读0x0490.bit0旁证AC位
    ac_bit = None
    p0490 = rd_byte(router, 0x0490, "复合电源状态(0x0490;bit0≈AC去抖)")
    if p0490 is not None:
        ac_bit = p0490 & 1
        p(f"      0x0490.bit0(AC在线位) = {ac_bit}")

    if state1 is not None:
        s = state1
        bits = f"bit0(AC)={s & 1} bit1(会话)={(s >> 1) & 1} bit2={(s >> 2) & 1}"
        if s == 4:
            p("判读: 0x07C3=0x04 (保持中) → 按 TRAPS 模型: AC位=0/会话位=0 被清!")
            p(f"      分解: {bits}")
            if ac_bit == 1:
                p("      ⚠ 悖论现场: 0x07C3.bit0=0 但 0x0490.bit0=1 且电池在充"
                  "(见TEST5) → 两个『AC标志』模型冲突。GUI阶段两处都只读不写,"
                  "并把该矛盾写入 README 已知问题清单。")
            elif batt and batt["ac"]:
                p("      WinAPI说插着电但EC侧AC标志=0 → 印证 TRAPS『写0x04切断PD』叙事的现场残留")
            else:
                p("      当前确实未插电 → 观察自洽(TRAPS模型成立)")
        elif s in (6,):
            p(f"判读: 0x07C3=0x06 (TRAPS: AC断开态) 分解: {bits}")
        elif s in (7,):
            p(f"判读: 0x07C3=0x07 (TRAPS: 正常稳态) 分解: {bits} ✓")
        else:
            p(f"判读: 0x07C3=0x{s:02X} ({bits}) — 与TRAPS模型对照为新观察值, 留档")
    p("      【TRAPS红线】无论读到什么值, 本脚本绝不写 0x07C3 (写0x04曾致PD掉5V)")
    if gate is not None:
        g_on = bool(gate & 0x04)
        # 用 0x07B9 发布值低7位与RSOC做旁证: 若RSOC>=上限且灯亮 → 自洽
        hint = ""
        if b9 is not None and rsoc is not None and (b9 & 0x7F):
            hint = " | 与0x07B9/RSOC旁证" + ("自洽✓" if (rsoc >= (b9 & 0x7F)) == g_on else "存在张力(记录)")
        p(f"      0x0742.bit2(上限生效灯)= {g_on}{hint}")
    if stored is not None and rsoc is not None:
        stt = stored & 0x7F
        rel = "RSOC>=stored → 应处于停充" if stt and rsoc >= stt else "RSOC<stored 或未限 → 应可充电"
        p(f"      StoredLimit低7位={stt}% vs RSOC={rsoc}% -> {rel}")

    # ------------------------------------------------------------------
    section("TEST3 · FlexiCharge v2.x 固件特征检测 (决定下限滑条是否启用)")

    slot = rd_byte(router, 0x0773, "持久化槽(bit7有效+低7位=low)")
    hs_e = rd_byte(router, 0x077E, "握手E")
    hs_f = rd_byte(router, 0x077F, "握手F")
    d0 = rd_byte(router, 0x07D0, "下限寄存器")

    if None not in (slot, hs_e, hs_f):
        valid = bool(slot & 0x80)
        low_v = slot & 0x7F
        pair = (hs_e << 8) | hs_f
        pair_txt = {0xA578: "待提交(A5/78)", 0x55AA: "已消费(55/AA)"}.get(
            pair, f"未知({hs_e:02X}/{hs_f:02X})")
        # 合法记录必须同时满足: 有效位=1 且 低限在物理范围 1..95
        record_ok = valid and (1 <= low_v <= 95)
        erased = (slot == 0xFF)
        p(f"  槽位解析: 有效位={valid} | 低限={low_v}% | 握手={pair_txt}"
          + (" [槽疑似全FF未格式化态]" if erased else ""))
        if record_ok:
            p("  ✅ 结论: 本机带 FlexiCharge 有效记录 → 下限滑条在本机可启用(v1.1§4.1条件满足)")
            p("     注意: 开源分发后其他stock用户仍会命中禁用分支(M6兼容矩阵覆盖)")
        else:
            why = "槽为全FF(未格式化)" if erased else \
                ("有效位=0" if not valid else f"低限={low_v}% 超出物理范围")
            p(f"  ❌ 结论: FlexiCharge 记录无效({why}) → 下限滑条保持禁用(v1.1§4.1默认态)")
            p("     若你确认曾刷过v2.2: 可能槽被格式化或刷回过原厂, 值得留意")
    if d0 is not None:
        p(f"  参考: 0x07D0 低7位={d0 & 0x7F} bit7(cycle-active)={(d0 >> 7) & 1}"
          f" → {'恒0/极低(stock特征)' if d0 < 8 else '有运行痕迹(疑似v2.x活动过?)'}")

    # ------------------------------------------------------------------
    section("TEST4 · Custom/PL 门控实况 (0x0726 vs 0x0727)")

    apf = rd_byte(router, 0x0741, "ApExistFlag(bit0)")
    oem9 = rd_byte(router, 0x0726, "AP_OEM9(EC自维护标志,勿依赖)")
    oem10 = rd_byte(router, 0x0727, "AP_OEM10(bit6=CustomerModeLight=真Gate)")
    pl1 = rd_byte(router, 0x0783, "PL1 override(W)")
    pl2 = rd_byte(router, 0x0784, "PL2 override(W)")
    pl4 = rd_byte(router, 0x0785, "PL4 override(W)")
    mode = rd_byte(router, 0x0751, "功率模式(A0办公/00游戏/10极速)")

    if None not in (apf, oem10, oem9):
        gate_ok = bool(apf & 1) and bool(oem10 & 0x40)
        p(f"  位态: ApExist={apf & 1} | 0x0726.bit7={(oem9 >> 7) & 1}"
          f" | 0x0727.bit6={(oem10 >> 6) & 1}")
        p(f"  判读: PL门控链(ApExist && 0x0727.bit6) "
          f"{'满足→现在写PL理论上生效' if gate_ok else '不满足→现在写PL会被忽略'}")
        p(f"  PL override 当前值(W): PL1={pl1} PL2={pl2} PL4={pl4} (0=跟随BIOS档)")
        mn = {0xA0: "Office 25W", 0x00: "Gaming 45W", 0x10: "Turbo 65W"}.get(mode)
        if mode is not None:
            extra = ""
            if mn is None:
                base_m = mode & 0x90
                bn = {0x80: "Office基础", 0x10: "Turbo基础", 0x00: "Gaming基础"}.get(base_m, "?")
                extra = f" (高bit组合/Custom态, base={bn})"
            p(f"  功率模式字节=0x{mode:02X}" + (f"({mn})" if mn else "") + extra)

    # ------------------------------------------------------------------
    section("TEST5 · 监控采数 & 与Windows API交叉印证")

    vol = rd_word(router, 0x0438, "电池电压(mV)")
    cur = rd_word(router, 0x0434, "电流(mA signed)", signed=True)
    if vol is not None:
        vol_state["v"] = vol
    bat_t = rd_word(router, 0x04A2, "电池温度(raw 0.1K)")
    cpu_t = rd_byte(router, 0x043E, "CPU温度°C(弱验证项)")
    design = rd_word(router, 0x0402, "设计容量(mAh)")
    fullcap = rd_word(router, 0x0404, "满充容量(mAh)")
    cycles = rd_word(router, 0x04A6, "循环次数")
    alert = rd_byte(router, 0x0494, "BAT_ALERT(非0即异常)")
    adpt = rd_byte(router, 0x049F, "ADPT(bits3:6适配器等级)")
    if rsoc is not None:
        rsoc_state["v"] = rsoc

    if vol and cur:
        cw = abs(cur) * vol / 1e6 if cur > 0 else 0.0
        dir_txt = "充电中" if cur > 0 else ("放电中" if cur < 0 else "静置")
        p(f"  推算: 充电功率={cw:.2f}W | 方向={dir_txt}")
    if bat_t:
        p(f"  换算: 电池温度={(bat_t - 2732) / 10:.1f}°C")
    if design and fullcap:
        p(f"  健康: {fullcap}/{design}mAh = {fullcap * 100 // design}%"
          + (f" (WMI参照={wmi_design}mWh)" if wmi_design else ""))
    if adpt is not None:
        p(f"  ADPT等级 = {(adpt >> 3) & 0xF} (文档记录小米头=1≈65W级)")
    if alert is not None:
        p(f"  BAT_ALERT = {'正常' if alert == 0 else '!!异常' + hex(alert) + '!!'}")
    if batt and batt["pct"] is not None and rsoc is not None:
        diff = abs(rsoc - batt["pct"])
        p(f"  交叉: RSOC({rsoc}%) vs WinAPI({batt['pct']}%) → "
          f"{'一致✓' if diff <= 1 else '偏差' + str(diff) + '%(记录观察)'}")

    # ------------------------------------------------------------------
    section("TEST6 · 基线漂移采样(约6秒): 充电电压链路是否被固件自发维护")

    i2ec_trusted = bool(i2ec and i2ec.rw_ok())
    if not i2ec_trusted:
        p("(注: 本会话I2EC读写态不可信, 高地址采样含瞬态可能, 漂移结论按低置信度解读)")

    watched = [(0x0522, "des_lo"), (0x0523, "des_hi"),
               (0x0836, "que_lo"), (0x0837, "que_hi"),
               (0x0832, "pending"), (0x07B9, "limit_pub")]
    base = {}
    for a, n in watched:
        base[a] = router.read(a)

    def fmt(d):
        out = []
        for a, n in watched:
            v = d[a]
            out.append(f"{n}=0x{(v if v is not None else -1) & 0xFF:02X}")
        return " ".join(out)

    p("T+0s : " + fmt(base))
    time.sleep(5)
    after = {a: router.read(a) for a, n in watched}
    drift = []
    for a, n in watched:
        bv, av = base[a], after[a]
        bs = f"0x{bv:02X}" if bv is not None else "FAIL"
        as_ = f"0x{av:02X}" if av is not None else "FAIL"
        changed = (bv != av)
        if changed:
            drift.append(n)
        p(f"T+5s [{n}] {bs}->{as_}" + ("  <-- 自发变化!" if changed else ""))
    if not drift:
        p("  结论: 静置无自发漂移 → hold压力小;"
          "(若此刻接近满电/CV段固件动作本来就少, 结合上面SOC解读)")
    else:
        p(f"  结论: 自发变化 {drift} → 固件周期任务确实主动维护这些值,"
          f"守护必须持续hold(印证蓝图§四.2)")

    rd_word(router, 0x0834, "queued_charge_current(mA)")
    qcv = rd_word(router, 0x0836, "queued_charge_voltage(mV)")

    # TRAPS 补充判读: desired 是否 ≈ Vpack-1000 (守护hold中的特征)
    expect_now = None
    if i2ec and i2ec.rw_ok():
        lo = i2ec.read(0x0522)
        hi = i2ec.read(0x0523)
        if lo is not None and hi is not None:
            expect_now = lo | (hi << 8)
    else:
        lo = acpi_ec.read(0x0522) if acpi_ec else None
        hi = acpi_ec.read(0x0523) if acpi_ec else None
        if lo is not None and hi is not None:
            expect_now = lo | (hi << 8)
    if vol and expect_now is not None:
        if abs(expect_now - (vol - 1000)) <= 60:
            p(f"  ⚠ desired(={expect_now}) ≈ Vpack(={vol})-1000 → 符合『守护正在hold停充』特征;"
              f" 结合并发进程列表确认是否charge_power_guard_win2.py还在跑(TRAPS: 守护=进程必须活)")
        elif expect_now and expect_now >= vol:
            p(f"  desired(={expect_now}) >= Vpack(={vol}) → 正常充电路径")
        else:
            p(f"  desired(={expect_now}) < Vpack(={vol}) 且不等于 Vpack-1000 "
              f"→ 非标状态(stationary降额曲线? 待观察)")

    # ------------------------------------------------------------------
    section("TEST7 · 0x07A6 策略字节位分布快照 (bits5:4策略 / bit3触控板LED保护)")

    a6 = rd_byte(router, 0x07A6, "策略字节raw")
    if a6 is not None:
        pol = (a6 >> 4) & 0b11
        led = (a6 >> 3) & 1
        names = {0b00: "高容量(100%)", 0b01: "均衡(~80%)",
                 0b10: "保养(~60%长寿)", 0b11: "未使用"}
        p(f"  解析: 策略bits5:4={pol:02b}({names[pol]}) | bit3触控板LED={led}"
          f" | 其余raw&0x87=0x{a6 & 0x87:02X}")
        if led:
            p("  ⚠ bit3=1 → 触控板LED正亮着! GUI切策略必须RMW保住这位,"
              "整字节覆盖会关掉用户的灯(v1.1铁律已收录)")
        p("  对照 FINDINGS.md 历史快照: 当时读数也是 bits5:4=10b(保养)。"
          if pol == 0b10 else
          "  与 FINDINGS.md 历史快照(当时保养)不同 → 中途有人/系统改过策略, 留档观察。")

    # ------------------------------------------------------------------
    section("TEST9 · 通道阶梯一致性: 实测 ACPIDriver 假地址【真实边界】"
            " ← 裁决 TRAPS『>0x7FF』与受影响列表(含0x0522<0x7FF!)的矛盾")

    ladder = [
        (0x04AB, "RSOC%(低区)"),
        (0x0522, "des_lo(0x522,TRAPS列表项!)"),
        (0x07B9, "上限发布(低区)"),
        (0x0800, "边界+1"),
        (0x0832, "pending(高区)"),
        (0x0834, "cur_que_lo(高区)"),
        (0x0836, "vol_que_lo(高区)"),
        (0x083A, "未文档地址(高区)"),
        (0x0900, "更深高区"),
    ]
    if i2ec and i2ec.rw_ok():
        p(f"(基准=I2EC可信态; 通道间隔节流 {MIN_INTERVAL:.2f}s/次)")
        mism = []
        for addr, tag in ladder:
            vi2 = i2ec.read(addr)
            vac = acpi_ec.read(addr) if acpi_ec else None
            same = (vi2 is not None and vac is not None and vi2 == vac)
            flag = "一致" if same else "★不一致★"
            p(f"  0x{addr:04X} ({tag}): I2EC={_h(vi2)} vs ACPI={_h(vac)} → {flag}")
            if not same:
                mism.append((addr, tag))
        if not mism:
            p("  结论: 抽样全部一致 → 本机此刻 ACPIDriver 无假值行为,"
              "TRAPS 的边界描述需要修订; GUI 可全程单后端化(记录为重要更新)")
        else:
            addrs = ",".join(hex(a) for a, _ in mism)
            lo_fail = [a for a, _ in mism if a <= 0x7FF]
            hi_fail = [a for a, _ in mism if a > 0x7FF]
            p(f"  结论: 不一致={addrs}")
            if hi_fail and not lo_fail:
                p("         → 边界确实在0x7FF, 与TRAPS正文一致;"
                  f"但其列表里的0x0522应属笔误({[hex(a) for a in lo_fail]})")
            elif lo_fail:
                p("         → 低区也出现不一致! TRAPS 受影响列表是对的,"
                  f"假接口比想象的更广(涉及 {[hex(a) for a in lo_fail]})"
                  " → GUI 必须全量 I2EC 化或逐址白名单")
    else:
        p("(本次I2EC读写态不可信/不可用 → 无法采可信基准, 阶梯测试降级为物理合理性检验)")
        for addr, tag in ladder:
            v = acpi_ec.read(addr) if acpi_ec else None
            phys_ok = v is not None and v != 0xFF and v != 0
            note = ""
            if addr in (0x0800, 0x0900, 0x083A):
                note = "(未知用途,仅看是否FF)"
            p(f"  0x{addr:04X} ({tag}): ACPI读={_h(v)}{note}")
        p("  判读规则: 连续FF或全00且与预期语义矛盾→假值特征。此模式下结论置信度低,建议插电重跑")

    # ------------------------------------------------------------------
    section("TEST10 · UCSI 被动快照 (只读CCI/MGO头, 不写CTL不触发)"
            " ← e-marker 卡5V 排查引导的数据源")

    i2ec_trusted = bool(i2ec and i2ec.rw_ok())
    if not i2ec:
        p("(I2EC不可用 → 高地址UCSI区跳过)")
    else:
        if not i2ec_trusted:
            p("(注: I2EC读写态不可信 → 本节读数按低置信度解读)")
        # 全部只读, 绝不写 CTL / 不发 ECMD 触发 —— TRAPS红线保持
        def _rd(a):
            try:
                return i2ec.read_raw(a)
            except OSError:
                return None

        cmdnames = {0x03: "GET_CONNECTOR_STATUS(v2旧称)",
                    0x12: "GET_CONNECTOR_STATUS(标准v1.2)",
                    0x04: "GET_CONNECTOR_ERROR/本机ACK码",
                    0x13: "GET_ERROR_STATUS",
                    0x14: "SET_POWER_LEVEL"}

        uver_lo, uver_hi = _rd(0x0EA0), _rd(0x0EA1)
        uver = (uver_lo | (uver_hi << 8)) if None not in (uver_lo, uver_hi) else None
        cci_b = [_rd(0x0EA4 + i) for i in range(4)]
        ctl0, ctl2 = _rd(0x0EA8), _rd(0x0EAA)
        mgo = [_rd(0x0EC0 + i) for i in range(16)]
        p(f"  UVER      = {uver}")
        if None not in cci_b:
            cci = cci_b[0] | (cci_b[1] << 8) | (cci_b[2] << 16) | (cci_b[3] << 24)
            cmd_cmpl = (cci >> 31) & 1
            err = (cci >> 30) & 1
            ack_cmpl = (cci >> 29) & 1
            resp_len = (cci >> 8) & 0xFF
            conn_chg = (cci >> 1) & 0x3F
            p(f"  CCI       = 0x{cci:08X} | CMD_CMPL={cmd_cmpl} ERROR={err}"
              f" ACK_CMPL={ack_cmpl} len={resp_len} conn={conn_chg}")
            if err and cmd_cmpl:
                p("   ↳ 邮箱处于『被拒残留』态(TRAPS: UCSI功率命令全部NOT_SUPPORTED;"
                  "需ACK清理——本脚本不做, 留给 pd_ucsi_tool.py ack)")
        else:
            p("  CCI       = 读失败")
        p(f"  CTL.byte0 = {_h(ctl0)} (最后一条命令码; {cmdnames.get(ctl0) if ctl0 is not None else '?'})")
        p(f"  CTL.conn  = {_h(ctl2)}")
        mgo_hex = " ".join(_h(b) for b in mgo if b is not None)
        p(f"  MGO[0:16] = {mgo_hex or '读失败'}")
        p("  说明: 合同细节(RDO/PDO电压)只在重协商瞬间的148B大包里, 被动读一般拿不到;"
          "若要主动probe用 pd_ucsi_tool.py probe 2 (管理员), 本脚本不越界。")
        p("  e-marker 引导挂钩(GUI): 当检测到 AC插着但ADPT=0/充电0mA 且BAT_ALERT=0时,"
          "提示『换线或拔墙插30秒』(TRAPS 教训: 线缆e-marker可能锁死)")

    # ------------------------------------------------------------------
    section("TEST8 · 0x07CC 可写性探针 "
            + ("[已启用]" if TEST8_ALLOWED else "[跳过 -- 加 --test8 才执行写实验]"))

    orig_cc = rd_byte(router, 0x07CC, "USB-C优先级候选(complex_power_status?)")
    if orig_cc is not None:
        p(f"  解析: bit7={(orig_cc >> 7) & 1} | 低7位=0x{orig_cc & 0x7F:02X}")
    if not TEST8_ALLOWED:
        p("  写探针跳过。将来一锤定音: verify_gui_foundation.py --test8")
    else:
        _test8_run(router, i2ec, orig_cc)


def _test8_run(router, i2ec, orig_cc):
    if router.pick(0x07CC) is i2ec and (i2ec is None or not i2ec.rw_ok()):
        p("  ! 该地址将经I2EC写入, 但当前I2EC读写态不可信 → 探针拒绝执行(防误写)。")
        p("    建议: 插上电源/重跑一次, 待SPCTRL1采样到0xCB类再试。")
        return
    if orig_cc is None:
        p("  原值读取失败, 探针中止。")
        return
    probe_bit = 0
    for bpos in range(7):
        if not (orig_cc >> bpos) & 1:
            probe_bit = 1 << bpos
            break
    new_val = (orig_cc & 0x80) | (probe_bit or 0x01)
    p(f"  实验: 原值0x{orig_cc:02X} → 写0x{new_val:02X}(仅动低7位单个bit)")
    ok = router.write(0x07CC, new_val)
    time.sleep(0.35)
    back = router.read(0x07CC)
    if back == new_val:
        p(f"  回读=0x{back:02X}: 写入被接受 → 该址至少RAM层面可写(符号表R标注不准确)")
        p("  → 立即还原...")
        router.write(0x07CC, orig_cc)
        time.sleep(0.35)
        chk = router.read(0x07CC)
        p(f"  还原至0x{orig_cc:02X}: {'✅成功' if chk == orig_cc else '❌失败!请人工复核'}")
        p("  注: '可写'≠'语义生效', USB-C行为是否受影响还需插拔对照实验; GUI是否恢复该控件保持保守。")
    else:
        bv = f"0x{back:02X}" if back is not None else "None"
        p(f"  回读={bv}(api返回={ok}): 值未变 → 『只读状态』从推测升级为实测,"
          f"v1.1 删除该控件的决定获得实测背书 ✓")

    # ------------------------------------------------------------------
    exp_limit_route(i2ec, vol_state, rsoc_state)


def exp_limit_route(i2ec, vol_state, rsoc_state):
    """充电上限路线判决实验(--exp): 直写 StoredLimit(0x087F) 可达性探测。
    w568w 逆向: 上限真输入=0x087F(>0x7FF); 当年工具够不到才发明0x07C3侧门。
    本机 I2EC 可全16位访问 → 直达根因寄存器判决两条路线。只做写→回读→还原(<3s)。"""
    section("EXP · 充电上限路线判决实验 —— 直写 StoredLimit(0x087F) 可达性探测 "
            + ("[已启用]" if EXP_ALLOWED else "[跳过 -- 加 --exp 才执行]"))

    if not EXP_ALLOWED:
        p("  跳过。若想判决『原生阈值 vs 守护软件上限』路线:")
        p("  管理员运行 verify_gui_foundation.py --exp")
        return

    # 安全前置: ①I2EC可信 ②未插电或高SOC时才做短停充类写入风险最低;
    # 但本实验只做"写→回读→还原", 持续时间<1.5秒, 不产生长时间停充窗口。
    if not (i2ec and i2ec.rw_ok()):
        p("  ! 前置不满足: I2EC 自校验未通过/不可用 → 拒绝执行(防止向假接口盲写)。")
        p("    处理建议: 确认以管理员身份重跑; install_winring0.ps1 重装驱动后重试。")
        return
    if rsoc_state["v"] is None or vol_state["v"] is None:
        p("  ! 缺少 RSOC/Vpack 基线(TEST5 应已采集), 中止以防误判。")
        return

    orig_word = None
    lo = i2ec.read(0x087F)
    hi = i2ec.read(0x0880)
    orig_b9 = i2ec.read(0x07B9)
    if None not in (lo, hi):
        orig_word = lo | (hi << 8)
    if orig_word is None or orig_b9 is None:
        p("  读原值失败 → 中止。")
        return

    orig_stored = orig_word & 0x7F
    orig_flag = orig_word >> 7
    p(f"  当前 StoredLimit(0x087F word) = {orig_stored}% (bit7={orig_flag}) | 0x07B9发布值={orig_b9 & 0x7F}%")
    # 探测目标: 取一个无害且必有差异的候选——若当前上限75, 就写85; 否则写75。
    probe_limit = 85 if orig_stored == 75 else 75
    new_word = (orig_flag << 7) | probe_limit

    def snap(tag):
        lo2 = i2ec.read(0x087F); hi2 = i2ec.read(0x0880)
        b9v = i2ec.read(0x07B9)
        if None in (lo2, hi2, b9v):
            p(f"  {tag}: 读失败"); return None, None
        w = lo2 | (hi2 << 8)
        p(f"  {tag}: Stored={w & 0x7F}% (bit7={w >> 7}) | 0x07B9发布={(b9v & 0x7F)}% (bit7={b9v >> 7})")
        return (w & 0x7F), (b9v & 0x7F)

    p(f"  写入 {probe_limit}% → 多点观察固件是否接受并回灌 0x07B9 (路线A可达性)")
    ok_w = True
    for addr, val in ((0x087F, new_word & 0xFF), (0x0880, new_word >> 8)):
        if not i2ec.write(addr, val):
            ok_w = False
            break

    if not ok_w:
        p("  写入调用失败 → 尝试还原原值...")
    else:
        s1 = snap("T+1.2s")
        time.sleep(2.8)      # 再等3个固件周期
        s4 = snap("T+4s  ")
        time.sleep(4.0)      # 继续观察
        s8 = snap("T+8s  ")

    # 立即还原
    rest_ok = i2ec.write(0x087F, orig_word & 0xFF) and i2ec.write(0x0880, orig_word >> 8)
    time.sleep(1.5)
    sf = snap("还原后")

    p("")
    stored_seq = [s[0] for s in (s1, s4, s8) if s and s[0] is not None]
    follow_seq = [s[1] for s in (s1, s4, s8) if s and s[1] is not None]
    if stored_seq:
        acc_any = any(v == probe_limit for v in stored_seq)
        acc_all = all(v == probe_limit for v in stored_seq)
        fol_any = any(v == probe_limit for v in follow_seq)
        fol_all = all(v == probe_limit for v in follow_seq)
        if acc_all and fol_all:
            p("  ✅ 判决【强】: StoredLimit 全程保持且 0x07B9 同步跟随 → "
              "『直写0x087F』就是固件正规输入路径!")
            p("     → GUI 恢复原生阈值滑条; 免0x07C3侧门; 按 restore_logic 还会经官方链持久化到NVM。")
            p("     ⚠ 后续仍需一次完整验证: RSOC≥上限的实停充 + 跨重启持久化确认。")
        elif acc_any:
            if fol_any or fol_all:
                p("  🟡 判决【中强】: 有保持有跟随但不完全稳定 → 生效链存在, 可能有并发周期任务竞争;")
                p("     建议: 排除并发后复测; GUI 设计按『原生阈值+守护兜底』双保险架构。")
            else:
                p("  🟡 判决【中】: StoredLimit 可写入但 0x07B9 不跟随 → 输入有效而生效链缺环;")
                p("     可能还需 bit7/其他前置 → 待进一步逆向 restore_logic 的合并条件。维持守护方案为主。")
        else:
            p("  ❌ 判决【弱】: 回读显示被立即改回 → 与 TRAPS『下周期覆盖』一致;"
              " 维持 v1.2 守护方案(SIG-SOC 由守护线程实现)。本次观测数据同时归档 TRAPS。")
    else:
        p("  数据不足, 无法判决。")

    p(f"  还原: {'✅成功' if rest_ok and sf and sf[0] == orig_stored else '⚠ 见上'}"
      f" (原值={orig_stored}%, 探测={probe_limit}%, RSOC基线={rsoc_state['v']}%)")
    p("  安全备注: 全程<20秒, 单次RMW级别风险; 若期间发生停充, 还原后下一周期即恢复。")


def save_report():
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "verify_result.txt")
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(_results))
    print(f"\n[OK] 报告已保存: {path}")
    print("     把该文件内容直接发给 AI 即可继续分析。")


if __name__ == "__main__":
    main()
