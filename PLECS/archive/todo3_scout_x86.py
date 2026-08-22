#!/usr/bin/env python3
"""待办3侦察 v2: 搜索 UTF-16LE + ASCII 双格式字符串, 完整串引用扫描"""
import mmap, struct, sys

def find_u16(mm, s):
    pat = s.encode('utf-16-le')
    offs, pos = [], 0
    while True:
        pos = mm.find(pat, pos)
        if pos == -1: break
        offs.append(pos); pos += 1
    return offs

def find_ascii(mm, s):
    pat = s.encode()
    offs, pos = [], 0
    while True:
        pos = mm.find(pat, pos)
        if pos == -1: break
        offs.append(pos); pos += 1
    return offs

def scan_rip_refs(mm, size, target_vas):
    """LEA (48/4c 8d /r rip-rel) + MOV (48/4c 8b/89 不适用) — 只扫 LEA + 直接 imm64 尾地址"""
    results = []
    for i in range(size - 7):
        if mm[i] not in (0x48, 0x4C) or mm[i+1] != 0x8D:
            continue
        if (mm[i+2] & 0xC7) != 0x05:
            continue
        disp = struct.unpack('<i', mm[i+3:i+7])[0]
        insn_va = 0x100000000 + i
        target = insn_va + 7 + disp
        if target in target_vas:
            results.append((i, insn_va, target))
    return results

if __name__ == '__main__':
    path = sys.argv[1]
    with open(path, 'rb') as f:
        mm = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
        size = len(mm)
        targets = {}
        for s in ['Open license manager', 'license file has been installed',
                  'flexlm_license_finder', 'license expires tonight']:
            for o in find_u16(mm, s):
                va = 0x100000000 + o
                targets[va] = f'U16 "{s}"'
                print(f'[u16 ] VA 0x{va:X}: "{s}"')
            for o in find_ascii(mm, s):
                va = 0x100000000 + o
                targets[va] = f'ASC "{s}"'
                print(f'[asc ] VA 0x{va:X}: "{s}"')
        print(f'\n共 {len(targets)} 个字符串实例, 扫描引用...')
        refs = scan_rip_refs(mm, size, set(targets.keys()))
        print(f'共 {len(refs)} 处 LEA 引用:')
        for off, insn_va, target in refs:
            print(f'  VA 0x{insn_va:X} -> 0x{target:X} {targets[target]}')
        mm.close()
