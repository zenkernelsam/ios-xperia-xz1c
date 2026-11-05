#!/bin/bash
# Wait until the fastboot device is usable again (the user replugged USB after
# the 12 GB userdata flash wedged the bulk endpoints), then patch and boot
# v637 once and start a serial capture. Never touches any other device.
# usage: auto_resume_v637.sh [capture_seconds]
set -u
cd "$(dirname "$0")/.." || exit 1
SECS="${1:-2400}"
TMP="${TEMP:-C:/Users/Cisco He/AppData/Local/Temp}"
LOG="$TMP/auto_resume_v637.log"
IMG="research/shim-4k-v637-longrun2-boot-gzdtb.img"
export MSYS_NO_PATHCONV=1

log() { echo "$(date '+%F %T') $*" >> "$LOG"; }
log "waiting for BH905ND69G with working endpoints"

ok=0
for i in $(seq 1 2160); do
	if fastboot devices 2>/dev/null | grep -q "^BH905ND69G"; then
		out=$(timeout 20 fastboot -s BH905ND69G getvar version-bootloader 2>&1)
		if echo "$out" | grep -q "version-bootloader:"; then
			ok=1
			log "fastboot healthy"
			break
		fi
	fi
	sleep 20
done
if [ "$ok" -ne 1 ]; then
	log "gave up: device never became usable"
	exit 1
fi

P=$( (cd unlock && ./xperable.exe -B -U -s 0xf49880 -x -4 -6 2>&1) )
C=$(echo "$P" | grep -c 'patched successfully')
log "patched $C/2"
if [ "$C" -ne 2 ]; then
	echo "$P" | tail -5 >> "$LOG"
	log "REFUSE: patch failed"
	exit 2
fi
if ! fastboot devices 2>/dev/null | grep -q "^BH905ND69G"; then
	log "REFUSE: fastboot lost after patch"
	exit 3
fi

(cd unlock && ./xperable.exe -I "../$IMG" -1 -c boot -1) >> "$LOG" 2>&1
sleep 8
if fastboot devices 2>/dev/null | grep -q "^BH905ND69G"; then
	log "REFUSE: image rejected, still in fastboot"
	exit 4
fi
log "booted v637; capture ${SECS}s"
powershell -ExecutionPolicy Bypass -File research/read_com_once.ps1 -Seconds "$SECS" -Out "$TMP/com17_v637.log" >> "$LOG" 2>&1
log "capture done"
