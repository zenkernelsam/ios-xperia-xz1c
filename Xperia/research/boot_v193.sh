#!/bin/bash
# One-shot after the phone is powered back into fastboot:
# patch xperable (once), boot the GPU test image, capture frames.
# Camera rule: single-frame endpoint only. /override is only for reviving
# a stuck camera; never use grab_cam.py (it crashes DroidCam).
set -u
cd "$(dirname "$0")/.." || exit 1
IMG="${1:-shim-4k-v198-nosec-gzdtb.img}"
TMP="${TEMP:-/c/Users/Cisco He/AppData/Local/Temp}"
CAM="http://192.168.68.57:4747/cam/1/frame.jpg"
TAG="${2:-v198}"
export MSYS_NO_PATHCONV=1

if ! fastboot devices 2>/dev/null | grep -q "BH905ND69G"; then
	echo "phone is not in fastboot; power it on / adb reboot bootloader first"
	exit 1
fi

echo "== xperable patch =="
(cd unlock && ./xperable.exe -B -U -s 0xf49880 -x -4 -6) || {
	echo "patch send failed; unplug/replug or retry once, do NOT devreset"
	exit 1
}
sleep 2

echo "== boot $IMG =="
(cd unlock && ./xperable.exe -I "$(pwd)/../$IMG" -1 -c boot -1) || true
sleep 22

echo "== capture =="
for i in 1 2 3 4 5 6 7 8; do
	curl -s -m 10 -o "$TMP/$TAG-$i.jpg" "$CAM"
	sleep 5
done
ls -l "$TMP/$TAG"-*.jpg
