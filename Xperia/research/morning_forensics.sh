#!/usr/bin/env bash
# Morning step 0: boot the adb-force Android image (read-only, no flash),
# collect kgsl/SMMU ground truth via adb, then return to fastboot.
# Requires the phone in fastboot (BH905ND69G).
set -uo pipefail
S=BH905ND69G
HERE="$(cd "$(dirname "$0")" && pwd)"
FB="C:/Android/platform-tools/fastboot.exe"

"$FB" -s "$S" getvar product >/dev/null 2>&1 || {
	echo "REFUSE: no $S in fastboot (long-press power, then vol-down)"; exit 1; }

echo "== boot insecure Android (adb explicit, no flash)"
"$FB" -s "$S" boot "D:/Desktop/Git/Patch/Xperia/research/boot-insecure-lilac.img" || \
	"$FB" -s "$S" boot "D:/Desktop/Git/Patch/Xperia/research/boot-adb-force-lilac.img" || {
	echo "ALERT: boot failed"; exit 1; }

echo "== waiting for adb (up to 150s)"
ok=0
for i in $(seq 1 75); do
	st=$(adb -s "$S" get-state 2>/dev/null)
	if [ "$st" = "device" ]; then ok=1; echo "adb at +$((i*2))s"; break; fi
	sleep 2
done
if [ "$ok" != 1 ]; then
	adb devices 2>&1 | head -5
	echo "ALERT: adb not up/authorized; unlock the phone and tap 'Allow USB debugging',"
	echo "       then run: bash research/probe_kgsl_stock.sh --reboot-fastboot"
	exit 3
fi

echo "== collecting kgsl ground truth"
bash "$HERE/probe_kgsl_stock.sh" --reboot-fastboot
