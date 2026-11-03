#!/usr/bin/env bash
# ABL UEFI-stage TZ probe for lilac (RAM only, no UFS writes).
#
# VERIFIED 2026-11-03: restore_sec_cfg(18,5)=-2, set_cb_format(18,5,1)=-1
# from the ABL -> TZ locks the GPU secure CB5 before UEFI too.
#
# PREREQUISITES / WARNINGS
#  - fastboot (blue LED), BH905ND69G the ONLY fastboot device: xperable opens
#    by VID/PID and cannot select a serial. Never run it with a second phone
#    (e.g. HA2A1PT2) in fastboot.
#  - Bad stub can hang ABL; recovery is Vol Up + Power ~10s.
#  - Everything is RAM-only; reboot drops it.
#
# What it does
#  1. exploit LinuxLoader (-x -4) and patch VerifiedBoot (-6)
#  2. write a patched LinuxLoader image (stub at 0xE6C28 + hook at 0x281FC)
#     with xperable's proven whole-image write path
#  3. trigger the hook with a harmless getvar
#  4. read the DDR result copy (no boot needed)
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
XP="D:/Desktop/Git/Patch/Xperia/unlock/xperable.exe"
FB="C:/Android/platform-tools/fastboot.exe"
SERIAL="BH905ND69G"
SRC="D:/Desktop/Git/Patch/Xperia/unlock/LinuxLoader-p114.pe"
STUB="$HERE/abl_stub.bin"
WORK="${TMPDIR:-/tmp}/ablprobe.$$"
mkdir -p "$WORK"
trap 'rm -rf "$WORK"' EXIT

# The filename MUST contain "LinuxLoader-p114.pe": xperable's -P only applies
# its -4 patch set when strstr(name, "LinuxLoader-p114.pe") matches.
PE="$WORK/LinuxLoader-p114.pe.ablstub.pe"

[ -f "$STUB" ] || { echo "build abl_stub.bin first (research/uefi-bridge/build.sh)"; exit 1; }
[ -f "$SRC" ] || { echo "missing $SRC"; exit 1; }
"$FB" -s "$SERIAL" getvar product >/dev/null 2>&1 || { echo "BH905ND69G not in fastboot"; exit 1; }

python - "$SRC" "$STUB" "$PE" <<'PY'
import sys
src, stubp, out = sys.argv[1], sys.argv[2], sys.argv[3]
d = bytearray(open(src, "rb").read())
stub = open(stubp, "rb").read()
d[0x281FC:0x28200] = bytes.fromhex("8bfa0214")   # b 0xE6C28
d[0xE6C28:0xE6C28+len(stub)] = stub
open(out, "wb").write(d)
print("patched PE:", out, "stub", len(stub), "bytes")
PY

echo "== exploit"
"$XP" -B -U -s 0xf49880 -x -4 -6

echo "== install stub+hook (whole-image write; must say 'applied LinuxLoader ext patch')"
OUT=$("$XP" -x -M LinuxLoader -P "$PE" -w 2>&1)
echo "$OUT" | tail -3
echo "$OUT" | grep -q "applied LinuxLoader ext patch" || { echo "PATCH NOT APPLIED (filename rule)"; exit 1; }

echo "== trigger dispatcher"
"$FB" -s "$SERIAL" getvar version-bootloader >/dev/null

echo "== read results"
"$XP" -a 0x9D7FF000 -s 40 -r -O "$WORK/abl_res.bin" >/dev/null
python - "$WORK/abl_res.bin" <<'PY'
import struct, sys
d = open(sys.argv[1], "rb").read()
q = lambda o: struct.unpack("<Q", d[o:o+8])[0]
print("magic 0x%08x (want 0x41424c31)" % (q(0) & 0xffffffff))
print("restore_sec_cfg(18,5)  status=%#x value=%#x" % (q(8), q(16)))
print("set_cb_format(18,5,1)  status=%#x value=%#x" % (q(24), q(32)))
PY
