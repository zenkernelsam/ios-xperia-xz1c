#!/usr/bin/env python3
"""
win506_va_calc.py — 把 "Fusion" 字符串的文件偏移换算成 VA/RVA
用法：python win506_va_calc.py <pe文件> <文件偏移hex>
"""
import struct
import sys


def fileoff_to_va(path, off):
    data = open(path, "rb").read(0x1000)
    pe_off = struct.unpack_from("<I", data, 0x3C)[0]
    nsec = struct.unpack_from("<H", data, pe_off + 6)[0]
    opt_size = struct.unpack_from("<H", data, pe_off + 20)[0]
    opt_off = pe_off + 24
    magic = struct.unpack_from("<H", data, opt_off)[0]
    image_base = struct.unpack_from("<Q", data, opt_off + 24)[0] if magic == 0x20B else \
                 struct.unpack_from("<I", data, opt_off + 28)[0]
    sec_off = opt_off + opt_size
    for _ in range(nsec):
        vsize, vaddr, rawsz, rawptr = struct.unpack_from("<IIII", data, sec_off + 8)
        if rawptr <= off < rawptr + rawsz:
            rva = vaddr + (off - rawptr)
            return image_base + rva, rva, vaddr
        sec_off += 40
    return None, None, None


if __name__ == "__main__":
    pe, off = sys.argv[1], int(sys.argv[2], 16)
    va, rva, vaddr = fileoff_to_va(pe, off)
    print(f"file_off=0x{off:X}  ->  RVA=0x{rva:X}  VA=0x{va:X}  (ImageBase+RVA)")
