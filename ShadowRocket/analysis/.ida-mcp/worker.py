#!/usr/bin/env python3
"""Unattended background analyst for the ShadowRocket PacketTunnel IDB.

Drives the local ida-pro-mcp server over HTTP to decompile protocol backend
methods and dumps raw pseudocode to disk (raw/), while appending progress to
worker.log. Designed to be launched in the background and polled.

Usage:
  python3 worker.py                # run to completion (all backend methods)
  python3 worker.py --loop         # run forever, re-scanning
"""
import json
import os
import re
import time
import sys
import argparse

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import idamcp_client as C  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
RAW = os.path.join(HERE, "raw")
LOG = os.path.join(HERE, "worker.log")
os.makedirs(RAW, exist_ok=True)


def log(msg):
    line = f"[{time.strftime('%H:%M:%S')}] {msg}"
    print(line, flush=True)
    with open(LOG, "a", encoding="utf-8") as f:
        f.write(line + "\n")


def safe(name):
    return re.sub(r"[^0-9A-Za-z_.\-]", "_", name)[:180]


FILTERS = [
    "*Backend *", "*Session*", "*Tunnel*", "*Socket*", "*Stream*",
    "*Manager *", "*Context*", "*Dispatcher*", "*Mux*", "*Mitm*",
    "*ControlChannel*", "*Resolver*", "*Scheduler*",
    "wa_sudoku_*", "_wireguard_*", "_trie_*", "vless_enc_*",
    # broad second sweep: full DLW ObjC surface
    "DLW*", "-[DLW*", "+[DLW*",
    # third sweep: all remaining ObjC (incl. non-DLW categories)
    "-[*", "+[*",
    # fourth sweep: customized / self-dev C libs
    "_OpenSSL*", "_SSL_*", "_ssh_*", "_wa_*", "_blake3*", "_sodium*", "_crypto_*",
]


def _toint(v):
    if isinstance(v, str) and v.lower().startswith("0x"):
        return int(v, 16)
    return int(v)


def _query_all(flt):
    """Page through entity_query until next_offset is null."""
    out = []
    offset = 0
    for _ in range(200):
        r = C.call_tool("entity_query", {"queries": [{
            "kind": "functions", "filter": flt, "count": 200,
            "fields": ["name", "addr", "size"], "sort_by": "name", "offset": offset,
        }]})
        try:
            q = r["result"][0]
        except Exception as e:
            log(f"query[{flt}] err {e}")
            break
        out += q.get("data", [])
        nxt = q.get("next_offset")
        if nxt is None:
            break
        offset = nxt
    return out


def get_targets():
    """Comprehensive coverage: protocol/session/helper ObjC classes + self-dev C."""
    seen = {}
    for flt in FILTERS:
        for d in _query_all(flt):
            seen[_toint(d["addr"])] = (d["name"], _toint(d["addr"]), _toint(d.get("size", 0)))
    return list(seen.values())


def already(path):
    return os.path.exists(path) and os.path.getsize(path) > 40


def run_once(force=False):
    targets = get_targets()
    log(f"targets: {len(targets)}")
    done = 0
    for name, addr, size in targets:
        p = os.path.join(RAW, f"{safe(name)}.{addr:x}.c")
        if not force and already(p):
            continue
        try:
            res = C.call_tool("decompile", {"addr": name, "include_addresses": False})
            code = res.get("code") or res.get("error") or ""
            with open(p, "w", encoding="utf-8") as f:
                f.write(f"// {name} @ {addr:#x} size={size:#x}\n")
                f.write(code)
            done += 1
            log(f"  decompiled {name} ({len(code)} chars) -> {os.path.basename(p)}")
        except Exception as e:
            log(f"  FAIL {name}: {e}")
        time.sleep(0.1)
    log(f"pass done, new={done}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--loop", action="store_true")
    ap.add_argument("--force", action="store_true", help="overwrite existing dumps")
    args = ap.parse_args()
    log(f"worker start (force={args.force})")
    C.wait_ready()  # gate: do not collect against a half-loaded / regenerating IDB
    while True:
        try:
            run_once(args.force)
        except Exception as e:
            log(f"run_once error: {e}")
        if not args.loop:
            break
        time.sleep(30)
    log("worker exit")


if __name__ == "__main__":
    main()
