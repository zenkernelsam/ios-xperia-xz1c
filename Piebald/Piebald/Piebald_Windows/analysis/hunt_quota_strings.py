#!/usr/bin/env python3
"""Hunt quota/limit error strings in 0.6.0 .rdata."""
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

PATTERNS = [
    rb"[Qq]uota[a-zA-Z_]*", rb"limit[_ ]reached", rb"usage[_ ]limit\w*",
    rb"[Ll]imit exceeded\w*", rb"out of (?:credits|tokens|usage)\w*",
    rb"rate[_ ]limit\w*", rb"upgrade[a-z_ ]{0,30}", rb"exceeded",
    rb"remaining", rb"unlimited", rb"reset_at", rb"percent",
]
seen = set()
for pat in PATTERNS:
    hits = set()
    for m in re.finditer(pat, rd):
        a = m.start()
        while a > 0 and 0x20 <= rd[a-1] < 0x7f: a -= 1
        b = m.end()
        while b < len(rd) and 0x20 <= rd[b] < 0x7f: b += 1
        full = rd[a:b].decode("ascii", errors="replace")
        if len(full) <= 100:
            hits.add(full)
    print(f"== {pat.decode()} ({len(hits)}) ==")
    for h in sorted(hits)[:16]:
        print("   ", h)
    print()
