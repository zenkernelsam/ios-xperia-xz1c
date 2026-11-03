#!/usr/bin/env bash
# Wait for lilac to return to fastboot, arm screen+serial capture, then boot one image.
set -u
FASTBOOT="/d/Desktop/Git/SchoolBox/Tools/platform-tools_ADB/fastboot.exe"
IMG="/d/Desktop/Git/Patch/Xperia/research/shim-4k-v496-trust0-boot-gzdtb.img"
WLOG="C:/Users/Cisco He/AppData/Local/Temp"
CAM=http://192.168.68.60:4747
echo "waiting for BH905ND69G $(date +%H:%M:%S)"
ok=0
for i in $(seq 1 240); do
    if "$FASTBOOT" devices 2>/dev/null | grep -q "BH905ND69G"; then ok=1; break; fi
    sleep 10
done
if [ "$ok" != 1 ]; then echo "NO_FASTBOOT"; exit 1; fi
echo "fastboot ready $(date +%H:%M:%S)"
# screen capture (DroidCam) in background
( curl -m 5 -s "$CAM/override" -o /dev/null
  sleep 1
  curl -m 5 -s "$CAM/cam/1/af" -o /dev/null
  sleep 2
  curl -m 90 -s -o "$WLOG/cam_v496b.mjpeg" "$CAM/video?1280x720" ) &
# serial capture
powershell -ExecutionPolicy Bypass -File "D:\\Desktop\\Git\\Patch\\Xperia\\research\\read_com_live.ps1" -Seconds 900 -Out "C:\\Users\\Cisco He\\AppData\\Local\\Temp\\com_v496b.log" &
sleep 3
echo "firing $(date +%H:%M:%S)"
"$FASTBOOT" -s BH905ND69G boot "$IMG"
echo "boot returned $? $(date +%H:%M:%S)"
