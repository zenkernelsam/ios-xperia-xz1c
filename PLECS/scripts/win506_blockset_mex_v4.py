#!/usr/bin/env python3
"""
win506_blockset_mex_v4.py - PLECS Blockset 5.0.6 win64: mex layer Patch Set v4.

v3 regression root cause (IDA-verified 2026-08-24, see verify/conclusion_blockset_506_win64.md S11):
  Sim-time license gate sim_time_license_gate (VA 0x1801703E0) queries the License
  object's checked-out cache: plecssv -> plecsview -> plecsedit. With Patch1+Patch5
  the refresh path ends in the DEMO fallback branch (License::checkout returns 1,
  NOT cached), so the cache stays empty and the gate hits its final failure branch:
    "No valid license found. All editing operations are disabled."
  Additionally License::checkout silently returns 0 without caching whenever the
  FlexNet job handle (+56) is NULL - the ctor allocates the job AFTER its own
  pre-checkout call, so any early failure poisons every later checkout.
  Hypotheses 1 (object mismatch) and 2 (outer refresh gate) were REFUTED by IDA:
  RootSI/RootRI/RootDI are ONE object (rcx passed through ctors); all license
  accessors resolve to the same singleton +176 slot.

Patch set v4 (mex layer only) = v3 + Patch 6 (kill switch):
  Patch1 (unchanged) file 0x3F97E80 : 31 C0 C3          FlexNet lc_checkout -> ret 0
  Patch5 (unchanged) file 0x100F80  : 90 90 90 E9 D3 00 00 00 90
      skip plecsview branch in license refresh, force plecsedit path
  Patch6 (NEW)       file 0x16F7E0  : B0 01 C3
      sim_time_license_gate @ VA 0x1801703E0 (file offset IDA-verified via
      get_fileregion_offset; function start == VA): MOV AL,1 ; RET
      => unconditional grant at simulation time. This function is the ONLY
      runtime producer of qword_1855E17B8 (xref-audited), so this patch cannot
      regress the GUI-side behavior delivered by v2/v3.

Usage:
  python win506_blockset_mex_v4.py <path-to-plecs.mexw64> [--out FILE]
"""
import hashlib
import sys
from datetime import datetime

# (offset, expected_original_prefix, patch_bytes, description)
PATCHES = [
    (
        0x3F97E80,
        bytes.fromhex("48895C240848896C2410488974241857"),
        bytes.fromhex("31C0C3"),
        "FlexNet lc_checkout entry -> XOR EAX,EAX; RET",
    ),
    (
        0x100F80,
        bytes.fromhex("83F8030F85D2000000"),
        bytes.fromhex("909090E9D300000090"),
        "license refresh: skip plecsview branch, force plecsedit path",
    ),
    (
        0x16F7E0,
        bytes.fromhex("48895C2408488974241048897C241855"),
        bytes.fromhex("B001C3"),
        "sim_time_license_gate (VA 0x1801703E0) -> MOV AL,1; RET (always grant)",
    ),
]


def sha256(b):
    return hashlib.sha256(b).hexdigest()


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)
    src = sys.argv[1]
    out = sys.argv[sys.argv.index("--out") + 1] if "--out" in sys.argv else src + ".v4patched"

    data = bytearray(open(src, "rb").read())
    print(f"input : {src} ({len(data):,}B)")
    print(f"sha256: {sha256(data)}")
    print("-" * 72)

    ok = True
    for off, orig, patch, desc in PATCHES:
        cur = bytes(data[off : off + len(patch)])
        cur_ctx = bytes(data[off : off + len(orig)])
        if cur == patch:
            print(f"[=] 0x{off:X}: already patched ({desc})")
        elif cur_ctx == orig or cur == orig[: len(patch)]:
            data[off : off + len(patch)] = patch
            print(f"[+] 0x{off:X}: patched ({desc})")
        else:
            print(f"[!] 0x{off:X}: FATAL mismatch")
            print(f"    expected: {orig.hex(' ')}")
            print(f"    found   : {cur_ctx.hex(' ')}")
            ok = False

    if not ok:
        print("ABORT - wrong build?")
        sys.exit(3)

    with open(out, "wb") as f:
        f.write(data)
    print("-" * 72)
    print(f"output: {out}")
    print(f"sha256: {sha256(bytes(data))}")
    with open(out + ".report.txt", "w") as f:
        f.write(f"PLECS Blockset 5.0.6 win64 mex v4 patch - {datetime.now()}\n")
        f.write(f"input : {src} sha256={sha256(open(src,'rb').read())}\n")
        f.write(f"output: {out} sha256={sha256(bytes(data))}\n")
        for off, orig, patch, desc in PATCHES:
            f.write(f"  0x{off:X}: {orig.hex(' ')} -> {patch.hex(' ')}  ({desc})\n")


if __name__ == "__main__":
    main()
