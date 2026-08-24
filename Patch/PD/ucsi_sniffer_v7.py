#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
ucsi_sniffer_v7.py - 事件后0.5秒快速突袭抓取
============================================
v6教训: OS毫秒级抢读MGO, 5秒退避必然错过
v7改进:
  - 事件检测后: 静默0.5秒(仅避最危险瞬间, 非5秒)
  - 立即读CCI(拿len) + 一次性抓MGO前40字节(单次突发, 非轮询)
  - 若抓到非零数据记录; 然后退回安全静默期(防蓝屏)
  - 仍保持单线程+最小500ms间隔

风险: 事件后0.5秒碰EC有轻微IRP冲突风险, 但仅2-3次单次读
      (远低于之前20ms轮询的持续压力), 可接受
用法(管理员): python ucsi_sniffer_v7.py [--minutes 8] [--log v7.csv]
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
GRAB_LEN = 40          # 单次突发抓前40字节(~1s, 安全)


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
    return bytes(out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--minutes", type=float, default=8)
    ap.add_argument("--log", default="v7_capture.csv")
    args = ap.parse_args()

    ec = EcChannel()
    print("[v7] event->0.5s突袭抓取 | 静默期后慢扫 | 单线程安全")
    print("[v7] 等弹窗或自行拔插, 每次插回瞬间是抓取窗口", flush=True)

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
    strike_until = 0.0     # 突袭期(事件+0.5s ~ +3s)
    quiet_until = 0.0      # 完全静默(突袭后 ~ +5s)
    t_end = time.time() + args.minutes * 60
    last_sig = None

    try:
        cur = ec.read16(R_BAT_CUR_LO, R_BAT_CUR_HI, signed=True)
        prev_cur = cur
        log("INIT", "current", f"{cur}mA")
    except Exception:
        pass

    while time.time() < t_end:
        now = time.time()

        # 电流监测
        try:
            cur = ec.read16(R_BAT_CUR_LO, R_BAT_CUR_HI, signed=True)
        except Exception:
            cur = prev_cur
        if prev_cur is not None and cur is not None and abs(cur - prev_cur) > 250:
            if now > quiet_until:   # 非静默期才响应
                log("EVENT", "detect", f"I {prev_cur}->{cur}mA -> STRIKE at +0.5s")
                strike_until = now + 0.5   # 0.5s后突袭
                quiet_until = now + 6.0    # 突袭后静默
        prev_cur = cur

        # 突袭窗口: 事件+0.5s 起, 持续2.5s (2-3次突袭机会)
        if strike_until and now >= strike_until and now < strike_until + 2.5:
            # 读CCI拿len
            cci = read_block_safe(ec, A_CCI, 4)
            if cci:
                v = int.from_bytes(cci, "little")
                ln = (v >> 8) & 0xFF
                flags = [n for bit, n in [(31, "CMD_CMPL"), (29, "ACK_CMPL"),
                                          (30, "ERROR"), (28, "BUSY")]
                         if v & (1 << bit)]
                log("STRIKE", f"len={ln}", f"CCI {' '.join(flags)}")
                # 若有数据, 抓MGO前40字节
                mgo = read_block_safe(ec, A_MGO, GRAB_LEN)
                if mgo:
                    sig = mgo.hex()
                    if sig != last_sig and any(mgo):
                        last_sig = sig
                        nz = sum(1 for b in mgo if b)
                        log("MGO-GRAB", f"nz={nz}", mgo.hex(" "))
            time.sleep(0.7)   # 突袭间隔, 非紧密轮询
            continue

        if now < quiet_until:
            time.sleep(0.25)
            continue

        # 常规慢扫 500ms
        cci = read_block_safe(ec, A_CCI, 4)
        ctl = read_block_safe(ec, A_CTL, 8)
        if cci and cci != prev_cci:
            v = int.from_bytes(cci, "little")
            ln = (v >> 8) & 0xFF
            flags = [n for bit, n in [(31, "CMD_CMPL"), (29, "ACK_CMPL"),
                                      (30, "ERROR"), (28, "BUSY")]
                     if v & (1 << bit)]
            log("CCI", "change", f"len={ln} {' '.join(flags)}")
            prev_cci = cci
        if ctl and ctl != prev_ctl:
            name = {0x03: "GET_CONNECTOR_STATUS", 0x04: "GET_CONNECTOR_ERROR",
                    0x0C: "GET_CABLE_PROPERTY", 0x13: "SET_RDO"}.get(
                        ctl[0], f"RESV_{ctl[0]:#04x}")
            log("CTL", f"{ctl[0]:#04x}", f"[{name}] {ctl.hex(' ')}")
            prev_ctl = ctl
        time.sleep(0.5)

    fh.close()
    print("[v7] done")


if __name__ == "__main__":
    main()
