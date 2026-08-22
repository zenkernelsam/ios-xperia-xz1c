#!/usr/bin/env python3
"""待办3 v5: 定位授权对象的 vtable, 解析 vtable[0x198] 槽位指向的函数"""
import mmap, struct, sys
from capstone import *

ARCH = sys.argv[1]
path = sys.argv[2]

if ARCH == 'x86':
    INIT_VA = 0x1000C7CB0
    md = Cs(CS_ARCH_X86, CS_MODE_64)
else:
    INIT_VA = 0x1000B8164
    md = Cs(CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN)

with open(path, 'rb') as f:
    mm = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
    off = INIT_VA - 0x100000000
    code = mm[off:off+0x200]
    insns = list(md.disasm(code, INIT_VA))
    print(f'=== {ARCH} 初始化函数 prologue (前 60 条) ===')
    for ins in insns[:60]:
        print(f'{ins.address:x}:  {ins.mnemonic} {ins.op_str}')
    mm.close()
