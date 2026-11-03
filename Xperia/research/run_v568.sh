#!/usr/bin/env bash
# v568: post-auth GPMU2 + post-cold-reset host AGC boot; capture COM17.
set -uo pipefail
SERIAL=BH905ND69G
IMG="${1:-D:/Desktop/Git/Patch/Xperia/research/shim-4k-v568-tzptbl-boot-gzdtb.img}"
LOG="C:/Users/Cisco He/AppData/Local/Temp/com17_v568.log"
FB="C:/Android/platform-tools/fastboot.exe"
XP="D:/Desktop/Git/Patch/Xperia/unlock/xperable.exe"

"$FB" -s "$SERIAL" getvar product >/dev/null 2>&1 || { echo "REFUSE: no $SERIAL in fastboot"; exit 1; }

echo "== capture COM17"
powershell -ExecutionPolicy Bypass -File "D:/Desktop/Git/Patch/Xperia/research/read_com_once.ps1" -Seconds 150 -Out "$LOG" &
CAP=$!
sleep 2

echo "== exploit"
(cd "D:/Desktop/Git/Patch/Xperia/unlock" && ./xperable.exe -B -U -s 0xf49880 -x -4 -6) | tail -3

echo "== boot"
"$XP" -I "$IMG" -1 -c boot -1 || true

wait "$CAP"
echo "== done, log: $LOG"
grep -a "SWEET GPU\|SWEET RPM" "$LOG" | tail -60
