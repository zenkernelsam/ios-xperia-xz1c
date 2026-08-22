#!/usr/bin/env python3
"""待办3 v10: 反汇编 vtable[0x198] 虚函数实现 (决定弹不弹 License Manager 的关键)"""
import mmap, sys
from capstone import *

ARCH = sys.argv[1]
path = sys.argv[2]
FN = 0x100040210 if ARCH == 'x86' else 0x100039664
md = Cs(CS_ARCH_X86, CS_MODE_64) if ARCH == 'x86' else Cs(CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN)
arch_name = lambda a: 'x86_64' if a == 'x86' else 'arm64'

with open(path, 'rb') as f:
    mm = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
    off = FN - 0x100000000
    code = mm[off:off+0x200]
    insns = list(md.disasm(code, FN))
    print(f'=== [{arch_name(ARCH)}] vtable[0x198] 实现 @ 0x{FN:X} ({len(insns)} 条) ===')
    for ins in insns:
        mark = ''
        if ins.mnemonic in ('cbz','cbnz','tbz','tbnz') or ins.mnemonic.startswith('b.') or ins.mnemonic == 'jmp':
            mark = '   ; <<< 分支'
        elif ins.mnemonic in ('cmp','test','tst'):
            mark = '   ; <<< 判断'
        elif ins.mnemonic in ('call','bl'):
            mark = '   ; >>> CALL'
        print(f'{ins.address:x}:  {ins.mnemonic} {ins.op_str}{mark}')
        # 函数结束条件: ret 后跟 padding
        if ins.mnemonic in ('ret',):
            break
    mm.close()

def arch_name(a):
    return 'x86_64' if a == 'x86' else 'arm64'
