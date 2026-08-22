#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Deobfuscate NanoPy_v2.2 pps506_patcher.py — MUST run under Python 3.14.

Stage 1: strip base64+marshal shell (static, nothing executed).
Stage 2: walk all code objects, dump readable disassembly.
Stage 3: attempt XOR-style string recovery from int-tuple constants.
"""
import re, base64, marshal, dis, types, sys

src = open('pps506_patcher.py', 'r', encoding='utf-8').read()
m = re.search(r"base64\.b64decode\('([^']+)'\)", src)
assert m, "payload not found"
raw = base64.b64decode(m.group(1))
print(f"[+] payload: {len(raw)} bytes, magic={raw[:4].hex()}", file=sys.stderr)
code = marshal.loads(raw)

# ---------- Stage 2: full structured dump ----------
out = []
seen = set()

def dump(c, depth=0):
    if not isinstance(c, types.CodeType) or id(c) in seen:
        return
    seen.add(id(c))
    pad = "  " * depth
    out.append(f"{pad}### {c.co_name}  (argc={c.co_argcount}, line={c.co_firstlineno})")
    out.append(f"{pad}    varnames: {c.co_varnames}")
    out.append(f"{pad}    names   : {c.co_names}")
    consts = []
    for k in c.co_consts:
        if isinstance(k, types.CodeType):
            consts.append(f"<code:{k.co_name}>")
        else:
            r = repr(k)
            consts.append(r if len(r) <= 120 else r[:120] + "…")
    out.append(f"{pad}    consts  : [{', '.join(consts)}]")
    lines = []
    for ins in dis.get_instructions(c, show_caches=False):
        if ins.opname == 'CACHE':
            continue
        lines.append(f"{ins.offset:5d} {ins.opname:<26} {ins.argrepr}".rstrip())
    out.append(pad + "    --- bytecode ---")
    for ln in lines:
        out.append(pad + "      " + ln)
    out.append("")
    for k in c.co_consts:
        if isinstance(k, types.CodeType):
            dump(k, depth + 1)

dump(code)
open('deobf6_out.txt', 'w').write("\n".join(out))
print(f"[+] wrote deobf6_out.txt ({len(out)} lines)", file=sys.stderr)

# ---------- Stage 3: XOR string recovery ----------
# Collect every tuple-of-ints constant; try single-byte XOR keys 0x80-0xFF
# plus key=0xFF (i.e. 255-x), pick printable results.
import itertools
tuples = []
def collect(c):
    if id(c) in seen2:
        return
    seen2.add(id(c))
    for k in c.co_consts:
        if isinstance(k, types.CodeType):
            collect(k)
        elif isinstance(k, tuple) and k and all(isinstance(x, int) for x in k):
            tuples.append((c.co_name, k))
        elif isinstance(k, frozenset):
            for x in k:
                if isinstance(x, tuple) and x and all(isinstance(i, int) for i in x):
                    tuples.append((c.co_name, x))

seen2 = set()
collect(code)

print(f"\n[+] {len(tuples)} int-tuples found; brute-forcing XOR keys...", file=sys.stderr)
results = []
for owner, t in tuples:
    best = None
    for key in range(0x80, 0x100):
        try:
            s = bytes((b ^ key) & 0xFF for b in t).decode('utf-8')
        except UnicodeDecodeError:
            continue
        if s and all(32 <= ord(ch) < 0x2FFF or ch in '\n\t' for ch in s):
            score = sum(1 for ch in s if ch.isalnum() or ch in ' _./:=\\-[](),%"\'')
            if best is None or score > best[1]:
                best = (s, score, key)
    if best:
        results.append((owner, t, best[0], best[2]))

with open('deobf6_strings.txt', 'w') as f:
    for owner, t, s, key in results:
        f.write(f"[{owner}] key=0x{key:02X} len={len(t)}\n  {s!r}\n\n")
print(f"[+] wrote deobf6_strings.txt ({len(results)} recovered)", file=sys.stderr)
