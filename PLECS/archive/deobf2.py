#!/usr/bin/env python3
"""Clean deobfuscation: dump all code objects with readable bytecode (no caches)."""
import re, base64, marshal, dis, types, sys

src = open('pps506_patcher.py', 'r', encoding='utf-8').read()
m = re.search(r"base64\.b64decode\('([^']+)'\)", src)
raw = base64.b64decode(m.group(1))
code = marshal.loads(raw)

seen = set()
all_strings = set()
all_ints = set()

def collect_consts(c):
    for k in c.co_consts:
        if isinstance(k, types.CodeType):
            collect_consts(k)
        elif isinstance(k, str):
            all_strings.add(k)
        elif isinstance(k, int):
            all_ints.add(k)
        elif isinstance(k, (tuple, frozenset)):
            for x in k:
                if isinstance(x, str):
                    all_strings.add(x)
                elif isinstance(x, int):
                    all_ints.add(x)

def dump(c, indent=0):
    if not isinstance(c, types.CodeType):
        return
    if id(c) in seen:
        return
    seen.add(id(c))
    pad = " " * indent
    print(f"{pad}=== {c.co_name!r}  argc={c.co_argcount} varnames={c.co_varnames!r}")
    print(f"{pad}names={c.co_names!r}")
    print(f"{pad}consts:")
    for i, k in enumerate(c.co_consts):
        if isinstance(k, types.CodeType):
            print(f"{pad}  [{i}] <nested code {k.co_name!r}>")
        else:
            s = repr(k)
            if len(s) > 120:
                s = s[:120] + f"...(+{len(k) if isinstance(k,(bytes,str)) else ''})"
            print(f"{pad}  [{i}] {s}")
    print(f"{pad}--- bytecode (clean) ---")
    for ins in dis.get_instructions(c, show_caches=False):
        print(f"{pad}  {ins.offset:6d} {ins.opname:<24} {ins.argrepr}")
    print()

# first dump structure (nested one level) then recursively
dump(code)

print("\n\n========== ALL UNIQUE STRING CONSTANTS ==========")
for s in sorted(all_strings):
    print(repr(s))
print("\n========== ALL UNIQUE INT CONSTANTS ==========")
for i in sorted(all_ints):
    print(f"{i}  (0x{i:x})")
