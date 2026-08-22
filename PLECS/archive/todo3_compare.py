#!/usr/bin/env python3
"""待办3 v4: 双架构授权初始化函数全量反汇编对比, 重点 dump 远跳目标之后的区域"""
import mmap, sys
from capstone import *

ARCH = sys.argv[1]  # x86 or arm
path = sys.argv[2]

if ARCH == 'x86':
    INIT_VA = 0x1000C7CB0
    md = Cs(CS_ARCH_X86, CS_MODE_64)
    FARTARGETS = [0x1000C806C]     # jne 远跳目标
    JOIN = 0x1000C7E7E
else:
    INIT_VA = 0x1000B8164
    md = Cs(CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN)
    FARTARGETS = [0x1000B84D4]
    JOIN = 0x1000B8340

with open(path, 'rb') as f:
    mm = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
    off = INIT_VA - 0x100000000
    code = mm[off:off+0x4000]
    insns = list(md.disasm(code, INIT_VA))
    idx_by_addr = {ins.address: i for i, ins in enumerate(insns)}

    def dump_range(start_va, count, label):
        if start_va not in idx_by_addr:
            print(f'[{label}] 地址 {start_va:x} 不在本函数线性流中!')
            return
        i = idx_by_addr[start_va]
        print(f'\n===== [{label}] 从 {start_va:x} 起 {count} 条 =====')
        for ins in insns[i:i+count]:
            mark = ''
            op = ins.op_str.lstrip('#')
            if ins.mnemonic in ('cbz','cbnz','tbz','tbnz') or ins.mnemonic.startswith('b.') or ins.mnemonic in ('jmp',):
                mark = '   ; <<< 分支'
            elif ins.mnemonic in ('cmp','test','tst'):
                mark = '   ; <<< 判断'
            elif ins.mnemonic in ('call','bl'):
                mark = f'   ; >>> CALL'
            print(f'{ins.address:x}:  {ins.mnemonic} {ins.op_str}{mark}')

    # 汇合点之后 250 条 (license manager 决策大概率在此)
    dump_range(JOIN, 250, f'JOIN后 {ARCH}')
    # 远跳目标之后 120 条
    for ft in FARTARGETS:
        dump_range(ft, 120, f'远跳目标 {ARCH}')
    mm.close()
