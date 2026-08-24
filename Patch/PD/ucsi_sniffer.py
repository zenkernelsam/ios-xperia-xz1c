#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
ucsi_sniffer.py - UCSI 邮箱窃听器
==================================
被动监听 Windows UCSI 驱动与 EC 的通信邮箱 (EC RAM 0x0EA0+):
  - 检测 MGI/CTL 变化 => OS 下发的命令 (含命令码)
  - 检测 CCI/MGO 变化 => EC 的应答 (含 GET_CAPABILITY/PDO 数据!)
  - 全部落 CSV, 控制台实时显示

UCSI 命令码参考(节选):
  0x01 PPM_RESET  0x02 CANCEL  0x03 GET_CONNECTOR_STATUS  0x04 GET_CONNECtor_ERROR
  0x05 SET_UOM    0x06 SET_UOR 0x07 SET_PPM 0x08 GET_CAM_SUPPORTED 0x0B GET_PDOS
  0x10 GET_CAPABILITY  0x11 GET_CONNECTOR_CAPABILITY 0x12 SET_CCOM
  0x13 SET_RDO  0x15 GET_ALTERNATE_MODES ...

用法(管理员): python ucsi_sniffer.py [--interval 0.05] [--minutes 30]
"""
import argparse
import csv
import datetime
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from uniwill_ec import EcChannel

# EC RAM 布局 (来自 SSDT_16 / DSDT ECMG 字段表)
A_UVER   = 0x0EA0
A_CCI    = 0x0EA8     # CCI0-3
A_CTL    = 0x0EB0     # CTL0-7
A_MGO    = 0x0EB8     # MGO0-15 (EC->OS 应答)
A_MGI    = 0x0EB4 + 16 - 16  # 占位, 实际 MGI 在 MGO 之后?
# 注意: DSDT 中顺序为 CCI(4) CTL(8) MGI(16) MGO(16)
# 0x0EA8 CCI0-3 | 0x0EAC? 不对——按 DSDT: Offset(0xEA0)UVER(2) RESV(2) CCI0-3 CTL0-7 MGI0-15 MGO0-15
# 精确地址:
#  UVER = 0xEA0..0xEA1
#  RESV = 0xEA2..0xEA3
#  CCI  = 0xEA4..0xEA7
#  CTL  = 0xEA8..0xEAF
#  MGI  = 0xEB0..0xEBF
#  MGO  = 0xEC0..0xECF

CMD_NAMES = {
    0x01: "PPM_RESET", 0x02: "CANCEL", 0x03: "GET_CONNECTOR_STATUS",
    0x04: "GET_CONNECTOR_ERROR", 0x05: "SET_UOM", 0x06: "SET_UOR",
    0x07: "SET_PPM", 0x08: "GET_CAM_SUPPORTED", 0x09: "GET_ALT_MODES",
    0x0B: "GET_PDOS", 0x0C: "GET_CABLE_PROPERTY", 0x0D: "GET_EXT_MSG",
    0x10: "GET_CAPABILITY", 0x11: "GET_CONNECTOR_CAPABILITY",
    0x12: "SET_CCOM", 0x13: "SET_RDO", 0x14: "SET_SRC_CTRL",
    0x15: "GET_ALTERNATE_MODES", 0x16: "SET_NEW_CAM", 0x17: "GET_PPM_INFO",
}

# CCI 位定义 (Linux ucsi.h / UCSI spec 2.0+)
CCI_BITS = {
    25: "NOT_SUPPORTED", 26: "CANCEL_COMPLETE", 27: "RESET_COMPLETE",
    28: "BUSY", 29: "ACK_COMPLETE", 30: "ERROR", 31: "COMMAND_COMPLETE",
}


def decode_cci(cci_bytes):
    """解码 CCI: bits6:1=变更连接器号, bit29=ACK完成, bit31=命令完成等。"""
    if not cci_bytes:
        return ""
    v = int.from_bytes(cci_bytes, "little")
    parts = []
    conn = (v >> 1) & 0x3F
    if conn:
        parts.append(f"connector_change=CC{conn}")
    for bit, name in CCI_BITS.items():
        if v >> bit & 1:
            parts.append(name)
    length = (v >> 8) & 0xFF
    if length:
        parts.append(f"MGO_len={length}")
    return " ".join(parts) or f"raw={v:#010x}"


def read_block(ec, addr, n):
    vals = []
    for a in range(addr, addr + n):
        v = ec.read_reg(a)
        if v is None:
            return None
        vals.append(v)
    return bytes(vals)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--interval", type=float, default=0.05)
    ap.add_argument("--minutes", type=float, default=30)
    ap.add_argument("--log", default=os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "ucsi_log.csv"))
    args = ap.parse_args()

    ec = EcChannel()
    print(f"[sniffer] 监听 UCSI 邮箱 @ECRAM 0x0EA0+, {args.interval}s轮询, "
          f"{args.minutes}分钟后自动退出")

    fh = open(args.log, "a", newline="", encoding="utf-8")
    wr = csv.writer(fh)
    if fh.tell() == 0:
        wr.writerow(["time", "dir", "cmd_code_hex", "detail"])

    def snapshot():
        return {
            "cci": read_block(ec, 0x0EA4, 4),
            "ctl": read_block(ec, 0x0EA8, 8),
            "mgi": read_block(ec, 0x0EB0, 16),
            "mgo": read_block(ec, 0x0EC0, 16),
        }

    prev = snapshot()
    t_end = time.time() + args.minutes * 60
    print("[sniffer] 初始快照:")
    for k, v in prev.items():
        print(f"    {k}: {v.hex(' ') if v else '?'}")

    try:
        while time.time() < t_end:
            cur = snapshot()
            # OS -> EC: CTL 或 MGI 变化
            if cur["ctl"] != prev["ctl"] or cur["mgi"] != prev["mgi"]:
                cmd = cur["ctl"][0] if cur["ctl"] else 0
                name = CMD_NAMES.get(cmd, f"RESERVED_{cmd:#04x}")
                ts = datetime.datetime.now().isoformat(timespec="milliseconds")
                detail = f"CTL={cur['ctl'].hex(' ')} MGI={cur['mgi'].hex(' ')}"
                print(f"{ts}  >>> OS->EC [{name}] {detail}", flush=True)
                wr.writerow([ts, "OS->EC", f"{cmd:#04x}", detail]); fh.flush()
            # EC -> OS: CCI 或 MGO 变化
            if cur["cci"] != prev["cci"] or cur["mgo"] != prev["mgo"]:
                cci_dec = decode_cci(cur["cci"])
                ts = datetime.datetime.now().isoformat(timespec="milliseconds")
                detail = (f"CCI={cur['cci'].hex(' ')} [{cci_dec}] "
                          f"MGO={cur['mgo'].hex(' ') if cur['mgo'] else ''}")
                print(f"{ts}  <<< EC->OS {detail}", flush=True)
                wr.writerow([ts, "EC->OS",
                             cur["cci"].hex() if cur["cci"] else "", detail])
                fh.flush()
            prev = cur
            time.sleep(args.interval)
    except KeyboardInterrupt:
        pass
    finally:
        fh.close()
        print(f"[sniffer] 结束, 日志: {args.log}")


if __name__ == "__main__":
    main()
