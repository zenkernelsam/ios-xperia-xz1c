#!/usr/bin/env python3
"""
Piebald v0.5.2 Windows x64 Pro Unlock Patch Script
===================================================
Applies 8 binary patches to the .text section of the Windows PE binary,
bypassing all three layers of subscription validation.

Usage:
    python3 patch_piebald_windows.py [path/to/piebald.exe]

If no path is given, patches the binary in-place at:
    piebald.exe

Original binary SHA256:
    3edc2c096d2d91c6f6391f661c4e8e30ef457ce4e5b96c0ebbed40967dfab814

Target: Piebald v0.5.2 (Windows x64) - PE32+ executable
"""

import sys
import os
import struct
import hashlib

# ============================================================
# CONSTANTS
# ============================================================

IMAGEBASE = 0x140000000
TEXT_VADDR = 0x1000
TEXT_RAWOFF = 0x400

EXPECTED_SHA256_ORIG = "3edc2c096d2d91c6f6391f661c4e8e30ef457ce4e5b96c0ebbed40967dfab814"
VERSION = "0.5.2"

# ============================================================
# PATCH DEFINITIONS
# ============================================================
# Format: (virtual_addr, original_bytes, patched_bytes, category, description)
# All byte strings are x86_64 instructions (variable length).

PATCHES = [
    # -------------------------------------------------------
    # LAYER 1: Serialize Override (2 patches, 3 bytes each)
    # Forces Tauri IPC to always serialize status=active, plan=pro
    # Original: movzx eax, byte ptr [rcx]  (0F B6 01, 3 bytes)
    # Patch:    mov al, X ; nop             (B0 XX 90, 3 bytes)
    # -------------------------------------------------------
    {
        "va":       0x1418D0115,
        "orig":     b"\x0f\xb6\x01",
        "patched":  b"\xb0\x00\x90",
        "category": "L1-Serialize",
        "desc":     "SubscriptionStatus::Serialize → mov al,0 (always 'active')",
    },
    {
        "va":       0x1418CFFC5,
        "orig":     b"\x0f\xb6\x01",
        "patched":  b"\xb0\x01\x90",
        "category": "L1-Serialize",
        "desc":     "PlanType::Serialize → mov al,1 (always 'pro')",
    },

    # -------------------------------------------------------
    # LAYER 2: validate_subscription — Status Discriminant (2 patches, 4 bytes)
    # Original: movzx eax, byte ptr [rdx+32h]  (0F B6 42 32)
    # Patch:    mov al, 0 ; nop ; nop           (B0 00 90 90)
    # Windows has only 1 monomorphized instance with 2 poll paths
    # -------------------------------------------------------
    {"va": 0x140D3A0CF, "orig": b"\x0f\xb6\x42\x32", "patched": b"\xb0\x00\x90\x90",
     "category": "L2-ValSub-Disc", "desc": "validate_subscription path1: status → active"},
    {"va": 0x140D39FB9, "orig": b"\x0f\xb6\x42\x32", "patched": b"\xb0\x00\x90\x90",
     "category": "L2-ValSub-Disc", "desc": "validate_subscription path2: status → active"},

    # -------------------------------------------------------
    # LAYER 2: validate_subscription — None Check Bypass (2 patches, 4 bytes)
    # Original: cmp rcx, 2  (48 83 F9 02)  — checks Option discriminant for None
    # Patch:    cmp rcx, 0xFF (48 83 F9 FF) — never matches, skips "No active subscription"
    # -------------------------------------------------------
    {"va": 0x140D39E5F, "orig": b"\x48\x83\xf9\x02", "patched": b"\x48\x83\xf9\xff",
     "category": "L2-ValSub-None", "desc": "validate_subscription path1: None check → never match"},
    {"va": 0x140D39F5A, "orig": b"\x48\x83\xf9\x02", "patched": b"\x48\x83\xf9\xff",
     "category": "L2-ValSub-None", "desc": "validate_subscription path2: None check → never match"},

    # -------------------------------------------------------
    # LAYER 3: validate_pro_plan — None Check (1 patch, 3 bytes)
    # Original: cmp dword ptr [rdx], 2  (83 3A 02)  — checks Option for None
    # Patch:    cmp dword ptr [rdx], 0xFF (83 3A FF) — never matches
    # -------------------------------------------------------
    {"va": 0x140D383E2, "orig": b"\x83\x3a\x02", "patched": b"\x83\x3a\xff",
     "category": "L3-ValPro-None", "desc": "validate_pro_plan: None check → never match"},

    # -------------------------------------------------------
    # LAYER 3: validate_pro_plan — Plan Type Check (1 patch, 2 bytes)
    # Original: jz short +0x0C (74 0C) — jumps to error if plan==0 (basic)
    # Patch:    nop ; nop (90 90) — fall-through to success
    # -------------------------------------------------------
    {"va": 0x140D3849C, "orig": b"\x74\x0c", "patched": b"\x90\x90",
     "category": "L3-ValPro-Plan", "desc": "validate_pro_plan: plan=basic check → NOP (skip)"},
]


def va_to_foff(va: int) -> int:
    """Convert VA to file offset within .text section."""
    return va - IMAGEBASE - TEXT_VADDR + TEXT_RAWOFF


def sha256_file(path: str) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def apply_patches(binary_path: str, dry_run: bool = False) -> int:
    with open(binary_path, "rb") as f:
        data = bytearray(f.read())

    applied = 0
    already = 0
    errors = 0

    print(f"\n{'='*70}")
    print(f"  Piebald v{VERSION} Windows x64 Pro Unlock Patcher")
    print(f"  Target: {binary_path}")
    print(f"  Patches: {len(PATCHES)}")
    print(f"{'='*70}\n")

    for p in PATCHES:
        foff = va_to_foff(p["va"])
        plen = len(p["patched"])
        current = bytes(data[foff:foff+plen])

        if current == p["patched"]:
            already += 1
            status = "✓ ALREADY PATCHED"
            color = "\033[33m"
        elif current == p["orig"]:
            if not dry_run:
                data[foff:foff+plen] = p["patched"]
            applied += 1
            status = "✓ PATCHED"
            color = "\033[32m"
        else:
            errors += 1
            status = f"✗ UNEXPECTED (got {current.hex()})"
            color = "\033[31m"
            if not dry_run:
                data[foff:foff+plen] = p["patched"]
            applied += 1

        reset = "\033[0m"
        print(f"  {color}{status}{reset} [{p['category']:16s}] "
              f"VA={hex(p['va']):>14s} → {p['patched'].hex()}  {p['desc']}")

    if not dry_run:
        with open(binary_path, "wb") as f:
            f.write(data)

    print(f"\n{'='*70}")
    print(f"  Results: {applied} patched, {already} already done, {errors} unexpected")
    print(f"{'='*70}\n")

    return applied + already


def verify_patches(binary_path: str) -> bool:
    with open(binary_path, "rb") as f:
        data = f.read()

    all_ok = True
    for p in PATCHES:
        foff = va_to_foff(p["va"])
        plen = len(p["patched"])
        actual = data[foff:foff+plen]
        if actual != p["patched"]:
            print(f"  ✗ MISMATCH @ {hex(p['va'])}: got {actual.hex()}, "
                  f"expected {p['patched'].hex()}")
            all_ok = False

    if all_ok:
        print(f"  ✓ All {len(PATCHES)} patches verified in binary.\n")
    return all_ok


def main():
    binary_path = None
    do_verify = False
    dry_run = False

    args = sys.argv[1:]
    for a in args:
        if a == "--verify":
            do_verify = True
        elif a == "--dry-run":
            dry_run = True
        elif a == "--help" or a == "-h":
            print(__doc__)
            print("\nOptions:")
            print("  --verify    Only verify existing patches")
            print("  --dry-run   Show what would be patched")
            print("  --help      Show this help")
            return
        else:
            binary_path = a

    if binary_path is None:
        script_dir = os.path.dirname(os.path.abspath(__file__))
        binary_path = os.path.join(script_dir, "piebald.exe")

    if not os.path.exists(binary_path):
        print(f"ERROR: Binary not found: {binary_path}")
        sys.exit(1)

    if do_verify:
        print("Verification mode:\n")
        if not verify_patches(binary_path):
            sys.exit(1)
        return

    file_hash = sha256_file(binary_path)
    print(f"  Binary SHA256: {file_hash}")
    if file_hash == EXPECTED_SHA256_ORIG:
        print(f"  ✓ Matches expected original (unpatched) hash.\n")
    else:
        print(f"  (Does not match original hash — may already be patched)\n")

    count = apply_patches(binary_path, dry_run=dry_run)

    if dry_run:
        print("  Dry run — no changes written.")
        return

    print("Verifying patches...")
    verify_patches(binary_path)

    print(f"\n✅ Done. {count}/{len(PATCHES)} patches active in {binary_path}")
    print("\nNOTE: Windows PE does not require re-signing for local execution.")
    print("      SmartScreen may warn on first run — click 'More info' → 'Run anyway'.")


if __name__ == "__main__":
    main()
