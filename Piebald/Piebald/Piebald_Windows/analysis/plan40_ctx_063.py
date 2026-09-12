#!/usr/bin/env python3
"""0.6.3: full context dump of every `80 7a 40 00` plan-check site."""
import re, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "0.6.0"))
from peutil_060 import PE

BASE = Path(__file__).resolve().parent.parent
pe = PE(BASE / "piebald_unpatched_0.6.3.exe")
data = pe.data
for n, va, vsz, roff, rsz in pe.sections:
    if n == ".text":
        tx = data[roff:roff+rsz]; tx_va = pe.imagebase + va

for m in re.finditer(rb"\x80\x7a\x40\x00", tx):
    h = m.start()
    va = tx_va + h
    back = tx[max(0, h-22):h]
    fwd = tx[h:h+10]
    print(f"{hex(va)}")
    print(f"    back: {back.hex(' ')}")
    print(f"    fwd : {fwd.hex(' ')}")
