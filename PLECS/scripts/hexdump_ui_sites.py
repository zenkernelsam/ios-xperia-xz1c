#!/usr/bin/env python3
"""hexdump_ui_sites.py - dump UI 补丁三个点位的实际字节。"""
import sys

PATH = sys.argv[1] if len(sys.argv) > 1 else r"D:\Desktop\Patch\PLECS\themes_archive\blockset_506_win64\PLECS_rebuilt_from_orig.windowsvista.uipatched.exe"
data = open(PATH, "rb").read()
print(PATH)
for site, length in ((0x2879CE, 12), (0x58DF9C, 12), (0x58DFFB, 12)):
    chunk = data[site:site+length]
    print(f"file {hex(site)}: {chunk.hex(' ')}")
# 也看看 plant 区
print("plant:", data[0x1018F7E:0x1018F7E+16])
