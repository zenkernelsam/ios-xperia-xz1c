#!/usr/bin/env python3
"""0.6.3: complete list of movzx [reg+42h] hits, decoded by register."""
import re, sys, collections
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "0.6.0"))
from peutil_060 import PE

BASE = Path(__file__).resolve().parent.parent
pe = PE(BASE / "piebald_unpatched_0.6.3.exe")
data = pe.data
for n, va, vsz, roff, rsz in pe.sections:
    if n == ".text":
        tx = data[roff:roff+rsz]; tx_va = pe.imagebase + va

allhits = collections.defaultdict(list)
# movzx r32, byte [reg+42h]: 0F B6 modrm 42  (modrm rm encodes base reg)
# REX variant: 44 0F B6 modrm 42
for m in re.finditer(rb"[\x44]?\x0f\xb6[\x40-\x7f]\x42", tx):
    b = tx[m.start():m.end()]
    modrm = b[-2]
    reg = modrm & 7
    if len(b) == 5:  # REX 44 => r8..r15
        forms = {0: "r8", 1: "r9", 2: "r10", 3: "r11", 5: "r13", 6: "r14", 7: "r15"}
    else:
        forms = {0: "eax(rax)", 1: "ecx(rcx)", 2: "edx(rdx)", 3: "ebx(rbx)",
                 5: "ebp(rbp)", 6: "esi(rsi)", 7: "edi(rdi)"}
    allhits[forms.get(reg, "?")].append(m.start())

for reg, offs in sorted(allhits.items()):
    print(f"[{reg}+42h]: {len(offs)}")
    print("   ", [hex(tx_va + o) for o in offs])
