#!/bin/bash
# After a RPM-recovering power cycle: flash the gl5 root (migration enabled,
# Setup skipped) and boot v645 for a two-hour migration/LS run.
# Run manually; stops on any USB problem instead of retrying blindly.
set -u
cd "$(dirname "$0")/.." || exit 1
TMP="C:/Users/Cisco He/AppData/Local/Temp"
LOG="$TMP/post_rpm_gl5.log"
SIMG="D:/Desktop/Git/ios-xperia-xz1c/research/ipsw-x/ios16-root-lilac-gl5.simg"
IMG="research/shim-4k-v645-longmig-boot-gzdtb.img"
export MSYS_NO_PATHCONV=1
log() { echo "$(date '+%F %T') $*" >> "$LOG"; }

if [ ! -s "$SIMG" ]; then echo "missing $SIMG"; exit 1; fi
fastboot devices 2>/dev/null | grep -q "^BH905ND69G" || { echo "no fastboot"; exit 2; }

log "flash gl5 start"
fastboot -s BH905ND69G flash userdata "$SIMG" >> "$LOG" 2>&1
rc=$?
log "flash rc=$rc"
if [ "$rc" -ne 0 ]; then echo "flash failed"; exit 3; fi

sleep 5
if ! timeout 20 fastboot -s BH905ND69G getvar version-bootloader 2>&1 | grep -q "version-bootloader:"; then
	log "USB wedged after flash - needs a physical replug"
	echo "wedged"
	exit 4
fi

P=$( (research/guarded_xperable.sh -B -U -s 0xf49880 -x -4 -6 2>&1) )
C=$(echo "$P" | grep -c 'patched successfully')
log "patch $C/2"
if [ "$C" -ne 2 ]; then echo "patch failed"; exit 5; fi

(research/guarded_xperable.sh -I "../$IMG" -1 -c boot -1) >> "$LOG" 2>&1
log "v645 booted; 2h capture running"
powershell -ExecutionPolicy Bypass -File research/read_com_once.ps1 \
	-Seconds 7200 -Out "$TMP/com17_v645.log" >> "$LOG" 2>&1
log "v645 capture done"
