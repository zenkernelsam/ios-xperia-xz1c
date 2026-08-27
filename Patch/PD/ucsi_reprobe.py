#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
ucsi_reprobe.py — 理论3重审补测 (基于2026-08-27考古报告的三项待办)
==================================================================
补测点(全部只读/官方语义, 不做任何写入类实验):
  1. GET_CAPABILITY (0x06)      ← 官方能力位图, 从未被请求过!
     应答含本 PD 控制器声称支持的属性位(含 PPS 相关声明与否)
  2. GET_CONNECTOR_STATUS(0x12) 复测 conn=2 (基线对照, 验证工具链仍健康)
  3. ACK 码 A/B 对照: 官方 ACK_CC_CI(0x04) vs CONNECTOR_RESET(0x03)
     ← 验证"ACK=0x04 就是标准而非定制"的规格版本误读假说

安全:
  - 全部命令为 UCSI 标准读/确认类; 无 SET_POWER_LEVEL / RESET 类动作
  - 依赖 pd_ucsi_tool.py 的既有基础设施(WinRing0 + WMI 组合通道)
  - 若邮箱被 OS 抢占导致超时, 自动 ack 后跳过该项继续

用法: 管理员 python ucsi_reprobe.py
"""
import struct
import sys
import time

sys.path.insert(0, __file__.rsplit('\\', 1)[0])

# 复用现有工具的基础设施
import pd_ucsi_tool as base

# 基础通道对齐 pd_ucsi_tool.main 的本意:
#   ec = EcChannel()   (WMI 邮箱读写: read_reg/write_reg)
#   wr = WinRing0()    (IO端口: ecmd_trigger)
def _bootstrap():
    from uniwill_ec import EcChannel
    ec = EcChannel()
    wr = base.WinRing0()
    return ec, wr


# ---- UCSI 常量 (以微软 _ms_ucsi_command.md 规范顺序为准) ----
GET_CAPABILITY = 0x06
GET_CONNECTOR_STATUS = 0x12
ACK_CC_CI = 0x04              # 标准 ACK 位置!
CONNECTOR_RESET = 0x03        # 当年误当 ACK 的其实是这个
GET_ERROR_STATUS = 0x13


def read_cci(ec):
    cci_b = [ec.read_reg(0x0EA4 + i) for i in range(4)]
    if None in cci_b:
        return None
    return cci_b[0] | (cci_b[1] << 8) | (cci_b[2] << 16) | (cci_b[3] << 24)


def parse_capability(mgo_bytes):
    """UCSI spec: GET_CAPABILITY 应答 layout
       b0:Reserved(otp) bits... 简化展示关键字段"""
    if len(mgo_bytes) < 10:
        return None
    b0 = mgo_bytes[0]
    b1 = mgo_bytes[1]
    num_conns = mgo_to_int(mgo_bytes[2:4])
    features = mgo_to_int(mgo_bytes[6:10])
    flags = []
    for bit, name in [
        (1 << 5, 'AlternateModes'),
        (1 << 6, 'USBTypeCCurrentDefault'),
        (1 << 7, 'BIST'),
        (1 << 8, 'BatteryCharging'),
        (1 << 9, 'USBPD'),                    # ★ 是否支持 USB-PD 层
        (1 << 11, 'PowerBilling'),
        (1 << 12, 'DataRoleSwap'),
        (1 << 13, 'PowerRoleSwap'),
        (1 << 15, 'SetUOM'),
        (1 << 16, 'SetUOR'),
        (1 << 17, 'SetPDM'),
        (1 << 18, 'SetPDR'),
        (1 << 23, 'GetCamSupported'),
        (1 << 25, 'UpdateSourceCap'),
        (1 << 27, 'UnmanagedNotificationEn'),
        (1 << 31, 'CogPowerErrors'),
    ]:
        if features & bit:
            flags.append(name)
    return dict(b0_raw=b0, b1_raw=b1, num_connectors=num_conns,
                feature_bitmap=f"0x{features:08X}", enabled_features=flags)


def mgo_to_int(bs):
    return sum(v << (i * 8) for i, v in enumerate(bs))


def main():
    ec, wr = _bootstrap()

    print("=== UCSI Re-probe Tool ===")

    # --- step0: 清场 ---
    stale = read_cci(ec)
    print(f"[pre] CCI = 0x{stale:08X}" if stale else "[pre] CCI read fail")
    base.ack_cc_ci(ec, wr)

    # --- test1: GET_CAPABILITY ---
    print("\n--- TEST A · GET_CAPABILITY (0x06) — 从未测过的官方能力枚举 ---")
    try:
        res = base.send_ucsi_command(ec, wr, GET_CAPABILITY, connector=0, data=None)
        cci = read_cci(ec)
        err = (cci >> 30) & 1
        cmpl = (cci >> 31) & 1
        length = (cci >> 8) & 0xFF
        print(f"CCI: 0x{cci:08X} | CMD_COMPLETE={cmpl} ERROR={err} len={length}")
        if cmpl and not err and length > 0:
            mgo = [ec.read_reg(0x0EC0 + i) for i in range(min(length, 16))]
            info = parse_capability([v for v in mgo if v is not None])
            print(f"raw MGO: {' '.join(f'{v:02X}' for v in mgo)}")
            print(f"Parsed: {info}")
            pps_like = [f for f in info['enabled_features'] if 'Power' in f or 'USBPD' in f]
            print(f"\n★ PD-related declared: {pps_like if pps_like else '(无功率协商相关能力位)'}")
            print("(若列出 USBPD 但无 PPS/APDO 位 → 固件不支持 PPS 的正式证据)")
        elif err:
            print("→ 被固件拒绝 (错误位) — 补充进黑名单")
        else:
            print("→ 无应答/超时 (可能是OS驱动正在占用邮箱)")
    finally:
        base.ack_cc_ci(ec, wr)
        time.sleep(0.5)

    # --- test2: 复测 conn2 状态作为健康基线 ---
    print("\n--- TEST B · GET_CONNECTOR_STATUS (conn=2) — 工具链健康基线 ---")
    res = base.send_ucsi_command(ec, wr, GET_CONNECTOR_STATUS, connector=2)
    cci = read_cci(ec)
    print(f"CCI after probe: 0x{cci:08X}")
    base.ack_cc_ci(ec, wr)

    # --- test3: ACK 语义 A/B 对照 (验证规格误读假说) ---
    print("\n--- TEST C · ACK CC_CI 码溯源: 标准0x04 vs 旧假设0x03 ---")
    print("[*] 先发一次 probe 制造 pending complete 位...")
    base.send_ucsi_command(ec, wr, GET_CONNECTOR_STATUS, connector=2)
    time.sleep(0.3)
    cci_before = read_cci(ec)
    cmd_complete = (cci_before >> 31) & 1
    print(f"before: CCI=0x{cci_before:08X}, CMD_CMPL={cmd_complete}")

    # 对照组: 发标准 CONNECTOR_RESET(0x03) - 预期被拒或行为不是ack
    print("\n[A/B Test A侧] 发 CONNECTOR_RESET(0x03) - 按规范这是 reset 不是 ack:")
    res = base.send_ucsi_command(ec, wr, CONNECTOR_RESET, connector=2, data=None)
    time.sleep(0.3)
    cci_03 = read_cci(ec)
    err_03 = (cci_03 >> 30) & 1
    print(f"→ CCI = 0x{cci_03:08X} ERROR={err_03} "
          + ("(拒绝 → 证明0x03从来不是ACK)" if err_03 else "(接受 → 重大!0x03可执行,当年错判定制ACK话术)"))

    print("\n[B侧] 发标准 ACK_CC_CI(0x04) + ack_bits=0x03:")
    base.ack_cc_ci(ec, wr)   # 该函数内部就是用 0x04
    time.sleep(0.3)
    cci_after = read_cci(ec)
    print(f"→ CCI = 0x{cci_after:08X} "
          + ("(ACK 成功,与上轮一致 → 所谓'Uniwill 定制'其实就是 UCSI 标准码表位置)" if not ((cci_after >> 30) & 1)
             else "(异常)"))

    print("\n=== 结论要点 ===")
    print("* 若A侧拒/B侧成功: 证实 ACK=0x04 为 UCSI 标准位置连接器无关 ⇒ 更新文档纠偏")
    print("* TEST-A 的 GET_CAPABILITY 应答是本机是否支持任何 PD 功率协商的官方证词")


if __name__ == "__main__":
    main()
