#!/usr/bin/env bash
# Wait for the v522 auto-reset, record the screen, then fire v523 (shim SID dump).
set -u
FASTBOOT="/d/Desktop/Git/SchoolBox/Tools/platform-tools_ADB/fastboot.exe"
IMG="/d/Desktop/Git/Patch/Xperia/research/shim-4k-v523-siddump-boot-gzdtb.img"
CAM=http://192.168.68.60:4747
OUT="C:/Users/Cisco He/AppData/Local/Temp/cam_v523.mjpeg"
echo "waiting $(date +%H:%M:%S)"
for i in $(seq 1 180); do
    if "$FASTBOOT" devices 2>/dev/null | grep -q "BH905ND69G"; then break; fi
    sleep 5
done
"$FASTBOOT" devices 2>/dev/null | grep -q "BH905ND69G" || { echo NO_FASTBOOT; exit 1; }
echo "fastboot $(date +%H:%M:%S)"
( curl -m 5 -s "$CAM/override" -o /dev/null
  sleep 1
  curl -m 5 -s "$CAM/cam/1/af" -o /dev/null
  sleep 2
  curl -m 40 -s -o "$OUT" "$CAM/video?1280x720" ) &
sleep 3
echo "fire $(date +%H:%M:%S)"
"$FASTBOOT" -s BH905ND69G boot "$IMG"
echo "booted $(date +%H:%M:%S)"
sleep 45
echo "done $(date +%H:%M:%S)"
