#!/usr/bin/env bash
# v493: post-zap A540 startup with SID0->CB0 non-secure identity map,
# GPMU on, CP MEM_WRITE/NOP fetch test (level 15).
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
PATCH="$(cd "$HERE/.." && pwd)"
IOS="$(cd "$PATCH/../../ios-xperia-xz1c" && pwd)"
FW="$PATCH/research/firmware-extract/fw-vendor"
TMP="$IOS/research/tmp"; mkdir -p "$TMP"
K="${1:?usage: make_v508.sh KERNEL_MACHO}"
ADT="$IOS/artifacts/lilac-v2.adt"
OUT="$PATCH/research/shim-4k-v508-trustpre-boot-gzdtb.img"
PAY="$TMP/p508.bin"
CONT="$PATCH/research/shim-4k-v338-el-secvid-boot-gzdtb.img"
SHIM="$IOS/shim/out/Image.gz-dtb"
CMD='serial=3 cpus=8 keepsyms=1 -noprogress -v rd=ufsroot0 ufsrw=1 rootrw=1 sweetar=1800 sweetfb_direct=0 sweetfb_noconsole=0 lilac_usbdbg=1 sweetrmi4=1 sweetrmi4delay=15 sweetrmi4scan=1 sweetgpu=15 sweetgpusid0=1 sweetgpu_norb=1 sweetgputrustpre=1 sweetgpustop=1'
python "$IOS/tools/mkpayload.py" "$K" "$ADT" "$PAY" \
  --cmdline "$CMD" \
  --blob "GPU-PM4=$FW/a530_pm4.fw" \
  --blob "GPU-PFP=$FW/a530_pfp.fw" \
  --blob "GPU-ZAP-MDT=$FW/a540_zap.mdt" \
  --blob "GPU-ZAP-SEG=$FW/a540_zap.b02" \
  --blob "GPU-GPMU=$FW/a540_gpmu.fw2"
python3 "$HERE/repack_kernel_boot.py" "$CONT" "$SHIM" "$PAY" "$OUT"
ls -la "$OUT"
