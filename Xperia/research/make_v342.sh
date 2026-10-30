#!/usr/bin/env bash
# Build the v342 ring-split boot image from a Mac-built kernel.
# usage: bash research/make_v342.sh /path/to/kernel.development.sweet
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"          # .../Patch/Xperia/research
PATCH="$(cd "$HERE/.." && pwd)"                # .../Patch/Xperia
IOS="$(cd "$PATCH/../../ios-xperia-xz1c" && pwd)" # .../ios-xperia-xz1c
FW="$PATCH/research/firmware-extract/fw-vendor"
TMP="$IOS/research/tmp"
mkdir -p "$TMP"

K="${1:?usage: make_v342.sh KERNEL_MACHO}"
ADT="$IOS/artifacts/lilac-v2.adt"   # base ADT (== v340 embedded ADT minus GPU entries)
OUT="$PATCH/research/shim-4k-v342-ringsplit-nozap-boot-gzdtb.img"
PAY="$TMP/p341.bin"
CONT="$PATCH/research/shim-4k-v338-el-secvid-boot-gzdtb.img"
SHIM="$IOS/shim/out/Image.gz-dtb"

CMD='serial=3 cpus=1 keepsyms=1 -noprogress -v rd=ufsroot0 unentitled_ios_sim_launch=1 ufsrw=1 rootrw=1 sweetfb_direct=2 sweetfb_noconsole=0 sweetar=180 sweetgpu=10 sweetgpupause=120 sweetgpmu=1 sweetgpmu2=0 sweetgpuresume=1 sweetgpugva=1 lilac_usbdbg=1 sweetgpustop=1 sweetgpuringsplit=1 sweetgpunozap=1'

python3 "$IOS/tools/mkpayload.py" "$K" "$ADT" "$PAY" \
  --cmdline "$CMD" \
  --blob "GPU-PM4=$FW/a530_pm4.fw" \
  --blob "GPU-PFP=$FW/a530_pfp.fw" \
  --blob "GPU-ZAP-MDT=$FW/a540_zap.mdt" \
  --blob "GPU-ZAP-SEG=$FW/a540_zap.b02" \
  --blob "GPU-GPMU=$FW/a540_gpmu.fw2"

python3 "$HERE/repack_kernel_boot.py" "$CONT" "$SHIM" "$PAY" "$OUT"
ls -la "$OUT"
