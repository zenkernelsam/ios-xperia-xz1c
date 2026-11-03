#!/usr/bin/env bash
# v591: warm-handoff record probe test. Includes a valid dummy 40B
# GPU-HANDOFF blob (version=1, flags=7, chip=0x05040001, pm4/pfp=0) and
# sweetgpuhandoff=1; the probe must print "handoff ok" and the normal
# cold-boot path must be unaffected.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
PATCH="$(cd "$HERE/.." && pwd)"
IOS="$(cd "$PATCH/../../ios-xperia-xz1c" && pwd)"
FW="$PATCH/research/firmware-extract/fw-vendor"
TMP="$IOS/research/tmp"; mkdir -p "$TMP"
K="${1:?usage: make_v591.sh KERNEL_MACHO}"
ADT="$IOS/artifacts/lilac-v2.adt"
OUT="$PATCH/research/shim-4k-v591-handoff-validate-boot-gzdtb.img"
PAY="$TMP/p588.bin"
CONT="$PATCH/research/shim-4k-v338-el-secvid-boot-gzdtb.img"
SHIM="$IOS/shim/out/Image.gz-dtb"
HO="$HERE/handoff-dummy.bin"
CMD='serial=3 cpus=8 keepsyms=1 -noprogress -v rd=ufsroot0 ufsrw=1 rootrw=1 sweetar=120 sweetfb_direct=0 sweetfb_noconsole=0 lilac_usbdbg=1 shimponly=1 sweetgpu=12 sweetgpuckl=1 sweetgpuhandoff=1 sweetgpunocold=1 sweetgpuringsplit=1 sweetgpusid0=1 sweetgpusid=1 sweetgpucb=1'
python - "$HO" <<'PY'
import struct, sys
# version, flags(non-secure|fw-init|quiesced), chip, mode, pm4, pfp, reserved
h = struct.pack('<IIIIQQQ', 1, 7, 0x05040001, 1, 0, 0, 0)
assert len(h) == 40
open(sys.argv[1], 'wb').write(h)
PY
python "$IOS/tools/mkpayload.py" "$K" "$ADT" "$PAY" \
  --cmdline "$CMD" \
  --blob "GPU-PM4=$FW/a530_pm4.fw" \
  --blob "GPU-PFP=$FW/a530_pfp.fw" \
  --blob "GPU-ZAP-MDT=$FW/a540_zap.mdt" \
  --blob "GPU-ZAP-SEG=$FW/a540_zap.b02" \
  --blob "GPU-GPMU=$FW/a540_gpmu.fw2" \
  --blob "GPU-HANDOFF=$HO"
python3 "$HERE/repack_kernel_boot.py" "$CONT" "$SHIM" "$PAY" "$OUT"
ls -la "$OUT"
