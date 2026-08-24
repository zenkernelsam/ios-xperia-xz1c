#!/usr/bin/env python3
"""FlexNet fingerprint triage for PLECS Blockset win64 candidates (v2)."""
import os

FILES = [
    r"D:\Desktop\Patch\PLECS\work_blockset_win\PLEBS.exe.orig",
    r"D:\Desktop\Patch\PLECS\work_blockset_win\plecs.mexw64.orig",
    r"D:\Desktop\Patch\PLECS\work_blockset_win\plecsrsim.dll.orig",
]

NEEDLES = {
    "lc_checkout":      b"lc_checkout",
    "lm_checkout":      b"lm_checkout",
    "l_goodbye_key":    b"l_goodbye_key",
    "FLEXnet":          b"FLEXnet",
    "flexnet":          b"flexnet",
    "Plexim":           b"Plexim",
    "plecsedit":        b"plecsedit",
    "plecssolve":       b"plecssolve",
    "plecscombocoder":  b"plecscombocoder",
    "SIGN=":            b"SIGN=",
    "vendor:":          b"vendor:",
    "license.dat":      b"license.dat",
    "localhost":        b"localhost",
    "@127.0.0.1":       b"@127.0.0.1",
    "demo expired":     b"This demonstration copy of PLECS",
}

for path in FILES:
    data = open(path, "rb").read()
    print("=" * 72)
    print(os.path.basename(path), f"({len(data):,} bytes)")
    print("=" * 72)
    for name, pat in NEEDLES.items():
        offs = []
        start = 0
        while True:
            i = data.find(pat, start)
            if i < 0 or len(offs) >= 12:
                break
            offs.append(i)
            start = i + 1
        if offs:
            pretty = ", ".join(f"0x{o:X}" for o in offs[:8])
            more = f" (+{len(offs)-8} more)" if len(offs) > 8 else ""
            print(f"  {name:<18} x{len(offs):<3} @ {pretty}{more}")
        else:
            print(f"  {name:<18} -")
    for feat, label in ((b"p\x00l\x00e\x00c\x00s\x00e\x00d\x00i\x00t\x00", "plecsedit"),
                        (b"P\x00L\x00E\x00C\x00S\x00", "PLECS")):
        cnt, start, first = 0, 0, None
        while True:
            i = data.find(feat, start)
            if i < 0 or cnt >= 20:
                break
            if first is None:
                first = i
            cnt += 1
            start = i + 2
        print(f"  utf16[{label:<9}] x{cnt}" + (f" first@0x{first:X}" if first else ""))
    print()
