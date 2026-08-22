#!/usr/bin/env python3
"""待办3 v15: arm64 [sp+0x1c] 写入点上下文 (w20 来源)"""
import mmap, sys
from capstone import *

path = '/Users/ciscohe/Downloads/PLECS/extracted/4.9.10_maca64.app/Contents/MacOS/PLECS'
CENTER = 0x100069A10

with open(path, 'rb') as f:
    mm = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
    start = CENTER - 0x100000000 - 0x180
    code = mm[start:CENTER - 0x100000000 + 0x80]
    md = Cs(CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN)
    insns = list(md.disasm(code, 0x100000000 + start))
    print(f'=== [arm64] 0x{CENTER:X} (str w20,[sp,#0x1c]) 前后文 ===')
    for ins in insns:
        if ins.address > CENTER + 0x60: break
        mark = '   ; ★' if ins.address == CENTER else ''
        if ins.mnemonic in ('bl',): mark += ' ; CALL'
        # 标记 w20 相关
        if 'w20' in ins.op_str or 'x20' in ins.op_str:
            mark += ' ; ← w20'
        print(f'{ins.address:x}:  {ins.mnemonic} {ins.op_str}{mark}')
    mm.close()
