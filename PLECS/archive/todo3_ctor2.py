#!/usr/bin/env python3
"""待办3 v9: 反汇编真实构造函数体, 找最派生 vtable 写入"""
import mmap, sys
from capstone import *

ARCH = sys.argv[1]
path = sys.argv[2]
CTOR = 0x1000C40F0 if ARCH == 'x86' else 0x1000B4B38
md = Cs(CS_ARCH_X86, CS_MODE_64) if ARCH == 'x86' else Cs(CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN)

with open(path, 'rb') as f:
    mm = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
    off = CTOR - 0x100000000
    code = mm[off:off+0x600]
    insns = list(md.disasm(code, CTOR))
    print(f'=== {ARCH} 真实构造函数 0x{CTOR:X} 前 80 条 ===')
    for ins in insns[:80]:
        print(f'{ins.address:x}:  {ins.mnemonic} {ins.op_str}')
    mm.close()
