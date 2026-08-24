#!/usr/bin/env python3
"""Dump PE headers (ImageBase + sections) for VA<->file-offset math.
Header parsing only -- all disassembly/decompilation happens in IDA."""
import struct

FILES = [
    r"D:\Desktop\Patch\PLECS\work_blockset_win\PLEBS.exe.orig",
    r"D:\Desktop\Patch\PLECS\work_blockset_win\plecs.mexw64.orig",
    r"D:\Desktop\Patch\PLECS\work_blockset_win\plecsrsim.dll.orig",
]

for path in FILES:
    data = open(path, "rb").read(4096)
    e_lfanew = struct.unpack_from("<I", data, 0x3C)[0]
    assert data[e_lfanew:e_lfanew+4] == b"PE\0\0", path
    coff = e_lfanew + 4
    machine, nsec, _, _, _, optsize, chars = struct.unpack_from("<HHIIIHH", data, coff)
    opt = coff + 20
    magic = struct.unpack_from("<H", data, opt)[0]
    assert magic == 0x20B, f"not PE32+: {path}"
    imagebase = struct.unpack_from("<Q", data, opt + 24)[0]
    print("=" * 76)
    print(path.split("\\")[-1], f"machine=0x{machine:X} sections={nsec} ImageBase=0x{imagebase:X}")
    print(f"{'name':<10} {'vaddr':>12} {'vsize':>12} {'rawptr':>12} {'rawsize':>12} {'chars':>8}")
    sec0 = opt + optsize
    for i in range(nsec):
        o = sec0 + i * 40
        name = data[o:o+8].rstrip(b"\0").decode()
        vsize, vaddr, rawsize, rawptr = struct.unpack_from("<IIII", data, o + 8)
        sc = struct.unpack_from("<I", data, o + 36)[0]
        print(f"{name:<10} 0x{vaddr:08X}   0x{vsize:08X}   0x{rawptr:08X}   0x{rawsize:08X}   0x{sc:06X}")
    print()
