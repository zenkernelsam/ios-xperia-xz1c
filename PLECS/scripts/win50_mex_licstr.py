#!/usr/bin/env python3
"""Locate the 'No valid license found' gate strings in plecs.mexw64.orig, compute VAs."""
import struct

PATH = r"D:\Desktop\Patch\PLECS\work_blockset_win\plecs.mexw64.orig"
data = open(PATH, "rb").read()

# mex PE section map (from earlier dump)
SECS = [
    ("text",    0x00001000, 0x03F89C96, 0x00000400, 0x03F89E00),
    ("textidx", 0x03F8B000, 0x0009A27F, 0x03F8A200, 0x0009A400),
    ("rdata",   0x04026000, 0x013C77C6, 0x04024600, 0x013C7800),
    ("data",    0x053EE000, 0x00268554, 0x053EBE00, 0x001F0200),
    ("pdata",   0x05657000, 0x001FA07C, 0x055DC000, 0x001FA200),
    ("fptable", 0x05852000, 0x00000100, 0x057D6200, 0x00000200),
    ("qtmimed", 0x05853000, 0x0000B0E9, 0x057D6400, 0x0000B200),
    ("rsrc",    0x0585F000, 0x000002F0, 0x057E1600, 0x00000400),
    ("reloc",   0x05860000, 0x000B3B34, 0x057E1A00, 0x000B3C00),
]
IB = 0x180000000

def va(off):
    for name, vaddr, vsize, rawptr, rawsize in SECS:
        if rawptr <= off < rawptr + rawsize:
            return IB + vaddr + (off - rawptr), name
    return None, None

NEEDLES = [
    b"No valid license",
    b"valid license found",
    b"All editing operations",
    b"editing operations are disabled",
    b"license found",
    b"demo mode",
    b"Demo mode",
    b"demo version",
    b"simulation mode",
    b"student",
    b"license error",
]
for n in NEEDLES:
    offs, start = [], 0
    while True:
        i = data.find(n, start)
        if i < 0 or len(offs) >= 20:
            break
        offs.append(i)
        start = i + 1
    if offs:
        print(f"{n.decode():<30} x{len(offs)}")
        for o in offs[:8]:
            v, sec = va(o)
            print(f"    file 0x{o:X} -> VA 0x{v:X} [{sec}]")
    else:
        print(f"{n.decode():<30} -")
