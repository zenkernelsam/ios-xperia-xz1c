# -*- coding: utf-8 -*-
"""
.pdata 函数表分析: 判断 0x614760 / 0x119AA0 是否为被抹掉函数体的 patch 点
RUNTIME_FUNCTION: BeginAddress(RVA) / EndAddress(RVA) / UnwindInfoAddress(RVA)
"""
import struct

PATH = r"C:\Users\Cisco He\Desktop\PLECS\Plexim PLECS Standalone 4.9.5 x64\Crack\PLECS.exe"

TARGETS = [0x614760, 0x119AA0]


def parse_pe(data):
    e_lfanew = struct.unpack_from('<I', data, 0x3C)[0]
    coff = e_lfanew + 4
    nsec = struct.unpack_from('<H', data, coff + 2)[0]
    opt_size = struct.unpack_from('<H', data, coff + 16)[0]
    opt = coff + 20
    secs = []
    for i in range(nsec):
        off = opt + opt_size + i * 40
        name = data[off:off + 8].split(b'\0')[0].decode(errors='replace')
        vsize, vaddr, rsize, raddr = struct.unpack_from('<IIII', data, off + 8)
        secs.append((name, vaddr, vsize, raddr, rsize))
    return secs


def rva2off(secs, rva):
    for _, vaddr, vsize, raddr, rsize in secs:
        if vaddr <= rva < vaddr + max(vsize, rsize):
            return raddr + (rva - vaddr)
    return None


def main():
    with open(PATH, 'rb') as f:
        data = f.read()
    secs = parse_pe(data)

    pdata = next(s for s in secs if s[0] == '.pdata')
    _, pvaddr, _, praddr, prsize = pdata
    cnt = prsize // 12
    print(".pdata 记录数: %d" % cnt)

    # 全表扫描, 找包含目标的记录 + 目标附近的记录
    recs = []
    for i in range(cnt):
        off = praddr + i * 12
        b, e, u = struct.unpack_from('<III', data, off)
        recs.append((b, e, u))

    for tgt in TARGETS:
        print("\n== 目标 0x%X ==" % tgt)
        found = [(i, r) for i, r in enumerate(recs) if r[0] <= tgt < r[1]]
        for i, (b, e, u) in found:
            print("  [%d] 函数范围 0x%X - 0x%X (大小 0x%X = %d 字节), unwind@0x%X"
                  % (i, b, e, e - b, e - b, u))
        if not found:
            print("  [!] 不在任何 pdata 函数范围内")

    # 目标前后的函数布局
    print("\n== 0x614760 附近函数布局 ==")
    nearby = [r for r in recs if r[0] > 0x614760 - 0x400 and r[0] < 0x614760 + 0x400]
    for b, e, u in sorted(nearby)[:12]:
        print("  0x%X - 0x%X (%4d 字节)" % (b, e, e - b))

    print("\n== 0x119AA0 附近函数布局 ==")
    nearby = [r for r in recs if r[0] > 0x119AA0 - 0x400 and r[0] < 0x119AA0 + 0x400]
    for b, e, u in sorted(nearby)[:12]:
        print("  0x%X - 0x%X (%4d 字节)" % (b, e, e - b))

    # 全表统计: 3 字节 stub 函数 (大小<=16) 的数量与分布
    small = [(b, e) for b, e, _ in recs if 0 < e - b <= 16]
    print("\n== 全表 <=16 字节的小函数: %d 个 (占 %d%%) ==" % (len(small), len(small) * 100 // cnt))
    for b, e in small[:40]:
        print("  0x%X - 0x%X" % (b, e))


if __name__ == '__main__':
    main()
