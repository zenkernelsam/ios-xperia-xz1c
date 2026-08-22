#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Pre-patch forensics for PLECS Windows 5.0.6.
Map file offsets <-> RVAs via section table, dump original bytes at the three
patch sites, and disassemble context around each code patch site."""
import struct, sys

BASE = "/Users/ciscohe/Downloads/PLECS/Unpatched/PLECS Windows 5.0.6"
EXE  = f"{BASE}/PLECS.exe"
DLL  = f"{BASE}/Qt6CorePlexim.dll"

def parse_pe(path):
    d = open(path, 'rb').read()
    e_lfanew = struct.unpack_from('<I', d, 0x3C)[0]
    assert d[e_lfanew:e_lfanew+4] == b'PE\x00\x00'
    coff = e_lfanew + 4
    nsec = struct.unpack_from('<H', d, coff+2)[0]
    opt_size = struct.unpack_from('<H', d, coff+16)[0]
    opt = coff + 20
    magic = struct.unpack_from('<H', d, opt)[0]
    image_base = struct.unpack_from('<Q', d, opt+24)[0]
    secs = []
    for i in range(nsec):
        o = opt + opt_size + i*40
        name = d[o:o+8].rstrip(b'\x00').decode(errors='replace')
        vsize, va, rsize, roff = struct.unpack_from('<IIII', d, o+8)
        secs.append((name, va, vsize, roff, rsize))
    return d, image_base, secs

def off2rva(secs, off):
    first_raw = min(s[3] for s in secs if s[3] > 0)
    if off < first_raw:
        return off, 'PE-headers'          # headers map at RVA 0
    for name, va, vsize, roff, rsize in secs:
        if roff <= off < roff + max(rsize, vsize):
            return va + (off - roff), name
    return None, None

def rva2off(secs, rva):
    for name, va, vsize, roff, rsize in secs:
        if va <= rva < va + max(vsize, rsize):
            return roff + (rva - va), name
    return None, None

def hexdump(d, off, before=32, after=32):
    s = max(0, off-before)
    chunk = d[s:off+after]
    lines = []
    for i in range(0, len(chunk), 16):
        row = chunk[i:i+16]
        addr = s + i
        marker = ' <-- PATCH' if s+i <= off < s+i+16 and off >= s else ''
        hx = ' '.join(f'{b:02x}' for b in row)
        asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in row)
        lines.append(f'  {addr:#010x}  {hx:<48}  |{asc}|{marker}')
    return '\n'.join(lines)

for path, label in ((EXE, 'PLECS.exe'), (DLL, 'Qt6CorePlexim.dll')):
    d, ib, secs = parse_pe(path)
    print(f"\n===== {label} ({len(d):,} bytes, ImageBase {ib:#x}) =====")
    for name, va, vsize, roff, rsize in secs:
        print(f"  {name:<10} VA {ib+va:#012x}  vsize {vsize:#010x}  rawoff {roff:#010x} rawsize {rsize:#010x}")

# ---- Patch site analysis ----
d_exe, ib_exe, sec_exe = parse_pe(EXE)
d_dll, ib_dll, sec_dll = parse_pe(DLL)

SITES = [
    (EXE, d_exe, sec_exe, 424,        bytes.fromhex('166f'),           'exe #1 header-area write'),
    (EXE, d_exe, sec_exe, 69410874,   bytes.fromhex('eb'),             'exe #2 EB branch flip'),
    (DLL, d_dll, sec_dll, 684656,     bytes.fromhex('c3909090909090'), 'dll ret-ify'),
]

print("\n===== PATCH SITES (original bytes) =====")
for path, d, secs, off, new, label in SITES:
    rva, secname = off2rva(secs, off)
    orig = d[off:off+len(new)]
    print(f"\n--- {label}: file_off {off:#x} -> RVA {rva:#x} (section {secname}) ---")
    print(f"  ORIGINAL: {orig.hex(' ')}")
    print(f"  NEW     : {new.hex(' ')}")
    print(hexdump(d, off))
