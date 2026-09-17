#!/bin/bash
# =============================================================================
# WitchOnTheHolyNight iOS · 冒烟：大小写敏感文件系统（复现 iOS 的归档扫描失效）
# -----------------------------------------------------------------------------
# 作者：Qoder（AI 协作），需求方：ciscohe
# 变更：初版 —— 为「iOS 真机上找不到 startup.tjs」这个 bug 做可自动化的回归冒烟。
#
# 为什么需要它（真机踩到的坑）
# --------------------------
#   iOS 文件系统**大小写敏感**，而引擎的 storage 名会被规范化为小写。
#   AutoMountXP3 用规范化后的（小写）路径去 opendir 找兄弟 xp3：
#     AutoMountXP3: nativeParent=/private/var/mobile/.../documents/applications/...
#     AutoMountXP3: opendir failed for: ...
#   → 一个归档都没挂载 → 启动报 “Cannot find storage startup.tjs”。
#   macOS 默认大小写**不**敏感，所以本机怎么跑都发现不了。
#
# 做法：造一个**大小写敏感的磁盘映像**，把带资源的 macOS App 拷进去运行。
#   此时 App 内资源所在的路径链就是大小写敏感的 —— 等价于 iOS 的失效条件。
#   · 修复前：会以 Cannot find storage startup.tjs 失败
#   · 修复后（补丁 0010）：日志出现「[won] 大小写敏感文件系统：改用原始父目录」，
#     且启动成功、出现首帧。
#
# 用法
#   ./tools/smoke_case_sensitive.sh                 # 自动找带资源的 macOS App
#   ./tools/smoke_case_sensitive.sh --app <x.app>   # 指定 App
#   ./tools/smoke_case_sensitive.sh --keep          # 保留磁盘映像便于排查
# 退出码：0 = 通过；1 = 失败
# =============================================================================
set -uo pipefail
# 允许非 -e：要把断言跑完再汇总，而不是第一条失败就退出。

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT_DIR="$ROOT/dist/smoke"
LOG_PATH="$HOME/Library/Containers/com.local.witchontheholynight/Data/Documents/WitchOnTheHolyNight-debug.log"
MOUNT="/tmp/won_casesens"
DMG="/tmp/won_casesens.dmg"
APP=""
KEEP="no"

while [ $# -gt 0 ]; do
  case "$1" in
    --app) shift; [ $# -gt 0 ] || { echo '--app 需要一个路径' >&2; exit 2; }; APP="$1" ;;
    --keep) KEEP="yes" ;;
    *) printf '未知参数：%s（可用 --app / --keep）\n' "$1" >&2; exit 2 ;;
  esac
  shift
done

if [ -z "$APP" ]; then
  APP="$(ls -d "$ROOT"/app/build/macos/Build/Products/Release/*.app 2>/dev/null | head -1)"
fi
[ -n "$APP" ] && [ -d "$APP" ] || { echo "找不到 macOS App（先跑 ./tools/build_app.sh macos release --with-game）" >&2; exit 2; }

# 必须是**带资源**的包，否则这条冒烟没有意义
if ! ls "$APP"/Contents/Resources/*.xp3 >/dev/null 2>&1; then
  echo "这个 App 不带资源（找不到 Contents/Resources/*.xp3）—— 请用 --with-game 构建后再跑。" >&2
  exit 2
fi

PASS=0; FAIL=0
ok()  { PASS=$((PASS + 1)); printf '  \033[32m✓\033[0m %s\n' "$1"; }
bad() { FAIL=$((FAIL + 1)); printf '  \033[31m✗\033[0m %s\n' "$1"; }
step(){ printf '\n\033[1m==> %s\033[0m\n' "$*"; }

cleanup() {
  pkill -x "$(basename "$APP" .app)" >/dev/null 2>&1 || true
  # ★ 归还日志（实测踩到的坑）：本冒烟跑的是“大小写敏感卷”这个**注定失败**的场景，
  #   如果把自己的日志留在共用位置，用户随后打开日志文件（或 App 面板）会看到
  #   “启动状态=失败”，误以为 macOS 也坏了。（已真实发生过一次）
  #   所以：把本次记录归档到 dist/smoke/，再把用户原本的日志换回去。
  if [ -f "$LOG_PATH" ]; then
    mkdir -p "$OUT_DIR"
    mv -f "$LOG_PATH" "$OUT_DIR/smoke_case_sensitive.log" 2>/dev/null || true
  fi
  if [ -f "$LOG_PATH.caseprev" ]; then
    mv -f "$LOG_PATH.caseprev" "$LOG_PATH" 2>/dev/null || true
  fi
  if [ "$KEEP" = "no" ]; then
    hdiutil detach "$MOUNT" >/dev/null 2>&1 || true
    rm -f "$DMG"
  else
    printf '(保留磁盘映像：%s，挂载点 %s)\n' "$DMG" "$MOUNT"
  fi
}
trap cleanup EXIT

mkdir -p "$OUT_DIR"

step '造一个大小写敏感的磁盘映像'
hdiutil detach "$MOUNT" >/dev/null 2>&1 || true
rm -f "$DMG"; mkdir -p "$MOUNT"
hdiutil create -quiet -size 3000m -fs 'Case-sensitive APFS' -volname WONCS "$DMG" \
  || hdiutil create -quiet -size 3000m -fs 'Case-sensitive HFS+' -volname WONCS "$DMG" \
  || { bad '创建大小写敏感映像失败'; exit 1; }
hdiutil attach -quiet -mountpoint "$MOUNT" "$DMG" || { bad '挂载失败'; exit 1; }
ok "已挂载大小写敏感卷：$MOUNT"

step '把带资源的 App 拷进去（约 1 GiB，请稍等）'
ditto "$APP" "$MOUNT/$(basename "$APP")" || { bad '拷贝失败（磁盘映像空间不足？）'; exit 1; }
APP="$MOUNT/$(basename "$APP")"
ok "已就位：$(basename "$APP")"

step '运行（关键：此时资源路径是大小写敏感的，等价于 iOS）'
if [ -f "$LOG_PATH" ]; then mv "$LOG_PATH" "$LOG_PATH.caseprev" 2>/dev/null || true; fi
pkill -x "$(basename "$APP" .app)" >/dev/null 2>&1 || true
sleep 2
open -n "$APP" || { bad 'open 失败'; exit 1; }
sleep "${WAIT_SECONDS:-90}"

step '断言'
if [ -f "$LOG_PATH" ]; then
  # 注意：引擎日志里的中文在日志文件里是乱码（编码问题），断言必须用 ASCII 标记 ——
  # 之前用中文串 grep 导致本条误报为失败（实测踩到）。
  grep -q 'StorageImpl: \[won\]' "$LOG_PATH" \
    && ok '命中了补丁 0010 的大小写纠正分支' \
    || bad '没有看到 StorageImpl: [won] 的日志 —— 补丁 0010 可能没编进去'
  grep -q '启动状态=成功' "$LOG_PATH" \
    && ok '引擎启动状态=成功' || bad '引擎未启动成功（仍可能在 Cannot find storage startup.tjs）'
  grep -q 'Cannot find storage startup.tjs' "$LOG_PATH" \
    && bad '出现了 Cannot find storage startup.tjs（归档没挂上 —— 正是这条冒烟要抓的回归）' \
    || ok '没有出现 Cannot find storage startup.tjs'
  grep -q '【首帧】' "$LOG_PATH" && ok '已出首帧（渲染真的跑起来了）' || bad '没有首帧'
else
  bad "没有日志文件：$LOG_PATH"
fi

printf '\n\033[1m结果：%d 通过，%d 失败\033[0m\n' "$PASS" "$FAIL"
[ "$FAIL" -eq 0 ] || exit 1
