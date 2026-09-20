#!/usr/bin/env python3
"""Runs INSIDE IDA (via ida-pro-mcp py_exec_file).

Decompiles all matching functions in-process (no per-call HTTP round trips) and
writes each to raw/.  Skips files already present (>40 bytes) so it is resumable.
Progress is appended to inida.log on the HOST filesystem.
"""
import os
import re
import time

import ida_hexrays
import ida_funcs
import idautils

OUT = "/Users/ciscohe/Desktop/Patch/ShadowRocket/analysis/.ida-mcp/raw"
LOG = "/Users/ciscohe/Desktop/Patch/ShadowRocket/analysis/.ida-mcp/inida.log"

# Name families to capture (application layer + customized C libs).
PAT = re.compile(
    r"(Backend |Session|Socket|Tunnel|Stream|Manager |Context|Dispatcher|"
    r"Mux|Mitm|ControlChannel|Resolver|Scheduler|DLW|-\[|\+\[|"
    r"wa_sudoku_|_wireguard_|_trie_|vless_enc_|_OpenSSL|_SSL_|_ssh_|_wa_|"
    r"_blake3|_sodium|_crypto_)"
)


def safe(n):
    return re.sub(r"[^0-9A-Za-z_.\-]", "_", n)[:180]


def log(m):
    with open(LOG, "a", encoding="utf-8") as f:
        f.write(f"[{time.strftime('%H:%M:%S')}] {m}\n")


def main():
    os.makedirs(OUT, exist_ok=True)
    log("inida start")
    t0 = time.time()
    done = 0
    skipped = 0
    scanned = 0
    for f in idautils.Functions():
        n = ida_funcs.get_func_name(f)
        if not n or not PAT.search(n):
            continue
        scanned += 1
        p = os.path.join(OUT, f"{safe(n)}.{f:x}.c")
        if os.path.exists(p) and os.path.getsize(p) > 30:
            skipped += 1
            continue
        try:
            c = ida_hexrays.decompile(f)
            code = str(c) if c is not None else ""
        except Exception as e:  # noqa: BLE001
            code = f"// ERR {e}"
        try:
            with open(p, "w", encoding="utf-8") as fh:
                fh.write(f"// {n} @ {f:#x}\n")
                fh.write(code)
            done += 1
        except Exception as e:  # noqa: BLE001
            log(f"write fail {n}: {e}")
        if done and done % 500 == 0:
            log(f"progress done={done} skipped={skipped} scanned={scanned} "
                f"elapsed={int(time.time()-t0)}s")
    log(f"inida done done={done} skipped={skipped} scanned={scanned} "
        f"elapsed={int(time.time()-t0)}s")
    print(f"INIDA_DONE done={done} skipped={skipped} scanned={scanned}")


main()
