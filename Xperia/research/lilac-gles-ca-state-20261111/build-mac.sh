#!/usr/bin/env bash
set -euo pipefail
GLES_STAGE="$(cd "$(dirname "$0")" && pwd)"
GLES_ROOT="$(cd "$GLES_STAGE/../.." && pwd)"
cd "$GLES_STAGE/sources"
set +e
SWEETGL_MESA_SOURCE="$GLES_ROOT/research/mesa" \
SWEETGL_MESA_BUILD="$GLES_ROOT/research/mesa-ios" \
    bash build.sh > "$GLES_STAGE/build.log" 2>&1
gles_rc=$?
printf '%s\n' "$gles_rc" > "$GLES_STAGE/build.rc"
exit "$gles_rc"
