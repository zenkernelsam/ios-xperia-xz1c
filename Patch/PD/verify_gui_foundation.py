#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
verify_gui_foundation.py — GUI_PLAN v1.1 第一部分遗留不确定点 · 只读审计 + 可选写探针
=====================================================================================
v2: 改为【按地址路由】架构 —— 正是 GUI_PLAN v1.1 §二 要求的双通道形态的微缩版:
      * 地址 <= 0x7FF  -> 优先 ACPIDriver(若可用)
      * 地址 >  0x7FF  -> 仅 WinRing0+I2EC 可达
    所有读操作不抛异常(失败打印为"读失败"), 单点故障不会中断整个审计。

安全性设计:
  * 除 TEST8 (0x07CC 探针, 默认跳过) 外全部只读。
  * EC 访问间隔强制 >=250ms, 全局节流器统一控制。
  * 结果写入 verify_result.txt。

用法(管理员):
  python verify_gui_foundation.py            # 全部只读审计 (~2 分钟)
  python verify_gui_foundation.py --test8    # 额外允许 TEST8 写探针(默认否)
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
        return any(s is not None and (s & 3) == 3 for s in self.spctrl_samples)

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


# -------------------------------------------------------------------- 报告器 --
_results = []


def section(title):
    line = "\n" + "=" * 70 + f"\n== {title}\n" + "=" * 70
    print(line)
    _results.append(line)


def p(text=""):
    print(text)
    _results.append(str(text))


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


def main():
    global TEST8_ALLOWED
    ap = argparse.ArgumentParser()
    ap.add_argument("--test8", action="store_true",
                    help="允许 TEST8: 0x07CC 可写性一次性写探针(风险极低但需明确同意)")
    args = ap.parse_args()
    TEST8_ALLOWED = args.test8

    section("会话0 · 环境与驱动可用性")
    is_admin = ctypes.windll.shell32.IsUserAnAdmin()
    p(f"管理员权限: {'YES' if is_admin else 'NO ! 请以管理员重跑(部分结果可能受限)'}")
    batt = get_battery_status_api()
    if batt:
        p(f"Windows电源API: AC={'插电' if batt['ac'] else '电池'} "
          f"| 电量={batt['pct'] if batt['pct'] is not None else '?'}%")
    wmi_design = get_design_capacity_wmi()
    p(f"WMI DesignCapacity: {wmi_design if wmi_design else '(不可得)'} mWh")

    i2ec = acpi_ec = None
    try:
        i2ec = I2ecWinRing0()
        smp = i2ec.probe_mode()
        txt = "/".join("None" if s is None else f"0x{s:02X}" for s in smp)
        p(f"WinRing0 服务: OK | SPCTRL1采样={txt} ({samples_txt(i2ec)})")
    except OSError as e:
        p(f"WinRing0 服务: 不可用 ({e})")
        i2ec = None

    try:
        acpi_ec = AcpidriverEC()
        p("ACPIDriver: OK")
    except OSError as e:
        p(f"ACPIDriver: 不可用 ({e})")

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
    if i2ec.rw_ok():
        return "检测到读写模式 → I2EC写路径可用"
    return "本次未采到读写态 → 只按可读使用(写测试将自动跳过)"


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

    if state1 == 4:
        p("判读: 0x07C3=0x04 仍在保持 ✓ (force_charge_stop 的效果还活着)")
    elif state1 is not None:
        tag = "属文档记录的本机常态值(platform-id说)" if state1 == 5 else "新观察值(留档)"
        p(f"判读: 0x07C3=0x{state1:02X}, 非0x04 → 触发已失效/曾被恢复({tag})")
        p("      → 印证蓝图§4.1『触发丢失自愈』必要性")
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
    bat_t = rd_word(router, 0x04A2, "电池温度(raw 0.1K)")
    cpu_t = rd_byte(router, 0x043E, "CPU温度°C(弱验证项)")
    design = rd_word(router, 0x0402, "设计容量(mAh)")
    fullcap = rd_word(router, 0x0404, "满充容量(mAh)")
    cycles = rd_word(router, 0x04A6, "循环次数")
    alert = rd_byte(router, 0x0494, "BAT_ALERT(非0即异常)")
    adpt = rd_byte(router, 0x049F, "ADPT(bits3:6适配器等级)")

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
    rd_word(router, 0x0836, "queued_charge_voltage(mV)")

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


def save_report():
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "verify_result.txt")
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(_results))
    print(f"\n[OK] 报告已保存: {path}")
    print("     把该文件内容直接发给 AI 即可继续分析。")


if __name__ == "__main__":
    main()
