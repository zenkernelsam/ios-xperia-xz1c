#!/usr/bin/env bash
# v636: long run (sweetar=300) to watch UI emerge
# restore_sec_cfg / set_cb_format probes, 20s screen hold for capture.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
PATCH="$(cd "$HERE/.." && pwd)"
IOS="$(cd "$PATCH/../../ios-xperia-xz1c" && pwd)"
FW="$PATCH/research/firmware-extract/fw-vendor"
TMP="$IOS/research/tmp"; mkdir -p "$TMP"
K="${1:?usage: make_v643.sh KERNEL_MACHO}"
ADT="$IOS/artifacts/lilac-v2-srgb.adt"
OUT="$PATCH/research/shim-4k-v643-flashprobe-boot-gzdtb.img"
PAY="$TMP/p567.bin"
CONT="$PATCH/research/shim-4k-v338-el-secvid-boot-gzdtb.img"
SHIM="$IOS/shim/out/Image.gz-dtb"
CMD='serial=3 cpus=8 keepsyms=1 -noprogress -v rd=ufsroot0 ufsrw=1 rootrw=1 sweetar=300 cs_enforcement_disable=1 amfi_get_out_of_my_way=1 launchd_unsecure_cache=1 sweetfb_direct=0 sweetfb_xf=8 sweetfb_noconsole=1 lilac_usbdbg=1 shimponly=1 sweetgpu=12 sweetgpuckl=1 sweetgpunocold=1 sweetgpuringsplit=1 sweetgpurm=1 sweetgpusid0=1 sweetgpusid=1 sweetgpucb=1 sweetgpusmmuimpl=1 sweetgpusmmuclk=1 sweetgpusvc=1 sweetgpudma=1 sweetrpmreset=1 sweetrmi4=1 sweetrmi4delay=60 sweetsample=SpringBoard,backboardd,lsd,frontboardd,iconservicesagent sweetsample_iv=10 sweetfbshot=1800 sweetfbshot_surface=1 sweetswipe=600 sweetenv=backboardd:DYLD_INSERT_LIBRARIES=/usr/lib/sweetgl.dylib,SWEETGL_TRACE=1'
python "$IOS/tools/mkpayload.py" "$K" "$ADT" "$PAY" \
  --cmdline "$CMD" \
  --blob "GPU-PM4=$FW/a530_pm4.fw" \
  --blob "GPU-PFP=$FW/a530_pfp.fw" \
  --blob "GPU-ZAP-MDT=$FW/a540_zap.mdt" \
  --blob "GPU-ZAP-SEG=$FW/a540_zap.b02" \
  --blob "GPU-GPMU=$FW/a540_gpmu.fw2"
python3 "$HERE/repack_kernel_boot.py" "$CONT" "$SHIM" "$PAY" "$OUT"
ls -la "$OUT"
