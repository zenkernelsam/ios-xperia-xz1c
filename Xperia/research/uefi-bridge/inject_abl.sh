#!/usr/bin/env bash
# ABL UEFI-stage probe injection for lilac (RAM only, no UFS writes).
#
# PREREQUISITES / WARNINGS
#  - Phone in fastboot (blue LED), user present: a bad stub can hang the ABL
#    and needs a physical power-cycle.
#  - xperable talks fastboot/USB, never the 9008 COM port.
#  - Everything here is RAM-only; a reboot drops it.
#  - Read tools/xperable -h and research/IDA-BOOTLOADER-NOTES.md first.
#
# What it does
#  1. exploit LinuxLoader (same -B -U -s/-x -4 -6 sequence used before)
#  2. list module bases (-m) and derive LinuxLoader's runtime base
#  3. write abl_stub.bin to the .text cave at RVA 0xE6C28
#  4. verify the readback
#  5. patch the fastboot dispatcher entry (0x281FC) to `b cave`
#  6. trigger with a harmless fastboot getvar; the stub writes its SCM results
#     to IMEM 0x146bf800 (magic 'ALB1', restore_sec_cfg/set_cb_format status)
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
XP="D:/Desktop/Git/Patch/Xperia/unlock/xperable.exe"
FB="D:/Desktop/Git/SchoolBox/Tools/platform-tools_ADB/fastboot.exe"
STUB="$HERE/abl_stub.bin"
SERIAL="BH905ND69G"
CAVE_RVA=0xE6C28
HOOK_RVA=0x281FC
HOOK_BYTES="8b,fa,02,14"   # b 0xE6C28 from 0x281FC

[ -f "$STUB" ] || { echo "build abl_stub.bin first (research/uefi-bridge/build.sh)"; exit 1; }
"$FB" -s "$SERIAL" getvar version-bootloader >/dev/null 2>&1 || { echo "not in fastboot"; exit 1; }

echo "== exploit + patch (RAM)"
"$XP" -B -U -s 0xf49880 -x -4 -6

echo "== module bases"
"$XP" -m | tee "$HERE/xp_modules.txt"
BASE=$(sed -n 's/^.*LinuxLoader[^0-9]*0x\([0-9a-fA-F]*\).*$/\1/p' "$HERE/xp_modules.txt" | head -1)
[ -n "$BASE" ] || { echo "could not parse LinuxLoader base; edit xp_modules.txt manually"; exit 1; }
BASE=$((16#$BASE))
echo "LinuxLoader base = $(printf '0x%x' "$BASE")"

echo "== write stub at $(printf '0x%x' $((BASE+CAVE_RVA)))"
"$XP" -a $((BASE+CAVE_RVA)) -I "$STUB" -w

echo "== readback verify"
"$XP" -a $((BASE+CAVE_RVA)) -s "$(stat -c%s "$STUB")" -r -O "$HERE/stub_read.bin"
cmp "$STUB" "$HERE/stub_read.bin" && echo "stub readback OK"

echo "== patch dispatcher 0x281FC"
"$XP" -a $((BASE+HOOK_RVA)) -p "0:$HOOK_BYTES" -w

echo "== trigger (harmless getvar); stub runs on the dispatcher entry"
"$FB" -s "$SERIAL" getvar version-bootloader

echo "done. Reboot the phone; read IMEM 0x146bf800 via the shim build that prints it."
