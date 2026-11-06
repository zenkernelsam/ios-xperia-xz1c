#!/bin/bash
# Unattended RPM probe loop: boot v644 (5 min, PON 0x06 auto-return),
# check the serial log for a successful GPU clock vote / CP, repeat.
# Stops on success or on a failed ABL patch. Never touches other devices.
set -u
cd "$(dirname "$0")/.." || exit 1
TMP="C:/Users/Cisco He/AppData/Local/Temp"
LOG="$TMP/auto_rpm_loop.log"
IMG="research/shim-4k-v644-scaler-boot-gzdtb.img"
export MSYS_NO_PATHCONV=1

log() { echo "$(date '+%F %T') $*" >> "$LOG"; }
log "rpm probe loop start"

for cycle in $(seq 1 30); do
	if ! fastboot devices 2>/dev/null | grep -q "^BH905ND69G"; then
		log "cycle $cycle: no fastboot, wait"
		sleep 30
		continue
	fi
	out=$(timeout 20 fastboot -s BH905ND69G getvar version-bootloader 2>&1)
	if ! echo "$out" | grep -q "version-bootloader:"; then
		log "cycle $cycle: fastboot endpoints wedged, wait"
		sleep 60
		continue
	fi

	P=$( (research/guarded_xperable.sh -B -U -s 0xf49880 -x -4 -6 2>&1) )
	C=$(echo "$P" | grep -c 'patched successfully')
	if [ "$C" -ne 2 ]; then
		log "cycle $cycle: patch $C/2 - stop for manual check"
		exit 2
	fi
	log "cycle $cycle: patched 2/2, boot"

	powershell -ExecutionPolicy Bypass -File research/read_com_once.ps1 \
		-Seconds 330 -Out "$TMP/rpm_cycle_$cycle.log" >/dev/null 2>&1 &
	CAP=$!
	(research/guarded_xperable.sh -I "../$IMG" -1 -c boot -1) >> "$LOG" 2>&1

	# wait for the PON 0x06 return to fastboot
	back=0
	for i in $(seq 1 84); do
		if fastboot devices 2>/dev/null | grep -q "^BH905ND69G"; then
			back=1; break
		fi
		sleep 5
	done
	wait $CAP 2>/dev/null
	if [ -s "$TMP/rpm_cycle_$cycle.log" ] && \
	   grep -q "rpm gpu clocks -> 0" "$TMP/rpm_cycle_$cycle.log"; then
		log "cycle $cycle: RPM OK (gpu clocks 0) - loop stop"
		exit 0
	fi
	if [ -s "$TMP/rpm_cycle_$cycle.log" ] && \
	   grep -q "CP LIVE\|exec SpringBoard" "$TMP/rpm_cycle_$cycle.log"; then
		log "cycle $cycle: CP LIVE / userland reached - loop stop"
		exit 0
	fi
	log "cycle $cycle: rpm still dead (back=$back)"
	sleep 60
done
log "loop exhausted"
