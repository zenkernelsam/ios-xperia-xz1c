# -*- coding: utf-8 -*-
"""
错误消息表分析: dump 指针表 + 定位引用表基址的函数 (消息格式化/验证代码)
"""
import struct
import sys

import numpy as np
from capstone import Cs, CS_ARCH_ARM64, CS_MODE_ARM

sys.stdout.reconfigure(encoding='utf-8', errors='replace')

PATH = r"C:\Users\Cisco He\Desktop\PLECS\macOS_extract\PLECS 4.9.10\PLECS 4.9.app\Contents\MacOS\PLECS"
TEXT_FILEOFF = 0xB5B8
TEXT_SIZE = 0x42A2484
TEXT_VA = 0x10000B5B8

TABLE_ANCHORS = [0x1050E3500, 0x1050EB0C0]  # "Missing Dongle Driver" 指针位置


def main():
    with open(PATH, 'rb') as f:
        data = f.read()

    # 1. dump 表结构: 从锚点向前找表起点, 向后列指针指向的字符串
    print("== 错误消息表结构 ==")
    table_bases = []
    for anchor in TABLE_ANCHORS:
        # 向前找表基址: 连续指针(指向__TEXT字符串区)的最早位置 (fileoff = VA - 0x100000000)
        base = anchor
        while base >= 0x104FEFC88 + 8:
            foff = base - 8 - 0x100000000
            v = struct.unpack_from('<Q', data, foff)[0]
            if 0x1045B1A68 <= v <= 0x10484F000:  # 指向 __cstring/__const 区域
                base -= 8
            else:
                break
        table_bases.append(base)
        print("\n表基址: 0x%X (锚点 0x%X)" % (base, anchor))
        # 列出表内容 (前 16 个指针)
        for i in range(16):
            foff = base + i * 8 - 0x100000000
            v = struct.unpack_from('<Q', data, foff)[0]
            if not (0x1045B1A68 <= v <= 0x104850000):
                continue
            # 读字符串
            so = v - 0x100000000
            s = data[so:so + 80]
            end = s.find(b'\0')
            if end >= 0:
                s = s[:end]
            try:
                txt = s.decode('ascii')
            except Exception:
                txt = "?"
            print("  [%2d] 0x%X -> 0x%X: %s" % (i, base + i * 8, v, txt[:52]))

    # 2. 对表基址做 ADRP+ADD xref
    print("\n== 引用表基址的代码 ==")
    text = data[TEXT_FILEOFF:TEXT_FILEOFF + TEXT_SIZE]
    w = np.frombuffer(text, dtype='<u4')
    mask = 0x9F000000
    idx = np.nonzero((w & mask) == 0x90000000)[0]
    immlo = (w[idx] >> 29) & 0x3
    immhi = (w[idx] >> 5) & 0x7FFFF
    imm = ((immhi << 2) | immlo).astype(np.int64)
    imm[imm & (1 << 20) != 0] -= (1 << 21)
    rd = w[idx] & 0x1F
    pc = TEXT_VA + idx.astype(np.int64) * 4
    page = (pc & ~0xFFF) + (imm << 12)

    md = Cs(CS_ARCH_ARM64, CS_MODE_ARM)
    for base in table_bases:
        tgt_page = base & ~0xFFF
        sel = np.nonzero(page == tgt_page)[0]
        hits = []
        for si in sel:
            i = int(idx[si])
            r = int(rd[si])
            for j in range(i + 1, min(i + 9, len(w))):
                nw = int(w[j])
                if (nw & 0xFF000000) == 0x91000000 and ((nw >> 5) & 0x1F) == r and (nw & 0x1F) == r:
                    imm12 = (nw >> 10) & 0xFFF
                    if (nw >> 22) & 0x1:
                        imm12 <<= 12
                    if (tgt_page + imm12) == base:
                        hits.append((TEXT_VA + i * 4, TEXT_VA + j * 4))
                    break
        print("\n表 0x%X: %d 处引用" % (base, len(hits)))
        for adrp_va, add_va in hits[:12]:
            off = add_va - TEXT_VA + TEXT_FILEOFF
            code = data[off - 8:off + 40]
            print("  adrp@0x%X add@0x%X (引用表基址):" % (adrp_va, add_va))
            for insn in md.disasm(code, add_va - 8):
                print("    0x%X: %-8s %s" % (insn.address, insn.mnemonic, insn.op_str))


if __name__ == '__main__':
    main()
