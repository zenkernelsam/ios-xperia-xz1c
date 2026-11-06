#!/bin/bash
# Safety lock around xperable (which cannot select a device by serial):
# refuse unless fastboot lists exactly BH905ND69G and libusb sees exactly
# one 0fce:0dde, whose serial (when readable) is BH905ND69G.
# usage: guarded_xperable.sh <xperable args...>
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
PATCH="$(cd "$HERE/.." && pwd)"
EXPECT=BH905ND69G

lines=$(fastboot devices 2>/dev/null | awk 'NF {print $1}')
nfb=$(printf '%s\n' "$lines" | grep -c . || true)
if [ "$nfb" -ne 1 ] || [ "$lines" != "$EXPECT" ]; then
	echo "REFUSE: fastboot set=[$lines] (need exactly $EXPECT)" >&2
	exit 10
fi

sn=$(python - "$EXPECT" <<'PY'
import sys
import libusb_package, usb.core, usb.util, usb.backend.libusb1 as L
expect = sys.argv[1]
b = L.get_backend(find_library=libusb_package.find_library)
devs = [d for d in usb.core.find(find_all=True, backend=b)
        if d.idVendor == 0x0fce and d.idProduct == 0x0dde]
if len(devs) != 1:
    print('COUNT=%d' % len(devs))
    sys.exit(0)
try:
    print(usb.util.get_string(devs[0], devs[0].iSerialNumber))
except Exception:
    print('UNREADABLE')
PY
)
case "$sn" in
COUNT=*)
	echo "REFUSE: libusb sees $sn fastboot devices" >&2
	exit 11
	;;
UNREADABLE)
	# one device only, fastboot already confirmed the serial
	;;
"$EXPECT")
	;;
*)
	echo "REFUSE: libusb serial=$sn" >&2
	exit 12
	;;
esac

cd "$PATCH/unlock" || exit 13
exec ./xperable.exe "$@"
