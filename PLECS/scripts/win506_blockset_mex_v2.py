#!/usr/bin/env python3
"""
win506_blockset_mex_v2.py - PLECS Blockset 5.0.6 win64: mex layer Patch Set v2.

Root cause of the Viewer-mode regression (found via IDA):
  The license refresh (plecs_license_refresh_and_notify @ VA 0x180101AF0) checks
  'plecsview' FIRST - a mutually-exclusive viewer feature. Patch1 (checkout entry
  always returns 0) made that check succeed, so PLECS Blockset ran as read-only
  PLECS Viewer => "No valid license found. All editing operations are disabled."

Patch set v2 (mex layer only):
  Patch1 (unchanged) file 0x3F97E80 : 31 C0 C3          FlexNet lc_checkout -> ret 0
  Patch5 (new)       file 0x100F80  : 90 90 90 E9 D3 00 00 00 90
      In plecs_license_refresh_and_notify: NOP the 'cmp eax,3' and force the
      conditional jump to ALWAYS take the plecsedit (full-license) branch,
      skipping the plecsview branch entirely.
      VA 0x180101B80: 83 F8 03 / 0F 85 D2 00 00 00  ->  nops + jmp rel32 + nop

Usage:
  python win506_blockset_mex_v2.py <path-to-plecs.mexw64> [--out FILE]
"""
import hashlib
import sys
from datetime import datetime

PATCHES = [
    (
        0x3F97E80,
        bytes.fromhex("48895C240848896C2410488974241857"),
        bytes.fromhex("31C0C3"),
        "FlexNet lc_checkout entry -> XOR EAX,EAX; RET",
    ),
    (
        0x100F80,
        bytes.fromhex("83F8030F85D2000000"),
        bytes.fromhex("909090E9D300000090"),
        "license refresh: skip plecsview branch, force plecsedit path",
    ),
]


def sha256(b):
    return hashlib.sha256(b).hexdigest()


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)
    src = sys.argv[1]
    out = sys.argv[sys.argv.index("--out") + 1] if "--out" in sys.argv else src + ".v2patched"

    data = bytearray(open(src, "rb").read())
    print(f"input : {src} ({len(data):,}B)")
    print(f"sha256: {sha256(data)}")
    print("-" * 72)

    ok = True
    for off, orig, patch, desc in PATCHES:
        cur = bytes(data[off : off + len(patch)])
        if cur == patch:
            print(f"[=] 0x{off:X}: already patched ({desc})")
        elif cur == orig[: len(patch)] or cur == orig:
            data[off : off + len(patch)] = patch
            print(f"[+] 0x{off:X}: patched ({desc})")
        else:
            print(f"[!] 0x{off:X}: FATAL mismatch")
            print(f"    expected: {orig.hex(' ')}")
            print(f"    found   : {cur.hex(' ')}")
            ok = False

    if not ok:
        print("ABORT - wrong build?")
        sys.exit(3)

    with open(out, "wb") as f:
        f.write(data)
    print("-" * 72)
    print(f"output: {out}")
    print(f"sha256: {sha256(bytes(data))}")
    with open(out + ".report.txt", "w") as f:
        f.write(f"PLECS Blockset 5.0.6 win64 mex v2 patch - {datetime.now()}\n")
        f.write(f"input : {src} sha256={sha256(open(src,'rb').read())}\n")
        f.write(f"output: {out} sha256={sha256(bytes(data))}\n")
        for off, orig, patch, desc in PATCHES:
            f.write(f"  0x{off:X}: {orig.hex(' ')} -> {patch.hex(' ')}  ({desc})\n")


if __name__ == "__main__":
    main()
