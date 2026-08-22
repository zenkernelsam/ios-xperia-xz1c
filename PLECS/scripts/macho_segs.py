#!/usr/bin/env python3
"""Mach-O 段映射解析器: 正确处理 vmaddr <-> file offset 转换 (x86_64 + arm64)"""
import struct, sys

def parse_segments(path):
    segs = []
    with open(path, 'rb') as f:
        magic = struct.unpack('<I', f.read(4))[0]
        f.seek(0)
        if magic == 0xFEEDFACF:      # 64-bit
            is64 = True
        elif magic == 0xFEEDFACE:
            is64 = False
        else:
            raise ValueError('not Mach-O')
        if is64:
            f.seek(4); ncmds = struct.unpack('<I', f.read(4))[0]
            f.seek(16)
        else:
            f.seek(4); ncmds = struct.unpack('<I', f.read(4))[0]
            f.seek(28)
        base = f.tell()
        for _ in range(ncmds):
            cmd, cmdsize = struct.unpack('<II', f.read(8))
            if cmd == 0x19:  # LC_SEGMENT_64
                name = f.read(16).rstrip(b'\x00').decode()
                vmaddr, vmsize, fileoff, filesize = struct.unpack('<QQQQ', f.read(32))
                segs.append((name, vmaddr, vmsize, fileoff, filesize))
            elif cmd == 0x1:  # LC_SEGMENT
                name = f.read(16).rstrip(b'\x00').decode()
                vmaddr, vmsize, fileoff, filesize = struct.unpack('<IIII', f.read(16))
                segs.append((name, vmaddr, vmsize, fileoff, filesize))
            f.seek(base + cmdsize - 8 - 4*2 + 8)  # 回到本命令末尾
            # 简化: 直接跳
            cur = f.tell()
            f.seek(cur)
            # 重新计算: 记录命令起点
    return segs

def parse_segments_v2(path):
    segs = []
    with open(path, 'rb') as f:
        data = f.read()
    magic = struct.unpack('<I', data[:4])[0]
    if magic == 0xFEEDFACF:
        ncmds = struct.unpack('<I', data[16:20])[0]
        off = 32
    else:
        raise ValueError('only 64-bit supported')
    for _ in range(ncmds):
        cmd, cmdsize = struct.unpack('<II', data[off:off+8])
        if cmd == 0x19:
            name = data[off+8:off+24].rstrip(b'\x00').decode()
            vmaddr, vmsize, fileoff, filesize = struct.unpack('<QQQQ', data[off+24:off+56])
            segs.append((name, vmaddr, vmsize, fileoff, filesize))
        off += cmdsize
    return segs

def va_to_off(segs, va):
    for name, vmaddr, vmsize, fileoff, filesize in segs:
        if vmaddr <= va < vmaddr + vmsize:
            return fileoff + (va - vmaddr), name
    return None, None

def off_to_va(segs, off):
    for name, vmaddr, vmsize, fileoff, filesize in segs:
        if fileoff <= off < fileoff + filesize:
            return vmaddr + (off - fileoff), name
    return None, None

if __name__ == '__main__':
    path = sys.argv[1]
    segs = parse_segments_v2(path)
    print(f'{"段名":<18} {"vmaddr":>14} {"vmsize":>14} {"fileoff":>14} {"filesize":>14}')
    for name, vmaddr, vmsize, fileoff, filesize in segs:
        print(f'{name:<18} {vmaddr:>14x} {vmsize:>14x} {fileoff:>14x} {filesize:>14x}')
