#!/usr/bin/env python3
"""Search UTF-16LE strings in mex + scan translations folder for the gate message."""
import os

MEX = r"D:\Desktop\Patch\PLECS\work_blockset_win\plecs.mexw64.orig"
data = open(MEX, "rb").read()

NEEDLES = [
    "No valid license",
    "valid license",
    "license found",
    "editing operations",
    "editing",
    "disabled",
]
print("=== UTF-16LE search in plecs.mexw64 ===")
for n in NEEDLES:
    pat = n.encode("utf-16-le")
    hits, start = [], 0
    while True:
        i = data.find(pat, start)
        if i < 0 or len(hits) >= 10:
            break
        hits.append(i)
        start = i + 2
    print(f"{n:<22} x{len(hits)}" + (f" first@0x{hits[0]:X}" if hits else ""))

print()
print("=== translations dir ===")
TR = r"C:\Program Files\Plexim\PLECS Blockset 5.0 (64 bit)\translations"
for root, dirs, files in os.walk(TR):
    for f in files:
        p = os.path.join(root, f)
        try:
            raw = open(p, "rb").read()
        except Exception as e:
            print(f, "ERR", e)
            continue
        found = []
        for n in NEEDLES:
            if raw.find(n.encode("utf-16-le")) >= 0 or raw.find(n.encode()) >= 0:
                found.append(n)
        print(f"{p}  ({len(raw)}B)" + (f"  HIT: {found}" if found else ""))
