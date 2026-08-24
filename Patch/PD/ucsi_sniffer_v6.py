#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
ucsi_sniffer_v6.py - 退避后延迟扫描捕获器
==========================================
v5教训: 20秒完全静默避开了协商报文(错过黄金窗口)
v6改进: 
  - 电源事件后: 5秒完全静默(避开IRP风暴危险瞬间)
  - 然后: 500ms慢速扫描(安全) + 事件后主动抓MGO全量残留
  - 事件后第6-25秒: 每2秒抓一次MGO全量(EC应答可能存活很久)

安全原则: 单线程, 最小间隔500ms, 事件后5秒内零访问
用法(管理员): python ucsi_sniffer_v6.py [--minutes 15] [--log v6.csv]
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
MGO_GRAB = 64          # 单次安全抓取量(~1.6s)

CMD_NAMES = {
    0x03: "GET_CONNECTOR_STATUS", 0x04: "GET_CONNECTOR_ERROR",
    0x0C: "GET_CABLE_PROPERTY", 0x13: "SET_RDO",
}


def read_reg_safe(ec, addr):
    for _ in range(3):
        try:
            v = ec.read_reg(addr)
            if v is not None:
                return v
        except Exception:
            time.sleep(0.15)
    return None


def read_block_safe(ec, addr, n):
    out = bytearray()
    for i in range(n):
        v = read_reg_safe(ec, addr + i)
        if v is None:
            return None
        out.append(v)
        time.sleep(0.005)
    return bytes(out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--minutes", type=float, default=15)
    ap.add_argument("--log", default="v6_capture.csv")
    args = ap.parse_args()

    ec = EcChannel()
    print("[v6] 退避5s静默+500ms扫描+事件后残留抓取 | 安全模式")
    print("[v6] 请间隔60秒以上拔插一次充电器", flush=True)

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
    quiet_until = 0.0        # 完全静默截止(事件+5s)
    grab_until = 0.0         # 残留抓取截止(事件+30s)
    t_end = time.time() + args.minutes * 60

    try:
        cur = ec.read16(R_BAT_CUR_LO, R_BAT_CUR_HI, signed=True)
        prev_cur = cur
        log("INIT", "current", f"{cur}mA")
    except Exception:
        pass

    last_grab_sig = None
    while time.time() < t_end:
        now = time.time()

        # 电流监测(安全区)
        try:
            cur = ec.read16(R_BAT_CUR_LO, R_BAT_CUR_HI, signed=True)
        except Exception:
            cur = prev_cur
        if prev_cur is not None and cur is not None and abs(cur - prev_cur) > 250:
            if now > quiet_until:          # 非静默期才响应(避免风暴)
                log("EVENT", "detect", f"I {prev_cur}->{cur}mA, quiet 5s + grab 30s")
                quiet_until = now + 5
                grab_until = now + 30
        prev_cur = cur

        if now < quiet_until:
            time.sleep(0.25)
            continue

        # 残留抓取: 事件后6-30秒, 每2秒抓一次MGO(可能含OS未读走的协商报文)
        if grab_until and now < grab_until:
            cci = read_block_safe(ec, A_CCI, 4)
            if cci:
                v = int.from_bytes(cci, "little")
                ln = (v >> 8) & 0xFF
                mgo = read_block_safe(ec, A_MGO, min(ln + 4 if ln else MGO_GRAB,
                                                     MGO_GRAB))
                if mgo:
                    sig = mgo.hex()
                    if sig != last_grab_sig and any(mgo):
                        last_grab_sig = sig
                        nz = sum(1 for b in mgo if b)
                        log("GRAB", f"len={ln} nz={nz}", mgo.hex(" "))
            time.sleep(2.0)
            continue

        # 常规扫描 500ms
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
            name = CMD_NAMES.get(ctl[0], f"RESV_{ctl[0]:#04x}")
            log("CTL", f"{ctl[0]:#04x}", f"[{name}] {ctl.hex(' ')}")
            prev_ctl = ctl
        time.sleep(0.5)

    fh.close()
    print("[v6] done")


if __name__ == "__main__":
    main()
