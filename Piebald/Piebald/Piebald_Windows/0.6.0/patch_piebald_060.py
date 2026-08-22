#!/usr/bin/env python3
"""
Piebald v0.6.0 Windows x64 — Pro bypass patch (v5 methodology port)
====================================================================
38 patches = L1 x2 + L2 disc x16 (8 instances) + L3 jz x4 + sync gates x16 (8 sites)
None checks PRESERVED (login flow must stay intact — see 0.5.2 v3 incident).
All-wide encodings only; every jz NOP is FULL 2 bytes (see 0.5.2 v4 incident).

Usage:
  python patch_piebald_060.py --dry-run
  python patch_piebald_060.py
  python patch_piebald_060.py --verify
"""
import sys
import hashlib
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from peutil_060 import PE
DIR = Path(__file__).resolve().parent          # 0.6.0/
BASE = DIR.parent                              # Piebald_Windows/
SRC = BASE / "piebald_unpatched_0.6.0.exe"
DST = DIR / "piebald_patched_060.exe"
EXPECTED_SHA256_ORIG = "f9cd3e04a6c15502fe74273848900faca0e5a629c808095f749108329985b731"

PATCHES = []
def add(name, va, orig, patch):
    PATCHES.append((name, va, bytes(orig), bytes(patch)))

# --- L1 Serialize ---
add("L1 Status::Serialize disc->active", 0x1412C3295,
    [0x0F,0xB6,0x01], [0x33,0xC0,0x90])                 # xor eax,eax; nop
add("L1 PlanType::Serialize disc->pro", 0x1412C3145,
    [0x0F,0xB6,0x01], [0x6A,0x01,0x58])                 # push 1; pop rax

# --- L2 async instances: disc pairs only ---
L2_DISCS = [
    ("L2#1 sub_1406BCB80", [(0x1406BD0CD,[0x0F,0xB6,0x42,0x32]), (0x1406BD1E3,[0x0F,0xB6,0x42,0x32])]),
    ("L2#2 sub_140996DC0", [(0x14099718A,[0x0F,0xB6,0x43,0x32]), (0x140997290,[0x0F,0xB6,0x43,0x32])]),  # rbx!
    ("L2#3 sub_1410C00D0", [(0x1410C04D8,[0x0F,0xB6,0x42,0x32]), (0x1410C05F1,[0x0F,0xB6,0x42,0x32])]),
    ("L2#4 sub_1418FD470", [(0x1418FD878,[0x0F,0xB6,0x42,0x32]), (0x1418FD991,[0x0F,0xB6,0x42,0x32])]),
    ("L2#5 sub_142454F20", [(0x142455802,[0x0F,0xB6,0x42,0x32]), (0x142455938,[0x0F,0xB6,0x42,0x32])]),
    ("L2#6 sub_142783EF0", [(0x1427842F8,[0x0F,0xB6,0x42,0x32]), (0x142784411,[0x0F,0xB6,0x42,0x32])]),
    ("L2#7 sub_1428D1EF0", [(0x1428D22F8,[0x0F,0xB6,0x42,0x32]), (0x1428D2411,[0x0F,0xB6,0x42,0x32])]),
    ("L2#8 hybrid sub_143212600", [(0x143212B47,[0x0F,0xB6,0x42,0x32]), (0x143212C65,[0x0F,0xB6,0x42,0x32])]),
]
for tag, pts in L2_DISCS:
    for va, orig in pts:
        add(f"{tag} disc @ {va:X}", va, orig, [0x33,0xC0,0x90,0x90])

# --- L3 async: plan==basic jz -> 90 90 (FULL 2 bytes) ---
for tag, va in [("L3#1 sub_1410BD4B0", 0x1410BD674),
                ("L3#2 sub_1418FB770", 0x1418FB934),
                ("L3#3 sub_1428D1540", 0x1428D1704),
                ("L3#hybrid sub_143212600", 0x1432130C5)]:
    add(f"{tag} plan jz @ {va:X}", va, [0x74,0x09], [0x90,0x90])

# --- sync bool gates x8: disc -> xor r8d,r8d ; jz -> 90 90 ---
SYNC_GATES = [0x14062F729, 0x140A63B89, 0x1410C5139, 0x141920259,
              0x142408B49, 0x142785359, 0x1428D2E19, 0x143215369]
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
        print("[!] hash mismatch vs known 0.6.0 original!"); return 1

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
