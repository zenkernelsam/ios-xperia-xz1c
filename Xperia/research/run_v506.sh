#!/usr/bin/env bash
# v506: swipe every supervisor attach (keeps the guest active).
set -u
FASTBOOT="/d/Desktop/Git/SchoolBox/Tools/platform-tools_ADB/fastboot.exe"
IMG="/d/Desktop/Git/Patch/Xperia/research/shim-4k-v506-activity-boot-gzdtb.img"
LOG="C:/Users/Cisco He/AppData/Local/Temp/com_v506.log"
echo "waiting $(date +%H:%M:%S)"
for i in $(seq 1 120); do
    if "$FASTBOOT" devices 2>/dev/null | grep -q "BH905ND69G"; then break; fi
    sleep 10
done
"$FASTBOOT" devices 2>/dev/null | grep -q "BH905ND69G" || { echo NO_FASTBOOT; exit 1; }
printf x > "$LOG.swipe"
powershell -ExecutionPolicy Bypass -File "D:\\Desktop\\Git\\Patch\\Xperia\\research\\com_supervisor.ps1" -Minutes 20 -Out "C:\\Users\\Cisco He\\AppData\\Local\\Temp\\com_v506.log" &
sleep 3
echo "fire $(date +%H:%M:%S)"
"$FASTBOOT" -s BH905ND69G boot "$IMG"
echo "booted $(date +%H:%M:%S)"
sleep 700
"$FASTBOOT" devices 2>&1
echo "check done $(date +%H:%M:%S)"
