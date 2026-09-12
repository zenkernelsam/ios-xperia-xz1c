#!/usr/bin/env python3
"""0.6.3: scan ALL sections for 8-byte pointers to the error strings."""
import struct, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "0.6.0"))
from peutil_060 import PE

BASE = Path(__file__).resolve().parent.parent
pe = PE(BASE / "piebald_unpatched_0.6.3.exe")
data = pe.data

TARGETS = {
    0x147d773e8: "L3 noActive #1", 0x147d773fe: "L3 onlyPro #1",
    0x147d7741c: "L3 payFail #1",
    0x147d441e4: "L2 noSub #1",
}

for t, label in TARGETS.items():
    pat = struct.pack("<Q", t)
    found = []
    for n, va, vsz, roff, rsz in pe.sections:
        body = data[roff:roff+rsz]
        start = 0
        while True:
            i = body.find(pat, start)
            if i < 0: break
            found.append((n, pe.imagebase + va + i if n != ".idata" else i, roff + i))
            start = i + 1
    print(f"{label} str@{hex(t)}: {len(found)} pointer occurrences")
    for sec, va, off in found[:10]:
        print(f"    in {sec}: file_off {hex(off)} va {hex(va)}")
    print()
