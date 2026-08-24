#!/usr/bin/env python3 -x utf8
# -*- coding: utf-8 -*-
"""
ec_hexdump.py - EC RAM 十六进制转储 (只读)
用法: python ec_hexdump.py <start_hex> <end_hex> [outfile]
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from uniwill_ec import EcChannel


def hexdump(ec, start, end):
    lines = []
    for base in range(start, end + 1, 16):
        row = []
        ascii_part = ""
        for a in range(base, base + 16):
            if a > end:
                row.append("  ")
                continue
            v = ec.read_reg(a)
            if v is None:
                row.append("??")
                ascii_part += "?"
            else:
                row.append(f"{v:02X}")
                ascii_part += chr(v) if 32 <= v <= 126 else "."
        lines.append(f"{base:04X}  {' '.join(row)}  |{ascii_part}|")
        # 每行之间小延迟已在 read_reg 内部无, 这里靠WMI本身速度
    return lines


def main():
    start = int(sys.argv[1], 16) if len(sys.argv) > 1 else 0x07C0
    end = int(sys.argv[2], 16) if len(sys.argv) > 2 else 0x07DF
    out_file = sys.argv[3] if len(sys.argv) > 3 else None

    ec = EcChannel()
    lines = [f"EC RAM dump 0x{start:04X}-0x{end:04X}",
             f"time: {__import__('datetime').datetime.now().isoformat(timespec='seconds')}", ""]
    lines += hexdump(ec, start, end)
    text = "\n".join(lines)
    print(text)
    if out_file:
        with open(out_file, "w", encoding="utf-8") as f:
            f.write(text + "\n")


if __name__ == "__main__":
    main()
