#!/usr/bin/env python3
"""待办3 v8: 解析授权对象 vtable, dump [0x198] 虚函数槽位及邻近槽位"""
import mmap, struct, sys
sys.path.insert(0, '/Users/ciscohe/Desktop/PLECS_macOS')
from macho_segs import parse_segments_v2, va_to_off

configs = [
    ('x86',   '/Users/ciscohe/Downloads/PLECS/extracted/4.9.10_maci64.app/Contents/MacOS/PLECS', 0x105CF4518),
    ('arm64', '/Users/ciscohe/Downloads/PLECS/extracted/4.9.10_maca64.app/Contents/MacOS/PLECS', 0x104FF3D00),
]

for arch, path, vt in configs:
    segs = parse_segments_v2(path)
    with open(path, 'rb') as f:
        mm = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
        print(f'=== [{arch}] vtable @ 0x{vt:X} ===')
        # 对象存 vtable+0x10 (跳过 RTTI/offset-to-top), 所以 vtable[0x198] 实际在 vt+0x10+0x198
        for label, addr in [('vtable[0x198] (实际读取点)', vt + 0x10 + 0x198),
                            ('vtable[0x190]', vt + 0x10 + 0x190),
                            ('vtable[0x1A0]', vt + 0x10 + 0x1A0)]:
            off, seg = va_to_off(segs, addr)
            if off is None:
                print(f'  {label} @ {addr:X}: 不在任何段内!')
                continue
            val = struct.unpack('<Q', mm[off:off+8])[0]
            print(f'  {label} @ {addr:X} ({seg}): -> 0x{val:X}')
        mm.close()
    print()
