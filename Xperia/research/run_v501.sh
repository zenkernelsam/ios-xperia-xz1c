#!/usr/bin/env bash
# v501: heartbeat + remote swipe. Continuous screen capture, supervised COM,
# and three swipe requests at ~4.5/5.7/6.8 minutes after boot.
set -u
FASTBOOT="/d/Desktop/Git/SchoolBox/Tools/platform-tools_ADB/fastboot.exe"
IMG="/d/Desktop/Git/Patch/Xperia/research/shim-4k-v501-hb-boot-gzdtb.img"
WLOG="C:/Users/Cisco He/AppData/Local/Temp"
CAM=http://192.168.68.60:4747
LOG="$WLOG/com_v501.log"
echo "waiting $(date +%H:%M:%S)"
ok=0
for i in $(seq 1 120); do
    if "$FASTBOOT" devices 2>/dev/null | grep -q "BH905ND69G"; then ok=1; break; fi
    sleep 10
done
if [ "$ok" != 1 ]; then echo NO_FASTBOOT; exit 1; fi
echo "fastboot $(date +%H:%M:%S)"
( curl -m 5 -s "$CAM/override" -o /dev/null
  sleep 1
  curl -m 5 -s "$CAM/cam/1/af" -o /dev/null
  sleep 2
  curl -m 800 -s -o "$WLOG/cam_v501.mjpeg" "$CAM/video?640x480" ) &
powershell -ExecutionPolicy Bypass -File "D:\\Desktop\\Git\\Patch\\Xperia\\research\\com_supervisor.ps1" -Minutes 16 -Out "C:\\Users\\Cisco He\\AppData\\Local\\Temp\\com_v501.log" &
sleep 3
echo "firing $(date +%H:%M:%S)"
"$FASTBOOT" -s BH905ND69G boot "$IMG"
echo "booted $(date +%H:%M:%S)"
sleep 270
printf x > "$LOG.swipe"; echo "swipe trigger 1 $(date +%H:%M:%S)"
sleep 70
printf x > "$LOG.swipe"; echo "swipe trigger 2 $(date +%H:%M:%S)"
sleep 70
printf x > "$LOG.swipe"; echo "swipe trigger 3 $(date +%H:%M:%S)"
sleep 60
"$FASTBOOT" devices 2>&1
echo "script done $(date +%H:%M:%S)"
