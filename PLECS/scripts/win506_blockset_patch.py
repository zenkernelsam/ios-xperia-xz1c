#!/usr/bin/env python3
"""
PLECS Blockset 5.0.6 (Windows x64) patch script - ReTeam defensive assessment.

Patches (13 bytes / 4 files), mirroring the Standalone 5.0.6 methodology:
  1. bin\\win64\\PLECS.exe          file 0x2F87080 : 31 C0 C3        (FlexNet lc_checkout entry -> XOR EAX,EAX; RET)
  2. plecs.mexw64                  file 0x3F97E80 : 31 C0 C3        (same, mex layer)
  3. bin\\win64\\plecsrsim.dll      file 0x20DD880 : 31 C0 C3        (same, RSim runtime)
  4. bin\\win64\\Qt6CorePlexim.dll  file 0x0A7270   : C3 90 x6       (Qt-layer quit-hook ret-ify; same build as Standalone)

No kill-timer patch needed: Blockset embedded GUI / mex / rsim have no demo timer
(verified via IDA across all six QTimer::start(int) call sites in the exe).

Safety gates:
  - original-byte assertion before every write (abort on mismatch)
  - idempotent (re-run detects already-patched state and verifies it)
  - SHA256 of every input/output recorded in PATCHES.txt next to output

Usage:
  python win506_blockset_patch.py <install_root> [--out DIR]
    install_root = "C:\\Program Files\\Plexim\\PLECS Blockset 5.0 (64 bit)"
"""
import hashlib
import os
import shutil
import sys
from datetime import datetime

CHECKOUT_PATCH = bytes([0x31, 0xC0, 0xC3])
QUIT_HOOK_PATCH = bytes([0xC3] + [0x90] * 6)

# (relative path, file offset, expected original bytes, patch bytes, description)
TARGETS = [
    (
        os.path.join("bin", "win64", "PLECS.exe"),
        0x2F87080,
        bytes.fromhex("48895C240848896C2410488974241857"),
        CHECKOUT_PATCH,
        "FlexNet lc_checkout entry (embedded GUI)",
    ),
    (
        os.path.join("plecs.mexw64"),
        0x3F97E80,
        bytes.fromhex("48895C240848896C2410488974241857"),
        CHECKOUT_PATCH,
        "FlexNet lc_checkout entry (mex layer)",
    ),
    (
        os.path.join("bin", "win64", "plecsrsim.dll"),
        0x20DD880,
        bytes.fromhex("48895C240848896C2410488974241857"),
        CHECKOUT_PATCH,
        "FlexNet lc_checkout entry (RSim runtime)",
    ),
    (
        os.path.join("bin", "win64", "Qt6CorePlexim.dll"),
        0x0A7270,
        bytes.fromhex("488B0579185200"),
        QUIT_HOOK_PATCH,
        "Qt-layer quit-hook ret-ify",
    ),
]


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def process(rel, off, orig, patch, desc, src, out_dir, log):
    out_path = os.path.join(out_dir, os.path.basename(rel))
    data = bytearray(open(src, "rb").read())
    cur = bytes(data[off : off + len(patch)])
    status = ""
    if cur == patch:
        print(f"[=] {rel}: already patched at 0x{off:X} ({desc})")
        status = "already-patched"
    elif cur == orig[: len(patch)] or cur == orig:
        data[off : off + len(patch)] = patch
        with open(out_path, "wb") as f:
            f.write(data)
        print(f"[+] {rel}: patched at 0x{off:X} ({desc}) -> {out_path}")
        status = "patched"
    else:
        print(f"[!] {rel}: FATAL byte mismatch at 0x{off:X}")
        print(f"    expected : {orig.hex(' ')}")
        print(f"    found    : {cur.hex(' ')}")
        print("    aborting this file (file may be a different build!)")
        return False
    log.append(
        f"{rel}\n  offset=0x{off:X} ({desc}) [{status}]\n"
        f"  input sha256 ={sha256(src)}\n"
        f"  output sha256={sha256(out_path) if status == 'patched' else '(unchanged, see input)'}"
    )
    return True


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)
    root = sys.argv[1]
    out_dir = os.path.join(os.path.dirname(os.path.abspath(__file__)), "blockset_win_patched_out")
    if "--out" in sys.argv:
        out_dir = sys.argv[sys.argv.index("--out") + 1]
    os.makedirs(out_dir, exist_ok=True)

    # sanity: all source files must exist
    missing = [t[0] for t in TARGETS if not os.path.isfile(os.path.join(root, t[0]))]
    if missing:
        print("[!] missing files under install root:")
        for m in missing:
            print("    " + m)
        sys.exit(2)

    print(f"Install root : {root}")
    print(f"Output dir   : {out_dir}")
    print("-" * 72)

    log = []
    ok_all = True
    for rel, off, orig, patch, desc in TARGETS:
        ok_all &= process(rel, off, orig, patch, desc, os.path.join(root, rel), out_dir, log)

    report = os.path.join(out_dir, "PATCHES.txt")
    with open(report, "w", encoding="utf-8") as f:
        f.write(f"PLECS Blockset 5.0.6 win64 patch report - {datetime.now()}\n")
        f.write("=" * 72 + "\n")
        for entry in log:
            f.write(entry + "\n\n")
    print("-" * 72)
    print(f"Report: {report}")
    if ok_all:
        print("ALL TARGETS OK (13 bytes / 4 files)")
    else:
        print("SOME TARGETS FAILED - do NOT deploy")
        sys.exit(3)


if __name__ == "__main__":
    main()
