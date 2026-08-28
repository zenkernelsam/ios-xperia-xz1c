#!/usr/bin/env python3
"""
Piebald v0.6.2 Windows x64 — Pro bypass patch (v5/0.6.0 methodology)
=====================================================================
40 patches = L1 x2 + L2 disc x12 (6 instances) + L3 jz x3 + hybrid x3 + sync gates x16 (8 sites)
None checks PRESERVED. All-wide encodings. jz NOPs FULL 2 bytes.
(actual table: 36 patches — L2 dropped from 8 to 6 instances in 0.6.2)

Usage:
  python patch_piebald_062.py --dry-run
  python patch_piebald_062.py
  python patch_piebald_062.py --verify
"""
import sys
import hashlib
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "0.6.0"))
from peutil_060 import PE   # version-agnostic dynamic section mapping

DIR = Path(__file__).resolve().parent          # 0.6.2/
BASE = DIR.parent                              # Piebald_Windows/
SRC = BASE / "piebald_unpatched_0.6.2.exe"
DST = DIR / "piebald_patched_0.6.2.exe"
EXPECTED_SHA256_ORIG = "86539e5b53db7903aa4946b859845399c93b239c2f461ca3255f3dad3582987d"

PATCHES = []
def add(name, va, orig, patch):
    PATCHES.append((name, va, bytes(orig), bytes(patch)))

# --- L1 Serialize ---
add("L1 Status::Serialize disc->active", 0x140BABAF5,
    [0x0F,0xB6,0x01], [0x33,0xC0,0x90])                 # xor eax,eax; nop
add("L1 PlanType::Serialize disc->pro", 0x140BAB9A5,
    [0x0F,0xB6,0x01], [0x6A,0x01,0x58])                 # push 1; pop rax

# --- L2 async instances: disc pairs only (None checks PRESERVED) ---
L2_DISCS = [
    ("L2#1 sub_1406B3C80", [(0x1406B41CD,[0x0F,0xB6,0x42,0x32]), (0x1406B42E3,[0x0F,0xB6,0x42,0x32])]),
    ("L2#2 sub_14097F070", [(0x14097F43A,[0x0F,0xB6,0x43,0x32]), (0x14097F540,[0x0F,0xB6,0x43,0x32])]),  # rbx!
    ("L2#3 sub_1411E75E0", [(0x1411E79E8,[0x0F,0xB6,0x42,0x32]), (0x1411E7B01,[0x0F,0xB6,0x42,0x32])]),
    ("L2#4 sub_141AAB7A0", [(0x141AABBA8,[0x0F,0xB6,0x42,0x32]), (0x141AABCC1,[0x0F,0xB6,0x42,0x32])]),
    ("L2#5 sub_142A7DF10", [(0x142A7E318,[0x0F,0xB6,0x42,0x32]), (0x142A7E431,[0x0F,0xB6,0x42,0x32])]),
    ("L2#6 sub_142E00EC0", [(0x142E012C8,[0x0F,0xB6,0x42,0x32]), (0x142E013E1,[0x0F,0xB6,0x42,0x32])]),
]
for tag, pts in L2_DISCS:
    for va, orig in pts:
        add(f"{tag} disc @ {va:X}", va, orig, [0x33,0xC0,0x90,0x90])

# --- L3 async triplet: plan==basic jz -> 90 90 (FULL 2 bytes) ---
# jz sits right after cmp byte [rdx+30h],0 (4 bytes); jz displacement read live:
L3_JZ = [
    ("L3#1 sub_1411E58E0", 0x1411E5AA4),
    ("L3#2 sub_141AA8B80", 0x141AA8D44),
    ("L3#3 sub_142E00510", 0x142E006D4),
]
for tag, va in L3_JZ:
    add(f"{tag} plan jz @ {va:X}", va, [0x74,0x09], [0x90,0x90])

# --- hybrid sub_143227F70: L2 disc pair + L3 jz ---
add("HYB disc1 @ 1432284B7", 0x1432284B7, [0x0F,0xB6,0x42,0x32], [0x33,0xC0,0x90,0x90])
add("HYB disc2 @ 1432285D5", 0x1432285D5, [0x0F,0xB6,0x42,0x32], [0x33,0xC0,0x90,0x90])
add("HYB plan jz @ 143228A35", 0x143228A35, [0x74,0x09], [0x90,0x90])

# --- sync bool gates x8: disc -> xor r8d,r8d ; jz -> 90 90 ---
SYNC_GATES = [0x140629D89, 0x140A53B69, 0x14120A4D9, 0x141AB0809,
              0x1428DA769, 0x142A7F379, 0x142E01DE9, 0x14322ACD9]
for i, base in enumerate(SYNC_GATES, 1):
    add(f"SYNC#{i}@{base:X} disc",    base + 6,  [0x44,0x0F,0xB6,0x42,0x32], [0x45,0x31,0xC0,0x90,0x90])
    add(f"SYNC#{i}@{base:X} plan jz", base + 21, [0x74,0x1C], [0x90,0x90])


def main() -> int:
    mode = sys.argv[1] if len(sys.argv) > 1 else ""
    if mode not in ("", "--dry-run", "--verify"):
        print(__doc__); return 2

    pe = PE(SRC)
    target = (DST if DST.exists() else SRC) if mode == "--verify" else SRC
    if not target.exists():
        print(f"[!] not found: {target}"); return 1

    data = bytearray(target.read_bytes())
    digest = hashlib.sha256(bytes(data)).hexdigest()
    print(f"[*] target : {target.name}")
    print(f"[*] sha256 : {digest}")
    if target == SRC and digest != EXPECTED_SHA256_ORIG:
        print("[!] hash mismatch vs known 0.6.2 original!"); return 1

    print(f"[*] patches: {len(PATCHES)}\n")
    ok = True
    for name, va, orig, patch in PATCHES:
        off = pe.va_to_off(va)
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
