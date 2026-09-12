#!/usr/bin/env python3
"""0.6.3: disk-side search for L2-style status reads + struct offset shifts."""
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

print("=== L2-style status movzx (non-REX forms) ===")
for pat, desc in [
    (rb"\x0f\xb6\x42\x32", "movzx eax,[rdx+32h]"),
    (rb"\x0f\xb6\x43\x32", "movzx eax,[rbx+32h]"),
    (rb"\x0f\xb6\x41\x32", "movzx eax,[rcx+32h]"),
    (rb"\x0f\xb6\x46\x32", "movzx eax,[rsi+32h]"),
    (rb"\x0f\xb6\x47\x32", "movzx eax,[rdi+32h]"),
]:
    hits = [m.start() for m in re.finditer(pat, tx)]
    print(f"{desc}: {len(hits)}", [hex(tx_va+h) for h in hits[:10]])

print()
print("=== all movzx byte [reg+disp] for disp 0x28..0x40 (field access cluster) ===")
for disp in range(0x28, 0x40):
    pat = rb"\x0f\xb6[\x40-\x7f]\x" + format(disp, "02x").encode()
    hits = [m.start() for m in re.finditer(pat, tx)]
    if hits:
        print(f"  disp +{disp:#04x}: {len(hits)} hits", [hex(tx_va+h) for h in hits[:6]])
