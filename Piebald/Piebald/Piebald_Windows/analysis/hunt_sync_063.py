#!/usr/bin/env python3
"""0.6.3: hunt for sync-gate refactor — relaxed component-wise search."""
import re, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "0.6.0"))
from peutil_060 import PE

BASE = Path(__file__).resolve().parent.parent
pe = PE(BASE / "piebald_unpatched_0.6.3.exe")
data = pe.data
for n, va, vsz, roff, rsz in pe.sections:
    if n == ".text":
        tx = data[roff:roff+rsz]
        tx_va = pe.imagebase + va

# Component probes
probes = {
    "none64 cmp+cjz [48 83 f9 02 74]": rb"\x48\x83\xf9\x02\x74.",
    "status movzx rdx [44 0f b6 42 32]": rb"\x44\x0f\xb6\x42\x32",
    "status movzx rbx? [44 0f b6 43 32]": rb"\x44\x0f\xb6\x43\x32",
    "status movzx any [0f b6 4? 32 w/ REX]": rb"\x44\x0f\xb6[\x40-\x7f]\x32",
    "past_due cmp r8b,3 [41 80 f8 03]": rb"\x41\x80\xf8\x03",
    "plan cmp [rdx+30h],0 [80 7a 30 00]": rb"\x80\x7a\x30\x00",
    "plan cmp [r+30h],0 any [80 7? 30 00]": rb"\x80[\x78-\x7f]\x30\x00",
}
for name, pat in probes.items():
    hits = [m.start() for m in re.finditer(pat, tx)]
    print(f"{name}: {len(hits)}")
    if len(hits) <= 20:
        for h in hits[:20]:
            print(f"    VA {hex(tx_va+h)}")

# co-occurrence: none64 zjz within 40 bytes of plan cmp
print("\n=== co-occurrence clusters (none-cmp .. plan-cmp within 40B) ===")
none_hits = [m.start() for m in re.finditer(rb"\x48\x83\xf9\x02\x74.", tx)]
plan_hits = [m.start() for m in re.finditer(rb"\x80[\x78-\x7f]\x30\x00", tx)]
clusters = []
for nh in none_hits:
    for ph in plan_hits:
        if 0 < ph - nh <= 40:
            clusters.append((nh, ph))
print(f"clusters: {len(clusters)}")
for nh, ph in clusters:
    print(f"  none@ VA {hex(tx_va+nh)}  plan@ VA {hex(tx_va+ph)}  span={ph-nh}")
    print(f"    bytes: {tx[nh:ph+7].hex(' ')}")
