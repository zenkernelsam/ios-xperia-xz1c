#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Capstone disassembly of the .textidx function containing the EB patch site.
Function RVA 0x4232F10..0x4233656 -> VA 0x144232F10 (ImageBase 0x140000000).
.textidx: rawoff 0x4226000 <-> RVA 0x4227000."""
from capstone import *

EXE = "/Users/ciscohe/Downloads/PLECS/Unpatched/PLECS Windows 5.0.6/PLECS.exe"
d = open(EXE, 'rb').read()

FUNC_RVA   = 0x4232F10
FUNC_SIZE  = 0x746
RAW_BASE   = 0x4226000
RVA_BASE   = 0x4227000
VA_BASE    = 0x140000000

fo = FUNC_RVA - RVA_BASE + RAW_BASE
code = d[fo:fo+FUNC_SIZE]
va_start = VA_BASE + FUNC_RVA

md = Cs(CS_ARCH_X86, CS_MODE_64)
md.detail = False

PATCH_VA = VA_BASE + 0x423303A

print(f"function VA {va_start:#x} .. {va_start+FUNC_SIZE:#x}  (EB site @ {PATCH_VA:#x})\n")
for ins in md.disasm(code, va_start):
    mark = ''
    if ins.address == PATCH_VA:
        mark = '   <<<<< PATCH SITE (75->eb)'
    if ins.address >= va_start + FUNC_SIZE:
        break
    print(f"  {ins.address:#x}  {ins.mnemonic:<8} {ins.op_str}{mark}")
