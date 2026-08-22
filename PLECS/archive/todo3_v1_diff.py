#!/usr/bin/env python3
"""
待办3 决定性实验: v1 patched vs 官方原版 全量字节 diff
预期差异: 已知双 patch (checkout + kill timer) + 签名块
任何第三处 __TEXT 差异 = 当年多打的隐藏 patch = 弹窗差异的直接解释
"""
import mmap, sys

def diff_files(orig_path, patched_path, label, known_patches):
    print(f'=== [{label}] 全量字节 diff ===')
    with open(orig_path, 'rb') as f1, open(patched_path, 'rb') as f2:
        m1 = mmap.mmap(f1.fileno(), 0, access=mmap.ACCESS_READ)
        m2 = mmap.mmap(f2.fileno(), 0, access=mmap.ACCESS_READ)
        if len(m1) != len(m2):
            print(f'  ⚠️ 文件大小不同: {len(m1)} vs {len(m2)}')
        n = min(len(m1), len(m2))
        # 找差异块 (合并相邻 <64 字节的差异)
        blocks = []
        i = 0
        in_diff = False
        start = 0
        CHUNK = 1 << 20  # 1MB 块扫描提速
        for base in range(0, n, CHUNK):
            end = min(base + CHUNK, n)
            c1 = m1[base:end]
            c2 = m2[base:end]
            if c1 == c2:
                continue
            for j in range(end - base):
                if c1[j] != c2[j]:
                    off = base + j
                    if in_diff and off - blocks[-1][1] <= 64:
                        blocks[-1] = (blocks[-1][0], off + 1)
                    else:
                        blocks.append((off, off + 1))
                        in_diff = True
        # 输出
        print(f'  共 {len(blocks)} 个差异块:')
        for s, e in blocks[:40]:
            size = e - s
            orig = bytes(m1[s:e])
            patch = bytes(m2[s:e])
            # 分类
            tag = ''
            for lo, hi, name in known_patches:
                if lo <= s < hi:
                    tag = f'  ✅ {name}'
            if not tag:
                # 签名块通常在文件尾部 LC_CODE_SIGNATURE 区域
                tag = '  🔍 未知!' if s < n - 0x200000 else '  (签名区)'
            print(f'  file 0x{s:X}-0x{e:X} ({size}B){tag}')
            if size <= 32:
                print(f'      原版:   {orig.hex()}')
                print(f'      v1:     {patch.hex()}')
        if len(blocks) > 40:
            print(f'  ... 还有 {len(blocks)-40} 块未显示')
        m1.close(); m2.close()
    print()

if __name__ == '__main__':
    pairs = [
        ('arm64', '/Users/ciscohe/Downloads/PLECS/extracted/4.9.10_maca64.app/Contents/MacOS/PLECS',
                  '/Users/ciscohe/Downloads/PLECS/extracted/v1_4.9.10_maca64.app/Contents/MacOS/PLECS',
                  [(0x1033C38, 0x1033C40, 'Patch1 checkout'), (0xB8288, 0xB828C, 'Patch2 killtimer')]),
        ('x86_64', '/Users/ciscohe/Downloads/PLECS/extracted/4.9.10_maci64.app/Contents/MacOS/PLECS',
                   '/Users/ciscohe/Downloads/PLECS/extracted/v1_4.9.10_maci64.app/Contents/MacOS/PLECS',
                   [(0x11B2CF0, 0x11B2CF3, 'Patch1 checkout'), (0xC7DD0, 0xC7DD5, 'Patch2 killtimer')]),
    ]
    for arch, o, p, kp in pairs:
        diff_files(o, p, f'4.9.10 {arch}', kp)
