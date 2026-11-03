#!/usr/bin/env bash
# One-shot supervised GPU shim test: exploit -> camera -> boot image -> classify
# the CPRES colour screen. Usage: run_gpu_test.sh <boot-gzdtb.img> [seconds]
set -euo pipefail
IMG="${1:?usage: run_gpu_test.sh IMG [seconds]}"
SECS="${2:-125}"
SERIAL=BH905ND69G
CAM=http://192.168.68.60:4747
XP="D:/Desktop/Git/Patch/Xperia/unlock/xperable.exe"
FB="C:/Android/platform-tools/fastboot.exe"
TMP="${TEMP:-C:/Users/Cisco He/AppData/Local/Temp}"
OUT="$TMP/gpu-test-$(date +%H%M%S)"
mkdir -p "$OUT"

"$FB" -s "$SERIAL" getvar product >/dev/null 2>&1 || { echo "REFUSE: no BH905ND69G in fastboot"; exit 1; }

echo "== exploit"
(cd "D:/Desktop/Git/Patch/Xperia/unlock" && ./xperable.exe -B -U -s 0xf49880 -x -4 -6)

echo "== camera session + AF"
curl -m 5 -s "$CAM/override" || true
sleep 1
curl -m 5 -s "$CAM/cam/1/af" || true
sleep 2

echo "== stream ${SECS}s in background"
curl -m "$SECS" -s -o "$OUT/stream.mjpeg" "$CAM/video?1280x720" &
CURL_PID=$!
sleep 1

echo "== boot"
"$XP" -I "$IMG" -1 -c boot -1 || true

wait "$CURL_PID" || true
echo "== frames -> $OUT"
python - "$OUT" <<'PY'
import sys
from pathlib import Path
from PIL import Image
out = Path(sys.argv[1])
d = (out / "stream.mjpeg").read_bytes()
frames, i = [], 0
while True:
    a = d.find(b"\xff\xd8", i)
    if a < 0: break
    b = d.find(b"\xff\xd9", a)
    if b < 0: break
    frames.append(d[a:b+2]); i = b + 2
print("frames", len(frames))
if not frames:
    raise SystemExit("no frames")
last = frames[-12:]
for k, fr in enumerate(last):
    (out / f"last{k:02d}.jpg").write_bytes(fr)
# dominant colour of the centre region of the final frame
im = Image.open(out / "last11.jpg").convert("RGB")
w, h = im.size
c = im.crop((w // 4, h // 4, 3 * w // 4, 3 * h // 4)).resize((1, 1), Image.LANCZOS).getpixel((0, 0))
print("centre RGB", c)
r, g, b = c
if g > 80 and g > r + 40 and g > b + 40:
    print("RESULT: GREEN (CP mi=1, RPTR hit 9)")
elif r > 80 and r > g + 40 and r > b + 40:
    print("RESULT: RED (CP mi=0)")
elif b > 80 and b > r + 40 and b > g + 40:
    print("RESULT: BLUE (CP mi=0; BGR-encoded red)")
else:
    print("RESULT: other / no colour hold captured")
PY
echo "artifacts: $OUT"
