#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Locate FlexNet checkout entry in PLECS.exe (Win 5.0.6) — OUR methodology v2.

Fixes vs v1:
  * LEA scan accepts all REX.W prefixes (48-4F), not just 48
  * Win64 arg convention: 0x4000 appears as 'mov [rsp+disp8], 0x4000'
    (C7 44 24 dd | 48 C7 44 24 dd) instead of SysV 'push 0x4000'
  * Wrapper discovery additionally seeded by functions containing
    'cmp eax,-8' (LM_BADCODE check)
"""
import struct
from collections import defaultdict

EXE = "/Users/ciscohe/Downloads/PLECS/Unpatched/PLECS Windows 5.0.6/PLECS.exe"
d = open(EXE, 'rb').read()
IB = 0x140000000

SECS = [
    ('.text',    0x1000,    0x04225AFE, 0x400,     0x04225C00),
    ('.textidx', 0x4227000, 0x0009A27F, 0x4226000, 0x0009A400),
    ('.rdata',   0x442C2000,0x01567EE2, 0x42C0400, 0x01568000),
]
EXEC = SECS[:2]

def off2rva(off):
    for n, rva, vs, ro, rs in SECS:
        if ro <= off < ro + rs:
            return IB + rva + (off - ro)
    return None

def rva2off(va):
    r = va - IB
    for n, srva, vs, ro, rs in SECS:
        if srva <= r < srva + max(vs, rs):
            return ro + (r - srva)
    return None

pdata_off, pdata_size = 0x5A76400, 0x224748
funcs = []
for i in range(pdata_size // 12):
    s, e, u = struct.unpack_from('<III', d, pdata_off + i*12)
    if s == 0: break
    funcs.append((IB+s, IB+e))
print(f"[+] {len(funcs)} runtime functions indexed")

import bisect
starts = [f[0] for f in funcs]
def owner_fn(va):
    i = bisect.bisect_right(starts, va) - 1
    if i >= 0 and funcs[i][0] <= va < funcs[i][1]:
        return funcs[i]
    return None

# ---- Step 1: anchors ----
anchor_hits = {}
for pat in (b'Checkout succeeded', b'SIGN= keyword required'):
    hits = []
    i = 0
    while True:
        j = d.find(pat, i)
        if j < 0: break
        va = off2rva(j)
        if va: hits.append(va)
        i = j+1
    anchor_hits[pat.decode()] = hits
anchor_vas = {v for hs in anchor_hits.values() for v in hs}
print(f"[+] anchors: { {k: [hex(v) for v in v_] for k, v_ in anchor_hits.items()} }")

# ---- Step 2: LEA rip-relative xref (all REX.W) ----
xrefs = defaultdict(list)
for name, rva, vs, ro, rs in EXEC:
    blob = d[ro:ro+rs]
    base_va = IB + rva
    n = len(blob)
    k = 0
    while k < n-7:
        if 0x48 <= blob[k] <= 0x4F and blob[k+1] == 0x8D and (blob[k+2] & 0xC7) == 0x05:
            disp = struct.unpack_from('<i', blob, k+3)[0]
            site_va = base_va + k
            tgt = site_va + 7 + disp
            if tgt in anchor_vas:
                xrefs[tgt].append(site_va)
            k += 7
        else:
            k += 1
print("\n[+] LEA xrefs:")
ref_fns = set()
for tgt, sites in sorted(xrefs.items()):
    for s in sites:
        f = owner_fn(s)
        print(f"    str {tgt:#x} <- site {s:#x} func {f[0]:#x}" if f else f"    str {tgt:#x} <- site {s:#x} func ?")
        if f: ref_fns.add(f)

# ---- Step 3: wrapper seeds ----
seeds = set(ref_fns)
for name, rva, vs, ro, rs in EXEC:
    blob = d[ro:ro+rs]
    base_va = IB + rva
    # mov dword [rsp+d8], 0x4000 : C7 44 24 dd 00 40 00 00
    i = 0
    while True:
        j = blob.find(b'\xc7\x44\x24', i)
        if j < 0 or j > len(blob)-8: break
        if blob[j+4:j+8] == b'\x00\x40\x00\x00':
            f = owner_fn(base_va + j)
            if f: seeds.add(f)
        i = j+1
    # mov qword variant 48 C7 44 24 dd imm32
    i = 0
    while True:
        j = blob.find(b'\x48\xc7\x44\x24', i)
        if j < 0 or j > len(blob)-9: break
        if blob[j+5:j+9] == b'\x00\x40\x00\x00':
            f = owner_fn(base_va + j)
            if f: seeds.add(f)
        i = j+1
print(f"\n[+] wrapper seed functions: {[hex(s[0]) for s in sorted(seeds)]}")

# ---- Step 4: entry candidates from wrappers' calls, filtered by retry pattern ----
def fn_off_range(rng):
    return rva2off(rng[0]), rva2off(rng[1])

def has_retry(fo_s, fo_e):
    seg = d[fo_s:fo_e]
    return seg.find(b'\xb0\x01\x00\x00') >= 0 and seg.find(b'\x00\x00\x02\x00') >= 0

entry_cands = set()
for w in sorted(seeds):
    fo_s, fo_e = fn_off_range(w)
    seg = d[fo_s:fo_e]
    base_va = w[0]
    for k in range(len(seg)-5):
        if seg[k] == 0xE8:
            rel = struct.unpack_from('<i', seg, k+1)[0]
            callee = base_va + k + 5 + rel
            cf = owner_fn(callee)
            if not cf or callee != cf[0]:
                continue
            c_s, c_e = fn_off_range(cf)
            if has_retry(c_s, c_e):
                entry_cands.add(cf)

print(f"\n[+] entry candidates: {[hex(c[0]) for c in sorted(entry_cands)]}")

# ---- Step 5: caller census + context ----
def caller_census(target_va):
    callers = []
    for name, rva, vs, ro, rs in EXEC:
        blob = d[ro:ro+rs]
        base_va = IB + rva
        i = 0
        n = len(blob)
        while True:
            j = blob.find(b'\xe8', i)
            if j < 0 or j > n-5: break
            rel = struct.unpack_from('<i', blob, j+1)[0]
            if base_va + j + 5 + rel == target_va:
                callers.append(base_va + j)
            i = j+1
    return callers

for c in sorted(entry_cands):
    callers = caller_census(c[0])
    fo_s, fo_e = fn_off_range(c)
    pro = d[fo_s:fo_s+16].hex(' ')
    ctx_ok = []
    for cl in callers:
        clf = owner_fn(cl)
        if clf:
            s_, e_ = fn_off_range(clf)
            if d[s_:e_].find(b'\x83\xf8\xf8') >= 0 or d[s_:e_].find(b'\x3d\xf8\xff\xff\xff') >= 0:
                ctx_ok.append(clf[0])
    print(f"\n=== candidate checkout entry {c[0]:#x} ===")
    print(f"  file_off {fo_s:#x}  size {c[1]-c[0]:#x}")
    print(f"  prologue: {pro}")
    print(f"  callers ({len(callers)}): {[hex(x) for x in callers]}")
    print(f"  callers w/ LM_BADCODE check: {len(ctx_ok)}")
