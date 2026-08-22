#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Pair each XOR-decode genexpr with its key tuple via bytecode order.
Python 3.14: code object arrives via LOAD_CONST right before MAKE_FUNCTION."""
import re, base64, marshal, dis, types, sys

src = open('pps506_patcher.py', 'r', encoding='utf-8').read()
raw = base64.b64decode(re.search(r"base64\.b64decode\('([^']+)'\)", src).group(1))
root = marshal.loads(raw)

pairs = []
seen = set()

def is_inttuple(k):
    return isinstance(k, tuple) and k and all(isinstance(x, int) and 0 <= x < 256 for x in k)

def walk(c):
    if id(c) in seen:
        return
    seen.add(id(c))
    last_code = None       # code object from most recent LOAD_CONST
    armed = False          # a decode-genexpr function was just built
    for ins in dis.get_instructions(c, show_caches=False):
        if ins.opname == 'LOAD_CONST':
            if isinstance(ins.argval, types.CodeType):
                last_code = ins.argval
            elif armed and is_inttuple(ins.argval):
                pairs.append((c.co_name, last_code.co_firstlineno, ins.argval, last_code))
                armed = False
        elif ins.opname == 'MAKE_FUNCTION':
            if isinstance(last_code, types.CodeType) and last_code.co_name == '<genexpr>':
                # only arm for single-int-const chr-xor genexprs
                ints = [k for k in last_code.co_consts if isinstance(k, int)]
                if len(ints) == 1:
                    armed = True
    for k in c.co_consts:
        if isinstance(k, types.CodeType):
            walk(k)

walk(root)

out = []
for owner, gl, tup, g in sorted(pairs, key=lambda p: (p[0], p[1])):
    # XOR key = operand of the BINARY_OP ^ inside the genexpr
    key = None
    for ins in dis.get_instructions(g, show_caches=False):
        if ins.opname == 'LOAD_SMALL_INT':
            key = ins.argval
            break
    if key is None:
        key = next(k for k in g.co_consts if isinstance(k, int) and not isinstance(k, bool))
    s = ''.join(chr(b ^ int(key)) for b in tup)
    out.append(f"{owner:<14} L{gl:<4} key={key:<4} -> {s!r}")

report = "\n".join(out)
open('deobf7_strings.txt', 'w').write(report + "\n")
print(report)
print(f"\n[+] {len(pairs)} strings recovered -> deobf7_strings.txt", file=sys.stderr)
