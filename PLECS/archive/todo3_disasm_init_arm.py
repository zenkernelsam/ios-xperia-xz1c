#!/usr/bin/env python3
"""待办3: arm64 侧授权初始化函数 sub_1000B8164 反汇编, 与 x86 侧对比 checkout 后控制流"""
import mmap, struct, sys
from capstone import *

path = sys.argv[1] if len(sys.argv) > 1 else \
    '/Users/ciscohe/Downloads/PLECS/extracted/4.9.10_maca64.app/Contents/MacOS/PLECS'

# arm64 4.9.10: sub_1000B8164, checkout 封装 sub_100E8E500
INIT_VA = 0x1000B8164
CHECKOUT_WRAPPER = 0x100E8E500

with open(path, 'rb') as f:
    mm = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
    off = INIT_VA - 0x100000000
    code = mm[off:off+0x2000]
    md = Cs(CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN)
    insns = list(md.disasm(code, INIT_VA))
    print(f'=== sub_1000B8164 (arm64) 共 {len(insns)} 条 ===')

    # 找 checkout wrapper 调用 (BL) — capstone arm64 目标格式: "#0x..."
    def parse_target(op):
        return int(op.lstrip('#'), 16)

    found = None
    for i, ins in enumerate(insns):
        if ins.mnemonic == 'bl':
            try:
                if parse_target(ins.op_str) == CHECKOUT_WRAPPER:
                    found = i
                    print(f'[+] BL checkout_wrapper @ {ins.address:x}')
            except ValueError:
                pass
    if found is None:
        print('未找到直接 BL, 列出所有 BL 目标:')
        bls = {}
        for ins in insns:
            if ins.mnemonic == 'bl':
                try:
                    bls.setdefault(parse_target(ins.op_str), []).append(ins.address)
                except ValueError:
                    pass
        for t in sorted(bls):
            print(f'  -> 0x{t:X} from {", ".join(f"{a:x}" for a in bls[t])}')
    else:
        print('\n--- checkout call 之后的控制流 (130 条) ---')
        for ins in insns[found:found+130]:
            mark = ''
            if ins.mnemonic in ('cbz', 'cbnz', 'tbz', 'tbnz') or ins.mnemonic.startswith('b.'):
                mark = '   ; <<< 分支'
            elif ins.mnemonic == 'cmp' or ins.mnemonic.startswith('tst'):
                mark = '   ; <<< 判断'
            print(f'{ins.address:x}:  {ins.mnemonic} {ins.op_str}{mark}')
    mm.close()
