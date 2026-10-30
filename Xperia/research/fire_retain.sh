#!/bin/bash
# Fire the retained read-only probe (v332) once the phone is in fastboot.
# Reads kgsl's leftover CP/SMMU state and stops (WDT returns to fastboot).
# usage: fire_retain.sh [image]
set -u
cd "$(dirname "$0")/.." || exit 1
IMG="${1:-research/shim-4k-v333-shimel-boot-gzdtb.img}"
TAG=retain
LOG="/tmp/$TAG-com.log"
WLOG=$(cygpath -w "$LOG" 2>/dev/null || echo "$LOG")
export MSYS_NO_PATHCONV=1

if ! fastboot devices 2>/dev/null | grep -q BH905ND69G; then
	echo "phone is not in fastboot"; exit 1
fi

(cd unlock && ./xperable.exe -B -U -s 0xf49880 -x -4 -6 2>&1) | tee /tmp/$TAG-patch.log >/dev/null
C=$(grep -c 'patched successfully' /tmp/$TAG-patch.log)
if [ "$C" -lt 2 ]; then
	fastboot reboot bootloader >/dev/null 2>&1; sleep 10
	(cd unlock && ./xperable.exe -B -U -s 0xf49880 -x -4 -6 2>&1) | tee /tmp/$TAG-patch.log >/dev/null
	C=$(grep -c 'patched successfully' /tmp/$TAG-patch.log)
fi
if [ "$C" -lt 2 ]; then
	echo "patch NOT confirmed ($C/2); refusing to boot"; exit 1
fi
echo "patched 2/2"

(cd unlock && ./xperable.exe -I "../$IMG" -1 -c boot -1) || true
sleep 3
if fastboot devices 2>/dev/null | grep -q BH905ND69G; then
	echo "image rejected"; exit 1
fi
echo "booted $IMG; waiting for COM17"

for i in $(seq 1 16); do
	PORTS=$(powershell -NoProfile -Command "[System.IO.Ports.SerialPort]::GetPortNames() -join ','" 2>/dev/null)
	if echo "$PORTS" | grep -q COM17; then
		echo "COM17 up after ~$((i*5))s"; break
	fi
	sleep 5
done
sleep 1
powershell -ExecutionPolicy Bypass -File research/read_com.ps1 -Port COM17 -Seconds 45 -Out "$WLOG" 2>&1
echo "--- RETAIN lines ---"
grep -a "RETAIN" "$LOG" | tail -12
echo "--- photo: capture the screen during pause with research/grab_stream.sh ---"
