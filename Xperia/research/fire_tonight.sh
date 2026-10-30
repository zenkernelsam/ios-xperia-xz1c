#!/usr/bin/env bash
# Tonight's sequential GPU run: for each image, patch+boot (run_v238.sh),
# snap the screen via DroidCam, then wait for the phone to return to fastboot.
# Requires an explicit CONFIRM=1 (user is home and authorized the session).
# usage: CONFIRM=1 bash research/fire_tonight.sh [img ...]
set -u
cd "$(dirname "$0")/.." || exit 1
TMP="${TEMP:-C:/Users/Cisco He/AppData/Local/Temp}"
CAM="http://192.168.68.60:4747"
export MSYS_NO_PATHCONV=1

if [ "${CONFIRM:-0}" != "1" ]; then
	echo "set CONFIRM=1 only when the user is home and the phone is in fastboot"
	exit 1
fi

IMGS=("$@")
if [ ${#IMGS[@]} -eq 0 ]; then
	IMGS=(
		research/shim-4k-v340-preresume-boot-gzdtb.img
		research/shim-4k-v341-ringsplit-boot-gzdtb.img
		research/shim-4k-v343-minit-first-boot-gzdtb.img
		research/shim-4k-v344-rm-boot-gzdtb.img
		research/shim-4k-v342-ringsplit-nozap-boot-gzdtb.img
		research/shim-4k-v338-el-secvid-boot-gzdtb.img
		research/shim-4k-v345-cb-boot-gzdtb.img
		research/shim-4k-v346-tsbap-boot-gzdtb.img
		research/shim-4k-v347-dma-boot-gzdtb.img
	)
fi

snap() {
	local tag="$1"
	curl -m 5 -s "$CAM/cam/1/af" >/dev/null 2>&1
	sleep 2
	if curl -m 10 -s -o "$TMP/cam-$tag.jpg" "$CAM/cam/1/frame.jpg"; then
		echo "snap: $TMP/cam-$tag.jpg"
	else
		echo "snap failed (camera offline?)"
	fi
}

wait_fastboot() {
	local i
	for i in $(seq 1 96); do
		if fastboot devices 2>/dev/null | grep -q BH905ND69G; then
			echo "fastboot back after ~$((i*5))s"
			return 0
		fi
		sleep 5
	done
	echo "phone did not return to fastboot within 8 min"
	return 1
}

if ! fastboot devices 2>/dev/null | grep -q BH905ND69G; then
	echo "phone is not in fastboot"
	exit 1
fi

for img in "${IMGS[@]}"; do
	tag=$(basename "$img" | sed -E 's/^shim-4k-([a-z0-9]+)-.*/\1/')
	sha=$(sha256sum "$img" 2>/dev/null | cut -c1-16)
	echo "=== $tag ($sha) ==="
	if ! bash research/run_v238.sh "$img" "$tag"; then
		echo "run failed for $tag; stopping"
		exit 1
	fi
	snap "$tag"
	echo "key result for $tag:"
	grep -aE "CP split A|CP consumed|SECVID|SHIM EL|SCM pre-resume|CP release" "$TMP/$tag-com.log" 2>/dev/null | tail -8
	if ! wait_fastboot; then
		exit 1
	fi
done
echo "all images dispatched"
