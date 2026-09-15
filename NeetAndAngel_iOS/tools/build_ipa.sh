#!/bin/bash
# =============================================================================
# NeetAndAngel iOS · 打包未签名 IPA
# -----------------------------------------------------------------------------
# 交接文档 §8 的步骤，做了三点加固：
#   1. 打包前先验产物：必须存在、必须是 arm64、必须确实「未签名」。
#      未签名的 IPA 才能交给 SideStore/LiveContainer 处理签名；如果这一步
#      混进了带签名的包，真机上会直接闪退且原因很难看出来。
#   2. 用 ditto 而不是 cp -R 拷贝 .app：ditto 会保留符号链接、权限与扩展属性，
#      cp -R 在含 Framework 的 bundle 上可能破坏 links。
#   3. 大体积资源用 zip -0（仅存储、不压缩）：webm/ogg/m4a/png 早已是压缩数据，
#      deflate 只会白烧几分钟 CPU 换不到体积收益；store 模式的 zip 一样是
#      LiveContainer/SideStore 能正常读取的标准 zip。
#
# 用法
#   ./tools/build_ipa.sh                          # 完整 IPA（含 game/，约 6.2GB）
#   ./tools/build_ipa.sh --lite                   # 精简 IPA（不含 game/，约 18MB）
#   ./tools/build_ipa.sh --both                   # 两个都出
#   ./tools/build_ipa.sh --lite --build-number 2  # 同时把 build number 改成 2
#
# 关于 --build-number（装到 LiveContainer / SideStore 时很关键）：
#   完整包与精简包的 CFBundleIdentifier 完全相同，因此属于**同一个 App**，
#   安装时会走「覆盖」而不是「全新安装」。但两者默认的 CFBundleVersion 也
#   相同（同一个构建产物），部分安装器会把「同包名 + 同版本」当成无事可做而
#   跳过。每次出更新包时递增 build number，就能稳定地触发覆盖升级。
#   因为产物是**未签名**的，后改写 Info.plist 不会破坏签名，
#   所以可以在打包阶段直接改写，不必为此重新跑一次构建。
# =============================================================================
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
APP="$ROOT/app/build/ios/iphoneos/Runner.app"
DIST="$ROOT/dist"
WORK="$DIST/_payload"

MODE="--full"
BUILD_NUMBER=""

log() { printf '\033[1m==> %s\033[0m\n' "$*"; }
die() { printf '\033[31m[ERROR] %s\033[0m\n' "$*" >&2; exit 1; }

while [ $# -gt 0 ]; do
  case "$1" in
    --full | --lite | --both) MODE="$1" ;;
    --build-number)
      shift
      [ $# -gt 0 ] || die "--build-number 需要一个数值"
      BUILD_NUMBER="$1"
      ;;
    --build-number=*) BUILD_NUMBER="${1#*=}" ;;
    *) die "未知参数：$1（可用：--full / --lite / --both / --build-number N）" ;;
  esac
  shift
done

[ -d "$APP" ] || die "找不到构建产物：$APP
请先在 app/ 下执行：flutter build ios --release --no-codesign"

# --- 防呆：产物必须比源码新 -------------------------------------------------
# 为什么必须查：flutter build 失败时，上一次的 Runner.app 会原地留着，
# 本脚本若不检查就会用**旧产物**打出一个看起来成功、实际是废品的 IPA
# （现场踩过：build 报错，但 IPA 照常生成、体积也正常，极具欺骗性）。
#
# 比较基准必须是 **App.framework/App** 而不是主程序 Runner：
# Dart 代码的变更只会重新生成 App.framework，Runner（iOS 原生壳）只有在
# 原生代码变动时才更新。拿 Runner 当基准会误报（实测拦下过一次正常打包）。
APP_MARK="$APP/Frameworks/App.framework/App"
[ -f "$APP_MARK" ] || APP_MARK="$APP/Runner"
STALE="$(find "$ROOT/app/lib" "$ROOT/app/ios/Runner" "$ROOT/app/tool" \
        "$ROOT/app/pubspec.yaml" -type f -newer "$APP_MARK" 2>/dev/null | head -1)"
[ -z "$STALE" ] || die "构建产物比源码旧，说明上次构建并未成功：
  比产物更新的文件：$STALE
请重新执行：cd app && flutter build ios --release --no-codesign"
log "新鲜度校验通过：产物比源码新"

# --- 打包前验证 -------------------------------------------------------------
ARCH="$(lipo -info "$APP/Runner" 2>/dev/null | sed 's/.*: //')"
[ "$ARCH" = "arm64" ] || die "可执行文件架构异常（期望 arm64，实际：$ARCH）。
真机只接受 arm64；出现 x86_64 通常说明误用了模拟器构建产物。"
log "架构校验通过：$ARCH"

if codesign -dv "$APP" >/dev/null 2>&1; then
  die "产物已带签名。未签名 IPA 才能交给 SideStore/LiveContainer 处理，
带签名包导入后会闪退。请改用：flutter build ios --release --no-codesign"
fi
log "签名校验通过：确认未签名"

APP_SIZE="$(du -sh "$APP" | cut -f1)"
log "产物体积：$APP_SIZE"

mkdir -p "$DIST"

pack() {
  local label="$1" ipa="$2" exclude_game="$3"

  log "组装 Payload（${label}）"
  rm -rf "$WORK"
  mkdir -p "$WORK/Payload"
  if [ "$exclude_game" = "yes" ]; then
    # 排除随包资源：仅用 rsync 的 exclude，不碰原始构建产物。
    rsync -a --exclude 'game' "$APP/" "$WORK/Payload/Runner.app/"
  else
    # ditto 保留符号链接 / 权限 / 扩展属性。
    ditto "$APP" "$WORK/Payload/Runner.app"
  fi

  rm -f "$ipa"

  # 可选：改写 build number，让安装器把这次安装识别为「新版本 → 覆盖升级」。
  # 产物未签名，改 Info.plist 不会破坏任何签名。
  local plist="$WORK/Payload/Runner.app/Info.plist"
  [ -f "$plist" ] || die "Payload 里找不到 Info.plist：$plist"
  if [ -n "$BUILD_NUMBER" ]; then
    plutil -replace CFBundleVersion -string "$BUILD_NUMBER" "$plist" \
      || die "写入 CFBundleVersion 失败"
    log "build number 已设为 $BUILD_NUMBER"
  fi

  log "压缩为 IPA（${label}）"
  ( cd "$WORK" && zip -q -0 -r "$ipa" Payload )

  # 打包后自检。
  #
  # 注意：这里先把清单落盘再匹配，绝不能写成 `unzip -l "$ipa" | grep -q ...`。
  # 因为本脚本开了 set -o pipefail，而 grep -q 命中首个结果就立刻退出，
  # unzip 会收到 SIGPIPE 并以非零码结束，pipefail 于是把整条流水线判为失败：
  # 一个明明存在的文件会被报成 “缺少 Info.plist”。（实测踩到过。）
  local listing="$WORK/ipa_listing.txt"
  unzip -l "$ipa" > "$listing"
  local count
  count="$(tail -1 "$listing" | awk '{print $2}')"

  grep -qE 'Payload/Runner\.app/Info\.plist$' "$listing" \
    || die "IPA 结构异常：缺少 Payload/Runner.app/Info.plist"
  if [ "$exclude_game" = "yes" ]; then
    if grep -qE 'Payload/Runner\.app/game/' "$listing"; then
      die "精简版意外包含了 game/ 资源"
    fi
  else
    grep -qE 'Payload/Runner\.app/game/index\.html$' "$listing" \
      || die "完整版缺少 game/index.html，资源未随包"
  fi

  printf '    %s\n    条目数 %s / 体积 %s\n' "$ipa" "$count" "$(du -h "$ipa" | cut -f1)"
  # 打印身份信息：这两份 IPA 必须是同一个 App（同包名），
  # 否则 LiveContainer 会把精简包当成另一个 App 而重新安装、丢掉数据容器。
  printf '    标识 %s  版本 %s  构建号 %s\n' \
    "$(plutil -extract CFBundleIdentifier raw -o - "$plist")" \
    "$(plutil -extract CFBundleShortVersionString raw -o - "$plist")" \
    "$(plutil -extract CFBundleVersion raw -o - "$plist")"
}

case "$MODE" in
  --full) pack "完整版·含 game/ 资源" "$DIST/NeetAndAngel.ipa" no ;;
  --lite) pack "精简版·资源放 Documents" "$DIST/NeetAndAngel-lite.ipa" yes ;;
  --both)
    pack "完整版·含 game/ 资源" "$DIST/NeetAndAngel.ipa" no
    pack "精简版·资源放 Documents" "$DIST/NeetAndAngel-lite.ipa" yes
    ;;
  *) die "未知参数：$MODE（可用：--full / --lite / --both）" ;;
esac

rm -rf "$WORK"
log "完成。产物目录：$DIST"
ls -lh "$DIST"/*.ipa
