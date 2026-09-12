#!/usr/bin/env python3
"""
Piebald v0.6.3 Windows x64 — Pro bypass patch (adapted for +0x10 struct shift)
================================================================================
0.6.3 changes vs 0.6.2:
  - SubscriptionData struct shifted +0x10: status @ +0x42 (was +0x32), plan @ +0x40 (was +0x30)
  - L2 async instances: 6 (one uses ecx destination variant)
  - L3: 3 triplets + 1 hybrid (plan jz 74 09) — same shape
  - Sync gates: 7 standard (0x123) + 1 r9b variant + 2 INLINED gates with 6-byte
    near-jz (0F 84 xx xx xx xx) inside giant functions
  - L1: PlanType::Serialize + TWO Status serializers (both patched for display)

39 patch ops = L1 x3 + L2 disc x12 + L3 jz x4 + sync gates x16 (8 sites x2)
              + inline gates x4 (2 sites x2)
None checks PRESERVED. All-wide encodings. jz NOPs FULL width (2 or 6 bytes).

Usage:
  python patch_piebald_063.py --dry-run
  python patch_piebald_063.py
  python patch_piebald_063.py --verify
"""
import sys
import hashlib
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "0.6.0"))
from peutil_060 import PE   # version-agnostic dynamic section mapping

DIR = Path(__file__).resolve().parent          # 0.6.3/
BASE = DIR.parent                              # Piebald_Windows/
SRC = BASE / "piebald_unpatched_0.6.3.exe"
DST = DIR / "piebald_patched_0.6.3.exe"
EXPECTED_SHA256_ORIG = "ef5fd6428f48b0e9be3b67d5ea25479bd10fb6de0aed3dcda481550200b39262"

PATCHES = []
def add(name, va, orig, patch):
    assert len(orig) == len(patch), name
    PATCHES.append((name, va, bytes(orig), bytes(patch)))

# --- L1 Serialize ---
add("L1 PlanType::Serialize disc->pro", 0x1409AA3D5,
    [0x0F,0xB6,0x01], [0x6A,0x01,0x58])                # push 1; pop rax
add("L1 Status::Serialize#1 disc->active", 0x140992CC5,
    [0x0F,0xB6,0x01], [0x33,0xC0,0x90])                # xor eax,eax; nop
add("L1 Status::Serialize#2 disc->active", 0x140992F15,
    [0x0F,0xB6,0x01], [0x33,0xC0,0x90])

# --- L2 async disc reads -> active(0) ---
L2_RDX = [0x1410A780D, 0x1410A7923, 0x1413602A8, 0x1413603C1,
          0x141AD9988, 0x141AD9AA1, 0x1424805C8, 0x1424806E1,
          0x1425EDCC8, 0x1425EDDE1]
for va in L2_RDX:
    add(f"L2 disc @ {va:X}", va, [0x0F,0xB6,0x42,0x42], [0x33,0xC0,0x90,0x90])
for va in [0x1437E69E3, 0x1437E6A5E]:                  # ecx-destination variant
    add(f"L2 disc(ecx) @ {va:X}", va, [0x0F,0xB6,0x4A,0x42], [0x31,0xC9,0x90,0x90])

# --- L3 async plan jz -> 90 90 (all 74 09) ---
for tag, va in [("L3#1", 0x14135E364), ("L3#2", 0x141AD6B24),
                ("L3#3", 0x1425ECD74), ("L3#4(hybrid)", 0x143274FA5)]:
    add(f"{tag} plan jz @ {va:X}", va, [0x74,0x09], [0x90,0x90])

# --- sync gates: read -> xor r8d,r8d ; plan jz -> 90 90 ---
SYNC = [(0x140CDC33F, 0x140CDC34E), (0x140FFE97F, 0x140FFE98E),
        (0x14138214F, 0x14138215E), (0x141ADE6EF, 0x141ADE6FE),
        (0x1424810EF, 0x1424810FE), (0x1425EED2F, 0x1425EED3E),
        (0x14327724F, 0x14327725E)]
for i, (rd, jz) in enumerate(SYNC, 1):
    add(f"SG{i} read @ {rd:X}", rd, [0x44,0x0F,0xB6,0x42,0x42], [0x45,0x31,0xC0,0x90,0x90])
    add(f"SG{i} jz @ {jz:X}",   jz, [0x74,0x1C], [0x90,0x90])

# --- inline gates (giant functions, 6-byte near-jz) ---
add("IG1 read @ 1413E3B69", 0x1413E3B69,
    [0x44,0x0F,0xB6,0x42,0x42], [0x45,0x31,0xC0,0x90,0x90])
add("IG1 near-jz @ 1413E3B7E", 0x1413E3B7E,
    [0x0F,0x84,0xEC,0xFE,0xFF,0xFF], [0x90]*6)
add("IG2 read @ 1432F76AD", 0x1432F76AD,
    [0x44,0x0F,0xB6,0x42,0x42], [0x45,0x31,0xC0,0x90,0x90])
add("IG2 near-jz @ 1432F76C2", 0x1432F76C2,
    [0x0F,0x84,0xE8,0xFE,0xFF,0xFF], [0x90]*6)

# --- r9b variant gate ---
add("SG9 read(r9) @ 141502A51", 0x141502A51,
    [0x44,0x0F,0xB6,0x4A,0x42], [0x45,0x31,0xC9,0x90,0x90])   # xor r9d,r9d
add("SG9 jz @ 141502A67", 0x141502A67, [0x74,0x26], [0x90,0x90])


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
        print("[!] hash mismatch vs known 0.6.3 original!"); return 1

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
