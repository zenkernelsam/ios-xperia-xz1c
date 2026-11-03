#!/usr/bin/env bash
# Boot A (v503, read/write postmortem cell) then Boot B to read its marks.
set -u
FASTBOOT="/d/Desktop/Git/SchoolBox/Tools/platform-tools_ADB/fastboot.exe"
IMG="/d/Desktop/Git/Patch/Xperia/research/shim-4k-v503-pm2-boot-gzdtb.img"
LOG="C:/Users/Cisco He/AppData/Local/Temp/com_v503.log"
waitfb() {
    for i in $(seq 1 120); do
        if "$FASTBOOT" devices 2>/dev/null | grep -q "BH905ND69G"; then return 0; fi
        sleep 10
    done
    return 1
}
waitfb || { echo NO_FASTBOOT; exit 1; }
echo "A fire $(date +%H:%M:%S)"
"$FASTBOOT" -s BH905ND69G boot "$IMG" || exit 1
echo "A booted $(date +%H:%M:%S)"
waitfb || { echo "A never returned"; exit 1; }
echo "A returned $(date +%H:%M:%S)"
powershell -ExecutionPolicy Bypass -File "D:\\Desktop\\Git\\Patch\\Xperia\\research\\read_com_live.ps1" -Seconds 200 -Out "C:\\Users\\Cisco He\\AppData\\Local\\Temp\\com_v503.log" &
sleep 3
echo "B fire $(date +%H:%M:%S)"
"$FASTBOOT" -s BH905ND69G boot "$IMG"
echo "B booted $(date +%H:%M:%S)"
sleep 165
echo "done $(date +%H:%M:%S)"
