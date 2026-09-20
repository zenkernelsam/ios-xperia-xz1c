#!/usr/bin/env python3
"""Runs INSIDE IDA: decompile an explicit address list (KEYSUBS.txt) into raw/.

Fills the gap of standalone sub_* helpers not matched by the name-family filter.
"""
import os
import re
import time

import ida_hexrays
import ida_funcs
import ida_name
import idaapi

HERE = "/Users/ciscohe/Desktop/Patch/ShadowRocket/analysis/.ida-mcp"
OUT = os.path.join(HERE, "raw")
LIST = os.path.join(HERE, "KEYSUBS.txt")
LOG = os.path.join(HERE, "verify.log")


def safe(n):
    return re.sub(r"[^0-9A-Za-z_.\-]", "_", n)[:180]


def log(m):
    with open(LOG, "a", encoding="utf-8") as f:
        f.write(f"[{time.strftime('%H:%M:%S')}] subset {m}\n")


def main():
    addrs = []
    with open(LIST) as f:
        for line in f:
            line = line.strip()
            if line and not line.startswith("#"):
                addrs.append(int(line, 16))
    done = 0
    fail = 0
    for a in addrs:
        n = ida_name.get_name(a) or f"sub_{a:X}"
        fn = ida_funcs.get_func(a)
        ea = fn.start_ea if fn else a
        p = os.path.join(OUT, f"{safe(n)}.{ea:x}.c")
        if os.path.exists(p) and os.path.getsize(p) > 30:
            continue
        try:
            c = ida_hexrays.decompile(ea)
            code = str(c) if c is not None else ""
        except Exception as e:  # noqa: BLE001
            code = f"// ERR {e}"
            fail += 1
        with open(p, "w", encoding="utf-8") as fh:
            fh.write(f"// {n} @ {ea:#x}\n")
            fh.write(code)
        done += 1
    log(f"count={len(addrs)} new={done} err={fail}")
    print(f"SUBSET count={len(addrs)} new={done} err={fail}")


main()
