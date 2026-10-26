#!/bin/bash
# Grab one still from DroidCam and close immediately.
# Method A: single-frame endpoint (works when the server is idle).
# Method B: open the MJPEG stream for <=6s and extract the first JPEG
#           (works when the browser viewer is closed; DroidCam serves one
#           client only and otherwise returns "DroidCam busy").
# usage: grab_stream.sh OUT
set -u
OUT="${1:-/tmp/frame.jpg}"
WOUT=$(cygpath -w "$OUT" 2>/dev/null || echo "$OUT")
rm -f "$OUT"

# Method A: single frame, short timeout.
curl -s -m 5 -o "$WOUT" "http://192.168.68.57:4747/cam/1/frame.jpg" || true
sz=$(stat -c %s "$OUT" 2>/dev/null || echo 0)
if [ "$sz" -gt 1000 ]; then
	echo "frame.jpg ok $sz"
	exit 0
fi

# Method B: MJPEG stream, extract first complete JPEG.
BIN="${OUT}.mjpeg"
WBIN=$(cygpath -w "$BIN" 2>/dev/null || echo "$BIN")
rm -f "$BIN"
curl -s -m 6 -o "$WBIN" "http://192.168.68.57:4747/video?1280x720" || true
if [ ! -s "$BIN" ]; then
	echo "stream empty"
	exit 1
fi
python - "$WBIN" "$WOUT" <<'PY'
import sys
b, o = sys.argv[1], sys.argv[2]
d = open(b, 'rb').read()
s = d.find(b'\xff\xd8')
e = d.find(b'\xff\xd9', s + 2) if s >= 0 else -1
if s >= 0 and e > s:
    open(o, 'wb').write(d[s:e + 2])
    print('stream ok', e - s + 2)
else:
    print('no jpeg', len(d))
    sys.exit(1)
PY
rc=$?
rm -f "$BIN"
exit $rc
