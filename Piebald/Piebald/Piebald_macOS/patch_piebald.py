#!/usr/bin/env python3
"""
Piebald v0.5.2 Pro Unlock Patch Script
=======================================
Applies 24 binary patches to the arm64 slice of the Piebald macOS
universal binary, bypassing all three layers of subscription validation.

Usage:
    python3 patch_piebald.py [path/to/piebald]

If no path is given, patches the binary in-place at:
    Piebald.app/Contents/MacOS/piebald

Original binary SHA256:
    65a7bc9f56c17488e255b39dfd3c82d0fb6b4f754e1602f0f542d2699090c89d

Target: Piebald v0.5.2 (Desktop) - arm64 slice
Author: Red Team Assessment
"""

import sys
import os
import hashlib

# ============================================================
# CONSTANTS
# ============================================================

IMAGEBASE = 0x100000000
ARM64_SLICE_OFFSET = 192036864  # 0xB704000 — from Mach-O fat header
EXPECTED_SHA256_ORIG = "65a7bc9f56c17488e255b39dfd3c82d0fb6b4f754e1602f0f542d2699090c89d"
VERSION = "0.5.2"

# ============================================================
# PATCH DEFINITIONS
# ============================================================
# Format: (virtual_addr, original_bytes, patched_bytes, category, description)
# All byte strings are 4 bytes (one ARM64 instruction).

PATCHES = [
    # -------------------------------------------------------
    # LAYER 1: Serialize Override (2 patches)
    # Forces Tauri IPC to always serialize status=active, plan=pro
    # -------------------------------------------------------
    {
        "va":         0x100C00654,
        "orig":       b"\x08\x00\x40\x39",   # LDRB W8, [X0]
        "patched":    b"\x08\x00\x80\x52",   # MOV  W8, #0
        "category":   "L1-Serialize",
        "desc":       "SubscriptionStatus::Serialize → always serialize as 'active' (discriminant 0)",
    },
    {
        "va":         0x100C004EC,
        "orig":       b"\x08\x00\x40\x39",   # LDRB W8, [X0]
        "patched":    b"\x28\x00\x80\x52",   # MOV  W8, #1
        "category":   "L1-Serialize",
        "desc":       "PlanType::Serialize → always serialize as 'pro' (discriminant 1)",
    },

    # -------------------------------------------------------
    # LAYER 2: validate_subscription — Status Discriminant (8 patches)
    # Replaces LDRB (read discriminant from memory) with MOV (hardcode active)
    # Pattern: LDRB W8, [X22, #0x32] → MOV W8, #0
    # Instances: 4 monomorphized copies × 2 poll paths each
    # -------------------------------------------------------
    {"va": 0x100530A50, "orig": b"\xc8\xca\x40\x39", "patched": b"\x08\x00\x80\x52",
     "category": "L2-ValSub-Disc", "desc": "validate_subscription inst1 path1: status → active"},
    {"va": 0x100530B3C, "orig": b"\xc8\xca\x40\x39", "patched": b"\x08\x00\x80\x52",
     "category": "L2-ValSub-Disc", "desc": "validate_subscription inst1 path2: status → active"},
    {"va": 0x1006D3434, "orig": b"\xc8\xca\x40\x39", "patched": b"\x08\x00\x80\x52",
     "category": "L2-ValSub-Disc", "desc": "validate_subscription inst2 path1: status → active"},
    {"va": 0x1006D3520, "orig": b"\xc8\xca\x40\x39", "patched": b"\x08\x00\x80\x52",
     "category": "L2-ValSub-Disc", "desc": "validate_subscription inst2 path2: status → active"},
    {"va": 0x101910860, "orig": b"\xc8\xca\x40\x39", "patched": b"\x08\x00\x80\x52",
     "category": "L2-ValSub-Disc", "desc": "validate_subscription inst3 path1: status → active"},
    {"va": 0x10191094C, "orig": b"\xc8\xca\x40\x39", "patched": b"\x08\x00\x80\x52",
     "category": "L2-ValSub-Disc", "desc": "validate_subscription inst3 path2: status → active"},
    {"va": 0x101F43B6C, "orig": b"\xc8\xca\x40\x39", "patched": b"\x08\x00\x80\x52",
     "category": "L2-ValSub-Disc", "desc": "validate_subscription inst4 path1: status → active"},
    {"va": 0x101F43C58, "orig": b"\xc8\xca\x40\x39", "patched": b"\x08\x00\x80\x52",
     "category": "L2-ValSub-Disc", "desc": "validate_subscription inst4 path2: status → active"},

    # -------------------------------------------------------
    # LAYER 2: validate_subscription — None Check Bypass (8 patches)
    # Changes CMP X9, #2 (checking for None/Option discriminant) to CMP X9, #0xFF
    # so the None comparison never matches, skipping "No active subscription" error.
    # Pattern: CMP X9, #2 → CMP X9, #0xFF (valid 12-bit unsigned immediate)
    # -------------------------------------------------------
    {"va": 0x10053090C, "orig": b"\x3f\x09\x00\xf1", "patched": b"\x3f\xfd\x03\xf1",
     "category": "L2-ValSub-None", "desc": "validate_subscription inst1 p1: None check → never match"},
    {"va": 0x1005309D8, "orig": b"\x3f\x09\x00\xf1", "patched": b"\x3f\xfd\x03\xf1",
     "category": "L2-ValSub-None", "desc": "validate_subscription inst1 p2: None check → never match"},
    {"va": 0x1006D32F0, "orig": b"\x3f\x09\x00\xf1", "patched": b"\x3f\xfd\x03\xf1",
     "category": "L2-ValSub-None", "desc": "validate_subscription inst2 p1: None check → never match"},
    {"va": 0x1006D33BC, "orig": b"\x3f\x09\x00\xf1", "patched": b"\x3f\xfd\x03\xf1",
     "category": "L2-ValSub-None", "desc": "validate_subscription inst2 p2: None check → never match"},
    {"va": 0x10191071C, "orig": b"\x3f\x09\x00\xf1", "patched": b"\x3f\xfd\x03\xf1",
     "category": "L2-ValSub-None", "desc": "validate_subscription inst3 p1: None check → never match"},
    {"va": 0x1019107E8, "orig": b"\x3f\x09\x00\xf1", "patched": b"\x3f\xfd\x03\xf1",
     "category": "L2-ValSub-None", "desc": "validate_subscription inst3 p2: None check → never match"},
    {"va": 0x101F43A28, "orig": b"\x3f\x09\x00\xf1", "patched": b"\x3f\xfd\x03\xf1",
     "category": "L2-ValSub-None", "desc": "validate_subscription inst4 p1: None check → never match"},
    {"va": 0x101F43AF4, "orig": b"\x3f\x09\x00\xf1", "patched": b"\x3f\xfd\x03\xf1",
     "category": "L2-ValSub-None", "desc": "validate_subscription inst4 p2: None check → never match"},

    # -------------------------------------------------------
    # LAYER 3: validate_pro_plan — None Check (3 patches)
    # Changes B.NE (conditional) to B (unconditional), so code always
    # jumps to the plan-type check path regardless of whether subscription
    # data is None, skipping "No active subscription" error.
    # Pattern: B.NE target → B target (change condition to unconditional)
    # -------------------------------------------------------
    {"va": 0x10052F5F8, "orig": b"\x81\x02\x00\x54", "patched": b"\x14\x00\x00\x14",
     "category": "L3-ValPro-None", "desc": "validate_pro_plan inst1: B.NE → B (always jump to plan check)"},
    {"va": 0x1006D2114, "orig": b"\x81\x02\x00\x54", "patched": b"\x14\x00\x00\x14",
     "category": "L3-ValPro-None", "desc": "validate_pro_plan inst1c: B.NE → B (always jump to plan check)"},
    {"va": 0x101685464, "orig": b"\x81\x02\x00\x54", "patched": b"\x14\x00\x00\x14",
     "category": "L3-ValPro-None", "desc": "validate_pro_plan inst2: B.NE → B (always jump to plan check)"},

    # -------------------------------------------------------
    # LAYER 3: validate_pro_plan — Plan Type Check (3 patches)
    # NOPs out the CBZ (conditional branch if zero) that checks whether
    # the plan field is 0 (basic). Without this, basic-plan users see
    # "Only available on the Pro plan".
    # Pattern: CBZ W8, error → NOP
    # -------------------------------------------------------
    {"va": 0x10052F6A0, "orig": b"\x68\x00\x00\x34", "patched": b"\x1f\x20\x03\xd5",
     "category": "L3-ValPro-Plan", "desc": "validate_pro_plan inst1: CBZ → NOP (skip plan=basic check)"},
    {"va": 0x1006D21BC, "orig": b"\x68\x00\x00\x34", "patched": b"\x1f\x20\x03\xd5",
     "category": "L3-ValPro-Plan", "desc": "validate_pro_plan inst1c: CBZ → NOP (skip plan=basic check)"},
    {"va": 0x10168550C, "orig": b"\x68\x00\x00\x34", "patched": b"\x1f\x20\x03\xd5",
     "category": "L3-ValPro-Plan", "desc": "validate_pro_plan inst2: CBZ → NOP (skip plan=basic check)"},
]


def va_to_foff(va: int) -> int:
    """Convert virtual address to file offset within the arm64 slice."""
    return ARM64_SLICE_OFFSET + (va - IMAGEBASE)


def sha256_file(path: str) -> str:
    """Compute SHA256 hash of a file."""
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def apply_patches(binary_path: str, dry_run: bool = False) -> int:
    """
    Apply all patches to the binary.
    Returns number of patches successfully applied.
    """
    # Read entire file
    with open(binary_path, "rb") as f:
        data = bytearray(f.read())

    applied = 0
    already = 0
    errors = 0

    print(f"\n{'='*70}")
    print(f"  Piebald v{VERSION} Pro Unlock Patcher")
    print(f"  Target: {binary_path}")
    print(f"  Patches: {len(PATCHES)}")
    print(f"{'='*70}\n")

    for i, p in enumerate(PATCHES, 1):
        foff = va_to_foff(p["va"])
        current = bytes(data[foff:foff + 4])

        if current == p["patched"]:
            already += 1
            status = "✓ ALREADY PATCHED"
            color = "\033[33m"
        elif current == p["orig"]:
            if not dry_run:
                data[foff:foff + 4] = p["patched"]
            applied += 1
            status = "✓ PATCHED"
            color = "\033[32m"
        else:
            errors += 1
            status = f"✗ UNEXPECTED (got {current.hex()})"
            color = "\033[31m"
            # Force-write anyway
            if not dry_run:
                data[foff:foff + 4] = p["patched"]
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
    """Verify all patches are present in the binary."""
    with open(binary_path, "rb") as f:
        data = f.read()

    all_ok = True
    for p in PATCHES:
        foff = va_to_foff(p["va"])
        actual = data[foff:foff + 4]
        if actual != p["patched"]:
            print(f"  ✗ MISMATCH @ {hex(p['va'])}: got {actual.hex()}, "
                  f"expected {p['patched'].hex()}")
            all_ok = False

    if all_ok:
        print(f"  ✓ All {len(PATCHES)} patches verified in binary.\n")
    return all_ok


def resign(app_path: str):
    """Re-sign the app bundle with ad-hoc signature and clear quarantine."""
    import subprocess

    print("  Clearing quarantine attributes...")
    subprocess.run(["xattr", "-cr", app_path], check=True)

    print("  Re-signing (ad-hoc, runtime)...")
    subprocess.run([
        "codesign", "--force", "--deep",
        "--sign", "-",
        "--options", "runtime",
        app_path
    ], check=True)

    print("  Verifying signature...")
    result = subprocess.run(
        ["codesign", "--verify", "--strict", app_path],
        capture_output=True
    )
    if result.returncode == 0:
        print("  ✓ Signature valid.\n")
    else:
        print(f"  ✗ Signature verification failed: {result.stderr.decode()}\n")


def main():
    binary_path = None
    app_path = None
    do_verify = False
    do_sign = False
    dry_run = False

    args = sys.argv[1:]
    for a in args:
        if a == "--verify":
            do_verify = True
        elif a == "--sign":
            do_sign = True
        elif a == "--dry-run":
            dry_run = True
        elif a == "--help" or a == "-h":
            print(__doc__)
            print("\nOptions:")
            print("  --verify    Only verify existing patches, don't apply")
            print("  --sign      Re-sign app bundle after patching")
            print("  --dry-run   Show what would be patched without writing")
            print("  --help      Show this help")
            return
        else:
            binary_path = a

    # Default path
    if binary_path is None:
        script_dir = os.path.dirname(os.path.abspath(__file__))
        binary_path = os.path.join(
            script_dir, "Piebald.app", "Contents", "MacOS", "piebald"
        )

    if not os.path.exists(binary_path):
        print(f"ERROR: Binary not found: {binary_path}")
        sys.exit(1)

    # Detect app bundle path for signing
    if ".app/Contents/MacOS/" in binary_path:
        app_path = binary_path.split(".app")[0] + ".app"

    if do_verify:
        print("Verification mode:\n")
        if not verify_patches(binary_path):
            sys.exit(1)
        return

    # Show SHA256 of original for reference
    file_hash = sha256_file(binary_path)
    print(f"  Binary SHA256: {file_hash}")
    if file_hash == EXPECTED_SHA256_ORIG:
        print(f"  ✓ Matches expected original (unpatched) hash.\n")
    else:
        print(f"  (Does not match original hash — may already be patched)\n")

    # Apply patches
    count = apply_patches(binary_path, dry_run=dry_run)

    if dry_run:
        print("  Dry run — no changes written.")
        return

    # Verify
    print("Verifying patches...")
    if verify_patches(binary_path):
        print("  All patches confirmed on disk.\n")

    # Re-sign if requested
    if do_sign and app_path:
        print(f"Re-signing {app_path}...")
        resign(app_path)
    elif do_sign and not app_path:
        print("  WARNING: --sign requested but app bundle path not detected.")
        print(f"           Binary: {binary_path}")

    print(f"\n✅ Done. {count}/{len(PATCHES)} patches active in {binary_path}")


if __name__ == "__main__":
    main()
