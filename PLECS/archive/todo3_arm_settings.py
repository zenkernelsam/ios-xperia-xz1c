#!/usr/bin/env python3
"""待办3 v14: arm64 侧找 [sp+0x1c] 的写入点 + 设置字段读取模式"""
import mmap, sys
from capstone import *

path = sys.argv[1] if len(sys.argv) > 1 else \
    '/Users/ciscohe/Downloads/PLECS/extracted/4.9.10_maca64.app/Contents/MacOS/PLECS'

with open(path, 'rb') as f:
    mm = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
    # arm64 调用者大函数: 覆盖 0x100069000-0x10006B000
    start_va = 0x100069000
    length = 0x2800
    off = start_va - 0x100000000
    code = mm[off:off+length]
    md = Cs(CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN)
    insns = list(md.disasm(code, start_va))

    print('=== [arm64] [sp+0x1c] 写入点 ===')
    for ins in insns:
        if ins.mnemonic in ('str', 'stur') and '[sp, #0x1c]' in ins.op_str:
            print(f'{ins.address:x}:  {ins.mnemonic} {ins.op_str}   ; ★ 写入')

    print('\n=== [arm64] 设置字段读取模式 (ldr #0x70/#0x78/#0xa0 + bl) ===')
    for i, ins in enumerate(insns):
        if ins.mnemonic == 'ldr' and any(f'#{h}' in ins.op_str for h in ('0x70', '0x78', '0xa0')):
            # 看后面 5 条内是否有 bl
            for j in range(i+1, min(i+6, len(insns))):
                if insns[j].mnemonic == 'bl':
                    print(f'{ins.address:x}:  {ins.mnemonic} {ins.op_str}')
                    print(f'{insns[j].address:x}:  {insns[j].mnemonic} {insns[j].op_str}   ; ★ 读取模式')
                    break
    mm.close()
