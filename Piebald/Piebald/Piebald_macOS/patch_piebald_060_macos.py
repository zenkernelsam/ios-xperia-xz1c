#!/usr/bin/env python3
"""
Piebald v0.6.0 macOS — Pro bypass patcher (fat binary, dual slice)
==================================================================
arm64 table: 40 patches, fully validated via IDA Pro 9.2 + ida-pro-mcp
(2025 session; see PIEBALD_PRO_BYPASS_REPORT_V060_MACOS.md).
x86_64 table: PENDING second-round analysis (thin the slice, load in IDA,
run the same census methodology, then fill X64_PATCHES).

Design notes (lessons inherited from 0.5.2 v1-v5 + Windows 060):
  - Slice offsets read dynamically from fat header (0.6.0 arm64 = 0xB414000,
    NOT the 0.5.2 0xB704000 — never hardcode).
  - None checks are NEVER patched (login flow depends on them; v3 incident).
  - All-wide encodings only (MOVZ Wn,#imm is full-width on ARM64; v1 incident).
  - Every patch verifies original bytes before writing (v4 orphan-byte incident).

Usage:
  python3 patch_piebald_060_macos.py --dry-run
  python3 patch_piebald_060_macos.py            # applies to a copy
  python3 patch_piebald_060_macos.py --verify   # checks patched bytes present
"""
import sys
import struct
import hashlib
import shutil
from pathlib import Path

DEFAULT_SRC = Path(__file__).resolve().parent / "Piebald_Unpatched_v0.6.0.app/Contents/MacOS/piebald"
EXPECTED_SHA256_ORIG = "a74fe46913967b64ba54056db516662f7d1ad6e0afa6b47e502e6c62558405ce"
IMAGEBASE_ARM64 = 0x100000000
CPU_TYPE_X86_64 = 0x01000007
CPU_TYPE_ARM64 = 0x0100000C


def fat_slices(data: bytes):
    """Parse Mach-O fat header -> {cputype: (offset, size)}."""
    if data[:4] != b"\xca\xfe\xba\xbe":
        raise SystemError("not a fat Mach-O")
    nfat = struct.unpack_from(">I", data, 4)[0]
    out = {}
    for i in range(nfat):
        cputype, _sub, off, size, _align = struct.unpack_from(">IIIII", data, 8 + i * 20)
        out[cputype] = (off, size)
    return out


# ---------------------------------------------------------------------------
# ARM64 patch table (VA within arm64 slice, original bytes LE hex, patch hex)
# Encoding reference:
#   MOV W8,#0 = 08 00 80 52 | MOV W8,#1 = 28 00 80 52 | MOV W9,#0 = 09 00 80 52
#   MOV W20,#1 = 34 00 80 52 | NOP = 1F 20 03 D5
# ---------------------------------------------------------------------------
ARM64_PATCHES = [
    # ---- L1 Serialize ----
    ("L1 PlanType::Serialize disc->pro",  0x1010610C4, "08004039", "28008052"),
    ("L1 Status::Serialize disc->active", 0x10106123C, "08004039", "08008052"),
    # ---- L2 validate_subscription disc reads -> active ----
    ("L2#1 inst p1",        0x100588B5C, "c8ca4039", "08008052"),
    ("L2#1 inst p2",        0x100588A9C, "c8ca4039", "08008052"),
    ("L2#2 inst p1",        0x10074B274, "c8ca4039", "08008052"),
    ("L2#2 inst p2",        0x10074B334, "c8ca4039", "08008052"),
    ("L2#3 inst p1",        0x1018FFF70, "c8ca4039", "08008052"),
    ("L2#3 inst p2",        0x101900030, "c8ca4039", "08008052"),
    ("L2#4 inst p1",        0x101C5F7D0, "c8ca4039", "08008052"),
    ("L2#4 inst p2",        0x101C5F890, "c8ca4039", "08008052"),
    ("L2 hybrid-embedded p1", 0x101778754, "e8ca4039", "08008052"),
    ("L2 hybrid-embedded p2", 0x101778840, "e8ca4039", "08008052"),
    ("L2 pollfn closure p1",  0x10100FBD8, "a8ca4039", "08008052"),
    ("L2 pollfn closure p2",  0x10100FCBC, "a8ca4039", "08008052"),
    ("L2 get_goal-inlined p1", 0x101EED574, "08cb4039", "08008052"),
    ("L2 get_goal-inlined p2", 0x101EED81C, "08cb4039", "08008052"),
    # ---- L3 plan==basic CBZ -> NOP (CBZ addr = LDRB addr + 4) ----
    ("L3#1 planCBZ->NOP",     0x100586D98, "68000034", "1f2003d5"),
    ("L3#2 planCBZ->NOP",     0x100749E14, "68000034", "1f2003d5"),
    ("L3#3 planCBZ->NOP",     0x1018FF6BC, "68000034", "1f2003d5"),
    ("L3-hybrid planCBZ->NOP", 0x101778B50, "68000034", "1f2003d5"),
]
_SYNC_BASES = [0x10058B208, 0x10075C2EC, 0x100FBF3D8, 0x10157B2C8,
               0x101779F4C, 0x1019004E0, 0x101C60174, 0x101EC9058]
for i, b in enumerate(_SYNC_BASES, 1):
    ARM64_PATCHES.append((f"SYNC#{i} disc->active", b + 0x9C, "a9ca4039", "09008052"))
    ARM64_PATCHES.append((f"SYNC#{i} planCBZ->NOP", b + 0xAC, "4a010034", "1f2003d5"))
ARM64_PATCHES += [
    ("GETPROJECTS-inl disc->active", 0x1008174A4, "29c84039", "09008052"),
    ("GETPROJECTS-inl planCBZ->NOP", 0x1008174B8, "ca010034", "1f2003d5"),
    ("FUSED-A fail->pass",           0x10078B998, "14008052", "34008052"),
    ("FUSED-B fail->pass",           0x1017B52AC, "14008052", "34008052"),
]

# ---------------------------------------------------------------------------
# x86_64 patch table — PENDING second-round analysis.
# Fill after thinning the x86_64 slice and running the IDA census
# (string-xref sweep + LDRB-equivalent structural scan + fused-gate hunt).
# VAs here are absolute within the x86_64 slice's own vmaddr space.
# ---------------------------------------------------------------------------
X86_PATCHES = []
X86_IMAGEBASE = None  # set after parsing the slice's __TEXT vmaddr (expect 0x100000000)


def apply_table(data, base_off, imagebase, patches, label):
    applied = already = mismatched = 0
    for tag, va, orig_hex, new_hex in patches:
        off = base_off + (va - imagebase)
        cur = data[off:off + len(bytes.fromhex(orig_hex))].hex()
        if cur == new_hex:
            already += 1
            print(f"  [==] {tag} @ {va:#x}")
            continue
        if cur != orig_hex:
            mismatched += 1
            print(f"  [!!] {tag} @ {va:#x}: expected {orig_hex}, found {cur}")
            continue
        data[off:off + len(bytes.fromhex(new_hex))] = bytes.fromhex(new_hex)
        applied += 1
        print(f"  [ok] {tag} @ {va:#x}: {orig_hex}->{new_hex}")
    print(f"  [{label}] {applied} patched, {already} already, {mismatched} mismatched\n")
    return mismatched == 0


def verify_table(data, base_off, imagebase, patches):
    bad = 0
    for tag, va, orig_hex, new_hex in patches:
        off = base_off + (va - imagebase)
        cur = data[off:off + 4].hex()
        if cur != new_hex:
            print(f"  [BAD] {tag} @ {va:#x}: want {new_hex}, got {cur}")
            bad += 1
    return bad == 0


def main() -> int:
    mode = sys.argv[1] if len(sys.argv) > 1 else ""
    if mode not in ("", "--dry-run", "--verify"):
        print(__doc__)
        return 2
    src = Path(sys.argv[2]) if len(sys.argv) > 2 else DEFAULT_SRC
    if not src.exists():
        print(f"[!] not found: {src}")
        return 1

    dst = src.with_name(src.stem + "_patched060")
    target = src
    if mode == "":
        if not dst.exists():
            shutil.copyfile(src, dst)
        target = dst

    data = bytearray(target.read_bytes())
    digest = hashlib.sha256(bytes(data)).hexdigest()
    print(f"[*] target : {target.name}")
    print(f"[*] sha256 : {digest}")
    if mode != "--verify" and src == target and digest != EXPECTED_SHA256_ORIG:
        print("[!] hash mismatch vs known 0.6.0 original!")
        return 1

    slices = fat_slices(bytes(data))
    ok = True

    if CPU_TYPE_ARM64 in slices:
        base_off, _sz = slices[CPU_TYPE_ARM64]
        print(f"[*] arm64 slice @ file {base_off:#x}")
        print(f"[*] applying {len(ARM64_PATCHES)} arm64 patches ({mode or 'APPLY'})\n")
        if mode == "--verify":
            ok &= verify_table(data, base_off, IMAGEBASE_ARM64, ARM64_PATCHES)
        else:
            ok &= apply_table(data, base_off, IMAGEBASE_ARM64, ARM64_PATCHES, "arm64")

    if CPU_TYPE_X86_64 in slices:
        base_off, _sz = slices[CPU_TYPE_X86_64]
        print(f"[*] x86_64 slice @ file {base_off:#x}")
        if not X86_PATCHES:
            print("  [--] table empty — pending second-round analysis\n")
        elif mode == "--verify":
            ok &= verify_table(data, base_off, X86_IMAGEBASE or IMAGEBASE_ARM64, X86_PATCHES)
        else:
            ok &= apply_table(data, base_off, X86_IMAGEBASE or IMAGEBASE_ARM64,
                              X86_PATCHES, "x86_64")

    if mode == "":
        target.write_bytes(bytes(data))
        final = hashlib.sha256(bytes(data)).hexdigest()
        print(f"[+] written {target.name}")
        print(f"[+] sha256  {final}")

    print("\n[+] DONE" if ok else "\n[-] MISMATCHES FOUND — inspect before deploying")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
