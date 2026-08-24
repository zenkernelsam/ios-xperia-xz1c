#!/usr/bin/env python3
"""
win506_blockset_exe_v5.py - PLECS Blockset 5.0.6 win64: embedded GUI (PLECS.exe)
Patch Set v5 = v1 (FlexNet checkout) + UI layer + Patch7 (student notice) + Patch8 (crash dialog).

New in v5 (IDA-verified 2026-08-24, see verify/conclusion_blockset_506_win64.md S12):

  Patch7  file 0xED621  VA 0x1400EE221 : command-dispatcher case 32
          'call student_notice_dialog_ctor' (E8 BA 9B 05 00) -> 90 x5.
          The ctor (sub_140147DE0) is the SOLE call site of the student-license
          notice dialog (QDialog + splash + decrypted 400B text blob @0x14319B980).
          NOPing the call turns command 32 into a no-op; mex keeps working.

  Patch8  file 0x5A3D10 VA 0x1405A4910 : CommServer::disconnected slot
          (commserver_on_disconnected_crash_dialog). Shows
          "Matlab crash detected.\n\nPLECS will end now." via QMessageBox::critical
          then QCoreApplication::exit(0). ANY disconnect - including normal MATLAB
          shutdown - triggers it. First byte -> C3 (RET) makes the slot a no-op;
          socket cleanup still runs (destructor path untouched).

Usage:
  python win506_blockset_exe_v5.py <path-to-PLECS.exe> [--out FILE]

NOTE: input may be the ORIGINAL exe or the already license-patched one
      (0x2F87080 = 31 C0 C3) - both accepted; UI-variant inputs
      (*windowsvista.uipatched*) are also accepted (0x1018F7E / 0x2879D1 /
      0x58DF9F / 0x58DFFE already modified).
"""
import hashlib
import sys
from datetime import datetime

# (offset, original_bytes, patch_bytes, description)
PATCHES = [
    (
        0x2F87080,
        bytes.fromhex("48895C240848896C2410488974241857"),
        bytes.fromhex("31C0C3"),
        "FlexNet lc_checkout entry -> XOR EAX,EAX; RET (v1, kept)",
    ),
    (
        0xED621,
        bytes.fromhex("E8BA9B0500"),
        bytes.fromhex("9090909090"),
        "case32: NOP call student_notice_dialog_ctor (Patch7)",
    ),
    (
        0x5A3D10,
        bytes.fromhex("4883EC48"),
        bytes.fromhex("C3"),
        "CommServer disconnected slot -> RET, no crash dialog (Patch8)",
    ),
]

# optional UI-layer sites: if present (uipatched input), keep them; if original
# bytes found, leave untouched here (UI layer is applied by win506_style_patch_auto.py)
UI_SITES = {
    0x1018F7E: ("windowsvista plant", bytes.fromhex("00000000000000000000000000")),
    0x2879D1: ("lea redirect 1", None),
    0x58DF9F: ("lea redirect 2", None),
    0x58DFFE: ("lea redirect 3", None),
}


def sha256(b):
    return hashlib.sha256(b).hexdigest()


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)
    src = sys.argv[1]
    out = sys.argv[sys.argv.index("--out") + 1] if "--out" in sys.argv else src + ".v5patched"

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
        f.write(f"PLECS Blockset 5.0.6 win64 exe v5 patch - {datetime.now()}\n")
        f.write(f"input : {src} sha256={sha256(open(src,'rb').read())}\n")
        f.write(f"output: {out} sha256={sha256(bytes(data))}\n")
        for off, orig, patch, desc in PATCHES:
            f.write(f"  0x{off:X}: {orig.hex(' ')} -> {patch.hex(' ')}  ({desc})\n")


if __name__ == "__main__":
    main()
