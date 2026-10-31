#!/usr/bin/env bash
# v415: kernel-side post-SPMI skip + TRUST read; shim powers GPU only (shimponly).
# usage: bash research/make_v415.sh /path/to/kernel.development.sweet
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
PATCH="$(cd "$HERE/.." && pwd)"
IOS="$(cd "$PATCH/../../ios-xperia-xz1c" && pwd)"
FW="$PATCH/research/firmware-extract/fw-vendor"
TMP="$IOS/research/tmp"
mkdir -p "$TMP"

K="${1:?usage: make_v415.sh KERNEL_MACHO}"
ADT="$IOS/artifacts/lilac-v2.adt"
OUT="$PATCH/research/shim-4k-v423-tsbwin-boot-gzdtb.img"
PAY="$TMP/p423.bin"
CONT="$PATCH/research/shim-4k-v338-el-secvid-boot-gzdtb.img"
SHIM="$IOS/shim/out/Image.gz-dtb"

CMD='serial=3 cpus=1 keepsyms=1 -noprogress -v rd=ufsroot0 ufsrw=1 rootrw=1 sweetar=180 sweetgpu=10 sweetfb_direct=0 sweetfb_noconsole=0 sweetgpusmmudump=1 sweetgpmu=1 sweetgpmu2=1 sweetgpugva=1 sweetgpustop=1 sweetgpunosmmureinit=1 sweetgpunocold=1 sweetgpuv2=0 sweetgpurm=1 sweetgpupause=180 lilac_usbdbg=1 sweetgpunospmi=1 sweetgpuresume=1 shimponly=1 sweetgputsb=1'

python "$IOS/tools/mkpayload.py" "$K" "$ADT" "$PAY" \
  --cmdline "$CMD" \
  --blob "GPU-PM4=$FW/a530_pm4.fw" \
  --blob "GPU-PFP=$FW/a530_pfp.fw" \
  --blob "GPU-ZAP-MDT=$FW/a540_zap.mdt" \
  --blob "GPU-ZAP-SEG=$FW/a540_zap.b02" \
  --blob "GPU-GPMU=$FW/a540_gpmu.fw2"

python3 "$HERE/repack_kernel_boot.py" "$CONT" "$SHIM" "$PAY" "$OUT"
ls -la "$OUT"
