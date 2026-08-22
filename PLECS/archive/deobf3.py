#!/usr/bin/env python3
"""Dump every nested code object (incl. genexprs) compactly: name, names, consts, short disasm."""
import re, base64, marshal, dis, types

src = open('pps506_patcher.py', 'r', encoding='utf-8').read()
m = re.search(r"base64\.b64decode\('([^']+)'\)", src)
raw = base64.b64decode(m.group(1))
code = marshal.loads(raw)

seen = set()

def short_dis(c):
    out = []
    for ins in dis.get_instructions(c, show_caches=False):
        # skip adaptive noise
        if ins.opname == 'CACHE':
            continue
        out.append(f"{ins.offset}:{ins.opname} {ins.argrepr}".strip())
    return " | ".join(out)

def walk(c, indent=0):
    if id(c) in seen:
        return
    seen.add(id(c))
    pad = "  " * indent
    print(f"{pad}# {c.co_name!r} argc={c.co_argcount} varnames={c.co_varnames!r}")
    print(f"{pad}  names={c.co_names!r}")
    print(f"{pad}  consts={[ (k.co_name if isinstance(k,types.CodeType) else k) for k in c.co_consts ]!r}")
    print(f"{pad}  code: {short_dis(c)}")
    print()
    for k in c.co_consts:
        if isinstance(k, types.CodeType):
            walk(k, indent+1)

walk(code)
