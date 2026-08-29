#!/usr/bin/env python3
"""check_license_patches.py - 校验 exe 的三个授权/行为补丁位（P1/P7/P8）。"""
import sys

PATH = sys.argv[1]
data = open(PATH, "rb").read()
print(PATH)

ok = True

# Patch1 @0x2F87080: 31 C0 C3
p1 = data[0x2F87080:0x2F87083]
print(f"P1 checkout  @0x2F87080: {p1.hex(' ')}  {'OK' if p1 == bytes.fromhex('31C0C3') else 'NOT PATCHED'}")
ok &= p1 == bytes.fromhex("31C0C3")

# Patch7 @0xED621: 90 90 90 90 90
p7 = data[0xED621:0xED626]
print(f"P7 student   @0x0ED621 : {p7.hex(' ')}  {'OK' if p7 == bytes.fromhex('90'*5) else 'NOT PATCHED'}")
ok &= p7 == bytes.fromhex("90") * 5

# Patch8 @0x5A3D10: C3
p8 = data[0x5A3D10:0x5A3D11]
print(f"P8 crashslot @0x5A3D10 : {p8.hex(' ')}  {'OK' if p8 == bytes.fromhex('C3') else 'NOT PATCHED'}")
ok &= p8 == bytes.fromhex("C3")

print()
print("LICENSE PATCHES:", "ALL PRESENT" if ok else "INCOMPLETE")
