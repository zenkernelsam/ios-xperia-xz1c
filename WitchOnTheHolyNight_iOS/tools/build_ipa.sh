#!/bin/bash
# =============================================================================
# WitchOnTheHolyNight iOS · 打包未签名 IPA（full / lite 双形态）
# -----------------------------------------------------------------------------
# 作者：Qoder（AI 协作），需求方：ciscohe
# 变更：初版 —— 结构对齐 NeetAndAngel_iOS/tools/build_ipa.sh，并按本工程调整。
#
# 两种形态（同一份二进制、同一个 Bundle Identifier → 系统认成同一个 App）
# ---------------------------------------------------------------------
#   --full   资源随包（Runner.app/game/，约 1 GiB）：导入即玩；
#            首次启动时面板里可「迁移资源到 Documents」。
#   --lite   不含资源：包小、出包快 —— **日常 debug 构建就用这个**，
#            资源一次性拷进 App 的 Documents（Files App 里可见）。
#
#   为什么两个形态要是同一个 App：覆盖安装才不会新建数据容器、
#   也才不会把 Documents 里的资源与存档弄丢。
#
#   为什么必须提供迁移：覆盖安装会**整体替换 App 包**，包内那份 game/ 会随
#   旧包消失。真正能跨更新活下来的只有 Documents。所以「趁还装着 full 包」时
#   把资源迁出去，之后才能安全换 lite 包。
#
# 用法
#   ./tools/build_ipa.sh --full
#   ./tools/build_ipa.sh --lite
#   ./tools/build_ipa.sh --both
#   ./tools/build_ipa.sh --lite --build-number 5   # 强制触发覆盖升级
#   ./tools/build_ipa.sh --lite --no-bump
# =============================================================================
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# 默认产物路径：build_app.sh ios 现在用 xcodebuild 出包，落在 ios/build/ios_dd 下。
# 找不到就自动搜（兼容旧路径 build/ios/iphoneos 与 Debug 配置），避免脚本之间路径漂移。
APP="$ROOT/app/ios/build/ios_dd/Build/Products/Release-iphoneos/Runner.app"
if [ ! -d "$APP" ]; then
  APP="$(find "$ROOT/app/ios/build" "$ROOT/app/build/ios" -maxdepth 5 -name "Runner.app" -type d 2>/dev/null | head -1)"
fi
DIST="$ROOT/dist"
WORK="$DIST/_payload"
VERSION_FILE="$ROOT/tools/version.txt"
GAME_SRC="${GAME_SRC:-$ROOT/【KRKR】【汉化高压】魔法使之夜}"

MODE=""
BUILD_NUMBER=""
RELEASE_VERSION=""
BUMP="yes"

log() { printf '\033[1m==> %s\033[0m\n' "$*"; }
die() { printf '\033[31m[ERROR] %s\033[0m\n' "$*" >&2; exit 1; }

# --- 自检：变量后不得紧跟非 ASCII 字符 -----------------------------------------
# 中文提示在本脚本里非常多，而 `$VAR中文` 这种写法会让 bash 把多字节字符当成
# 变量名的一部分，直接报 unbound variable。（NeetAndAngel 在同款脚本上踩过两次。）
# 用 awk 单进程完成，刻意不用管道：`grep | grep | head` 在未命中时首个 grep 返回 1，
# 配合 pipefail 会把「自检通过」判成失败（实测踩到过）。
BAD_VAR="$(awk '
  /^[[:space:]]*#/ { next }
  /\$[A-Za-z_][A-Za-z0-9_]*[^ -~]/ { print FNR ": " $0; n++; if (n >= 3) exit }
' "${BASH_SOURCE[0]}")"
[ -z "$BAD_VAR" ] || die "本脚本存在「变量后紧跟非 ASCII 字符」，必须写成花括号形式：
${BAD_VAR}"

while [ $# -gt 0 ]; do
  case "$1" in
    --full|--lite|--both) MODE="$1" ;;
    --build-number) shift; [ $# -gt 0 ] || die "--build-number 需要一个数值"; BUILD_NUMBER="$1" ;;
    --build-number=*) BUILD_NUMBER="${1#*=}" ;;
    --no-bump) BUMP="no" ;;
    *) die "未知参数：$1（可用：--full / --lite / --both / --build-number N / --no-bump）" ;;
  esac
  shift
done
[ -n "$MODE" ] || die "必须指定形态：--full / --lite / --both"

[ -d "$APP" ] || die "找不到构建产物：$APP
请先执行：./tools/build_app.sh ios release"

# --- 版本号（唯一来源 tools/version.txt）---------------------------------------
if [ ! -f "$VERSION_FILE" ]; then
  printf '1.0.0\n' > "$VERSION_FILE"
  log "已创建版本号文件：$VERSION_FILE"
fi
RELEASE_VERSION="$(tr -d '[:space:]' < "$VERSION_FILE")"
case "$RELEASE_VERSION" in
  [0-9]*.[0-9]*.[0-9]*) ;;
  *) die "版本号格式非法：${RELEASE_VERSION}（应为 X.Y.Z）" ;;
esac
log "本次版本号：${RELEASE_VERSION}"

# --- 防呆：产物必须比源码新 -----------------------------------------------------
# 为什么查：flutter build 失败时上一次的 Runner.app 会原地留着，不检查就会用
# 旧产物打出一个「体积正常、其实没更新」的假包。
# 基准取 App.framework/App（Dart 产物）而不是主可执行文件：Dart 改动只重新生成
# App.framework，用主程序当基准会误报。
APP_MARK="$APP/Frameworks/App.framework/App"
[ -f "$APP_MARK" ] || APP_MARK="$APP/Runner"
STALE="$(find "$ROOT/app/lib" "$ROOT/app/ios/Runner" "$ROOT/app/pubspec.yaml" \
        -type f -newer "$APP_MARK" 2>/dev/null | head -1)"
[ -z "$STALE" ] || die "构建产物比源码旧，说明上次构建并未成功：
  比产物更新的文件：${STALE}
请重新执行：./tools/build_app.sh ios release"

# --- 产物校验：arm64 + 未签名 ---------------------------------------------------
ARCH="$(lipo -info "$APP/Runner" 2>/dev/null | sed 's/.*: //')"
[ "$ARCH" = "arm64" ] || die "可执行文件架构异常（期望 arm64，实际：${ARCH}）。
真机只接受 arm64；出现 x86_64 通常是误用了模拟器构建产物。"
log "架构校验通过：${ARCH}"

if codesign -dv "$APP" >/dev/null 2>&1; then
  die "产物已带签名。未签名 IPA 才能交给 SideStore/LiveContainer 处理，
带签名包导入后会闪退。请用 --no-codesign 构建。"
fi
log "签名校验通过：确认未签名"

pack() {
  local label="$1" include_game="$2"
  local base="WitchOnTheHolyNight"
  local out_name="${base}_${RELEASE_VERSION}.ipa"
  [ "$include_game" = "no" ] && out_name="${base}-lite_${RELEASE_VERSION}.ipa"
  local ipa="$DIST/${out_name}"

  log "组装 Payload（${label}）"
  rm -rf "$WORK"
  mkdir -p "$WORK/Payload"

  if [ "$include_game" = "yes" ]; then
    # ditto 保留符号链接/权限/扩展属性（含 Framework 的 bundle 用 cp -R 会坏链接）
    ditto "$APP" "$WORK/Payload/Runner.app"
    [ -d "$GAME_SRC" ] || die "找不到资源目录：${GAME_SRC}（可用 GAME_SRC 环境变量指定）"
    log "拷入游戏资源（约 1 GiB，这一步最慢）"
    # ★ 布局至关重要（实测踩坑，花了一小时定位）：引擎的 AutoMountXP3 只扫
    #   **工程目录的父目录**里的 *.xp3（core/base/impl/StorageImpl.cpp:1523-1545），
    #   并跳过与工程目录同名的归档。所以：
    #     Runner.app/game/   ← 工程目录：松散脚本/字体/偏好/plugin
    #     Runner.app/*.xp3   ← 归档放**包根**（工程目录的同级）
    #   若把 xp3 与松散文件一起塞进 game/，一个归档都不会被挂载，
    #   表现为启动报 Cannot find storage startup.tjs（它就在 data.xp3 里）。
    local dest="$WORK/Payload/Runner.app"
    rm -rf "$dest/game"
    rm -f "$dest"/*.xp3
    mkdir -p "$dest/game"
    rsync -a --exclude '*.xp3' \
      --exclude '模拟器/' --exclude '*.apk' --exclude '*.exe' \
      --exclude '.DS_Store' --exclude 'Thumbs.db' --exclude 'desktop.ini' "$GAME_SRC"/ "$dest/game/"
    local xp3_n=0
    for _f in "$GAME_SRC"/*.xp3; do
      [ -f "$_f" ] || continue
      cp -p "$_f" "$dest/"
      xp3_n=$((xp3_n + 1))
    done
    [ "$xp3_n" -gt 0 ] || die "资源目录里没有任何 *.xp3 —— 布局不对，引擎不会挂载任何归档"
    log "  已放 ${xp3_n} 个 xp3 到包根（工程目录同级）"
  else
    rsync -a "$APP/" "$WORK/Payload/Runner.app/"
    # 双保险：精简包绝不能夹带资源（game/ 与包根的 xp3 都要清）
    rm -rf "$WORK/Payload/Runner.app/game"
    rm -f "$WORK/Payload/Runner.app"/*.xp3
  fi

  rm -f "$ipa"

  # 未签名产物改 Info.plist 不会破坏签名，所以版本号在这里写
  local plist="$WORK/Payload/Runner.app/Info.plist"
  [ -f "$plist" ] || die "Payload 里找不到 Info.plist：${plist}"
  plutil -replace CFBundleShortVersionString -string "$RELEASE_VERSION" "$plist" \
    || die "写入 CFBundleShortVersionString 失败"
  if [ -n "$BUILD_NUMBER" ]; then
    plutil -replace CFBundleVersion -string "$BUILD_NUMBER" "$plist" \
      || die "写入 CFBundleVersion 失败"
    log "build number 已设为 ${BUILD_NUMBER}"
  else
    plutil -replace CFBundleVersion -string "$RELEASE_VERSION" "$plist" \
      || die "写入 CFBundleVersion 失败"
    log "版本号 ${RELEASE_VERSION}（build 与版本号一致）"
  fi

  # 1 GiB 资源早已是压缩数据，deflate 只烧 CPU 不换体积 → zip -0（仅存储）
  log "压缩为 IPA（${label}）"
  ( cd "$WORK" && zip -q -0 -r "$ipa" Payload )

  # 打包后自检。注意：先把清单落盘再匹配，不要写 `unzip -l | grep -q`：
  # 本脚本开了 pipefail，grep -q 命中即退出会让 unzip 收到 SIGPIPE 并非零退出，
  # 于是「文件明明存在」被误报成缺少（实测踩到过）。
  local listing="$WORK/ipa_listing.txt"
  unzip -l "$ipa" > "$listing"
  local count
  count="$(tail -1 "$listing" | awk '{print $2}')"

  grep -qE 'Payload/Runner\.app/Info\.plist$' "$listing" \
    || die "IPA 结构异常：缺少 Payload/Runner.app/Info.plist"
  if [ "$include_game" = "yes" ]; then
    # 注意布局（实测踩坑）：xp3 必须在**工程目录(game/)的同级**，也就是包根
    # Runner.app/ 下，因为引擎的 AutoMountXP3 只扫工程目录的父目录
    # （core/base/impl/StorageImpl.cpp:1523-1545）。松散脚本仍在工程目录里。
    grep -qE 'Payload/Runner\.app/data\.xp3$' "$listing" \
      || die "完整版缺少 Runner.app/data.xp3（xp3 必须放工程目录同级，否则引擎不会挂载）"
    grep -qE 'Payload/Runner\.app/game/xp3filter\.tjs$' "$listing" \
      || die "完整版缺少 game/xp3filter.tjs（包外滤镜文件要在工程目录里）"
  else
    grep -qE 'Payload/Runner\.app/game/' "$listing" && die "精简版意外包含了 game/ 资源"
    grep -qE 'Payload/Runner\.app/[^/]*\.xp3$' "$listing" && die "精简版意外包含了 xp3 归档"
  fi

  printf '    %s\n    条目数 %s / 体积 %s\n' "$ipa" "$count" "$(du -h "$ipa" | cut -f1)"
  # 打印身份：两个形态必须是同一个 App（同包名），否则 LiveContainer 会把
  # 精简包当成另一个 App 重新安装，从而丢掉数据容器。
  printf '    标识 %s  版本 %s  构建号 %s\n' \
    "$(plutil -extract CFBundleIdentifier raw -o - "$plist")" \
    "$(plutil -extract CFBundleShortVersionString raw -o - "$plist")" \
    "$(plutil -extract CFBundleVersion raw -o - "$plist")"

  if [ "$BUMP" = "yes" ]; then
    local previous="$RELEASE_VERSION" next
    next="$(printf '%s' "$RELEASE_VERSION" | awk -F. '{printf "%s.%s.%d", $1, $2, $3+1}')"
    printf '%s\n' "$next" > "$VERSION_FILE"
    RELEASE_VERSION="$next"
    log "版本号已递增：${previous} → ${next}（下次打包生效）"
  fi
}

mkdir -p "$DIST"
case "$MODE" in
  --full) pack "完整版·含资源" yes ;;
  --lite) pack "精简版·不含资源" no ;;
  --both) pack "完整版·含资源" yes; pack "精简版·不含资源" no ;;
esac

rm -rf "$WORK"
log "完成。产物目录：${DIST}"
ls -lh "$DIST"/*.ipa
