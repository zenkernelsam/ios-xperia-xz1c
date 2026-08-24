#!/usr/bin/env python3
"""Find the exact gate strings across all candidate binaries (ASCII + UTF-16LE)."""
import os

TARGETS = [
    r"D:\Desktop\Patch\PLECS\work_blockset_win\PLEBS.exe.orig",
    r"D:\Desktop\Patch\PLECS\work_blockset_win\plecsrsim.dll.orig",
    r"D:\Desktop\Patch\PLECS\work_blockset_win\plecs.mexw64.orig",
]
NEEDLES = [
    b"No valid license",
    b"All editing operations",
    b"editing operations are disabled",
    b"valid license found",
]

for path in TARGETS:
    data = open(path, "rb").read()
    print("=" * 70)
    print(os.path.basename(path))
    for n in NEEDLES:
        # ASCII
        a = data.find(n)
        # UTF-16LE
        u = data.find(n.decode().encode("utf-16-le"))
        line = f"  {n.decode():<32} ascii={('0x%X' % a) if a >= 0 else '-'}"
        line += f"  utf16={('0x%X' % u) if u >= 0 else '-'}"
        print(line)
    print()
