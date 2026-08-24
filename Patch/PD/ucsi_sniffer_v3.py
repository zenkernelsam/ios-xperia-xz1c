#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
ucsi_sniffer_v3.py - UCSI 全量报文捕获器
=========================================
v3 升级:
  - 快速轮询只读 CCI(4B)+CTL(8B) 保持 ~100ms 节奏
  - 检测到带长度的新应答时, 突发读取 MGO 全量(最多160B)
  - 解码 CONNECTOR_STATUS: 工作模式/连接状态/功率方向/RDO合同/取流电流
  - RDO 解码出笔记本与小米头谈下的真实电压电流!

用法(管理员): python ucsi_sniffer_v3.py [--minutes 5] [--log xxx.csv]
"""
import argparse
import csv
import datetime
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from uniwill_ec import EcChannel

# EC RAM 地址 (DSDT ECMG 字段表实测校准)
A_CCI = 0x0EA4      # CCI0-3 (4B)
A_CTL = 0x0EA8      # CTL0-7 (8B)
A_MGO = 0x0EC0      # MGO0.. (应答区, 最长148B)

CMD_NAMES = {
    0x01: "PPM_RESET", 0x02: "CANCEL", 0x03: "GET_CONNECTOR_STATUS",
    0x04: "GET_CONNECTOR_ERROR", 0x05: "SET_UOM", 0x06: "SET_UOR",
    0x07: "SET_PPM", 0x08: "GET_CAM_SUPPORTED", 0x09: "GET_ALT_MODES",
    0x0B: "GET_PDOS", 0x0C: "GET_CABLE_PROPERTY", 0x0D: "GET_EXT_MSG",
    0x10: "GET_CAPABILITY", 0x11: "GET_CONNECTOR_CAPABILITY",
    0x12: "SET_CCOM", 0x13: "SET_RDO", 0x14: "SET_SRC_CTRL",
    0x15: "GET_ALTERNATE_MODES", 0x16: "SET_NEW_CAM", 0x17: "GET_PPM_INFO",
}


def read_block(ec, addr, n):
    out = bytearray()
    for a in range(addr, addr + n):
        v = ec.read_reg(a)
        if v is None:
            return None
        out.append(v)
    return bytes(out)


def decode_cci(b):
    if not b:
        return ""
    v = int.from_bytes(b, "little")
    parts = []
    conn = (v >> 1) & 0x3F
    if conn:
        parts.append(f"chg_conn=CC{conn}")
    ln = (v >> 8) & 0xFF
    if ln:
        parts.append(f"len={ln}")
    names = [(25, "NOT_SUP"), (26, "CANCEL_CMPL"), (27, "RESET_CMPL"),
             (28, "BUSY"), (29, "ACK_CMPL"), (30, "ERROR"),
             (31, "CMD_CMPL")]
    for bit, nm in names:
        if v >> bit & 1:
            parts.append(nm)
    return " ".join(parts) or f"raw={v:#010x}"


def decode_rdo(rdo):
    """Fixed-supply RDO 解码。"""
    pos = (rdo >> 28) & 0x7
    mv = ((rdo >> 10) & 0x3FF) * 50
    ma = (rdo & 0x3FF) * 10
    ops = (rdo >> 10) & 0x3FF
    return (f"PDO#{pos} {mv}mV/{ma}mA "
            f"(op={ops*10}mA, EPR={'y' if rdo >> 27 & 1 else 'n'}, "
            f"USB_SUSP={'y' if rdo >> 25 & 1 else 'n'})")


def decode_conn_status(b):
    """UCSI CONNECTOR_STATUS 结构最佳努力解码。"""
    lines = []
    if len(b) >= 2:
        chg = int.from_bytes(b[0:2], "little")
        lines.append(f"status_change_bits=0x{chg:04X}")
    if len(b) >= 6:
        f = int.from_bytes(b[2:6], "little")
        opmode = f & 3
        om = {0: "Default(5V)", 1: "PD2.0", 2: "PD3.0", 3: "TypeC-1.5/3.0A"}[
            opmode]
        connected = (f >> 2) & 1
        pwrdir = "SRC" if (f >> 3) & 1 else "SNK"
        lines.append(f"op_mode={om} connected={connected} power_dir={pwrdir}")
    if len(b) >= 10:
        rdo = int.from_bytes(b[6:10], "little")
        if rdo:
            lines.append(f"RDO=0x{rdo:08X} [{decode_rdo(rdo)}]")
        else:
            lines.append("RDO=0 (无活动合同)")
    # 取流电流常见偏移 24 (spec v2.x), 附带原始hex便于人工核对
    if len(b) >= 26:
        cur10 = int.from_bytes(b[24:26], "little")
        lines.append(f"@24 current_draw={cur10 * 10}mA (offset猜测)")
    return lines


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--minutes", type=float, default=5)
    ap.add_argument("--interval", type=float, default=0.02,
                    help="快速轮询间隔(仅CCI+CTL)")
    ap.add_argument("--log", default="ucsi_v3.csv")
    args = ap.parse_args()

    ec = EcChannel()
    print(f"[v3] 快速轮询CCI+CTL @ {args.interval}s, "
          f"MGO全量突发捕获开启, 时长{args.minutes}min")

    fh = open(args.log, "a", newline="", encoding="utf-8")
    wr = csv.writer(fh)
    if fh.tell() == 0:
        wr.writerow(["time", "dir", "code", "detail"])

    prev_cci = read_block(ec, A_CCI, 4)
    prev_ctl = read_block(ec, A_CTL, 8)
    print(f"[v3] 初始 CCI={prev_cci.hex(' ')} CTL={prev_ctl.hex(' ')}")

    t_end = time.time() + args.minutes * 60
    last_mgo_sig = None
    try:
        while time.time() < t_end:
            t0 = time.time()
            cci = read_block(ec, A_CCI, 4)
            ctl = read_block(ec, A_CTL, 8)
            if cci is None or ctl is None:
                time.sleep(args.interval)
                continue

            ts = lambda: datetime.datetime.now().isoformat(timespec="milliseconds")

            # --- OS->EC 新命令 ---
            if ctl != prev_ctl:
                cmd = ctl[0]
                name = CMD_NAMES.get(cmd, f"RESV_{cmd:#04x}")
                print(f"{ts()} >>> OS->EC [{name}] CTL={ctl.hex(' ')}", flush=True)
                wr.writerow([ts(), "OS->EC", f"{cmd:#04x}", ctl.hex(" ")])
                fh.flush()

            # --- EC->OS 应答 (含长度则全量捕获) ---
            if cci != prev_cci:
                dec = decode_cci(cci)
                v = int.from_bytes(cci, "little")
                length = (v >> 8) & 0xFF
                cmpl = v >> 31 & 1
                ackc = v >> 29 & 1

                mgo_hex = ""
                decoded = []
                if length and (cmpl or ackc):
                    # 突发读全量 MGO
                    grab = min(length + 4, 160)
                    mgo = read_block(ec, A_MGO, grab)
                    if mgo:
                        sig = mgo.hex()
                        if sig != last_mgo_sig:
                            last_mgo_sig = sig
                            mgo_hex = mgo[:length].hex(" ")
                            if ctl and ctl[0] == 0x03:
                                decoded = decode_conn_status(mgo[:length])
                            print(f"{ts()} <<< EC->OS [{dec}] "
                                  f"MGO({length}B)={mgo_hex}", flush=True)
                            for d in decoded:
                                print(f"      · {d}", flush=True)
                            wr.writerow([ts(), "EC->OS", dec,
                                         f"{mgo_hex} || {'; '.join(decoded)}"])
                        else:
                            print(f"{ts()} <<< EC->OS [{dec}] (同前次载荷)",
                                  flush=True)
                    else:
                        print(f"{ts()} <<< EC->OS [{dec}] MGO读取失败", flush=True)
                else:
                    print(f"{ts()} <<< EC->OS [{dec}]", flush=True)
                fh.flush()

            prev_cci, prev_ctl = cci, ctl
            elapsed = time.time() - t0
            time.sleep(max(0.01, args.interval - elapsed))
    except KeyboardInterrupt:
        pass
    finally:
        fh.close()
        print("[v3] 结束")


if __name__ == "__main__":
    main()
