#!/usr/bin/env python3
"""Unzip .slx/.mdl models and grep everything for the gate message + check lua dir."""
import zipfile, os, glob

NEEDLES = [b"valid license", b"editing operations", b"license", b"plecsview",
           b"viewer", b"disabled"]

def scan_bytes(raw, label):
    low = raw.lower()
    for n in NEEDLES:
        i = low.find(n.lower())
        if i >= 0:
            print(f"  [{n.decode()}] {label}")

ROOT = r"C:\Program Files\Plexim\PLECS Blockset 5.0 (64 bit)"

# 1) the failing model
model = os.path.join(ROOT, "demos", "boost_converter", "boost_converter.slx")
print("=== boost_converter.slx entries ===")
z = zipfile.ZipFile(model)
for zi in z.namelist():
    raw = z.read(zi)
    if len(raw) > 30 * 1024 * 1024:
        continue
    hits = False
    low = raw.lower()
    for n in NEEDLES:
        i = low.find(n.lower())
        if i >= 0:
            print(f"  [{n.decode()}] {zi} @0x{i:X}")
            hits = True
    if not hits:
        pass

# 2) plecslib.slx
lib = os.path.join(ROOT, "plecslib.slx")
print("=== plecslib.slx entries (license-ish) ===")
z2 = zipfile.ZipFile(lib)
for zi in z2.namelist():
    raw = z2.read(zi)
    low = raw.lower()
    for n in NEEDLES[:4]:
        if low.find(n.lower()) >= 0:
            print(f"  [{n.decode()}] {zi}")

# 3) lua dir listing
print("=== lua dir ===")
luadir = os.path.join(ROOT, "lua")
for root, dirs, files in os.walk(luadir):
    for f in files:
        p = os.path.join(root, f)
        print(f"  {p.replace(luadir, 'lua')} ({os.path.getsize(p)}B)")
