# -*- coding: utf-8 -*-
"""dsdt_context.py - 定位 DSDT 中关键 AML 结构并输出十六进制上下文"""
import re

data = open(r"D:\Desktop\Patch\Patch\PD\dsdt.aml", "rb").read()


def ctx(pattern, before=32, after=96, max_hits=2):
    hits = [m.start() for m in re.finditer(re.escape(pattern), data)]
    print(f"\n########## {pattern} : {len(hits)} hit(s) ##########")
    for off in hits[:max_hits]:
        lo, hi = max(0, off - before), min(len(data), off + after)
        chunk = data[lo:hi]
        for i in range(0, len(chunk), 16):
            row = chunk[i:i+16]
            hexs = ' '.join(f'{b:02X}' for b in row)
            asc = ''.join(chr(b) if 32 <= b <= 126 else '.' for b in row)
            mark = ' <==' if (lo + i) <= off < lo + i + 16 else ''
            print(f'  {lo+i:#07x}  {hexs:<47} |{asc}|{mark}')
        print()


# PDxx 方法定义区(第一个) —— 看操作码和返回值
ctx(b"PD12", before=40, after=140)
# 最后一个 PD90 对比
ctx(b"PD90", before=40, after=140)
# 适配器方法
ctx(b"ADPT", before=40, after=160)
# EC 固件 ID 方法
ctx(b"GFID", before=40, after=120)
# UCSI 邮箱方法之一
ctx(b"MGI0", before=48, after=120)
# 微软 UCSI DSM GUID (little-endian 二进制)
ucsi_guid = bytes([0xC2, 0x98, 0x83, 0x6F, 0xA4, 0x7C, 0x9D, 0x44,
                   0xF3, 0x00, 0x1B, 0xC3, 0x7D, 0x94, 0xAD, 0x02])
ctx(ucsi_guid, before=24, after=80)
