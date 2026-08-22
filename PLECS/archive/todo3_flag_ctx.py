#!/usr/bin/env python3
"""待办3 v13: dump 标志赋值点上下文"""
import mmap, sys
from capstone import *

mode = sys.argv[1]
path = sys.argv[2]

if mode == 'x86_write':
    CENTER = 0x100073314; BACK = 45; FWD = 8
    md = Cs(CS_ARCH_X86, CS_MODE_64)
elif mode == 'arm_load1':
    CENTER = 0x100069D84; BACK = 30; FWD = 12
    md = Cs(CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN)
else:  # arm_load2
    CENTER = 0x100069ED4; BACK = 30; FWD = 12
    md = Cs(CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN)

with open(path, 'rb') as f:
    mm = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
    start = CENTER - 0x100000000 - BACK*8
    code = mm[start:CENTER - 0x100000000 + FWD*16 + 64]
    insns = list(md.disasm(code, 0x100000000 + start))
    print(f'=== [{mode}] 0x{CENTER:X} 上下文 ===')
    for ins in insns:
        if ins.address > CENTER + FWD*16: break
        mark = '   ; ★' if ins.address == CENTER else ''
        if ins.mnemonic in ('call','bl'): mark += ' ; CALL'
        print(f'{ins.address:x}:  {ins.mnemonic} {ins.op_str}{mark}')
    mm.close()
