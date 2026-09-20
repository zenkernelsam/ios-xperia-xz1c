#!/usr/bin/env python3
"""
Piebald v0.7.0 macOS — Pro bypass patcher (fat binary, dual slice)
==================================================================
arm64 table: 27 patches, fully validated via IDA Pro 9.2 + ida-pro-mcp.
See PIEBALD_PRO_BYPASS_REPORT_V070_MACOS.md.

0.7.0 changes vs 0.6.0:
  - SubscriptionData layout SHIFTED: status disc +0x32 -> +0x42,
    plan +0x30 -> +0x40, trial-expiry +0x28 -> +0x38 (official's first
    mild offset shuffle - our report's hardening menu, item 2).
  - Gate topology CONSOLIDATED: L2 async 3 instances (was 4+3 variant
    forms), L3 async 2 (was 3+hybrid). pollfn-closure and get_goal-inlined
    L2 forms are GONE. L1 Serialize now has 3 serde forms per enum
    (vec_u8 + value::Serializer + RawValueEmitter) - all covered.
  - Domain gate refactor: new SubscriptionGate::is_pro types
    (http_logging, projects) with own disc reads; ChatEffects and
    ToolApplication polls are thin wrappers over Context::is_pro (covered
    by the Context trio). get_projects handler still has an INLINED gate.
  - Sync gates: 3x Context::is_pro (0x138) + 2 domain gates + 2 inlined
    sites (big Context fn + get_projects handler). No CCMP-fused gates
    this round.
  - ROUND-2 (live-test finding): 0.7.0 added a FOURTH gate layer -
    store_subscription_state (3 instances) computes has_active_subscription
    for the SubscriptionStateChangedEvent from internal copies +0x98/+0x9A.
    The frontend trusts this bool; without patching it, Pro stays locked in
    the UI even with all backend gates bypassed. 6 additional patches.

Usage:
  python3 patch_piebald_070_macos.py --dry-run
  python3 patch_piebald_070_macos.py            # applies to a copy
  python3 patch_piebald_070_macos.py --verify
"""
import sys
import struct
import hashlib
import shutil
from pathlib import Path

DEFAULT_SRC = Path(__file__).resolve().parent / "Piebald_Unpatched_v0.7.0.app/Contents/MacOS/piebald"
EXPECTED_SHA256_ORIG = "f670ff650cc2bdd6e6750b136c92980b51d9ea3329cd0cc7008c60d7bcef4153"
IMAGEBASE_ARM64 = 0x100000000
CPU_TYPE_X86_64 = 0x01000007
CPU_TYPE_ARM64 = 0x0100000C


def fat_slices(data: bytes):
    if data[:4] != b"\xca\xfe\xba\xbe":
        raise SystemError("not a fat Mach-O")
    nfat = struct.unpack_from(">I", data, 4)[0]
    out = {}
    for i in range(nfat):
        cputype, _sub, off, size, _align = struct.unpack_from(">IIIII", data, 8 + i * 20)
        out[cputype] = (off, size)
    return out


# Encoding reference (ARM64, LE):
#   MOV W8,#0 = 08 00 80 52 | MOV W8,#1 = 28 00 80 52
#   MOV W9,#0 = 09 00 80 52 | MOV W20,#0/#1 = 34 00 80 52 (imm in byte0)
#   NOP = 1F 20 03 D5
#   LDRB W8,[X22,#0x42] = C8 0A 41 39 | LDRB W9,[X21,#0x42] = A9 0A 41 39
ARM64_PATCHES = [
    # ---- L1 Serialize (5 forms: vec_u8 + value::Serializer + RawValueEmitter) ----
    ("L1 Plan vec_u8 disc->pro",       0x1007FB0D0, "08004039", "28008052"),
    ("L1 Plan value_ser disc->pro",    0x1007FB008, "14004039", "34008052"),
    ("L1 Status vec_u8 disc->active",  0x1007FB460, "08004039", "08008052"),
    ("L1 Status value_ser disc->active", 0x1007FB23C, "14004039", "34008052"),
    ("L1 Status rawvalue disc->active",  0x1007FB394, "09004039", "09008052"),
    # ---- L2 async validate_subscription: disc reads [X22,#0x42] -> MOV W8,#0 ----
    ("L2#1 p1 disc->active", 0x1000D3FA8, "c80a4139", "08008052"),
    ("L2#1 p2 disc->active", 0x1000D4068, "c80a4139", "08008052"),
    ("L2#2 p1 disc->active", 0x10055C89C, "c80a4139", "08008052"),
    ("L2#2 p2 disc->active", 0x10055C95C, "c80a4139", "08008052"),
    ("L2#3 p1 disc->active", 0x101639C1C, "c80a4139", "08008052"),
    ("L2#3 p2 disc->active", 0x101639CDC, "c80a4139", "08008052"),
    # ---- L3 async validate_pro_plan: plan(+0x40)==basic CBZ -> NOP ----
    ("L3#1 planCBZ->NOP", 0x1000D20FC, "68000034", "1f2003d5"),
    ("L3#2 planCBZ->NOP", 0x101639040, "68000034", "1f2003d5"),
]
# ---- Sync gates: Context::is_pro x3 ----
_IS_PRO = [0x1000D64E8, 0x100569474, 0x10163A2A8]
for i, b in enumerate(_IS_PRO, 1):
    ARM64_PATCHES.append((f"is_pro#{i} disc->active", b + 0x9C, "a90a4139", "09008052"))
    ARM64_PATCHES.append((f"is_pro#{i} planCBZ->NOP", b + 0xAC, "4a010034", "1f2003d5"))
# ---- Domain gates (own disc reads; called via trait objects) ----
ARM64_PATCHES += [
    ("http_gate disc->active",   0x101658A08, "a90a4139", "09008052"),
    ("http_gate planCBZ->NOP",   0x101658A18, "4a010034", "1f2003d5"),
    ("proj_gate disc->active",   0x101663C58, "a90a4139", "09008052"),
    ("proj_gate planCBZ->NOP",   0x101663C68, "cafdff34", "1f2003d5"),
    # ---- Inlined gates ----
    ("bigfn_ctx-inl disc->active", 0x1014B1790, "090b4139", "09008052"),
    ("bigfn_ctx-inl planCBZ->NOP", 0x1014B17A0, "4a010034", "1f2003d5"),
    ("getproj-inl disc->active",   0x100175FD8, "e90a4139", "09008052"),
    ("getproj-inl planCBZ->NOP",   0x100175FE8, "0a020034", "1f2003d5"),
    # ---- L4: store_subscription_state has_active_subscription bool chain ----
    # (computed from internal copies +0x98/+0x9A, feeds SubscriptionStateChangedEvent
    #  to the frontend; None check preserved. Round-2 fix after live test showed
    #  Pro still locked - frontend trusted this bool, not the backend gates.)
    ("STORE#1 status3 B.EQ->NOP", 0x1000D46DC, "80010054", "1f2003d5"),
    ("STORE#1 plan CBZ->NOP",     0x1000D46E4, "4b010034", "1f2003d5"),
    ("STORE#2 status3 B.EQ->NOP", 0x10055CF98, "80010054", "1f2003d5"),
    ("STORE#2 plan CBZ->NOP",     0x10055CFA0, "4b010034", "1f2003d5"),
    ("STORE#3 status3 B.EQ->NOP", 0x1014B1558, "80010054", "1f2003d5"),
    ("STORE#3 plan CBZ->NOP",     0x1014B1560, "4b010034", "1f2003d5"),
]

X86_PATCHES = []
X86_IMAGEBASE = None  # pending second-round analysis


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

    dst = src.with_name(src.stem + "_patched070")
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
        print("[!] hash mismatch vs known 0.7.0 original!")
        return 1

    slices = fat_slices(bytes(data))
    ok = True

    if CPU_TYPE_ARM64 in slices:
        base_off, _sz = slices[CPU_TYPE_ARM64]
        print(f"[*] arm64 slice @ file {base_off:#x}")
        print(f"[*] {len(ARM64_PATCHES)} arm64 patches ({mode or 'APPLY'})\n")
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
        print(f"[+] written {target.name}")
        print(f"[+] sha256  {hashlib.sha256(bytes(data)).hexdigest()}")

    print("\n[+] DONE" if ok else "\n[-] MISMATCHES FOUND — inspect before deploying")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
