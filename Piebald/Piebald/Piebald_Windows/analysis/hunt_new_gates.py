#!/usr/bin/env python3
"""Hunt new-in-0.6.0 gating/feature strings that might explain missing Pro features."""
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
    rb"[Ss]ave [&a][Nn][Dd] [Rr]egenerate", rb"save_and_regen\w*",
    rb"regenerate", rb"send_immediately", rb"send_now",
    rb"feature[_ ]flag\w*", rb"entitle\w*", rb"upgrade_to_pro\w*",
    rb"pro_feature\w*", rb"requires_pro\w*", rb"plan_required\w*",
    rb"subscription\.errors\.[a-zA-Z]+",
    rb"Only available on [Tt]he Pro plan",
    rb"queue[a-z_]*",
]
seen = set()
for pat in PATTERNS:
    hits = set()
    for m in re.finditer(pat, rd):
        s = m.group()
        # extend to full printable run
        a = m.start()
        while a > 0 and 0x20 <= rd[a-1] < 0x7f: a -= 1
        b = m.end()
        while b < len(rd) and 0x20 <= rd[b] < 0x7f: b += 1
        full = rd[a:b].decode("ascii", errors="replace")
        if len(full) <= 80:
            hits.add(full)
    print(f"== {pat.decode()} ==")
    for h in sorted(hits)[:14]:
        print("   ", h)
    print()
