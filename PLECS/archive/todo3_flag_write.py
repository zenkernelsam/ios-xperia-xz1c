#!/usr/bin/env python3
"""待办3 v12: 找标志字节的写入点 (x86: [rbp-0x188], arm64: w21)"""
import mmap, sys
from capstone import *

ARCH = sys.argv[1]
path = sys.argv[2]
CALLSITE = 0x100074B70 if ARCH == 'x86' else 0x10006ACEC
md = Cs(CS_ARCH_X86, CS_MODE_64) if ARCH == 'x86' else Cs(CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN)

with open(path, 'rb') as f:
    mm = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
    # 回溯更大范围 0x3000 字节
    start = CALLSITE - 0x100000000 - 0x3000
    code = mm[start:CALLSITE - 0x100000000 + 0x40]
    insns = list(md.disasm(code, 0x100000000 + start))
    print(f'=== [{ARCH}] 标志写入点搜索 (回溯 0x3000 字节) ===')
    for ins in insns:
        hit = False
        if ARCH == 'x86':
            # 写 [rbp-0x188]: mov byte ptr [rbp - 0x188], ... / mov [rbp-0x188], al 等
            if 'byte ptr [rbp - 0x188]' in ins.op_str and ins.mnemonic in ('mov','movzx','and','or','xor','add','sub'):
                # 排除读取(mov x, [rbp-0x188] 是读; mov [rbp-0x188], x 是写)
                parts = ins.op_str.split(',')
                if len(parts) == 2 and '[rbp - 0x188]' in parts[0]:
                    hit = True
        else:
            # w21 写入: mov w21, ... / and w21,... 等 (目标操作数是 w21)
            parts = ins.op_str.split(',')
            if len(parts) >= 2 and parts[0].strip() in ('w21',):
                hit = True
        if hit:
            print(f'{ins.address:x}:  {ins.mnemonic} {ins.op_str}   ; ★★★ 标志写入')
    mm.close()
