#!/usr/bin/env python3
"""Robustly walk all code objects; dump genexprs + key functions disasm."""
import re, base64, marshal, dis, types

src = open('pps506_patcher.py', 'r', encoding='utf-8').read()
m = re.search(r"base64\.b64decode\('([^']+)'\)", src)
raw = base64.b64decode(m.group(1))
code = marshal.loads(raw)

seen = set()

def short_dis(c):
    out = []
    for ins in dis.get_instructions(c, show_caches=False):
        if ins.opname == 'CACHE':
            continue
        try:
            out.append(f"{ins.offset}:{ins.opname} {ins.argrepr}".strip())
        except Exception as e:
            out.append(f"{ins.offset}:{ins.opname} <err:{e}>")
    return " | ".join(out)

def walk(c, indent=0):
    if id(c) in seen:
        return
    seen.add(id(c))
    pad = "  " * indent
    consts = []
    for k in c.co_consts:
        if isinstance(k, types.CodeType):
            consts.append(f"<code {k.co_name!r}>")
        elif isinstance(k, (tuple, list)):
            consts.append(tuple(k))
        else:
            consts.append(k)
    print(f"{pad}# {c.co_name!r} argc={c.co_argcount} varnames={c.co_varnames!r}")
    print(f"{pad}  names={c.co_names!r}")
    print(f"{pad}  consts={consts!r}")
    print(f"{pad}  code: {short_dis(c)}")
    print()
    for k in c.co_consts:
        if isinstance(k, types.CodeType):
            try:
                walk(k, indent+1)
            except Exception as e:
                print(f"{pad}  !! walk failed for {k.co_name!r}: {e}")

walk(code)
