#!/usr/bin/env bash
#
# 从游戏自带图标生成 iOS App 图标集。
#
# 为什么需要脚本而不是手工改几张图
# --------------------------------
# 1. **iOS 图标不能带 alpha 通道**：系统会套自己的圆角遮罩，透明像素会被
#    判为不合规（App Store 直接拒，部分工具侧显示也异常）。而游戏自带的
#    game/data/icon.png 是一张带透明圆角的 RGBA 图，必须先压底再缩放。
# 2. 图标集要 15 个文件（20@1x 一直到 1024@1x），手改容易漏。
#
# 用法
#   tools/make_app_icons.sh                  # 默认底色
#   tools/make_app_icons.sh 0xFFF0E0         # 指定压底色
#
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SOURCE="$ROOT/game/data/icon.png"
ICONSET="$ROOT/app/ios/Runner/Assets.xcassets/AppIcon.appiconset"
BACKGROUND="${1:-0xFFF0E0}"

if [ ! -f "$SOURCE" ]; then
  echo "[ERROR] 找不到源图: $SOURCE" >&2
  exit 1
fi
if [ ! -d "$ICONSET" ]; then
  echo "[ERROR] 找不到图标集目录: $ICONSET" >&2
  exit 1
fi
command -v ffmpeg >/dev/null || { echo "[ERROR] 需要 ffmpeg" >&2; exit 1; }

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

# 压底：把透明像素合成到指定底色上，并强制转成没有 alpha 的 rgb24。
# 底色取源图左右边缘那种浅暖色——透明区正好在四个圆角，与画面背景接近才自然。
# 注意 `-frames:v 1`：lavfi 的 color 源是**无限帧流**，不加这一条 overlay
# 会一直产出帧，image2 muxer 会报 "Cannot write more than one file with the
# same name"（第一次踩到就是这里）。
ffmpeg -v error -y -i "$SOURCE" -f lavfi -i "color=c=$BACKGROUND:s=400x400" \
  -filter_complex "[1:v][0:v]overlay,format=rgb24" -frames:v 1 "$WORK/master.png"

echo "源图    : $SOURCE"
echo "压底色  : $BACKGROUND → $WORK/master.png"
echo

# 尺寸表：文件名 像素。120 出现两次是正常的（40x40@3x 与 60x60@2x 同像素）。
SIZES=(
  "Icon-App-20x20@1x.png 20"
  "Icon-App-20x20@2x.png 40"
  "Icon-App-20x20@3x.png 60"
  "Icon-App-29x29@1x.png 29"
  "Icon-App-29x29@2x.png 58"
  "Icon-App-29x29@3x.png 87"
  "Icon-App-40x40@1x.png 40"
  "Icon-App-40x40@2x.png 80"
  "Icon-App-40x40@3x.png 120"
  "Icon-App-60x60@2x.png 120"
  "Icon-App-60x60@3x.png 180"
  "Icon-App-76x76@1x.png 76"
  "Icon-App-76x76@2x.png 152"
  "Icon-App-83.5x83.5@2x.png 167"
  "Icon-App-1024x1024@1x.png 1024"
)

for entry in "${SIZES[@]}"; do
  name="${entry%% *}"
  pixels="${entry##* }"
  # 1024 是唯一需要**放大**的（源图只有 400px），放大后加一道轻度锐化，
  # 否则在 App Store 那种大尺寸展示下会显得发糊。
  if [ "$pixels" -gt 400 ]; then
    filter="scale=${pixels}:${pixels}:flags=lanczos,unsharp=5:5:0.6:5:5:0.0"
    note="（放大，已锐化）"
  else
    filter="scale=${pixels}:${pixels}:flags=lanczos"
    note=""
  fi
  ffmpeg -v error -y -i "$WORK/master.png" -vf "$filter,format=rgb24" -frames:v 1 "$ICONSET/$name"
  printf "  %-30s %4spx  %6s bytes %s\n" "$name" "$pixels" "$(stat -f%z "$ICONSET/$name")" "$note"
done

echo
echo "完成。校验：下面每一项都应为 RGB（不带 alpha）"
for entry in "${SIZES[@]}"; do
  name="${entry%% *}"
  printf "  %-30s %s\n" "$name" "$(file -b "$ICONSET/$name" | cut -d, -f1,2)"
done
