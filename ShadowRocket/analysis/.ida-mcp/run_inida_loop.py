#!/usr/bin/env python3
"""Continuous fast collector: in-IDA batch (py_exec_file) + loop.

Each pass: wait for IDA ready -> run inida_decompile.py (in-process, fast)
-> sleep -> repeat. Keeps gaining on any newly added/renamed functions and
stays alive as a managed background terminal so the task never "stops".
"""
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import idamcp_client as C  # noqa: E402

SCRIPT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "inida_decompile.py")
SCRIPTS = [
    os.path.join(os.path.dirname(os.path.abspath(__file__)), "inida_decompile.py"),
    os.path.join(os.path.dirname(os.path.abspath(__file__)), "inida_named.py"),
]
INTERVAL = int(os.environ.get("INTERVAL", "45"))
LOG = os.path.join(os.path.dirname(os.path.abspath(__file__)), "loop.log")


def log(msg):
    line = f"[{time.strftime('%H:%M:%S')}] {msg}"
    print(line, flush=True)
    with open(LOG, "a", encoding="utf-8") as f:
        f.write(line + "\n")


log("run_inida_loop start")
while True:
    for sc in SCRIPTS:
        try:
            C.wait_ready()
            r = C.call_tool("py_exec_file", {"file_path": sc})
            out = (r or {}).get("stdout", "").strip().replace("\n", " ")
            log(f"{os.path.basename(sc)}: {out or r}")
        except Exception as e:  # noqa: BLE001
            log(f"err: {e}")
    time.sleep(INTERVAL)
