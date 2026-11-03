#!/usr/bin/env bash
# Wait for fastboot, boot the 1-hour sampler-off image, keep serial capture
# running and take a 20 s screen snapshot every 10 minutes.
set -u
FASTBOOT="/d/Desktop/Git/SchoolBox/Tools/platform-tools_ADB/fastboot.exe"
IMG="/d/Desktop/Git/Patch/Xperia/research/shim-4k-v499-long-boot-gzdtb.img"
WLOG="C:/Users/Cisco He/AppData/Local/Temp"
CAM=http://192.168.68.60:4747
echo "waiting for BH905ND69G $(date +%H:%M:%S)"
ok=0
for i in $(seq 1 180); do
    if "$FASTBOOT" devices 2>/dev/null | grep -q "BH905ND69G"; then ok=1; break; fi
    sleep 10
done
if [ "$ok" != 1 ]; then echo "NO_FASTBOOT"; exit 1; fi
echo "fastboot ready $(date +%H:%M:%S)"
powershell -ExecutionPolicy Bypass -File "D:\\Desktop\\Git\\Patch\\Xperia\\research\\com_supervisor.ps1" -Minutes 66 -Out "C:\\Users\\Cisco He\\AppData\\Local\\Temp\\com_v499.log" &
sleep 3
echo "firing $(date +%H:%M:%S)"
"$FASTBOOT" -s BH905ND69G boot "$IMG"
echo "boot returned $? $(date +%H:%M:%S)"
for i in 1 2 3 4 5 6; do
    sleep 600
    echo "snapshot $i $(date +%H:%M:%S)"
    curl -m 5 -s "$CAM/override" -o /dev/null
    sleep 1
    curl -m 5 -s "$CAM/cam/1/af" -o /dev/null
    sleep 2
    curl -m 20 -s -o "$WLOG/cam_run_$i.mjpeg" "$CAM/video?1280x720"
done
echo "long run done $(date +%H:%M:%S)"
