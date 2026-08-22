#!/usr/bin/env python3
"""Extract targeted code objects: all genexprs + key named functions. Print clean disasm."""
import re, base64, marshal, dis, types

src = open('pps506_patcher.py', 'r', encoding='utf-8').read()
m = re.search(r"base64\.b64decode\('([^']+)'\)", src)
raw = base64.b64decode(m.group(1))
code = marshal.loads(raw)

INTERESTING = {'<genexpr>', 'LGSOorlyjb', 'AIJRvnGCXH', 'RX1KO7Da7h', 'cvWB4CJBeK',
               'bodCodAA3z', 'qoW1x38DQT', 'm2TF4pboDS', 'tq7isX3dFy', 'vhgk2V1NB6',
               'f62OXLGVQS', 'rwZreO2tfK', 'nP1DcFWbki', 'main', 'O7fIIgvIqa',
               'CPMOY4y91D', '_sys_guard', '_sys_san', '_clean_excepthook'}

seen = set()
order = []

def short_dis(c):
    out = []
    for ins in dis.get_instructions(c, show_caches=False):
        if ins.opname == 'CACHE':
            continue
        try:
            out.append(f"{ins.offset}:{ins.opname} {ins.argrepr}".strip())
        except Exception as e:
            out.append(f"{ins.offset}:{ins.opname} <err>")
    return "\n    ".join(out)

def collect(c):
    if id(c) in seen:
        return
    seen.add(id(c))
    order.append(c)
    for k in c.co_consts:
        if isinstance(k, types.CodeType):
            collect(k)

collect(code)

for c in order:
    if c.co_name in INTERESTING:
        consts = []
        for k in c.co_consts:
            if isinstance(k, types.CodeType):
                consts.append(f"<code {k.co_name!r}>")
            elif isinstance(k, tuple):
                consts.append(tuple(k))
            else:
                consts.append(k)
        print("="*100)
        print(f"FUNC {c.co_name!r}  argc={c.co_argcount} varnames={c.co_varnames!r}")
        print(f"  names={c.co_names!r}")
        print(f"  consts={consts!r}")
        print(f"  code:\n    {short_dis(c)}")
        print()
