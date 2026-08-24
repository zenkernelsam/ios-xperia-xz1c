#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
pd_mitm_tool.py - USB-PD 中间人上位机工具（模拟模式 + 串口模式）

架构:
    [充电器] --CC--> [MITM板(FUSB302/RP2040)] --CC--> [笔记本]
             |<---------------VBUS 直通--------------->|

MITM 板对上游扮演 Sink（读 PDO、发 Request），对下游扮演 Source（广播
改写过的 PDO）。本脚本运行在 PC 上，通过串口与 MITM 板固件交互。

两种运行方式:
  1. --simulate   无硬件演示：完整走一遍 Sink→Source 协议状态机，
                  展示如何"读PDO → 改写 → 重播给下游"
  2. --port COMx  连接真实 MITM 板（固件侧需实现下述简单文本协议）

板端固件协议 (115200 8N1, 行式):
  <CAPS?                PC -> 板: 查询上游充电器的 PDO 列表
  >REQ <idx> <ma>       PC -> 板: 向上游请求第 idx 个 PDO @ ma
  <CAPS <mv>,<ma>;...   板 -> PC: 上游充电器实际广播的 PDO
  <STAT <vbus_mv> <ibus_ma>   板 -> PC: 周期性遥测
  <EVNT <text>          板 -> PC: 事件(如 GoodCRC 失败/HardReset)
"""

import argparse
import sys
import time

# ============================================================
# PD 控制消息 / 数据消息类型 (SOP, USB PD 3.x)
# ============================================================
CTRL_TYPE = {
    0x01: "GoodCRC", 0x02: "Accept", 0x03: "Reject",
    0x04: "PS_RDY", 0x05: "Get_Source_Cap", 0x09: "Soft_Reset",
    0x12: "Not_Supported", 0x06: "Get_Sink_Cap", 0x10: "EPR_Mode",
}

DATA_TYPE = {
    0x01: "Source_Capabilities",
    0x02: "Request",
    0x04: "Sink_Capabilities",
    0x08: "Vendor_Defined (VDM)",
}

# ============================================================
# 报文语义层 —— 真实硬件上 BMC 编码由 FUSB302/RP2040 PHY 完成,
# 这里只做 PDO/RDO 的编解码。
# ============================================================

def parse_source_caps(raw_u32s):
    """解析 Source_Capabilities 消息中的 32bit PDO 数组。"""
    caps = []
    for i, w in enumerate(raw_u32s):
        supply_type = (w >> 30) & 0b11      # 00=Fixed 01=Battery 10=Variable 11=APDO
        if supply_type == 0:                # Fixed Supply PDO
            caps.append({
                "index": i + 1,
                "type": "FIXED",
                "mv": ((w >> 10) & 0x3FF) * 50,   # 单位 50mV
                "ma": (w & 0x3FF) * 10,           # 单位 10mA
            })
        elif supply_type == 3:              # Augmented PDO
            apdo_type = (w >> 28) & 0b11    # 00 = SPR PPS
            if apdo_type == 0:
                caps.append({
                    "index": i + 1,
                    "type": "PPS",
                    "min_mv": ((w >> 8) & 0xFF) * 100,
                    "max_mv": ((w >> 17) & 0xFF) * 100,
                    "ma": (w & 0x7F) * 50,
                })
    return caps


def encode_request_rdo(pdo_index_1based, requested_ma):
    """构造 Request 数据消息的 RDO (Fixed supply 布局, 简化版)。"""
    rdo = 0
    rdo |= (pdo_index_1based - 1) << 28     # Object Position
    rdo |= 1 << 27                          # No_USB_Suspend
    rdo |= (requested_ma // 10) << 10       # Max Operating Current (10mA)
    rdo |= (requested_ma // 10) << 0        # Operating Current (10mA)
    return rdo


# ============================================================
# 模拟充电器 (上游 Source) —— 用于 --simulate 模式
# ============================================================
class FakeCharger:
    """模拟典型 65W GaN 充电器：5V/9V/12V/15V/20V 固定档 + 过热降档。"""

    def __init__(self):
        self.pdos = [
            {"index": 1, "type": "FIXED", "mv": 5000,  "ma": 3000},
            {"index": 2, "type": "FIXED", "mv": 9000,  "ma": 3000},
            {"index": 3, "type": "FIXED", "mv": 12000, "ma": 3000},
            {"index": 4, "type": "FIXED", "mv": 15000, "ma": 3000},
            {"index": 5, "type": "FIXED", "mv": 20000, "ma": 3250},
        ]
        self.temp_c = 25.0
        self.contracted = None          # (mv, ma) or None

    def advertise_caps(self):
        return [dict(p) for p in self.pdos]

    def request(self, pdo_idx, ma):
        pdo = next((p for p in self.pdos if p["index"] == pdo_idx), None)
        if pdo is None:
            return ("Reject", f"object position {pdo_idx} not advertised")
        if ma > pdo["ma"]:
            return ("Reject", f"{ma}mA exceeds advertised {pdo['ma']}mA")
        self.contracted = (pdo["mv"], ma)
        return ("Accept", f"{pdo['mv']}mV @ {ma}mA")

    def tick(self, load_w):
        """每 tick 模拟发热；超过 OTP 阈值回落 vSafe5V（复现你的现象）。"""
        load = load_w if self.contracted else 1
        self.temp_c += (load - 20) * 0.02
        if self.temp_c >= 85.0:
            self.contracted = (5000, 500)
            return f"OTP TRIP! temp={self.temp_c:.1f}C -> fallback vSafe5V/0.5A"
        return f"temp={self.temp_c:.1f}C normal, contract={self.contracted}"


# ============================================================
# Transport 层
# ============================================================
class SimTransport:
    name = "SIMULATION"

    def __init__(self):
        self.charger = FakeCharger()

    def get_source_caps(self):
        return self.charger.advertise_caps()

    def request(self, idx, ma):
        return self.charger.request(idx, ma)


class SerialTransport:
    """连接真实 MITM 板的传输层（板端固件需实现行协议）。"""
    name = "SERIAL"

    def __init__(self, port, baud=115200):
        try:
            import serial
        except ImportError:
            sys.exit("需要 pyserial: pip install pyserial")
        self.ser = serial.Serial(port, baud, timeout=2)

    def _cmd(self, line):
        self.ser.write((line + "\n").encode())
        resp = self.ser.readline().decode(errors="replace").strip()
        return resp

    def get_source_caps(self):
        raw = self._cmd("<CAPS?")
        body = raw.split(" ", 1)[1] if " " in raw else ""
        out = []
        for i, pair in enumerate(body.split(";")):
            if not pair:
                continue
            mv_s, ma_s = pair.split(",")
            out.append({"index": i + 1, "type": "FIXED", "mv": int(mv_s), "ma": int(ma_s)})
        return out

    def request(self, idx, ma):
        resp = self._cmd(f">REQ {idx} {ma}")
        parts = resp.split(": ", 1)
        status = parts[0].lstrip("<>").strip() or "Unknown"
        detail = parts[1] if len(parts) > 1 else ""
        return (status, detail)


# ============================================================
# MITM 主逻辑
# ============================================================
class PdMitm:
    def __init__(self, transport):
        self.transport = transport
        self.upstream_caps = []      # 充电器原始 PDO
        self.downstream_caps = []    # 我们将广播给笔记本的（可能改写过）PDO
        self.policy = "passthrough"  # passthrough | clamp | deny
        self.clamp_v = 15000         # clamp 模式的电压上限 (mV)

    # ---- 对上游（扮演 Sink）----
    def discover_upstream(self):
        print("[*] Phase 1: 作为 Sink 获取上游 Source_Capabilities ...")
        self.upstream_caps = self.transport.get_source_caps()
        for c in self.upstream_caps:
            if c["type"] == "PPS":
                print(f"    PDO#{c['index']}: PPS  {c['min_mv']}-{c['max_mv']}mV / {c['ma']}mA")
            else:
                print(f"    PDO#{c['index']}: {c['type']:6} {c['mv']}mV / {c['ma']}mA")
        return self.upstream_caps

    def request_upstream(self, idx, ma):
        print(f"[>] Request upstream PDO#{idx} @ {ma}mA")
        status, detail = self.transport.request(idx, ma)
        print(f"[<] {status}: {detail}")
        return status.lower().startswith("accept")

    # ---- 对下游（扮演 Source）----
    def build_downstream_caps(self):
        if self.policy == "deny":
            # 只保留 5V 档 => 相当于"禁止快充"
            self.downstream_caps = [p for p in self.upstream_caps if p.get("mv") == 5000]
        elif self.policy == "clamp":
            self.downstream_caps = [p for p in self.upstream_caps
                                    if p.get("type") == "FIXED" and p.get("mv", 0) <= self.clamp_v]
        else:
            self.downstream_caps = list(self.upstream_caps)

        # clamp 时重排 Object Position（PD 要求连续编号）
        if self.policy != "passthrough":
            for new_idx, c in enumerate(self.downstream_caps, start=1):
                c["orig_index"] = c["index"]
                c["index"] = new_idx
        return self.downstream_caps

    def run_discovery_cycle(self):
        self.discover_upstream()
        ds = self.build_downstream_caps()
        print(f"[*] Phase 2: 策略={self.policy}, 将向下游笔记本广播:")
        for c in ds:
            tag = f" (原PDO#{c['orig_index']})" if "orig_index" in c else ""
            print(f"    PDO#{c['index']}: {c['type']:6} {c['mv']}mV / {c['ma']}mA{tag}")
        if not ds:
            print("    !! 无可广播档位，下游将只能走 5V 默认 USB 供电")
        return ds


def main():
    ap = argparse.ArgumentParser(description="USB-PD MITM host tool")
    ap.add_argument("--simulate", action="store_true", help="无硬件模拟演示")
    ap.add_argument("--port", help="真实硬件串口, 例如 COM5")
    ap.add_argument("--policy", choices=["passthrough", "clamp", "deny"], default="passthrough")
    ap.add_argument("--clamp-v", type=int, default=15000,
                    help="clamp 模式允许的最高电压/mV (默认 15000)")
    args = ap.parse_args()

    if args.port:
        transport = SerialTransport(args.port)
    else:
        transport = SimTransport()
        print("[i] 未指定 --port, 进入模拟模式\n")

    m = PdMitm(transport)
    m.policy = args.policy
    m.clamp_v = args.clamp_v
    m.run_discovery_cycle()

    # 演示一次完整的合同协商 + 过热降档复现
    if isinstance(transport, SimTransport):
        best_fixed = max(
            (c for c in m.downstream_caps if c["type"] == "FIXED"),
            key=lambda c: c["mv"], default=None,
        )
        if best_fixed:
            print("\n[*] Phase 3: 演示向上游请求最高固定档并模拟发热 ...")
            ok = m.request_upstream(best_fixed["index"], min(3000, best_fixed["ma"]))
            chg = transport.charger
            for step in range(8):
                print(f"    tick{step}: {chg.tick(60 if ok else 5)}")
                time.sleep(0.25)


if __name__ == "__main__":
    main()
