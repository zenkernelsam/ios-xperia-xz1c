#!/usr/bin/env bash
# Boot v504 with host_reboot suppressed and serial supervisor running.
set -u
FASTBOOT="/d/Desktop/Git/SchoolBox/Tools/platform-tools_ADB/fastboot.exe"
IMG="/d/Desktop/Git/Patch/Xperia/research/shim-4k-v504-nohostrb-boot-gzdtb.img"
echo "waiting $(date +%H:%M:%S)"
for i in $(seq 1 120); do
    if "$FASTBOOT" devices 2>/dev/null | grep -q "BH905ND69G"; then break; fi
    sleep 10
done
"$FASTBOOT" devices 2>/dev/null | grep -q "BH905ND69G" || { echo NO_FASTBOOT; exit 1; }
powershell -ExecutionPolicy Bypass -File "D:\\Desktop\\Git\\Patch\\Xperia\\research\\com_supervisor.ps1" -Minutes 15 -Out "C:\\Users\\Cisco He\\AppData\\Local\\Temp\\com_v504.log" &
sleep 3
echo "fire $(date +%H:%M:%S)"
"$FASTBOOT" -s BH905ND69G boot "$IMG"
echo "booted $(date +%H:%M:%S)"
sleep 620
"$FASTBOOT" devices 2>&1
echo "check done $(date +%H:%M:%S)"
