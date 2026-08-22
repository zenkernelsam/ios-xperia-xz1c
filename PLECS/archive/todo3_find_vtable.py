#!/usr/bin/env python3
"""待办3 v6: 找授权初始化函数的调用者 -> 回溯对象 vtable -> 解析 vtable[0x198]"""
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
    size = len(mm)

    if ARCH == 'x86':
        # 扫 E8 rel32 call INIT_VA
        callers = []
        pos = 0
        while True:
            pos = mm.find(b'\xe8', pos)
            if pos == -1 or pos + 5 > size: break
            rel = struct.unpack('<i', mm[pos+1:pos+5])[0]
            if 0x100000000 + pos + 5 + rel == INIT_VA:
                callers.append(0x100000000 + pos)
            pos += 1
    else:
        # 扫 ARM64 BL: opcode 0x94000000/25 位
        callers = []
        for off in range(0, size - 4, 4):
            w = struct.unpack('<I', mm[off:off+4])[0]
            if (w >> 26) == 0x25:  # BL
                imm26 = w & 0x3FFFFFF
                if imm26 & 0x2000000: imm26 -= 0x4000000
                target = 0x100000000 + off + imm26 * 4
                if target == INIT_VA:
                    callers.append(0x100000000 + off)

    print(f'[{ARCH}] 初始化函数 0x{INIT_VA:X} 的调用者: {[f"0x{c:X}" for c in callers]}')

    # 反汇编每个调用者前后文, 找对象构造 (vtable 写入)
    for cva in callers:
        coff = cva - 0x100000000
        start = max(0, coff - 0x400)
        code = mm[start:coff + 0x100]
        insns = list(md.disasm(code, 0x100000000 + start))
        print(f'\n=== 调用者 0x{cva:X} 前后文 ===')
        for ins in insns:
            if abs(ins.address - cva) > 0x60: continue
            mark = ' <<< CALL INIT' if ins.address == cva else ''
            # 标记 vtable 相关
            if 'adrp' in ins.mnemonic or 'lea' in ins.mnemonic or 'mov' in ins.mnemonic:
                if '#0x' in ins.op_str or 'rip' in ins.op_str:
                    mark += ' (ptr?)'
            print(f'  {ins.address:x}: {ins.mnemonic} {ins.op_str}{mark}')
    mm.close()
