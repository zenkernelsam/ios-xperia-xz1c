#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Deobfuscate NanoPy-obfuscated pps506_patcher.py WITHOUT executing it.

Extracts the marshal payload, then recursively walks the code objects and
prints: names, constants (incl. nested code), varnames, and full disassembly.
This is a static analysis only — nothing in the payload is exec'd.
"""
import re, base64, marshal, dis, sys, types

src = open('pps506_patcher.py', 'r', encoding='utf-8').read()
m = re.search(r"base64\.b64decode\('([^']+)'\)", src)
assert m, "base64 payload not found"
b64 = m.group(1)
raw = base64.b64decode(b64)
print(f"decoded {len(raw)} bytes, magic/header: {raw[:16]!r}")
code = marshal.loads(raw)
print(f"top-level object type: {type(code).__name__}")

seen = set()

def dump_code(c, indent=0):
    if not isinstance(c, types.CodeType):
        print(" " * indent + f"NON-CODE const: {c!r}")
        return
    if id(c) in seen:
        print(" " * indent + f"(already dumped {c.co_name!r})")
        return
    seen.add(id(c))
    pad = " " * indent
    print(f"{pad}=== CODE: {c.co_name!r}  file={c.co_filename!r}  "
          f"argc={c.co_argcount} varnames={c.co_varnames!r} "
          f"names={c.co_names!r}")
    print(f"{pad}     freevars={c.co_freevars!r} cellvars={c.co_cellvars!r} "
          f"flags={c.co_flags:#x} firstlineno={c.co_firstlineno}")
    # constants
    for i, k in enumerate(c.co_consts):
        if isinstance(k, types.CodeType):
            print(f"{pad}  const[{i}] -> nested code:")
            dump_code(k, indent + 4)
        else:
            s = repr(k)
            if len(s) > 200:
                s = s[:200] + f"... ({len(k)} bytes)" if isinstance(k, (bytes, str)) else s[:200] + "..."
            print(f"{pad}  const[{i}] = {s}")
    # disassembly
    print(f"{pad}  --- disassembly ({len(c.co_code)} bytes) ---")
    try:
        for ins in dis.get_instructions(c):
            print(f"{pad}    {ins.offset:6d} {ins.opname:<22} {ins.argrepr}")
    except Exception as e:
        print(f"{pad}    dis failed: {e}")
    print(f"{pad}  --- end {c.co_name!r} ---")

dump_code(code)
