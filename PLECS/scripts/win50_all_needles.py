#!/usr/bin/env python3
"""Report ALL needles per file (case-insensitive) for the three core binaries."""
import os

BINS = [
    r"D:\Desktop\Patch\PLECS\work_blockset_win\PLEBS.exe.orig",
    r"D:\Desktop\Patch\PLECS\work_blockset_win\plecs.mexw64.orig",
    r"D:\Desktop\Patch\PLECS\work_blockset_win\plecsrsim.dll.orig",
]
NEEDLES = [b"no valid license", b"valid license found", b"all editing",
           b"editing operations", b"editing", b"license found", b"plecsview",
           b"viewer mode", b"read-only", b"read only"]

for path in BINS:
    data = open(path, "rb").read()
    low = data.lower()
    print("=" * 66)
    print(os.path.basename(path))
    for n in NEEDLES:
        hits, start = [], 0
        while True:
            i = low.find(n.lower(), start)
            if i < 0 or len(hits) >= 12:
                break
            hits.append(i)
            start = i + 1
        if hits:
            print(f"  {n.decode():<18} x{len(hits)}  first=0x{hits[0]:X}")
        else:
            print(f"  {n.decode():<18} -")
