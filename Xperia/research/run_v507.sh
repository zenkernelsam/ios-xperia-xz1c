#!/usr/bin/env bash
# v507: touch driver disabled; check whether the ~5-9 min reset disappears.
set -u
FASTBOOT="/d/Desktop/Git/SchoolBox/Tools/platform-tools_ADB/fastboot.exe"
IMG="/d/Desktop/Git/Patch/Xperia/research/shim-4k-v507-notouch-boot-gzdtb.img"
echo "waiting $(date +%H:%M:%S)"
for i in $(seq 1 120); do
    if "$FASTBOOT" devices 2>/dev/null | grep -q "BH905ND69G"; then break; fi
    sleep 10
done
"$FASTBOOT" devices 2>/dev/null | grep -q "BH905ND69G" || { echo NO_FASTBOOT; exit 1; }
powershell -ExecutionPolicy Bypass -File "D:\\Desktop\\Git\\Patch\\Xperia\\research\\com_supervisor.ps1" -Minutes 16 -Out "C:\\Users\\Cisco He\\AppData\\Local\\Temp\\com_v507.log" &
sleep 3
echo "fire $(date +%H:%M:%S)"
"$FASTBOOT" -s BH905ND69G boot "$IMG"
echo "booted $(date +%H:%M:%S)"
sleep 700
"$FASTBOOT" devices 2>&1
echo "check done $(date +%H:%M:%S)"
