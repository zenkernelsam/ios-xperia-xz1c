#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
ucsi_sniffer_v5.py - 安全参数分段拼接捕获器
============================================
安全原则:
  - 单线程, 250ms轮询 (远低于危险阈值)
  - 检测到电源事件(电流突变)后自动退避20秒不碰UCSI区
  - 所有捕获片段立即落盘累积

战术: 抢不过OS读全量148B, 就多次拔插收集不同字节段碎片, 事后拼图。
每次拔插OS会重发GET_CONNECTOR_STATUS, EC回完整应答;
我们250ms采样可能截到应答存活期的不同窗口(部分被OS清零前/后)。

用法(管理员): python ucsi_sniffer_v5.py [--minutes 12] [--log v5.csv]
操作: 每~40秒拔插一次充电器, 共约10次
"""
import argparse
import csv
import datetime
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from uniwill_ec import EcChannel, R_BAT_CUR_LO, R_BAT_CUR_HI

A_CCI = 0x0EA4
A_CTL = 0x0EA8
A_MGO = 0x0EC0
MGO_GRAB = 60          # 每次"抽奖"抓前60B (单次安全耗时~1.5s)

CMD_NAMES = {
    0x01: "PPM_RESET", 0x02: "CANCEL", 0x03: "GET_CONNECTOR_STATUS",
    0x04: "GET_CONNECTOR_ERROR", 0x05: "SET_UOM", 0x06: "SET_UOR",
    0x07: "SET_PPM", 0x08: "GET_CAM_SUPPORTED",
    0x0B: "GET_PDOS", 0x0C: "GET_CABLE_PROPERTY",
    0x10: "GET_CAPABILITY", 0x11: "GET_CONNECTOR_CAPABILITY",
    0x12: "SET_CCOM", 0x13: "SET_RDO", 0x14: "SET_SRC_CTRL",
}


def read_reg_safe(ec, addr):
    for _ in range(3):
        try:
            v = ec.read_reg(addr)
            if v is not None:
                return v
        except Exception:
            time.sleep(0.1)
    return None


def read_block_safe(ec, addr, n):
    out = bytearray()
    for i in range(n):
        v = read_reg_safe(ec, addr + i)
        if v is None:
            return None
        out.append(v)
        time.sleep(0.003)      # 字节间微延迟, 减轻总线压力
    return bytes(out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--minutes", type=float, default=12)
    ap.add_argument("--interval", type=float, default=0.25)
    ap.add_argument("--log", default="v5_capture.csv")
    args = ap.parse_args()

    ec = EcChannel()
    print(f"[v5] SAFE mode: {args.interval}s poll, backoff after power events.")
    print(f"[v5] UNPLUG/REPLUG charger every ~40s! Window={args.minutes}min")

    fh = open(args.log, "a", newline="", encoding="utf-8")
    wr = csv.writer(fh)
    if fh.tell() == 0:
        wr.writerow(["time", "type", "code", "detail"])

    def log(t, c, d):
        ts = datetime.datetime.now().isoformat(timespec="milliseconds")
        wr.writerow([ts, t, c, d]); fh.flush()
        print(f"{ts} [{t}|{c}] {d}", flush=True)

    prev_cci = None
    prev_ctl = None
    prev_cur = None
    backoff_until = 0.0
    t_end = time.time() + args.minutes * 60

    # 初始状态
    prev_cur_raw = None
    try:
        cur = ec.read16(R_BAT_CUR_LO, R_BAT_CUR_HI, signed=True)
        prev_cur = cur
        log("INIT", "current", f"{cur}mA")
    except Exception:
        pass

    while time.time() < t_end:
        now = time.time()

        # ---- 电源事件监测(安全寄存器, 非UCSI区) ----
        try:
            cur = ec.read16(R_BAT_CUR_LO, R_BAT_CUR_HI, signed=True)
        except Exception:
            cur = prev_cur
        power_event = False
        if prev_cur is not None and cur is not None:
            if abs((cur or 0) - prev_cur) > 300:      # 300mA跳变
                power_event = True
        prev_cur = cur

        if power_event and now > backoff_until:
            log("PWR-EVENT", "detect", f"I jumped to {cur}mA -> backoff 20s")
            backoff_until = now + 20
            time.sleep(20)
            continue

        if now < backoff_until:
            time.sleep(args.interval)
            continue

        # ---- UCSI 区轮询(仅退避期外) ----
        cci = read_block_safe(ec, A_CCI, 4)
        ctl = read_block_safe(ec, A_CTL, 8)
        if cci is None or ctl is None:
            time.sleep(args.interval)
            continue

        v = int.from_bytes(cci, "little")
        ln = (v >> 8) & 0xFF
        cmpl = bool(v & 0x80000000)
        ackc = bool(v & 0x20000000)

        if cci != prev_cci:
            dec = []
            if ln:
                dec.append(f"len={ln}")
            if cmpl:
                dec.append("CMD_CMPL")
            if ackc:
                dec.append("ACK_CMPL")
            log("CCI", "change", " ".join(dec) if dec else cci.hex(" "))

            # 大包 => 立刻抽前60字节
            if ln >= 32 and cmpl:
                frag = read_block_safe(ec, A_MGO, MGO_GRAB)
                if frag:
                    nonzero = sum(1 for b in frag if b)
                    log(f"MGO-FRAG({MGO_GRAB}B)", f"nonzero={nonzero}",
                        frag.hex(" "))
            elif ln and cmpl:
                frag = read_block_safe(ec, A_MGO, min(ln, MGO_GRAB))
                if frag:
                    log(f"MGO-SMALL({ln}B)", "", frag.hex(" "))

        if ctl != prev_ctl:
            name = CMD_NAMES.get(ctl[0], f"RESV_{ctl[0]:#04x}")
            log("CTL", f"{ctl[0]:#04x}", f"[{name}] {ctl.hex(' ')}")

        prev_cci = cci
        prev_ctl = ctl
        time.sleep(args.interval)

    fh.close()
    print("[v5] done")


if __name__ == "__main__":
    main()
