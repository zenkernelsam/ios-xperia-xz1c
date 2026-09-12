#!/usr/bin/env python3
"""0.6.3: emulated xref — find LEA instructions whose RIP-relative target is a validator error string."""
import re, struct, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "0.6.0"))
from peutil_060 import PE

BASE = Path(__file__).resolve().parent.parent
pe = PE(BASE / "piebald_unpatched_0.6.3.exe")
data = pe.data
secs = {}
for n, va, vsz, roff, rsz in pe.sections:
    secs[n] = (pe.imagebase + va, roff, rsz)
tx_va, tx_off, tx_sz = secs[".text"]
tx = data[tx_off:tx_off+tx_sz]

# target strings (0.6.3 census addresses)
TARGETS = {
    0x147d773e8: "L3 noActive #1", 0x147d9a598: "L3 noActive #2",
    0x147e2eb78: "L3 noActive #3", 0x147eef280: "L3 noActive #4",
    0x147d773fe: "L3 onlyPro #1", 0x147d9a5ae: "L3 onlyPro #2",
    0x147e2eb8e: "L3 onlyPro #3", 0x147eef297: "L3 onlyPro #4",
    0x147d441e4: "L2 noSub #1", 0x147d66881: "L2 noSub #2", 0x147d83560: "L2 noSub #3",
    0x147dad088: "L2 noSub #4", 0x147e1fff0: "L2 noSub #5", 0x147e37ae4: "L2 noSub #6",
    0x147ef7db6: "L2 noSub #7",
}

# scan for lea reg,[rip+disp32]: REX 48/4C + 8D + modrm(mod=00, rm=101 => 05,0D,15,1D,25,2D,35,3D)
hits = {}
for m in re.finditer(rb"[\x48\x4c]\x8d[\x05\x0d\x15\x1d\x25\x2d\x35\x3d](....)", tx, re.S):
    disp = struct.unpack("<i", m.group(1))[0]
    insn_va = tx_va + m.start()
    target = insn_va + 7 + disp
    if target in TARGETS:
        hits.setdefault(target, []).append(insn_va)

print("=== LEA sites referencing validator error strings ===")
for t in sorted(hits):
    print(f"{TARGETS[t]:18s} str@{hex(t)}")
    for h in hits[t]:
        print(f"    lea @ VA {hex(h)}")

# also check 8-byte "(ptr,len)" style data refs in .rdata (Rust string pairs)
print("\n=== .rdata (ptr,len) data-refs to error strings ===")
rd_va, rd_off, rd_sz = secs[".rdata"]
rd = data[rd_off:rd_off+rd_sz]
pairs = {}
for t in TARGETS:
    pat = struct.pack("<Q", t)
    hits2 = [m.start() for m in re.finditer(re.escape(pat), rd)]
    for h in hits2:
        pairs.setdefault(t, []).append(rd_va + h)
for t in sorted(pairs):
    print(f"{TARGETS[t]:18s} str@{hex(t)} -> pair entries at {[hex(x) for x in pairs[t]]}")
