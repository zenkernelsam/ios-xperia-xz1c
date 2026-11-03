#!/usr/bin/env bash
# Morning verification for the two pending GPU/UI checks.
# Requires the phone in fastboot (BH905ND69G). Uses the exploit+boot flow.
#   1) v590: surface-content ASCII shot (is the real UI a logo or a home screen?)
#   2) v591: warm-handoff consumer validation (dummy record -> "skipped")
# Logs: %TEMP%/com17_v590.log, com17_v591.log
set -uo pipefail
S=BH905ND69G
HERE="$(cd "$(dirname "$0")" && pwd)"
TMP="${TEMP:-C:/Users/Cisco He/AppData/Local/Temp}"
XP="D:/Desktop/Git/Patch/Xperia/unlock/xperable.exe"
FB="C:/Android/platform-tools/fastboot.exe"

"$FB" -s "$S" getvar product >/dev/null 2>&1 || {
	echo "REFUSE: no $S in fastboot (long-press power, then vol-down)"; exit 1; }

run_one() { # run_one <img> <log> <seconds>
	local img="$1" log="$2" secs="$3"
	echo "== $img"
	powershell -ExecutionPolicy Bypass -File "$HERE/read_com_once.ps1" \
		-Seconds "$secs" -Out "$log" &
	local cap=$!
	sleep 2
	(cd "D:/Desktop/Git/Patch/Xperia/unlock" && ./xperable.exe -B -U -s 0xf49880 -x -4 -6) | tail -2
	"$XP" -I "$img" -1 -c boot -1 || true
	wait "$cap"
}

run_one "D:/Desktop/Git/Patch/Xperia/research/shim-4k-v590-tzptbl-boot-gzdtb.img" \
	"$TMP/com17_v590.log" 540
echo "== v590 key lines"
grep -a "SWEET FB SHOT:\|SWEET FB SHOT end\|SWEET FB SURF id=\|SURF|\|SWEET FB SURF end" \
	"$TMP/com17_v590.log" | tail -80

echo "== waiting for v590 auto-reset (sweetar=900) -> fastboot"
for i in $(seq 1 100); do
	if "$FB" -s "$S" getvar product >/dev/null 2>&1; then
		echo "fastboot at +$((i * 5))s"; break
	fi
	sleep 5
done
"$FB" -s "$S" getvar product >/dev/null 2>&1 || {
	echo "NOTE: still not in fastboot; power-cycle needed before v591"; exit 0; }

run_one "D:/Desktop/Git/Patch/Xperia/research/shim-4k-v591-handoff-validate-boot-gzdtb.img" \
	"$TMP/com17_v591.log" 150
echo "== v591 key lines"
grep -a "handoff" "$TMP/com17_v591.log" | tail -20
