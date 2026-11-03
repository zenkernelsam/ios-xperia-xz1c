#!/usr/bin/env bash
# v539: secure-SMMU page tables (TZ PTBL_SIZE/PTBL_INIT) before the
# restore_sec_cfg / set_cb_format probes, 20s screen hold for capture.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
PATCH="$(cd "$HERE/.." && pwd)"
IOS="$(cd "$PATCH/../../ios-xperia-xz1c" && pwd)"
FW="$PATCH/research/firmware-extract/fw-vendor"
TMP="$IOS/research/tmp"; mkdir -p "$TMP"
K="${1:?usage: make_v539.sh KERNEL_MACHO}"
ADT="$IOS/artifacts/lilac-v2.adt"
OUT="$PATCH/research/shim-4k-v539-tzptbl-boot-gzdtb.img"
PAY="$TMP/p539.bin"
CONT="$PATCH/research/shim-4k-v338-el-secvid-boot-gzdtb.img"
SHIM="$IOS/shim/out/Image.gz-dtb"
CMD='serial=3 cpus=8 keepsyms=1 -noprogress -v rd=ufsroot0 ufsrw=1 rootrw=1 sweetar=120 sweetfb_direct=0 sweetfb_noconsole=0 lilac_usbdbg=1 shimgpu=1 shimkgsl=1 shimcp=1 shimgpmu=1 shimcfg=1 shimtsb=1 shimtzhold=1 shimcphold=1'
python "$IOS/tools/mkpayload.py" "$K" "$ADT" "$PAY" \
  --cmdline "$CMD" \
  --blob "GPU-PM4=$FW/a530_pm4.fw" \
  --blob "GPU-PFP=$FW/a530_pfp.fw" \
  --blob "GPU-ZAP-MDT=$FW/a540_zap.mdt" \
  --blob "GPU-ZAP-SEG=$FW/a540_zap.b02" \
  --blob "GPU-GPMU=$FW/a540_gpmu.fw2"
python3 "$HERE/repack_kernel_boot.py" "$CONT" "$SHIM" "$PAY" "$OUT"
ls -la "$OUT"
