#!/usr/bin/env python3
"""0.6.3: LEA clusters for ALL error-string pools."""
import re, struct, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "0.6.0"))
from peutil_060 import PE

BASE = Path(__file__).resolve().parent.parent
pe = PE(BASE / "piebald_unpatched_0.6.3.exe")
data = pe.data
secs = {n: (pe.imagebase + va, roff, rsz) for n, va, vsz, roff, rsz in pe.sections}
tx_va, tx_off, tx_sz = secs[".text"]
tx = data[tx_off:tx_off+tx_sz]

POOLS = {
    "L3.A": 0x147d773e8, "L3.B": 0x147d9a598, "L3.C": 0x147e2eb78, "L3.D": 0x147eef280,
    "L2.A": 0x147d441e4, "L2.B": 0x147d66881, "L2.C": 0x147d83560, "L2.D": 0x147dad088,
    "L2.E": 0x147e1fff0, "L2.F": 0x147e37ae4, "L2.G": 0x147ef7db6,
}
WIN = 200

for label, sva in sorted(POOLS.items()):
    sites = []
    for m in re.finditer(rb"[\x48\x4c]\x8d[\x05\x0d\x15\x1d\x25\x2d\x35\x3d](....)", tx, re.S):
        disp = struct.unpack("<i", m.group(1))[0]
        insn_va = tx_va + m.start()
        target = insn_va + 7 + disp
        if target <= sva < target + WIN:
            sites.append(insn_va)
    if sites:
        lo, hi = min(sites), max(sites)
        print(f"{label} str@{hex(sva)}: {len(sites)} lea sites, region {hex(lo)}..{hex(hi)}")
        # sub-clusters
        sites.sort()
        clusters = []
        cur = [sites[0]]
        for s in sites[1:]:
            if s - cur[-1] > 0x800:
                clusters.append((cur[0], cur[-1]))
                cur = [s]
            else:
                cur.append(s)
        clusters.append((cur[0], cur[-1]))
        for c in clusters:
            print(f"      sub-cluster {hex(c[0])}..{hex(c[1])}")
    else:
        print(f"{label} str@{hex(sva)}: NO lea sites")
