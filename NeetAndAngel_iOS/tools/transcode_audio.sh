#!/bin/bash
# =============================================================================
# NeetAndAngel iOS 移植 · 音频转码脚本  (ogg -> m4a / AAC-LC)
# -----------------------------------------------------------------------------
# 作用：把 TyranoScript 游戏里所有 .ogg (Ogg Vorbis) 转为同名 .m4a (AAC)。
#       引擎在 Safari/WKWebView 下会自动把 ".ogg" 请求改写为 ".m4a"
#       （见 handover 文档 §1.4），因此本脚本是 iOS 可播放音频的关键前提。
#
# 用法：
#   chmod +x tools/transcode_audio.sh
#   ./tools/transcode_audio.sh [GAME_DIR]     # GAME_DIR 默认 "game"
#
# 依赖：ffmpeg (macOS: brew install ffmpeg)
# =============================================================================
set -euo pipefail

ROOT="${1:-game}"          # 指向解包后的 game 目录（内含 data/ 与 tyrano/）
BITRATE="132k"             # AAC 码率；语音/SE 足够，可调 96k~160k
JOBS="$(sysctl -n hw.ncpu 2>/dev/null || echo 4)"

if [ ! -d "$ROOT" ]; then
  echo "[ERROR] 目录不存在: $ROOT" >&2
  exit 1
fi

if ! command -v ffmpeg >/dev/null 2>&1; then
  echo "[ERROR] 未找到 ffmpeg，请先执行: brew install ffmpeg" >&2
  exit 1
fi

OGG_COUNT="$(find "$ROOT" -type f -name '*.ogg' | wc -l | tr -d ' ')"
echo "== NeetAndAngel 音频转码 =="
echo "root      : $ROOT"
echo "ogg count : $OGG_COUNT  (预期约 2953)"
echo "bitrate   : $BITRATE  |  jobs: $JOBS"
echo "--------------------------------------------"

if [ "$OGG_COUNT" -eq 0 ]; then
  echo "[WARN] 未找到任何 .ogg，请确认 GAME_DIR 是否正确。"
  exit 0
fi

# 并行转码；已存在同名 .m4a 的会跳过（可重复运行，断点续跑）
find "$ROOT" -type f -name '*.ogg' -print0 | \
xargs -0 -P "$JOBS" -I{} bash -c '
  f="{}"
  o="${f%.ogg}.m4a"
  if [ -f "$o" ]; then
    echo "SKIP  $f"
  else
    if ffmpeg -hide_banner -loglevel error -y -i "$f" -vn -c:a aac -b:a '"$BITRATE"' -ac 2 "$o"; then
      echo "OK    $f -> $o"
    else
      echo "FAIL  $f" >&2
    fi
  fi
'

M4A_COUNT="$(find "$ROOT" -type f -name '*.m4a' | wc -l | tr -d ' ')"
echo "--------------------------------------------"
echo "m4a produced: $M4A_COUNT  (预期约 2954 = 原 2953 + 包内已有的 1)"
echo "完成。"
