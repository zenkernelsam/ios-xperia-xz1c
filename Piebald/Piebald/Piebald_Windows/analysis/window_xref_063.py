#!/usr/bin/env python3
"""0.6.3: windowed xref emulation — LEA/pointer targets that COVER the error substrings."""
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
rd_va, rd_off, rd_sz = secs[".rdata"]
rd = data[rd_off:rd_off+rd_sz]

STRINGS = {
    "noActive": 0x147d773e8, "onlyPro": 0x147d773fe, "payFail": 0x147d7741c,
    "noSubscription": 0x147d441e4, "trialExpired": 0x147d44206, "genericSecurity": 0x147d44257,
}
WIN = 200  # pool-base may sit up to N bytes before the substring

def covers(target, s):
    return target <= s < target + WIN

# ---- LEA scan ----
print("=== LEA sites (window) ===")
for sname, sva in STRINGS.items():
    sites = []
    for m in re.finditer(rb"[\x48\x4c]\x8d[\x05\x0d\x15\x1d\x25\x2d\x35\x3d](....)", tx, re.S):
        disp = struct.unpack("<i", m.group(1))[0]
        insn_va = tx_va + m.start()
        target = insn_va + 7 + disp
        if covers(target, sva):
            sites.append((insn_va, target))
    print(f"{sname} str@{hex(sva)}: {len(sites)} lea sites")
    for va, t in sites[:12]:
        print(f"    lea @ {hex(va)} -> {hex(t)}")

# ---- pointer scan (8-byte values anywhere) ----
print("\n=== 8-byte ptr values (window), scanned in .rdata/.data ===")
for sname, sva in STRINGS.items():
    found = []
    for secname in (".rdata", ".data"):
        _, off, sz = secs[secname]
        body = data[off:off+sz]
        base_va = pe.imagebase + dict((n,v) for n,v,_,_,_ in [(x[0],x[1],0,0,0) for x in pe.sections])[secname]
        for i in range(0, len(body)-7, 1):
            v = struct.unpack_from("<Q", body, i)[0]
            if covers(v, sva):
                found.append((secname, base_va + i, v))
    print(f"{sname}: {len(found)} ptr entries")
    for sec, va, v in found[:8]:
        print(f"    {sec} @ {hex(va)} = {hex(v)}")
