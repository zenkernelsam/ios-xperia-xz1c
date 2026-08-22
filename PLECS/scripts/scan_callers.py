#!/usr/bin/env python3
"""
扫描 ELF x86-64 二进制中所有 E8 rel32 call 指令，找出指向目标 VA 的调用者。
用于验证 FlexNet checkout 入口的调用者结构（4.9.10 已知 4 个应用层调用者）。
非 PIE 基址 0x400000，file_offset = VA - 0x400000。
"""
import mmap, sys, struct

def scan_callers(path, target_va):
    results = []
    with open(path, 'rb') as f:
        mm = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
        size = len(mm)
        pos = 0
        e8 = b'\xe8'
        while True:
            pos = mm.find(e8, pos)
            if pos == -1 or pos + 5 > size:
                break
            rel = struct.unpack('<i', mm[pos+1:pos+5])[0]
            caller_va = pos + 0x400000          # call 指令自身 VA
            target = caller_va + 5 + rel        # rel32 语义: 下一指令地址 + 偏移
            if target == target_va:
                results.append((caller_va, pos))
            pos += 1
        mm.close()
    return results

if __name__ == '__main__':
    pairs = [
        ('4.9.10', '/Users/ciscohe/Downloads/PLECS/extracted/4.9.10_linux/plecs/PLECS.bin', 0x1AA7780),
        ('5.0.6',  '/Users/ciscohe/Downloads/PLECS/extracted/5.0.6_linux/plecs/PLECS.bin',  0x2639250),
    ]
    for ver, path, va in pairs:
        callers = scan_callers(path, va)
        print(f'=== {ver}: 指向 checkout 入口 VA 0x{va:X} 的 call 指令 ===')
        for cva, off in callers:
            print(f'  caller VA 0x{cva:X}  (file 0x{off:X})')
        print(f'  共 {len(callers)} 个调用者\n')
