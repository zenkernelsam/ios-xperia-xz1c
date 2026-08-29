#!/usr/bin/env python3
"""dump_sections.py - 打印 exe 节表，校准 file<->VA 映射。"""
import struct
import sys

PATH = sys.argv[1]
data = open(PATH, "rb").read()
pe = struct.unpack_from("<I", data, 0x3C)[0]
nsec = struct.unpack_from("<H", data, pe+6)[0]
opt_size = struct.unpack_from("<H", data, pe+20)[0]
so = pe + 24 + opt_size
print(f"{'name':<10} {'vaddr':>12} {'vsize':>12} {'rawptr':>12} {'rawsize':>12}")
for _ in range(nsec):
    name = data[so:so+8].rstrip(b"\0").decode()
    vsize, vaddr, rawsz, rawptr = struct.unpack_from("<IIII", data, so+8)
    print(f"{name:<10} {vaddr:12X} {vsize:12X} {rawptr:12X} {rawsz:12X}")
    so += 40
