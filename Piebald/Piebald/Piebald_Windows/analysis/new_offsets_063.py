#!/usr/bin/env python3
"""0.6.3: NEW-offset scans — struct shifted +0x10 (status=+0x42, plan=+0x40)."""
import re, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "0.6.0"))
from peutil_060 import PE

BASE = Path(__file__).resolve().parent.parent
pe = PE(BASE / "piebald_unpatched_0.6.3.exe")
data = pe.data
for n, va, vsz, roff, rsz in pe.sections:
    if n == ".text":
        tx = data[roff:roff+rsz]; tx_va = pe.imagebase + va

# L2 status disc reads at +42h
print("=== movzx r32, byte [reg+42h] (L2 status reads, new offset) ===")
for pat, desc in [
    (rb"\x0f\xb6\x42\x42", "movzx eax,[rdx+42h]"),
    (rb"\x0f\xb6\x43\x42", "movzx eax,[rbx+42h]"),
    (rb"\x0f\xb6\x41\x42", "movzx eax,[rcx+42h]"),
    (rb"\x44\x0f\xb6\x42\x42", "movzx r8d,[rdx+42h] (REX)"),
    (rb"\x44\x0f\xb6\x43\x42", "movzx r8d,[rbx+42h] (REX)"),
]:
    hits = [m.start() for m in re.finditer(pat, tx)]
    print(f"{desc}: {len(hits)}", [hex(tx_va+h) for h in hits[:12]])

print()
print("=== cmp byte [r+40h], 0 (plan check, new offset) ===")
for pat, desc in [(rb"\x80\x7a\x40\x00", "[rdx+40h]"), (rb"\x80\x7b\x40\x00", "[rbx+40h]"),
                  (rb"\x80\x79\x40\x00", "[rcx+40h]"), (rb"\x80\x7e\x40\x00", "[rsi+40h]")]:
    hits = [m.start() for m in re.finditer(pat, tx)]
    print(f"{desc}: {len(hits)}", [hex(tx_va+h) for h in hits[:12]])

print()
print("=== NEW sync-gate signature attempt (status+42, plan+40) ===")
TIGHT = re.compile(
    rb"\x48\x8b.\x48\x83[\xf8-\xff]\x02\x74."
    rb"\x44\x0f\xb6[\x40-\x7f]\x42\x41\x80[\xf8-\xff]\x03\x74."
    rb"\x80[\x78-\x7f]\x40\x00\x74.")
LOOSE = re.compile(
    rb"\x48\x83[\xf8-\xff]\x02\x74."
    rb"\x44\x0f\xb6[\x40-\x7f]\x42\x41\x80[\xf8-\xff]\x03\x74."
    rb"\x80[\x78-\x7f]\x40\x00\x74.")
seen = {}
for m in TIGHT.finditer(tx): seen[m.start()] = "TIGHT"
for m in LOOSE.finditer(tx): seen.setdefault(m.start(), "LOOSE")
print(f"hits: {len(seen)}")
for off in sorted(seen):
    print(f"  [{seen[off]}] VA {hex(tx_va+off)}  {tx[off:off+23].hex(' ')}")
