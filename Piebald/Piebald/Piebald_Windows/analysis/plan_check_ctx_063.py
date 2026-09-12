#!/usr/bin/env python3
"""0.6.3: dump context around all `cmp byte [rdx+30h],0` (plan check candidates)."""
import re, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "0.6.0"))
from peutil_060 import PE

BASE = Path(__file__).resolve().parent.parent
pe = PE(BASE / "piebald_unpatched_0.6.3.exe")
data = pe.data
tx_va = None
for n, va, vsz, roff, rsz in pe.sections:
    if n == ".text":
        tx = data[roff:roff+rsz]; tx_va = pe.imagebase + va

print("=== contexts of `80 7a 30 00` (cmp byte[rdx+30h],0) ===")
for m in re.finditer(rb"\x80\x7a\x30\x00", tx):
    h = m.start()
    va = tx_va + h
    # print 8 bytes before (the None check zone) and 6 after (the jz)
    before = tx[max(0,h-12):h]
    after = tx[h:h+8]
    print(f"{hex(va)}: {before.hex(' ')} | {after.hex(' ')}")

print()
print("=== contexts of `83 3a 02` (cmp dword[rdx],2 None32) ===")
for m in re.finditer(rb"\x83\x3a\x02", tx):
    h = m.start()
    va = tx_va + h
    after = tx[h:h+10]
    print(f"{hex(va)}: {after.hex(' ')}")
