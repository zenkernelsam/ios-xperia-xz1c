#!/usr/bin/env python3
"""待办3 v16: 反汇编设置加载函数, 找标志字段默认值与 QSettings 键名"""
import mmap, sys
from capstone import *

ARCH = sys.argv[1]
path = sys.argv[2]
FN = 0x10001A3C0 if ARCH == 'x86' else 0x1000146C8
md = Cs(CS_ARCH_X86, CS_MODE_64) if ARCH == 'x86' else Cs(CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN)

with open(path, 'rb') as f:
    mm = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
    off = FN - 0x100000000
    code = mm[off:off+0xA00]
    insns = list(md.disasm(code, FN))
    print(f'=== [{ARCH}] 设置加载函数 0x{FN:X} ({len(insns)} 条, 截取前 200) ===')
    for ins in insns[:200]:
        mark = ''
        if ins.mnemonic in ('call','bl'): mark = ' ; CALL'
        # 标记偏移写入
        if ARCH == 'x86' and any(f'+ 0x{h:x}]' in ins.op_str for h in (0x58,0x60,0x68,0x70,0x78)):
            mark = ' ; ★ 字段'
        if ARCH != 'x86' and any(f'#{h}' in ins.op_str for h in ('0x40','0x48','0x50','0x58','0x60')):
            mark = ' ; ★ 字段?'
        print(f'{ins.address:x}:  {ins.mnemonic} {ins.op_str}{mark}')
    mm.close()
