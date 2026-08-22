# -*- coding: utf-8 -*-
"""
arm64 ADRP+ADD xref 重建: 定位引用 FlexNet 关键字符串的函数
证明: 字符串 -> xref -> 验证函数的定位路径在 macOS 版上畅通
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

# 目标字符串 (文件偏移 -> VA)
TARGETS = {
    0x104609C20: "SIGN= keyword required but missing from the license certificate",
    0x10462038B: "You need to obtain a SIGN= version of this license",
    0x10461E6CB: "Checkout succeeded",
    0x104609C09: "Missing Dongle Driver",
    0x104609C4C: "license certificate.",
}


def decode_adrp(word):
    """返回 (目标页, rd)"""
    immlo = (word >> 29) & 0x3
    immhi = (word >> 5) & 0x7FFFF
    imm = (immhi << 2) | immlo
    if imm & (1 << 20):
        imm -= (1 << 21)
    rd = word & 0x1F
    return imm, rd


def main():
    with open(PATH, 'rb') as f:
        data = f.read()
    text = data[TEXT_FILEOFF:TEXT_FILEOFF + TEXT_SIZE]
    w = np.frombuffer(text, dtype='<u4')

    print("__text 指令数: %d" % len(w))

    # ADRP 检测: bit31=1, bit30=1, bit29=0
    mask = 0x9F000000
    adrp_mask = ((w & mask) == 0x90000000)
    idx = np.nonzero(adrp_mask)[0]
    print("ADRP 总数: %d" % len(idx))

    # 向量化解码 imm
    immlo = (w[idx] >> 29) & 0x3
    immhi = (w[idx] >> 5) & 0x7FFFF
    imm = (immhi << 2) | immlo
    imm = imm.astype(np.int64)
    imm[imm & (1 << 20) != 0] -= (1 << 21)
    rd = w[idx] & 0x1F

    pc = TEXT_VA + idx.astype(np.int64) * 4
    page = (pc & ~0xFFF) + (imm << 12)

    print("\n== xref 结果 ==")
    for tgt_va, label in TARGETS.items():
        tgt_page = tgt_va & ~0xFFF
        tgt_off = tgt_va & 0xFFF
        sel = np.nonzero(page == tgt_page)[0]
        print("\n[%s] VA 0x%X (页 0x%X, 偏移 0x%X)" % (label[:44], tgt_va, tgt_page, tgt_off))
        if len(sel) == 0:
            print("  无 ADRP 直接命中 (可能通过指针表/间接引用)")
            continue
        refs = []
        for si in sel:
            i = int(idx[si])
            r = int(rd[si])
            # 向后找 ADD xN, xN, #imm12 (N == r)
            for j in range(i + 1, min(i + 9, len(w))):
                nw = int(w[j])
                if (nw & 0xFF000000) == 0x91000000 and ((nw >> 5) & 0x1F) == r and (nw & 0x1F) == r:
                    imm12 = (nw >> 10) & 0xFFF
                    shift = (nw >> 22) & 0x1
                    if shift:
                        imm12 <<= 12
                    target = (tgt_page + imm12) & 0xFFFFFFFFFFFFFFFF
                    if target == tgt_va:
                        add_va = TEXT_VA + j * 4
                        refs.append((TEXT_VA + i * 4, add_va))
                    break
                # 若遇到影响 rn 的指令(非 nop/adrp)则停止? 简化: 只找紧邻
                if (nw & 0xFF000000) != 0x91000000 and (nw & 0xFF000000) != 0xD5000000 and j > i + 1:
                    # 允许中间有 nop/其他 adrp, 但遇到 mov/add 改写 xN 就停
                    if (nw & 0xFF000000) in (0x91000000, 0xD2800000, 0xAA000000):
                        break
        if refs:
            print("  引用点: %d 处" % len(refs))
            md = Cs(CS_ARCH_ARM64, CS_MODE_ARM)
            for adrp_va, add_va in refs[:20]:
                off = add_va - TEXT_VA + TEXT_FILEOFF
                code = data[off - 12:off + 16]
                print("    adrp@0x%X add@0x%X" % (adrp_va, add_va))
                for insn in md.disasm(code, add_va - 12):
                    print("      0x%X: %-8s %s" % (insn.address, insn.mnemonic, insn.op_str))
        else:
            print("  ADRP 命中但无紧邻 ADD 匹配 (可能通过 LDR/指针表)")

    # 补充: 全文件 8 字节指针表 (FlexNet 错误消息表)
    print("\n== 8字节指针表间接引用 (错误消息表) ==")
    ptr_regions = [
        ("__DATA_CONST.__const", 0x4FEFC88, 0x4B5CE8),
        ("__DATA.__data", 0x54AEF50, 0x55650),
    ]
    ptr_map = {}  # tgt_va -> [(ptr_va, region)]
    for rname, roff, rsize in ptr_regions:
        rdata = data[roff:roff + rsize]
        n = len(rdata) // 8
        rw = np.frombuffer(rdata[:n * 8], dtype='<u8')
        for tgt_va, label in TARGETS.items():
            hits = np.nonzero(rw == tgt_va)[0]
            for h in hits:
                pva = 0x100000000 + roff + int(h) * 8
                ptr_map.setdefault(tgt_va, []).append((pva, rname))
    for tgt_va, label in TARGETS.items():
        if tgt_va in ptr_map:
            print("  %s:" % label[:44])
            for pva, rname in ptr_map[tgt_va]:
                print("    指针 @ 0x%X (%s)" % (pva, rname))
                # 反向 xref: 找 ADRP+ADD 引用该指针地址的代码
                tgt_page = pva & ~0xFFF
                tgt_off = pva & 0xFFF
                sel = np.nonzero(page == tgt_page)[0]
                found = False
                for si in sel:
                    i = int(idx[si])
                    r = int(rd[si])
                    for j in range(i + 1, min(i + 9, len(w))):
                        nw = int(w[j])
                        if (nw & 0xFF000000) == 0x91000000 and ((nw >> 5) & 0x1F) == r and (nw & 0x1F) == r:
                            imm12 = (nw >> 10) & 0xFFF
                            shift = (nw >> 22) & 0x1
                            if shift:
                                imm12 <<= 12
                            if (tgt_page + imm12) == pva:
                                print("      <- adrp@0x%X add@0x%X" % (TEXT_VA + i * 4, TEXT_VA + j * 4))
                                found = True
                            break
                if not found:
                    print("      (无直接代码引用, 可能表内索引访问)")
        else:
            print("  %s: 无指针表引用" % label[:44])


if __name__ == '__main__':
    main()
