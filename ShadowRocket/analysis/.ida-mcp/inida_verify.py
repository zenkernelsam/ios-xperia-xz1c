#!/usr/bin/env python3
"""Runs INSIDE IDA: verify completeness of raw/ against the collector's rules.

Uses the SAME name families and filename scheme as inida_decompile.py, then
checks every expected file exists with a non-trivial body (and is not an ERR).
Writes a summary to verify.log on the host filesystem.
"""
import os
import re
import time

import ida_funcs
import idautils

OUT = "/Users/ciscohe/Desktop/Patch/ShadowRocket/analysis/.ida-mcp/raw"
LOG = "/Users/ciscohe/Desktop/Patch/ShadowRocket/analysis/.ida-mcp/verify.log"

PAT = re.compile(
    r"(Backend |Session|Socket|Tunnel|Stream|Manager |Context|Dispatcher|"
    r"Mux|Mitm|ControlChannel|Resolver|Scheduler|DLW|-\[|\+\[|"
    r"wa_sudoku_|_wireguard_|_trie_|vless_enc_|_OpenSSL|_SSL_|_ssh_|_wa_|"
    r"_blake3|_sodium|_crypto_)"
)


def safe(n):
    return re.sub(r"[^0-9A-Za-z_.\-]", "_", n)[:180]


def main():
    total = 0
    present = 0
    missing = []
    err = []
    short = []
    for f in idautils.Functions():
        n = ida_funcs.get_func_name(f)
        if not n or not PAT.search(n):
            continue
        total += 1
        p = os.path.join(OUT, f"{safe(n)}.{f:x}.c")
        if not os.path.exists(p):
            missing.append(f"{n} @ {f:#x}")
            continue
        if os.path.getsize(p) <= 30:
            short.append(f"{n} @ {f:#x}")
            continue
        # detect error dumps
        try:
            with open(p, "r", encoding="utf-8", errors="ignore") as fh:
                fh.readline()
                line2 = fh.readline()
            if line2.startswith("// ERR"):
                err.append(n)
                continue
        except Exception:
            pass
        present += 1
    done_ok = present
    with open(LOG, "a", encoding="utf-8") as w:
        w.write(f"[{time.strftime('%H:%M:%S')}] verify total={total} ok={done_ok} "
                f"missing={len(missing)} short={len(short)} err={len(err)}\n")
        for m in missing[:30]:
            w.write(f"  MISSING {m}\n")
        for m in short[:30]:
            w.write(f"  SHORT {m}\n")
        for m in err[:30]:
            w.write(f"  ERR {m}\n")
    print(f"VERIFY total={total} ok={done_ok} missing={len(missing)} "
          f"short={len(short)} err={len(err)}")
    if missing:
        print("MISSING_SAMPLE " + " | ".join(missing[:5]))


main()
