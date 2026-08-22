#!/usr/bin/env python3
"""待办3 v11: 回溯调用者中 [obj+0x261] 标志字节的计算来源"""
import mmap, sys
from capstone import *

ARCH = sys.argv[1]
path = sys.argv[2]
# 调用者: x86 0x100074B70 处 call init; arm64 0x10006ACEC 处 bl init
CALLSITE = 0x100074B70 if ARCH == 'x86' else 0x10006ACEC
md = Cs(CS_ARCH_X86, CS_MODE_64) if ARCH == 'x86' else Cs(CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN)

with open(path, 'rb') as f:
    mm = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
    # 向前回溯 0x800 字节找标志来源
    start = CALLSITE - 0x100000000 - 0x800
    code = mm[start:CALLSITE - 0x100000000 + 0x40]
    insns = list(md.disasm(code, 0x100000000 + start))
    print(f'=== [{ARCH}] 调用点 0x{CALLSITE:X} 前 0x800 字节回溯 ===')
    for ins in insns:
        mark = ''
        if ARCH == 'x86' and ('0x188' in ins.op_str or '0x260' in ins.op_str or '0x261' in ins.op_str):
            mark = '   ; ★★★ 标志相关'
        if ARCH != 'x86' and ('w21' in ins.op_str or 'x21' in ins.op_str or '#0x261' in ins.op_str):
            mark = '   ; ★★★ 标志相关'
        if ins.mnemonic in ('call','bl'):
            mark += ' ; CALL'
        print(f'{ins.address:x}:  {ins.mnemonic} {ins.op_str}{mark}')
    mm.close()
