#!/usr/bin/env python3
"""Full case-insensitive binary sweep of the ENTIRE install dir + work binaries
for the viewer-mode gate strings. No extension filter this time."""
import os

ROOTS = [
    r"C:\Program Files\Plexim\PLECS Blockset 5.0 (64 bit)",
]
BINS = [
    r"D:\Desktop\Patch\PLECS\work_blockset_win\PLEBS.exe.orig",
    r"D:\Desktop\Patch\PLECS\work_blockset_win\plecs.mexw64.orig",
    r"D:\Desktop\Patch\PLECS\work_blockset_win\plecsrsim.dll.orig",
]
NEEDLES = [b"valid license", b"editing operations", b"no valid", b"plecsview",
           b"viewer", b"editing is", b"disabled"]

def scan_file(path, label):
    try:
        raw = open(path, "rb").read()
    except Exception:
        return
    if len(raw) > 400 * 1024 * 1024:
        return
    low = raw.lower()
    for n in NEEDLES:
        nl = n.lower()
        i = low.find(nl)
        if i >= 0:
            print(f"[{n.decode()}] {label}: 0x{i:X}")
            break  # one report per file is enough

print("=== work binaries ===")
for b in BINS:
    scan_file(b, os.path.basename(b))

print("=== install tree (all files) ===")
nfiles = 0
for root, dirs, files in os.walk(ROOTS[0]):
    for f in files:
        p = os.path.join(root, f)
        scan_file(p, p.replace(ROOTS[0], "<inst>"))
        nfiles += 1
print(f"scanned {nfiles} files")
