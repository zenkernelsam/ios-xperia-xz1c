#!/usr/bin/env bash
# Run the SMMU-fix A/B matrix (v592 -> v593 -> v594) unattended.
# Requires the phone in fastboot (BH905ND69G). Each image has sweetar=120,
# so the phone returns to fastboot ~2.5 min after boot; we poll for it.
set -uo pipefail
S=BH905ND69G
HERE="$(cd "$(dirname "$0")" && pwd)"
TMP="${TEMP:-C:/Users/Cisco He/AppData/Local/Temp}"
XP="D:/Desktop/Git/Patch/Xperia/unlock/xperable.exe"
FB="C:/Android/platform-tools/fastboot.exe"

"$FB" -s "$S" getvar product >/dev/null 2>&1 || {
	echo "REFUSE: no $S in fastboot"; exit 1; }

wait_fastboot() {
	for i in $(seq 1 60); do
		if "$FB" -s "$S" getvar product >/dev/null 2>&1; then
			echo "fastboot at +$((i*5))s"; return 0
		fi
		sleep 5
	done
	return 1
}

run_one() { # <tag> <img> <seconds>
	local tag="$1" img="$2" secs="$3" log="$TMP/com17_${tag}.log"
	echo "== $tag"
	powershell -ExecutionPolicy Bypass -File "$HERE/read_com_once.ps1" \
		-Seconds "$secs" -Out "$log" &
	local cap=$!
	sleep 2
	(cd "D:/Desktop/Git/Patch/Xperia/unlock" && ./xperable.exe -B -U -s 0xf49880 -x -4 -6) | tail -1
	"$XP" -I "$img" -1 -c boot -1 || true
	wait "$cap"
	echo "-- $tag key lines"
	grep -a "SMMU impl-defs written\|SMMU GCC clk\|SMMU ATOS\|CP split A\|CP consumed\|GPMU host ready" \
		"$log" | tail -20
}

run_one v592 "D:/Desktop/Git/Patch/Xperia/research/shim-4k-v592-smmuimpl-boot-gzdtb.img" 150
wait_fastboot || { echo "ALERT: power-cycle needed before v593"; exit 3; }

run_one v593 "D:/Desktop/Git/Patch/Xperia/research/shim-4k-v593-smmuclk-boot-gzdtb.img" 150
wait_fastboot || { echo "ALERT: power-cycle needed before v594"; exit 3; }

run_one v594 "D:/Desktop/Git/Patch/Xperia/research/shim-4k-v594-smmuclk-nocb-boot-gzdtb.img" 150
echo "== matrix done; logs: $TMP/com17_v59{2,3,4}.log"
