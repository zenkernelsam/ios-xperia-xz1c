#!/usr/bin/env python3
"""Probe 0.6.0 Status enum string layout (did the enum change?)."""
import re, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from peutil_060 import PE

pe = PE(Path(__file__).resolve().parent / "piebald_unpatched_0.6.0.exe")
rd = None
for n, va, vsz, roff, rsz in pe.sections:
    if n == ".rdata":
        rd = pe.data[roff:roff+rsz]
        rd_va = pe.imagebase + va
assert rd is not None

probes = [b"activetrialcanceledpast_duepausedtrialing",   # 0.5.2 exact table
          b"activetrial", b"active", b"past_duepausedtrialing",
          b"trialcanceledpast_duepausedtrialing",
          b"incompleteexpired",                            # common new variants
          b"past_due", b"trialing", b"canceled", b"paused"]
for t in probes:
    hits = [m.start() for m in re.finditer(re.escape(t), rd)]
    print(f"{t.decode():45s} x{len(hits)}  {[hex(rd_va+h) for h in hits[:8]]}")

# dump context around first 'active' occurrence to see the merged pool layout
i = rd.find(b"\x00active")
if i < 0:
    i = rd.find(b"active")
print("\ncontext around 'active':")
chunk = rd[max(0,i-64):i+128]
print(repr(chunk))
