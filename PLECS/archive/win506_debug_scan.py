#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Debug: verify LEA scanner against the known 2026-08-10 reference site,
then dump all direct callees of the 11 wrapper seeds (no retry filter)."""
import struct, bisect
from collections import defaultdict

EXE = "/Users/ciscohe/Downloads/PLECS/Unpatched/PLECS Windows 5.0.6/PLECS.exe"
d = open(EXE, 'rb').read()
IB = 0x140000000
SECS = [
    ('.text',    0x1000,    0x04225AFE, 0x400,     0x04225C00),
    ('.textidx', 0x4227000, 0x0009A27F, 0x4226000, 0x0009A400),
    ('.rdata',   0x442C2000,0x01567EE2, 0x42C0400, 0x01568000),
]

def rva2off(va):
    r = va - IB
    for n, srva, vs, ro, rs in SECS:
        if srva <= r < srva + max(vs, rs):
            return ro + (r - srva)
    return None

# self-test: known site VA 0x140C6E2F8 -> SIGN= @ 0x1444BC630
site = 0x140C6E2F8
fo = rva2off(site)
raw = d[fo:fo+8]
print(f"site {site:#x} file {fo:#x} bytes: {raw.hex(' ')}")
if raw[0] >= 0x48 and raw[1] == 0x8D:
    disp = struct.unpack_from('<i', raw, 3)[0]
    print(f"  LEA target = {site+7+disp:#x}  (SIGN= @ 0x1444bc630?)")

pdata_off, pdata_size = 0x5A76400, 0x224748
funcs = []
for i in range(pdata_size // 12):
    s, e, u = struct.unpack_from('<III', d, pdata_off + i*12)
    if s == 0: break
    funcs.append((IB+s, IB+e))
starts = [f[0] for f in funcs]
def owner_fn(va):
    i = bisect.bisect_right(starts, va) - 1
    if i >= 0 and funcs[i][0] <= va < funcs[i][1]:
        return funcs[i]
    return None

# dump callees of seeds (2 levels), flag functions referencing SIGN= strings
SIGN_VAS = {0x1844BE630, 0x1845B4E40}
CHECKOUT_LOG_VA = 0x1845AF0B8

# build xref map for these strings first (all rip-relative lea variants)
targets = SIGN_VAS | {CHECKOUT_LOG_VA}
xref_map = defaultdict(set)
for name, rva, vs, ro, rs in SECS[:2]:
    blob = d[ro:ro+rs]
    base_va = IB + rva
    n = len(blob)
    k = 0
    while k < n-7:
        b0 = blob[k]
        if 0x48 <= b0 <= 0x4F and blob[k+1] == 0x8D and (blob[k+2] & 0xC7) == 0x05:
            disp = struct.unpack_from('<i', blob, k+3)[0]
            site_va = base_va + k
            tgt = site_va + 7 + disp
            if tgt in targets:
                xref_map[tgt].add(site_va)
            k += 7
        else:
            k += 1
print("\n[+] xref_map:")
for t, sites in sorted(xref_map.items()):
    for s in sites:
        f = owner_fn(s)
        print(f"    {t:#x} <- {s:#x} in func {f[0]:#x}..{f[1]:#x}" if f else f"    {t:#x} <- {s:#x} func ?")

SEEDS = [0x140c87200, 0x140c87590, 0x140c8a670, 0x140c8b140, 0x140e71030,
         0x140e71df0, 0x141287390, 0x142c90860, 0x1430d9c70, 0x1430e82f0, 0x14388b120]

def fn_calls(rng):
    fo_s, fo_e = rva2off(rng[0]), rva2off(rng[1])
    seg = d[fo_s:fo_e]
    out = []
    for k in range(len(seg)-5):
        if seg[k] == 0xE8:
            rel = struct.unpack_from('<i', seg, k+1)[0]
            out.append(rng[0] + k + 5 + rel)
    return out

print("\n[+] seed callee analysis (level-1 callees that are fn starts):")
for s0 in SEEDS:
    f = (s0, owner_fn(s0)[1])
    callees = fn_calls(f)
    starts_set = set(starts)
    fn_callees = sorted({c for c in callees if c in starts_set})
    # which of those reference the anchor strings anywhere in their body?
    interesting = []
    for c in fn_callees:
        cf = owner_fn(c)
        c_s, c_e = rva2off(cf[0]), rva2off(cf[1])
        seg = d[c_s:c_e]
        base_va = cf[0]
        refs = []
        for k in range(len(seg)-7):
            b0 = seg[k]
            if 0x48 <= b0 <= 0x4F and seg[k+1] == 0x8D and (seg[k+2] & 0xC7) == 0x05:
                disp = struct.unpack_from('<i', seg, k+3)[0]
                tgt = base_va + k + 7 + disp
                if tgt in targets:
                    refs.append(tgt)
        if refs:
            interesting.append((c, len(cf), [hex(r) for r in refs]))
    print(f"  seed {s0:#x} size {f[1]-f[0]:#x}: {len(fn_callees)} fn-callees"
          + (f"  INTERESTING: {[(hex(c), sz, rr) for c, sz, rr in interesting]}" if interesting else ""))
