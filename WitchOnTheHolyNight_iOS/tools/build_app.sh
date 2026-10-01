#!/bin/bash
# =============================================================================
# WitchOnTheHolyNight iOS · 构建 App（macOS 本地验证 / iOS 出包前置）
# -----------------------------------------------------------------------------
# 作者：Qoder（AI 协作），需求方：ciscohe
# 变更：初版 —— 把「引擎产物怎么进到 App 里」这一步单独拎出来。
#
# 为什么必须按平台分开处理
# ----------------------
#   · **macOS**：引擎是动态库。构建完之后还要三步，少一步就起不来：
#       1) 把 libengine_api.dylib 拷进 X.app/Contents/Frameworks/
#       2) `install_name_tool -id @executable_path/../Frameworks/...`
#          —— 否则 dylib 里记的还是构建目录的绝对路径，换台机器就找不到
#       3) 带 entitlements 重新 ad-hoc 签名（Flutter 产物本身是签过的，
#          插入新 dylib 会让签名失效 → App 直接拒绝启动）
#   · **iOS**：引擎是**静态库**，已经被 CocoaPods 链进主可执行文件，
#     这一步只需要 `flutter build ios --no-codesign` 出未签名的 Runner.app。
#
# 两个平台都支持 `--with-game`：把 1 GiB 资源放进包内（对应 IPA 的 full 形态）。
# macOS 放 `Contents/Resources/game`，iOS 放 `Runner.app/game` —— 两处都已写进
# lib/game_root.dart 的候选路径，所以同一份代码两端都能找到。
#
# 用法
#   ./tools/build_app.sh macos [debug|release] [--with-game]
#   ./tools/build_app.sh ios   [release]       [--with-game]
# =============================================================================
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
APP_DIR="$ROOT/app"
ENGINE_DIR="${ENGINE_DIR:-$ROOT/_ref/KrKr2-Next}"
# 资源来源：默认就用本仓库里那份「汉化高压」目录
GAME_SRC="${GAME_SRC:-$ROOT/【KRKR】【汉化高压】魔法使之夜}"

PLATFORM="${1:-}"
shift || true
BUILD_TYPE="release"
WITH_GAME="no"
for arg in "$@"; do
  case "$arg" in
    debug|release) BUILD_TYPE="$arg" ;;
    --with-game) WITH_GAME="yes" ;;
    *) printf '未知参数：%s\n' "$arg" >&2; exit 1 ;;
  esac
done

log() { printf '\033[1m==> %s\033[0m\n' "$*"; }
die() { printf '\033[31m[ERROR] %s\033[0m\n' "$*" >&2; exit 1; }

case "$PLATFORM" in
  macos|ios) ;;
  *) die "用法：$0 <macos|ios> [debug|release] [--with-game]" ;;
esac

# 本机 xcode-select 指向 CommandLineTools：所有 Xcode 相关命令都要显式指定
export DEVELOPER_DIR="${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}"
FLUTTER="${FLUTTER_BIN:-$(command -v flutter)}"
[ -x "$FLUTTER" ] || die "找不到 flutter，请确认它在 PATH 里"

log "平台=${PLATFORM} 类型=${BUILD_TYPE} 随包资源=${WITH_GAME}"

if [ "$PLATFORM" = "macos" ]; then
  DYLIB="$ENGINE_DIR/out/macos/$BUILD_TYPE/bridge/engine_api/libengine_api.dylib"
  [ -f "$DYLIB" ] || die "找不到引擎动态库：$DYLIB
请先执行：./tools/build_engine.sh macos $BUILD_TYPE"

  log "flutter build macos --$BUILD_TYPE"
  ( cd "$APP_DIR" && "$FLUTTER" build macos "--$BUILD_TYPE" )

  APP_BUNDLE="$APP_DIR/build/macos/Build/Products/$(printf '%s' "${BUILD_TYPE:0:1}" | tr '[:lower:]' '[:upper:]')${BUILD_TYPE:1}/witchontheholynight.app"
  [ -d "$APP_BUNDLE" ] || APP_BUNDLE="$(find "$APP_DIR/build/macos" -maxdepth 4 -name "*.app" -type d | head -1)"
  [ -n "$APP_BUNDLE" ] && [ -d "$APP_BUNDLE" ] || die "找不到 Flutter macOS 产物"

  log "拷贝引擎动态库进包"
  FRAMEWORKS="$APP_BUNDLE/Contents/Frameworks"
  mkdir -p "$FRAMEWORKS"
  cp -f "$DYLIB" "$FRAMEWORKS/libengine_api.dylib"
  install_name_tool -id "@executable_path/../Frameworks/libengine_api.dylib" \
    "$FRAMEWORKS/libengine_api.dylib" 2>/dev/null || true

  if [ "$WITH_GAME" = "yes" ]; then
    [ -d "$GAME_SRC" ] || die "找不到资源目录：$GAME_SRC"
    log "拷游戏资源进包（约 1 GiB，请稍等）"
    # ★ 布局很关键（实测踩坑，花了一小时定位）：
    #   引擎的 AutoMountXP3 只扫**工程目录的父目录**里的 *.xp3
    #   （core/base/impl/StorageImpl.cpp:1523-1545），并且跳过与工程目录同名的那个。
    #   所以布局必须是：
    #     Contents/Resources/game/    ← 工程目录：松散脚本/字体/偏好/plugin
    #     Contents/Resources/*.xp3    ← 归档放**同级**
    #   把 xp3 放在 game/ 里面的话一个都不会挂载，表现为启动报
    #   “Cannot find storage startup.tjs”（因为 startup.tjs 就在 data.xp3 里）。
    mkdir -p "$APP_BUNDLE/Contents/Resources/game"
    rsync -a --exclude '*.xp3' \
      --exclude '模拟器/' --exclude '*.apk' --exclude '*.exe' \
      --exclude '.DS_Store' --exclude 'Thumbs.db' --exclude 'desktop.ini' "$GAME_SRC"/ "$APP_BUNDLE/Contents/Resources/game/"
    XP3_COUNT=0
    for _f in "$GAME_SRC"/*.xp3; do
      [ -f "$_f" ] || continue
      cp -p "$_f" "$APP_BUNDLE/Contents/Resources/"
      XP3_COUNT=$((XP3_COUNT + 1))
    done
    [ "$XP3_COUNT" -gt 0 ] || die "资源目录里没有任何 *.xp3 —— 布局不对，引擎不会挂载任何归档"
    log "  已放 ${XP3_COUNT} 个 xp3 到工程目录同级（引擎只从那里挂载）"
  fi

  # 插入了新 dylib / 新资源 → 原签名失效，必须重签
  ENTITLEMENTS="$APP_DIR/macos/Runner/Release.entitlements"
  [ "$BUILD_TYPE" = "debug" ] && ENTITLEMENTS="$APP_DIR/macos/Runner/DebugProfile.entitlements"
  log "ad-hoc 重签名（entitlements=${ENTITLEMENTS##*/}）"
  codesign --force --deep --sign - --entitlements "$ENTITLEMENTS" "$APP_BUNDLE" 2>&1 | tail -3 || \
    log "警告：codesign 返回非零（本地开发通常仍可运行）"

  log "完成。启动方式："
  printf '    open "%s"\n' "$APP_BUNDLE"
  printf '    或前台运行看日志： "%s/Contents/MacOS/witchontheholynight"\n' "$APP_BUNDLE"
else
  PLUGIN_LIBS="$ENGINE_DIR/bridge/flutter_engine_bridge/ios/Libs"
  [ -f "$PLUGIN_LIBS/libengine_project.a" ] && [ -f "$PLUGIN_LIBS/libengine_vendors.a" ] || die "缺少 iOS 引擎静态库（${PLUGIN_LIBS}）
请先执行：./tools/build_engine.sh ios $BUILD_TYPE"

  log "flutter pub get"
  ( cd "$APP_DIR" && "$FLUTTER" pub get )

  # ★ 不走 `flutter build ios`（连 --config-only 也会跑“要不要 Development Team”的签名
  # 检查，直接判失败；实测：它其实已经把 Xcode 编完了，只是之后的检查把它判死 ——
  # 典型的误导性报错）。
  # 正解：交给 **xcodebuild**。Flutter 的 iOS 工程里本来就有 Run Script 阶段调
  # `flutter assemble` 编 Dart（这就是 Flutter 的标准集成方式），
  # 而 `flutter pub get` 已经生成了 Generated.xcconfig，所以 xcodebuild 能独立编出完整 App。
  log "pod install"
  ( cd "$APP_DIR/ios" && pod install ) || die "pod install 失败"

  xc_config="Release"
  [ "$BUILD_TYPE" = "debug" ] && xc_config="Debug"
  # 构建戳（P1-2）：让日志第一行就能认出包里的代码批次 —— 排查
  # 「跑的是不是新包」不再靠猜。机制：DART_DEFINES 会作为环境变量
  # 传到 Flutter 的 Run Script 阶段（flutter assemble 读它），格式是
  # base64(key=value) 逗号拼接；Dart 侧用 String.fromEnvironment 读。
  WON_BUILD_STAMP="$(git -C "$ROOT" rev-parse --short HEAD 2>/dev/null || echo nogit)-$(date +%y%m%d%H%M)"
  DART_DEFINES_B64="$(printf 'WON_BUILD_STAMP=%s' "$WON_BUILD_STAMP" | base64)"
  log "构建戳 WON_BUILD_STAMP=$WON_BUILD_STAMP"

  log "xcodebuild（CODE_SIGNING_ALLOWED=NO，产出未签名 Runner.app）"
  # 注意：xcodebuild 可能返回非 0，但产物其实已经生成 —— 实测踩到过
  # （例如它对未签名包仍报 code-signing 相关警告/错误码）。
  # 所以这里**以产物为准**：只要 Runner.app 存在就继续，只把返回码记进日志。
  ( cd "$APP_DIR/ios" && xcodebuild \
      DART_DEFINES="$DART_DEFINES_B64" \
      -workspace Runner.xcworkspace -scheme Runner \
      -configuration "$xc_config" -sdk iphoneos \
      -derivedDataPath build/ios_dd \
      CODE_SIGNING_ALLOWED=NO CODE_SIGNING_REQUIRED=NO CODE_SIGN_IDENTITY="" \
      build )
  xc_rc=$?
  [ "$xc_rc" -eq 0 ] || printf '\033[33m==> xcodebuild 返回 %s（以产物为准，继续）\033[0m\n' "$xc_rc"

  APP_BUNDLE="$APP_DIR/ios/build/ios_dd/Build/Products/${xc_config}-iphoneos/Runner.app"
  [ -d "$APP_BUNDLE" ] || die "找不到 iOS 产物：$APP_BUNDLE"

  if [ "$WITH_GAME" = "yes" ]; then
    [ -d "$GAME_SRC" ] || die "找不到资源目录：$GAME_SRC"
    log "把资源拷进包内（full 形态；lite 形态请勿使用本参数）"
    # 布局与 macOS 同理（引擎只从工程目录的父目录挂载 xp3）：
    #   Runner.app/game/       ← 工程目录（松散脚本/字体/偏好/plugin）
    #   Runner.app/*.xp3       ← 归档放包根（工程目录的同级）
    rm -rf "$APP_BUNDLE/game"
    mkdir -p "$APP_BUNDLE/game"
    rsync -a --exclude '*.xp3' \
      --exclude '模拟器/' --exclude '*.apk' --exclude '*.exe' \
      --exclude '.DS_Store' --exclude 'Thumbs.db' --exclude 'desktop.ini' "$GAME_SRC"/ "$APP_BUNDLE/game/"
    XP3_COUNT=0
    for _f in "$GAME_SRC"/*.xp3; do
      [ -f "$_f" ] || continue
      cp -p "$_f" "$APP_BUNDLE/"
      XP3_COUNT=$((XP3_COUNT + 1))
    done
    [ "$XP3_COUNT" -gt 0 ] || die "资源目录里没有任何 *.xp3 —— 布局不对，引擎不会挂载任何归档"
    log "  已放 ${XP3_COUNT} 个 xp3 到包根（工程目录同级）"
  fi

  log "完成。产物：$APP_BUNDLE"
  echo "    打包 IPA：./tools/build_ipa.sh --full / --lite / --both"
fi
