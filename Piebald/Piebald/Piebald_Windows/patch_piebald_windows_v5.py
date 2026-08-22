#!/usr/bin/env python3
"""
Piebald v0.5.2 Windows x64 — Pro bypass patch v5 (JZ FULL-WIDTH FIX)
=====================================================================
v4 缺陷: 8 处 plan==basic 的 `jz short` 是 2 字节指令 (74 xx),
v4 只 NOP 了操作码 1 字节, 残留的位移字节成为孤儿指令, 后续流解码
整体错位 -> Access Violation (实测崩溃 @ 0x141B473D6, 即 inst2 内).

v5 = v4 全部语义 + 8 处 jz 改为完整 90 90:
  - L3#2 inst2   @ 0x141B473CC : 74 0C -> 90 90
  - L3#3 hybrid  @ 0x142E46201 : 74 0C -> 90 90
  - SYNC x6      @ base+21     : 74 1C -> 90 90

用法:
  python patch_piebald_windows_v5.py --dry-run
  python patch_piebald_windows_v5.py
  python patch_piebald_windows_v5.py --verify
"""
import sys
import hashlib
from pathlib import Path

DIR = Path(__file__).resolve().parent
SRC = DIR / "piebald_unpatched.exe"
DST = DIR / "piebald_patched_v5.exe"
EXPECTED_SHA256_ORIG = "3edc2c096d2d91c6f6391f661c4e8e30ef457ce4e5b96c0ebbed40967dfab814"

def va_to_off(va: int) -> int:
    return va - 0x140000000 - 0x1000 + 0x400

PATCHES = []
def add(name, va, orig, patch):
    PATCHES.append((name, va, bytes(orig), bytes(patch)))

# --- L1 Serialize ---
add("L1 Status::Serialize disc->active", 0x1418D0115,
    [0x0F,0xB6,0x01], [0x33,0xC0,0x90])
add("L1 PlanType::Serialize disc->pro", 0x1418CFFC5,
    [0x0F,0xB6,0x01], [0x6A,0x01,0x58])

# --- L2 async: disc pairs only (None checks PRESERVED) ---
L2_DISCS = [
    ("L2#1 sub_140D39C20", 0x140D3A0CF, [0x0F,0xB6,0x42,0x32]),
    ("L2#1 sub_140D39C20", 0x140D39FB9, [0x0F,0xB6,0x42,0x32]),
    ("L2#2 sub_1401CDFE0", 0x1401CE3A5, [0x0F,0xB6,0x43,0x32]),
    ("L2#2 sub_1401CDFE0", 0x1401CE4D0, [0x0F,0xB6,0x43,0x32]),
    ("L2#3 sub_1407150A0", 0x140715543, [0x0F,0xB6,0x42,0x32]),
    ("L2#3 sub_1407150A0", 0x140715686, [0x0F,0xB6,0x42,0x32]),
    ("L2#4 sub_141B48900", 0x141B48C99, [0x0F,0xB6,0x42,0x32]),
    ("L2#4 sub_141B48900", 0x141B48DAF, [0x0F,0xB6,0x42,0x32]),
    ("L2#5 sub_142211CE0", 0x142212079, [0x0F,0xB6,0x42,0x32]),
    ("L2#5 sub_142211CE0", 0x14221218F, [0x0F,0xB6,0x42,0x32]),
    ("L2#6 sub_1427AA8A0", 0x1427AB0EE, [0x0F,0xB6,0x42,0x32]),
    ("L2#6 sub_1427AA8A0", 0x1427AB341, [0x0F,0xB6,0x42,0x32]),
    ("L2#7 sub_142D0A5D0", 0x142D0A969, [0x0F,0xB6,0x42,0x32]),
    ("L2#7 sub_142D0A5D0", 0x142D0AA7F, [0x0F,0xB6,0x42,0x32]),
    ("L2#8 hybrid",        0x142E45CCA, [0x0F,0xB6,0x42,0x32]),
    ("L2#8 hybrid",        0x142E45E13, [0x0F,0xB6,0x42,0x32]),
]
for tag, va, orig in L2_DISCS:
    add(f"{tag} disc @ {va:X}", va, orig, [0x33,0xC0,0x90,0x90])

# --- L3 async: plan-jz NOP (FULL 2-BYTE) ---
add("L3#1 sub_140D382D0 plan jz", 0x140D3849C, [0x74,0x0C], [0x90,0x90])
add("L3#2 sub_141B47200 plan jz", 0x141B473CC, [0x74,0x0C], [0x90,0x90])   # FIXED v5
add("L3#3 hybrid plan jz",        0x142E46201, [0x74,0x0C], [0x90,0x90])   # FIXED v5

# --- sync bool gates: disc->0 + plan-jz NOP (FULL 2-BYTE) ---
SYNC_GATES = [
    0x1402A0BE7, 0x140672767, 0x140D3B847,
    0x141B66D17, 0x1422130B8, 0x142E47877,
]
for i, base in enumerate(SYNC_GATES, 1):
    add(f"SYNC#{i}@{base:X} disc",    base + 6,  [0x44,0x0F,0xB6,0x42,0x32], [0x45,0x31,0xC0,0x90,0x90])
    add(f"SYNC#{i}@{base:X} plan jz", base + 21, [0x74,0x1C], [0x90,0x90])              # FIXED v5


def main() -> int:
    mode = sys.argv[1] if len(sys.argv) > 1 else ""
    if mode not in ("", "--dry-run", "--verify"):
        print(__doc__); return 2

    target = (DST if DST.exists() else SRC) if mode == "--verify" else SRC
    if not target.exists():
        print(f"[!] not found: {target}"); return 1

    data = bytearray(target.read_bytes())
    digest = hashlib.sha256(bytes(data)).hexdigest()
    print(f"[*] target : {target.name}")
    print(f"[*] sha256 : {digest}")
    if target == SRC and digest != EXPECTED_SHA256_ORIG:
        print("[!] hash mismatch vs known original!"); return 1

    print(f"[*] patches: {len(PATCHES)}\n")
    ok = True
    for name, va, orig, patch in PATCHES:
        off = va_to_off(va)
        cur = bytes(data[off:off+len(orig)])
        if mode == "--verify":
            good = cur == patch
            ok &= good
            if not good:
                print(f"  [BAD] {name}: expect {patch.hex(' ')} got {cur.hex(' ')}")
        else:
            if cur != orig:
                ok = False
                print(f"  [!!] {name} @ 0x{va:X}: expected {orig.hex(' ')} found {cur.hex(' ')}")
                continue
            if mode != "--dry-run":
                data[off:off+len(patch)] = patch

    if mode == "--verify":
        print("\n[+] verify PASSED" if ok else "\n[-] verify FAILED")
        return 0 if ok else 1
    if mode == "--dry-run":
        print(f"\n[+] dry-run: {'ALL MATCH' if ok else 'MISMATCHES FOUND'} , no writes")
        return 0 if ok else 1

    DST.write_bytes(bytes(data))
    print(f"\n[+] written {DST.name}")
    print(f"[+] sha256  {hashlib.sha256(bytes(data)).hexdigest()}")
    return 0

if __name__ == "__main__":
    sys.exit(main())
