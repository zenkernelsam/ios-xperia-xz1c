#!/usr/bin/env python3
"""0.6.3: window xref for status enum string + LEA scan for 'active' etc."""
import re, struct, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "0.6.0"))
from peutil_060 import PE

BASE = Path(__file__).resolve().parent.parent
pe = PE(BASE / "piebald_unpatched_0.6.3.exe")
data = pe.data
for n, va, vsz, roff, rsz in pe.sections:
    if n == ".text":
        tx = data[roff:roff+rsz]; tx_va = pe.imagebase + va

STR_ACTIVE = 0x147D2134B   # "activepaused..." merged pool
WIN = 0x90

hits = []
for m in re.finditer(rb"[\x48\x4c]\x8d[\x05\x0d\x15\x1d\x25\x2d\x35\x3d](....)", tx, re.S):
    disp = struct.unpack("<i", m.group(1))[0]
    insn_va = tx_va + m.start()
    target = insn_va + 7 + disp
    if target <= STR_ACTIVE < target + WIN or (STR_ACTIVE <= target < STR_ACTIVE + 0x40):
        hits.append((insn_va, target))

print(f"LEAs covering 'active' pool: {len(hits)}")
for va, t in sorted(hits):
    print(f"  lea @ {hex(va)} -> {hex(t)}")

# also scan for direct string refs by any reg to exactly ['active'..pool start+0x40]
hits2 = []
for m in re.finditer(rb"[\x48\x4c]\x8d[\x05\x0d\x15\x1d\x25\x2d\x35\x3d](....)", tx, re.S):
    disp = struct.unpack("<i", m.group(1))[0]
    insn_va = tx_va + m.start()
    target = insn_va + 7 + disp
    if 0x147D2134B <= target < 0x147D21410:
        hits2.append((insn_va, target))
print(f"\nexact-range LEAs (0x147D2134B..0x147D21410): {len(hits2)}")
for va, t in sorted(set(hits2)):
    print(f"  lea @ {hex(va)} -> {hex(t)}")
