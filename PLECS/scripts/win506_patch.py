#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
PLECS Windows 5.0.6 patcher — PLECS ReTeam v2 methodology (independent of xblue).

Targets located via OUR pipeline in IDA Pro 9.x:
  string anchors -> xref -> call-chain walk -> structural fingerprint match
  (lock/classify(7)/dispatcher/0x20000-retry + 4 app-layer callers + 0x4000 arg)

Patch 1  checkout entry  VA 0x144234C80  file 0x4234080
         orig: 48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57
         new : 31 C0 C3                      (XOR EAX,EAX; RET — same as macOS x86/Linux)
Patch 2  kill timer      VA 0x14014B2B7  file 0x14A6B7
         orig: FF 15 DB A1 17 04             (call cs:QTimer::start, IAT indirect)
         new : 90 90 90 90 90 90             (NOP x6)

Safety: triple assertion (orig fingerprint -> write -> readback), idempotent.
License: SIGN=0 config -> %LOCALAPPDATA%\\Plexim\\PLECS\\licenses\\plexim.lic
"""
import os, sys, hashlib

FILES = {
    'exe': "/Users/ciscohe/Downloads/PLECS/Unpatched/PLECS Windows 5.0.6/PLECS.exe",
    'dll': "/Users/ciscohe/Downloads/PLECS/Unpatched/PLECS Windows 5.0.6/Qt6CorePlexim.dll",
}

# Optional integrity gate: official SHA256 (from our forensics)
EXPECTED_SHA = {
    FILES['exe']: "701df71520090950b3ccc0f41010a1a35b9890d141e219db234fcba7f034a539",
    FILES['dll']: "7dc5518cc9e1a9aac829a39ea91451437898a47b4cabe8da87dd5e28f5d919bd",
}

PATCHES = [
    # (file_key, offset, original_bytes, new_bytes, description)
    # NOTE: FlexNet chain lives in .textidx (VA 0x144227000 @ raw 0x4226000):
    #   file_off = VA - 0x144227000 + 0x4226000
    ('exe', 0x4233C80,
     bytes.fromhex('48895C240848896C2410488974241857'),
     bytes.fromhex('31C0C3'),
     'checkout entry -> XOR EAX,EAX; RET'),
    # .text (VA 0x140001000 @ raw 0x400): file_off = VA - 0x140000000 - 0xC00
    ('exe', 0x14A6B7,
     bytes.fromhex('FF15DBA11704'),
     bytes.fromhex('90') * 6,
     'kill timer QTimer::start -> NOP x6'),
    ('dll', 0xA7270,
     bytes.fromhex('488B0579185200'),
     bytes.fromhex('C3') + bytes.fromhex('90') * 6,
     'Qt-layer license trigger ret-ify (our 4.9.5 finding, RVA 0xA7E70)'),
]

def sha256(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for chunk in iter(lambda: f.read(1 << 20), b''):
            h.update(chunk)
    return h.hexdigest()

def main():
    apply_sha = '--skip-sha' not in sys.argv
    for path, want in EXPECTED_SHA.items():
        got = sha256(path)
        status = 'OK' if got == want else 'MISMATCH'
        print(f"[sha256] {os.path.basename(path)}: {status}")
        if got != want and apply_sha:
            print("  !! refusing to patch unexpected build (use --skip-sha to override)")
            return 1

    # backup once
    for path in FILES.values():
        bak = path + '.orig'
        if not os.path.exists(bak):
            with open(path, 'rb') as src, open(bak, 'wb') as dst:
                dst.write(src.read())
            print(f"[backup] {bak}")

    ok = True
    for key, off, orig, new, desc in PATCHES:
        path = FILES[key]
        size = os.path.getsize(path)
        if off + len(new) > size:
            print(f"[FAIL] {key} offset {off:#x} out of range")
            ok = False
            continue
        with open(path, 'r+b') as f:
            f.seek(off)
            cur = f.read(max(len(orig), len(new)))
            if cur.startswith(new):
                print(f"[skip] {key} {off:#x} already patched ({desc})")
                continue
            if not cur.startswith(orig):
                print(f"[ABORT] {key} {off:#x} fingerprint mismatch:\n"
                      f"        expected {orig.hex(' ')}\n"
                      f"        found    {cur[:len(orig)].hex(' ')}")
                ok = False
                continue
            f.seek(off)
            f.write(new)
            f.seek(off)
            back = f.read(len(new))
            if back != new:
                print(f"[FAIL] {key} {off:#x} readback mismatch")
                ok = False
            else:
                print(f"[done] {key} {off:#x}: {desc}  ({orig.hex(' ')} -> {new.hex(' ')})")

    print("\n[result] " + ("ALL PATCHES APPLIED" if ok else "ERRORS OCCURRED"))
    return 0 if ok else 1

if __name__ == '__main__':
    sys.exit(main())
