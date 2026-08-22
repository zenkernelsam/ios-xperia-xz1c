#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Robust anchor-reference scan: skip-data disassembly (never stops on junk),
plus manual verification of the 0x140C6E2FB LEA."""
import struct, bisect
from capstone import *
from capstone import CS_OP_MEM
from capstone.x86 import X86_REG_RIP

EXE = "/Users/ciscohe/Downloads/PLECS/Unpatched/PLECS Windows 5.0.6/PLECS.exe"
d = open(EXE, 'rb').read()
IB = 0x140000000
SECS = [
    ('.text',    0x1000,    0x04225AFE, 0x400,     0x04225C00),
    ('.textidx', 0x4227000, 0x0009A27F, 0x4226000, 0x0009A400),
    ('.rdata',   0x442C2000,0x01567EE2, 0x42C0400, 0x01568000),
]
def rva2off(va):
    r = va - IB
    for n, srva, vs, ro, rs in SECS:
        if srva <= r < srva + max(vs, rs):
            return ro + (r - srva)
    return None

# ---- manual check of the known site ----
fo = rva2off(0x140C6E2F0)
print(f"bytes @0x140C6E2F0: {d[fo:fo+24].hex(' ')}")
# LEA at 0x140C6E2FB (48 8d 15 dd .. .. .. ..)
lea_site = 0x140C6E2FB
fo2 = rva2off(lea_site)
if d[fo2] == 0x48 and d[fo2+1] == 0x8D and (d[fo2+2] & 0xC7) == 0x05:
    disp = struct.unpack_from('<i', d, fo2+3)[0]
    tgt = lea_site + 7 + disp
    print(f"LEA @ {lea_site:#x} -> target {tgt:#x}  (SIGN= #1 = 0x1844be630)  match={tgt==0x1844BE630}")

# ---- robust full sweep ----
pdata_off, pdata_size = 0x5A76400, 0x224748
funcs = []
for i in range(pdata_size // 12):
    s, e, u = struct.unpack_from('<III', d, pdata_off + i*12)
    if s == 0: break
    funcs.append((IB+s, IB+e))

ANCHORS = {0x1845AF0B8:'Checkout succeeded', 0x1844BE630:'SIGN= #1', 0x1845B4E40:'SIGN= #2'}
md = Cs(CS_ARCH_X86, CS_MODE_64); md.detail = True

anchor_fns = {}
call_edges = {}
for idx, (fs, fe) in enumerate(funcs):
    fo_s, fo_e = rva2off(fs), rva2off(fe)
    if fo_s is None: continue
    code = d[fo_s:fo_e]
    n = len(code)
    pos = 0
    hits = []
    calls = set()
    while pos < n:
        ins = None
        for i in md.disasm(code[pos:], fs+pos, count=1):
            ins = i
        if ins is None:
            pos += 1          # skip junk byte
            continue
        if ins.mnemonic == 'call' and ins.op_str.startswith('0x'):
            calls.add(int(ins.op_str, 16))
        for op in ins.operands:
            if op.type == CS_OP_MEM and op.mem.base == X86_REG_RIP:
                tgt = ins.address + ins.size + op.mem.disp
                if tgt in ANCHORS:
                    hits.append((ins.address, ANCHORS[tgt]))
        pos += ins.size
    if hits:
        anchor_fns[fs] = hits
    if calls:
        call_edges[fs] = calls
    if (idx+1) % 30000 == 0:
        print(f"    {idx+1}/{len(funcs)}")

print("\n[+] functions referencing FlexNet anchors (robust scan):")
for f, hits in sorted(anchor_fns.items()):
    print(f"    func {f:#x}: {hits}")
