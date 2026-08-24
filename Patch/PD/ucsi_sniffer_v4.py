#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
ucsi_sniffer_v4.py - 重协商全量捕获器 (最终版)
==============================================
目标: 拔插充电器时抓取 GET_CONNECTOR_STATUS 完整应答(148B级)
方法: 双线程 —— A高频盯CCI并突发读MGO全量, B盯CTL记录当前命令
"""
import argparse
import csv
import datetime
import os
import sys
import threading
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from uniwill_ec import EcChannel

A_CCI = 0x0EA4
A_CTL = 0x0EA8
A_MGO = 0x0EC0
MGO_MAX = 160

CMD_NAMES = {
    0x01: "PPM_RESET", 0x02: "CANCEL", 0x03: "GET_CONNECTOR_STATUS",
    0x04: "GET_CONNECTOR_ERROR", 0x05: "SET_UOM", 0x06: "SET_UOR",
    0x07: "SET_PPM", 0x08: "GET_CAM_SUPPORTED", 0x09: "GET_ALT_MODES",
    0x0B: "GET_PDOS", 0x0C: "GET_CABLE_PROPERTY",
    0x10: "GET_CAPABILITY", 0x11: "GET_CONNECTOR_CAPABILITY",
    0x12: "SET_CCOM", 0x13: "SET_RDO", 0x14: "SET_SRC_CTRL",
    0x16: "SET_NEW_CAM",
}


def read_block(ec, addr, n):
    out = bytearray()
    for i in range(n):
        v = ec.read_reg(addr + i)
        if v is None:
            return None
        out.append(v)
    return bytes(out)


class COMError(Exception):
    pass


def safe_read_block(ec, addr, n, retries=5):
    for attempt in range(retries):
        try:
            return read_block(ec, addr, n)
        except Exception:
            # COM调用偶发失败: 重建通道后重试
            try:
                ec.reconnect()
            except Exception:
                pass
            time.sleep(0.05)
    return None


def decode_rdo(rdo):
    pos = (rdo >> 28) & 0x7
    mv = ((rdo >> 10) & 0x3FF) * 50
    ma = (rdo & 0x3FF) * 10
    return f"PDO#{pos} {mv}mV/{ma}mA"


def decode_conn_status(b):
    out = []
    if len(b) >= 6:
        f = int.from_bytes(b[2:6], "little")
        om = {0: "Default5V", 1: "PD2", 2: "PD3", 3: "TypeC"}.get(f & 3, "?")
        out.append(f"op_mode={om} connected={(f >> 2) & 1} "
                   f"dir={'SRC' if (f >> 3) & 1 else 'SNK'}")
        rdo = int.from_bytes(b[6:10], "little")
        out.append(f"RDO=0x{rdo:08X} [{decode_rdo(rdo)}]" if rdo else "RDO=0")
    for off in (20, 22, 24):
        if len(b) >= off + 2:
            cur10 = int.from_bytes(b[off:off + 2], "little")
            if 0 < cur10 < 500:
                out.append(f"@{off}: draw={cur10 * 10}mA?")
    return out


class Sniffer:
    def __init__(self, minutes, logpath):
        self.ec = None          # 每线程独立COM实例
        self.t_end = time.time() + minutes * 60
        self.fh = open(logpath, "a", newline="", encoding="utf-8")
        self.wr = csv.writer(self.fh)
        if self.fh.tell() == 0:
            self.wr.writerow(["time", "dir", "code", "detail"])
        self.lock = threading.Lock()
        self.last_sig = None
        self.running = True
        self.cur_cmd = 0

    def log(self, d, code, detail):
        ts = datetime.datetime.now().isoformat(timespec="milliseconds")
        with self.lock:
            self.wr.writerow([ts, d, code, detail])
            self.fh.flush()
        print(f"{ts} {d} [{code}] {detail}", flush=True)

    def watch_ctl(self):
        ec = EcChannel()                      # 线程独立COM
        prev = safe_read_block(ec, A_CTL, 8)
        while self.running and time.time() < self.t_end:
            ctl = safe_read_block(ec, A_CTL, 8)
            if ctl and ctl != prev:
                self.cur_cmd = ctl[0]
                name = CMD_NAMES.get(ctl[0], f"RESV_{ctl[0]:#04x}")
                self.log("OS->EC", f"{ctl[0]:#04x}",
                         f"[{name}] {ctl.hex(' ')}")
                prev = ctl
            time.sleep(0.04)

    def watch_cci_mgo(self):
        ec = EcChannel()                      # 线程独立COM
        prev = safe_read_block(ec, A_CCI, 4)
        while self.running and time.time() < self.t_end:
            cci = safe_read_block(ec, A_CCI, 4)
            if not cci:
                time.sleep(0.02)
                continue
            v = int.from_bytes(cci, "little")
            ln = (v >> 8) & 0xFF
            cmpl = bool(v & 0x80000000)
            ackc = bool(v & 0x20000000)
            if cci != prev:
                if ln and (cmpl or ackc):
                    mgo = safe_read_block(ec, A_MGO, min(ln + 8, MGO_MAX))
                    payload = mgo[:ln].hex(" ") if mgo else "?"
                    if payload != self.last_sig:
                        self.last_sig = payload
                        self.log("EC->OS", f"BIG{ln}B", payload)
                        if mgo and self.cur_cmd == 0x03:
                            for d in decode_conn_status(mgo[:ln]):
                                self.log("DECODE", "-", d)
                    else:
                        self.log("EC->OS", f"BIG{ln}B", "(same)")
                elif cmpl or ackc:
                    flags = [n for bit, n in [(31, "CMD_CMPL"), (29, "ACK_CMPL"),
                                              (30, "ERROR"), (28, "BUSY")]
                             if v & (1 << bit)]
                    self.log("EC->OS", "cci", f"len={ln} {' '.join(flags)}")
                prev = cci
            time.sleep(0.008)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--minutes", type=float, default=8)
    ap.add_argument("--log", default="v4_capture.csv")
    args = ap.parse_args()

    s = Sniffer(args.minutes, args.log)
    t1 = threading.Thread(target=s.watch_cci_mgo, daemon=True)
    t2 = threading.Thread(target=s.watch_ctl, daemon=True)
    t1.start(); t2.start()
    print(f"[v4] started ({args.minutes}min). NOW unplug/replug the charger!",
          flush=True)
    try:
        while time.time() < s.t_end:
            time.sleep(0.5)
    except KeyboardInterrupt:
        pass
    s.running = False
    t1.join(timeout=3); t2.join(timeout=3)
    print("[v4] done", flush=True)


if __name__ == "__main__":
    main()
