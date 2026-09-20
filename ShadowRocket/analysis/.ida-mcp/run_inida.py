#!/usr/bin/env python3
"""Host-side driver: ask IDA to run the in-process batch decompiler.

Single py_exec_file call -> IDA loops internally (no per-function HTTP)."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import idamcp_client as C  # noqa: E402

SCRIPT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "inida_decompile.py")

C.wait_ready()  # gate: ensure auto_analysis_ready before bulk decompile
res = C.call_tool("py_exec_file", {"file_path": SCRIPT})
print("RESULT:", res)
