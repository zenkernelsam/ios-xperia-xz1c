#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Deep-dive: decode exe header field @0x1A8, find .pdata function for the
EB patch site, and count license-check pattern occurrences in the DLL."""
import struct

BASE = "/Users/ciscohe/Downloads/PLECS/Unpatched/PLECS Windows 5.0.6"
d_exe = open(f"{BASE}/PLECS.exe", 'rb').read()
d_dll = open(f"{BASE}/Qt6CorePlexim.dll", 'rb').read()

# ---------- 1) exe header field @ 0x1A8 ----------
e_lfanew = struct.unpack_from('<I', d_exe, 0x3C)[0]
coff = e_lfanew + 4
opt = coff + 20
print(f"e_lfanew={e_lfanew:#x}  COFF@{coff:#x}  OptHeader@{opt:#x}")
ts, = struct.unpack_from('<I', d_exe, coff+12)
print(f"TimeDateStamp={ts:#x} ({'zeroed' if ts==0 else 'real'})")
rel = 0x1A8 - opt
print(f"0x1A8 is +{rel:#x} into optional header")
# PE32+ optional header map (partial)
OPT64 = {
    0x00:'Magic',0x08:'SizeOfCode',0x10:'SizeOfInitializedData',0x14:'SizeOfUninitializedData',
    0x18:'AddressOfEntryPoint',0x1C:'BaseOfCode',0x20:'ImageBase',0x28:'SectionAlignment',
    0x2C:'FileAlignment',0x30:'OSVersion',0x38:'ImageVersion',0x3C:'SubsysVersion',
    0x40:'Win32Version',0x44:'SizeOfImage',0x48:'SizeOfHeaders',0x4C:'CheckSum',
    0x50:'Subsystem',0x54:'DllCharacteristics',0x58:'StackReserve',0x60:'StackCommit',
    0x68:'HeapReserve',0x70:'HeapCommit',0x78:'LoaderFlags',0x7C:'NumberOfRvaAndSizes',
}
if rel in OPT64:
    print(f"  -> field: {OPT64[rel]}")
elif rel >= 0x80:
    idx = (rel - 0x80) // 8
    part = 'VA' if (rel-0x80) % 8 == 0 else 'Size'
    DIRS = ['Export','Import','Resource','Exception','Security','BaseReloc','Debug',
            'Architecture','GlobalPtr','TLS','LoadConfig','BoundImport','IAT',
            'DelayImport','CLR','Reserved']
    name = DIRS[idx] if idx < len(DIRS) else f'Dir#{idx}'
    print(f"  -> DataDirectory[{idx}] ({name}) {part}")
    v, s = struct.unpack_from('<II', d_exe, 0x80+opt+idx*8)
    print(f"     full dir: VA={v:#x} Size={s:#x}")
else:
    print("  -> within fixed part, see map above")

# section table location sanity
nsec = struct.unpack_from('<H', d_exe, coff+2)[0]
opt_size = struct.unpack_from('<H', d_exe, coff+16)[0]
sectab = opt + opt_size
print(f"section table @ {sectab:#x} ({nsec} entries, ends {sectab + nsec*40:#x})")

# ---------- 2) .pdata lookup for exe EB site ----------
RVA_TARGET = 0x423303A
pdata_off, pdata_size = 0x5A76400, 0x224748
lo, hi = 0, (pdata_size // 12) - 1
found = None
while lo <= hi:
    mid = (lo + hi) // 2
    start, end, unw = struct.unpack_from('<III', d_exe, pdata_off + mid*12)
    if start == 0 and end == 0:
        hi = mid - 1; continue
    if RVA_TARGET < start: hi = mid - 1
    elif RVA_TARGET >= end: lo = mid + 1
    else:
        found = (start, end, unw, mid); break
print(f"\n.exe EB site RVA {RVA_TARGET:#x}:")
if found:
    start, end, unw, idx = found
    print(f"  RUNTIME_FUNCTION[{idx}]: func RVA {start:#x}..{end:#x}  (size {end-start:#x})")
    fo = start - 0x1000 + 0x400
    code = d_exe[fo:fo+64]
    print(f"  prologue @file {fo:#x}: {code.hex(' ')}")
else:
    print("  NOT COVERED by .pdata!")

# ---------- 3) license-check pattern count in DLL ----------
pat = bytes.fromhex('488b05')  # mov rax,[rip+..] — too generic; use the flag cmp
pat_flag = bytes.fromhex('80b9e800000000')   # cmp byte [rcx+0xE8], 0
pat_full = bytes.fromhex('4885c074')          # test rax,rax; jz (after the mov)
hits = []
i = 0
while True:
    j = d_dll.find(pat_flag, i)
    if j < 0: break
    hits.append(j)
    i = j + 1
print(f"\nDLL: 'cmp byte [rcx+0xE8],0' occurrences: {len(hits)} at {[hex(h) for h in hits]}")
for h in hits:
    ctx = d_dll[max(0,h-32):h+40]
    print(f"  @{h:#x}: ...{ctx.hex(' ')}...")
