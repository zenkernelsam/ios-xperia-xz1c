#!/usr/bin/env python3
"""待办3 v3: 从 license 相关 ASCII 字符串的代码引用反查 License Manager 弹窗路径"""
import mmap, struct, sys
from capstone import *

path = sys.argv[1]
with open(path, 'rb') as f:
    mm = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
    size = len(mm)

    # 1. 找关键字符串
    keys = [
        b'license file has been installed',
        b'Open license manager',
        b'License Manager',
        b'license manager',
        b'No valid license',
        b'no valid license',
        b'Demo Mode',
        b'demo mode',
        b'Demo mode',
    ]
    str_vas = {}
    for k in keys:
        pos = 0
        while True:
            pos = mm.find(k, pos)
            if pos == -1: break
            va = 0x100000000 + pos
            # 确认是字符串起点(前面是\0或非字母)
            prev = mm[pos-1] if pos > 0 else 0
            if prev in (0, 0x20, 0x2e) or pos == 0:
                str_vas[va] = k.decode()
                print(f'[str] 0x{va:X}: {k.decode()!r}')
            pos += 1

    # 2. 扫描全部 LEA rip-relative 引用这些字符串
    print(f'\n扫描引用 ({len(str_vas)} 个目标)...')
    refs = []
    for i in range(size - 7):
        if mm[i] not in (0x48, 0x4C) or mm[i+1] != 0x8D:
            continue
        if (mm[i+2] & 0xC7) != 0x05:
            continue
        disp = struct.unpack('<i', mm[i+3:i+7])[0]
        insn_va = 0x100000000 + i
        target = insn_va + 7 + disp
        if target in str_vas:
            refs.append((insn_va, target))

    for insn_va, target in refs:
        print(f'\n[ref] 0x{insn_va:X} -> "{str_vas[target]}"')
        # 反汇编前后文
        off = insn_va - 0x100000000 - 96
        md = Cs(CS_ARCH_X86, CS_MODE_64)
        code = mm[off:off+192]
        for ins in md.disasm(code, 0x100000000 + off):
            mark = ' <<<' if ins.address == insn_va else ''
            print(f'  {ins.address:x}: {ins.mnemonic} {ins.op_str}{mark}')
            if ins.address > insn_va + 48:
                break
    mm.close()
