#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
ucsi_getpdos.py — 用规范编码重发 GET_PDOS, 查适配器 PDO 表中是否有 APDO(PPS)
================================================================================
背景(D6b 判决): GET_CAPABILITY 官方声明 features.Bit4=PDO_DETAILS=1,
意味着 GET_PDOS 按规范应被支持。当年"GET_PDOS 被拒"疑因参数编码错误。

UCSI 规范 GET_PDOS (0x10) CTL 编码:
  byte0   = 0x10 命令码
  byte2   = connector number (0 = con 层查询Source PDO时可用 partner 标志)
  byte5-6 = 操作数(Opr):
    bit23(SrcPDO) 当设为1 → "返回 Sink 的 Source PDOs"(即对方给我们的合同!)
        注: 规范 GET_PDOS 只对 Partner PDO 有意义:
        - Partner Src PDO (充电器给的) : bit23=1, 用于 Sink 场景 ← 本项目目标!
        - Partner Snk PDO             : bit23=0
    bit24-31 = PDO Offset (从第几个开始)
    byte7    = NumPDOS 要几个(默认最多7)

本脚本扫全部连接器 × {PartnerSrcPDO, PartnerSnkPDO}, 解码所有 PDO,
标出 APDO(PPS) —— 若充电器方声明了 PPS 而 EC 不转发请求, 即坐实"EC侧封锁";
若根本无 APDO 项, 则方案3(协议层功率直控)在本机彻底无门。
"""
import sys
import time

sys.path.insert(0, __file__.rsplit('\\', 1)[0])
import pd_ucsi_tool as base
from uniwill_ec import EcChannel


def pdo_decode(v):
    """按 USB-PD 规范(strict)解码一个32bit PDO。
    v2 修正: 类型位=高2位(v>>30); APDO 还要求 bit28:27=00(SPR-PPS/EPX 细分),
    且 0x990619F4 类值(高两位=10b)是 Variable 档 —— v1 曾把它误标为 APDO(PPS),
    导致 D7 的"APDO 存在"误报(已撤回, 见 GUI_PLAN 附录 D8)。
    现对非法/矛盾组合显式标注, 不再硬套模板。"""
    tp = (v >> 30) & 0x3
    if tp == 0:      # Fixed Supply
        volts = ((v >> 10) & 0x3FF) * 50          # 50mV units
        amps = (v & 0x3FF) * 10                   # 10mA units
        # 合理性校验: Fixed 电压应为 5V 的倍数档(5000mV 上下)
        if volts == 0 or volts > 48000:
            return f"Fixed? {volts/1000:.2f}V @{amps/1000:.2f}A [参数越界,疑似非PDO数据]"
        return f"Fixed {volts/1000:.2f}V @{amps/1000:.2f}A"
    elif tp == 1:    # Battery
        mv = ((v >> 10) & 0x3FF) * 50
        mah = (v & 0x3FF) * 100
        return f"Battery {mv}mV {mah}mAh"
    elif tp == 2:    # Variable (non-battery)
        mv_max = ((v >> 17) & 0x3FF) * 50
        mv_min = ((v >> 7) & 0x3FF) * 50
        ma = (v & 0x3FF) * 10
        if mv_max > 48000 or mv_min > mv_max:
            return f"Variable? {mv_min}-{mv_max}mV @{ma/1000:.2f}A [参数越界,疑似非PDO数据]"
        return f"Variable {mv_min/1000:.2f}-{mv_max/1000:.2f}V @{ma/1000:.2f}A"
    else:            # tp==3: APDO — 还需 bit28:27==00 才是 SPR-PPS
        sub = (v >> 28) & 0x3
        if sub == 0:   # SPR Programmable Power Supply
            maxv = ((v >> 17) & 0x3FF) * 100       # 100mV
            minv = ((v >> 8) & 0xFF) * 100         # 100mV
            ma = (v & 0x7F) * 50                   # 50mA
            return f"APDO(PPS!) {minv/1000:.1f}-{maxv/1000:.1f}V @{ma/1000:.2f}A"
        elif sub == 1:
            return f"APDO(EPR) raw=0x{v:08X}"
        elif sub == 2:
            return f"APDO(RDTS?) raw=0x{v:08X}"
        return f"APDO(保留子类) raw=0x{v:08X}"


def main():
    ec = EcChannel()         # WMI 邮箱
    wr = base.WinRing0()     # 端口触发

    print("=== GET_PDOS 正规化重发 ===")
    print("[*] 先用 GET_CONNECTOR_STATUS 扫出当前活跃的连接器")
    active_conns = []
    for conn in (1, 2, 3):
        res = base.send_ucsi_command(ec, wr, 0x12, connector=conn)
        if not res:
            continue
        b = res.get("mgi")
        if not b or len(b) < 10:
            continue
        # UCSI Connector Status 前 10 字节 (v1.x):
        # [0:2]=change位图 [2:4]=flags/opmode+connected+pwr_dir [4:6]... [6:10]部分与RDO相关
        w = int.from_bytes(b[0:4], 'little')
        connected = (w >> 19) & 1
        pwr_dir = (w >> 20) & 1
        opmode = (w >> 16) & 7
        rdo_raw = int.from_bytes(b[6:10], 'little') if len(b) >= 10 else 0
        print(f"  conn{conn}: connected={connected} pwr_dir={'src' if pwr_dir==0 else 'snk'} "
              f"opmode={opmode}(3=PD) RDO≈0x{rdo_raw:08X}")
        if connected and opmode == 3:
            active_conns.append(conn)
        time.sleep(0.3)

    if not active_conns:
        active_conns = [2]   # 兜底: 文档记录的历史活跃口
    print(f"[*] PD 活跃连接器: {active_conns}")

    # --- 关键: 正确编码的 GET_PDOS ---
    # CTL 是 64bit LE; Operand 区从 bit16(conn) 之后的布局按 UCSI v1.2 spec:
    #   GET_PDOS: [7:0]=cmd [15:8]=DataLen [22:16]=ConnNum
    #             [23]=SrcPDO标志(1=对方Source能力=充电器PDO表!)
    #             [31:24]=PDO_Offset  [39:32]=NumPDOS
    for conn in active_conns:
        for src_pdo in (True, False):
            def build_ctl(src, offset, num):
                ctl = bytearray(8)
                ctl[0] = 0x10
                ctl[1] = 0x00
                ctl[2] = conn & 0x7F
                # byte3 未用
                operand = ((src and 1) << (23 - 24)) if False else 0
                # 直接按位拼在 CTL 的 bit23..bit39 区域:
                def set_bit(buf, bitpos, val):
                    byte_i = bitpos // 8
                    bit_i = bitpos % 8
                    if val:
                        buf[byte_i] |= (1 << bit_i)
                    else:
                        buf[byte_i] &= ~(1 << bit_i) & 0xFF

                ctl[3] = 0
                set_bit(ctl, 23, src)               # SrcPDO 标志
                # Offset(bit24..31) -> 第4字节整字节
                ctl[4] = offset & 0xFF
                # Num(bit32..38) -> 第5字节低7位
                ctl[5] = num & 0x7F
                ctl[6] = 0
                ctl[7] = 0
                return bytes(ctl)

            label = "PARTNER SOURCE PDOs(充电器能力表)" if src_pdo \
                    else "PARTNER SINK PDOs"
            print(f"\n--- GET_PDOS conn={conn} · {label} ---")
            ctl_bytes = build_ctl(src_pdo, offset=0, num=7)
            print(f"    CTL raw = {ctl_bytes.hex(' ')}")

            ok = base.write_block(ec, base.A_CTL, bytes(ctl_bytes))
            if not ok:
                print("    CTL写入失败"); continue
            try:
                wr.ecmd_trigger(0x93)
            except Exception as e:
                print("    trigger fail:", e); continue

            cci_final = None
            for _ in range(40):
                time.sleep(0.25)
                raw = base.read_block(ec, base.A_CCI, 4)
                if not raw: continue
                v = int.from_bytes(raw, 'little')
                cmpl, err = (v >> 31) & 1, (v >> 30) & 1
                ln = (v >> 8) & 0xFF
                if cmpl or err:
                    cci_final = (v, ln, err)
                    break
            if not cci_final:
                print("    无完成位(超时)"); base.ack_cc_ci(ec, wr); continue
            v, ln, err = cci_final
            print(f"    CCI = 0x{v:08X} | complete={cmpl_flag(v)} error={err} len={ln}")
            if err:
                print("    ❌ 被拒 — 记录该方向结果, 试另一方向")
                base.ack_cc_ci(ec, wr); continue

            data = base.read_block(ec, base.A_MGI, ln) if ln else None
            print(f"    ✅ 成功! 数据({ln}B): {data.hex(' ') if data else 'None'}")
            if data and len(data) >= 4:
                first = int.from_bytes(data[:4], 'little')
                num_obj = (first >> 28) & 0x7          # GP+NumObjects 位域(高半字节)
                print(f"    首dword=0x{first:08X} → NumObjects={(first >> 28) & 0x7},"
                      f" 其余位(GP等)=0x{first & 0x0FFFFFFF:X}")
                pdos = data[4:]
                for i in range(len(pdos)//4):
                    pv = int.from_bytes(pdos[i*4:i*4+4], 'little')
                    print(f"    PDO#{i}: 0x{pv:08X} → {pdo_decode(pv)}")
                    if ((pv >> 30) & 3) == 3:
                        print(f"         ★★ APDO(PPS 槽位)!! ★★")
                if not any(((int.from_bytes(pdos[i*4:i*4+4],'little') >> 30)&3)==3
                           for i in range(len(pdos)//4)):
                    print("    (全表无 APDO → 充电器未声明任何 PPS 连续调压档)")
            base.ack_cc_ci(ec, wr)
        break  # 只扫第一个活跃连接器即可

def cmpl_flag(v):
    return bool((v >> 31) & 1)


if __name__ == "__main__":
    main()
