#!/bin/bash
# One-command GPU test: patch -> boot -> camera frames -> USB timeline.
# usage: bash research/run_gpu_test.sh <img> <tag>
# Requires the phone in fastboot; never boots unless both patches confirm.
set -u
cd "$(dirname "$0")/.." || exit 1
IMG="${1:?image name}"
TAG="${2:-test}"
TMP="${TEMP:-/c/Users/Cisco He/AppData/Local/Temp}"
CAM="http://192.168.68.57:4747/cam/1/frame.jpg"
export MSYS_NO_PATHCONV=1

if ! fastboot devices 2>/dev/null | grep -q BH905ND69G; then
	echo "phone is not in fastboot"; exit 1
fi

patch_once() {
	(cd unlock && ./xperable.exe -B -U -s 0xf49880 -x -4 -6 2>&1)
}
P=$(patch_once); C=$(echo "$P" | grep -c 'patched successfully')
if [ "$C" -lt 2 ]; then
	echo "patch stalled ($C/2); refreshing fastboot session"
	fastboot reboot bootloader >/dev/null 2>&1; sleep 10
	P=$(patch_once); C=$(echo "$P" | grep -c 'patched successfully')
fi
if [ "$C" -lt 2 ]; then
	echo "patch NOT confirmed; refusing to boot"; echo "$P" | tail -3; exit 1
fi
echo "patched 2/2"

( for i in $(seq 1 28); do
	curl -s -m 8 -o "$TMP/$TAG-$i.jpg" "$CAM"
	if [ ! -s "$TMP/$TAG-$i.jpg" ]; then
		curl -s -m 8 "http://192.168.68.57:4747/override" >/dev/null 2>&1
		curl -s -m 8 -o "$TMP/$TAG-$i.jpg" "$CAM"
	fi
	sleep 5
  done ) &
CAP=$!

(cd unlock && ./xperable.exe -I "../$IMG" -1 -c boot -1) || true
START=$(date +%s); PREV=
for i in $(seq 1 70); do
	N=$(timeout 5 fastboot devices 2>/dev/null | grep -c BH905ND69G)
	if [ "$N" != "$PREV" ]; then
		echo "t=$(( $(date +%s) - START ))s fastboot=$N"
		PREV=$N
	fi
	sleep 2
done
wait $CAP
echo "frames: $(ls "$TMP/$TAG"-*.jpg 2>/dev/null | wc -l)"
