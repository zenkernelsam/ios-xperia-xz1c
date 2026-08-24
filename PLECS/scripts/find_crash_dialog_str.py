#!/usr/bin/env python3
"""Scan PLECS Blockset binaries for 'crash detected' / 'will end now' in ASCII and UTF-16LE."""
import os

BASE = r"D:\Desktop\Patch\PLECS\work_blockset_win"
FILES = [
    "plecs.mexw64.orig",
    "PLEBS.exe.orig",
    "plecsrsim.dll.orig",
    r"zip_extract\bin\win64\Qt6CorePlexim.dll",
]
NEEDLES = [b"crash detected", b"will end now", b"Matlab crash", b"MATLAB crash"]

for f in FILES:
    p = os.path.join(BASE, f)
    if not os.path.exists(p):
        print(f"[skip] {f}")
        continue
    data = open(p, "rb").read()
    print(f"== {f} ({len(data):,}B)")
    for n in NEEDLES:
        for enc, tag in ((n, "ascii"), (n.decode().encode("utf-16-le"), "utf16")):
            start = 0
            cnt = 0
            while True:
                i = data.find(enc, start)
                if i < 0:
                    break
                cnt += 1
                if cnt <= 5:
                    print(f"   {tag:5} {n.decode():<18} file 0x{i:X}")
                start = i + 1
            if cnt:
                print(f"   {tag:5} {n.decode():<18} total x{cnt}")
