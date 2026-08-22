#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Sandbox-exec the NanoPy payload with mocked native/Qt modules.
__name__ != '__main__' so only data structures are built, no patching runs.
Restore sys.excepthook immediately (payload installs a decoy hook that
prints 'Runtime Error: Execution halted.' and exits).
Run under Python 3.14."""
import re, base64, marshal, types, sys, json, traceback
from unittest.mock import Mock

src = open('pps506_patcher.py', 'r', encoding='utf-8').read()
raw = base64.b64decode(re.search(r"base64\.b64decode\('([^']+)'\)", src).group(1))
code = marshal.loads(raw)

def mock_module(name):
    m = types.ModuleType(name)
    m.__getattr__ = lambda attr: Mock(name=f"{name}.{attr}")
    return m

for name in ('winreg', 'ctypes', 'PyQt6', 'PyQt6.QtWidgets', 'PyQt6.QtGui', 'PyQt6.QtCore'):
    sys.modules[name] = mock_module(name)

sandbox = {'__name__': 'pps506_sandboxed', '__builtins__': __builtins__}
try:
    exec(code, sandbox)
finally:
    # undo the payload's decoy excepthook no matter what
    sys.excepthook = sys.__excepthook__

print("[+] module executed OK in sandbox", file=sys.stderr)
real_hook = sys.excepthook

def safe_len(v):
    try:
        return len(v)
    except Exception:
        return ''

names = []
for k, v in list(sandbox.items()):
    if k.startswith('__'):
        continue
    try:
        tname = type(v).__name__
        sz = safe_len(v)
        print(f"    {k:<14} {tname:<10} {sz}", file=sys.stderr)
        names.append((k, v))
    except Exception as e:
        print(f"    {k:<14} <introspect error: {e}>", file=sys.stderr)

def jsonify(obj, depth=0):
    if depth > 12:
        return "<deep>"
    try:
        if isinstance(obj, dict):
            return {str(k): jsonify(v, depth+1) for k, v in obj.items()}
        if isinstance(obj, (list, tuple)):
            return [jsonify(x, depth+1) for x in obj]
        if isinstance(obj, bytes):
            return obj.hex()
        if isinstance(obj, Mock):
            return "<MOCK>"
        if obj is None or isinstance(obj, (str, int, float, bool)):
            return obj
        return repr(obj)
    except Exception as e:
        return f"<err:{e}>"

dump = {}
for k, v in names:
    if isinstance(v, dict):
        print(f"\n[+] dict {k!r} keys: {list(v.keys())}", file=sys.stderr)
        dump[k] = jsonify(v)

with open('pps506_data.json', 'w', encoding='utf-8') as f:
    json.dump(dump, f, indent=2, ensure_ascii=False)
print(f"\n[+] wrote pps506_data.json ({len(dump)} dicts)", file=sys.stderr)
