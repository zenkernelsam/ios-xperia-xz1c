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

# 版本号唯一来源：tools/version.txt（形如 1.0.1）。
# 每次成功打完一个 IPA 就自动把 patch 位 +1，所以：
#   · 不需要手工记当前版本；
#   · 「先全量、后精简」两次打包天然得到 1.0.1 → 1.0.2，
#     精简包版本天然高于全量包，安装器就会认成升级（这正是想要的）。
# --version 可临时指定，--no-bump 可打完不递增。
VERSION_FILE="$ROOT/tools/version.txt"
BUMP_VERSION="yes"
RELEASE_VERSION=""

log() { printf '\033[1m==> %s\033[0m\n' "$*"; }
die() { printf '\033[31m[ERROR] %s\033[0m\n' "$*" >&2; exit 1; }

# --- 自检：变量后不得紧跟非 ASCII 字符 -----------------------------------------
# 中文提示在本脚本里很常见，而“美元变量名紧跟多字节字符”这种写法会让 bash
# 把那些字节当成变量名的一部分，直接报 unbound variable。
# 本脚本已经因此抦过两次，其中两处还是旧代码里一直没走到的错误分支，随时可能炸。
#
# 用 awk 单进程完成，刻意不用管道：写成 `grep | grep | head` 时，
# “没有命中”会让首个 grep 返回 1，配合 set -o pipefail 直接把脚本判为失败——
# 也就是自检在“通过”时会杀掉自己（已实测踩到）。
BAD_VAR="$(awk '
  /^[[:space:]]*#/ { next }
  /\$[A-Za-z_][A-Za-z0-9_]*[^ -~]/ { print FNR ": " $0; n++; if (n >= 3) exit }
' "${BASH_SOURCE[0]}")"
[ -z "$BAD_VAR" ] || die "本脚本存在「变量后紧跟非 ASCII 字符」，必须写成花括号形式：
$BAD_VAR"

while [ $# -gt 0 ]; do
  case "$1" in
    --full | --lite | --both) MODE="$1" ;;
    --build-number)
      shift
      [ $# -gt 0 ] || die "--build-number 需要一个数值"
      BUILD_NUMBER="$1"
      ;;
    --build-number=*) BUILD_NUMBER="${1#*=}" ;;
    --version) shift; RELEASE_VERSION="${1:-}" ;;
    --version=*) RELEASE_VERSION="${1#*=}" ;;
    --no-bump) BUMP_VERSION="no" ;;
    *) die "未知参数：$1（可用：--full / --lite / --both / --build-number N）" ;;
  esac
  shift
done

[ -d "$APP" ] || die "找不到构建产物：$APP
请先在 app/ 下执行：flutter build ios --release --no-codesign"

# --- 解析本次版本号 ---------------------------------------------------------
if [ -z "$RELEASE_VERSION" ]; then
  [ -f "$VERSION_FILE" ] || die "找不到版本号文件：$VERSION_FILE"
  RELEASE_VERSION="$(tr -d '[:space:]' < "$VERSION_FILE")"
fi
# 必须是 X.Y.Z 三段数字，否则后面写进 Info.plist 会得到非法版本号。
case "$RELEASE_VERSION" in
  [0-9]*.[0-9]*.[0-9]*) ;;
  *) die "版本号格式非法：${RELEASE_VERSION}（应为 X.Y.Z，例如 1.0.1）" ;;
 esac
log "本次版本号：$RELEASE_VERSION"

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
[ "$ARCH" = "arm64" ] || die "可执行文件架构异常（期望 arm64，实际：${ARCH}）。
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
  local label="$1" exclude_game="$2"

  # 产物文件名带版本号（如 NeetAndAngel_1.0.9.ipa / NeetAndAngel-lite_1.0.10.ipa）。
  # 为什么必须带：固定文件名会把上一次的包**直接覆盖**——之前就因为这一点，
  # 差点把用来做对照实验的旧包弄丢。带上版本号后，多个版本可以共存互不干扰。
  local base="NeetAndAngel"
  if [ "$exclude_game" = "yes" ]; then
    base="NeetAndAngel-lite"
  fi
  local ipa="$DIST/${base}_${RELEASE_VERSION}.ipa"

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

  # 版本号：CFBundleShortVersionString 用 tools/version.txt；
  # 未显式给 build number 时，让 CFBundleVersion 也跟版本号一致。
  # 这样全量 1.0.1 → 精简 1.0.2，版本比较是逐段数字比较，精简包自然更高，
  # 不需要再手工维护 build number 的顺序。
  plutil -replace CFBundleShortVersionString -string "$RELEASE_VERSION" "$plist" \
    || die "写入 CFBundleShortVersionString 失败"
  if [ -n "$BUILD_NUMBER" ]; then
    plutil -replace CFBundleVersion -string "$BUILD_NUMBER" "$plist" \
      || die "写入 CFBundleVersion 失败"
    log "build number 已显式设为 ${BUILD_NUMBER}（版本号 ${RELEASE_VERSION}）"
  else
    plutil -replace CFBundleVersion -string "$RELEASE_VERSION" "$plist" \
      || die "写入 CFBundleVersion 失败"
    log "版本号已设为 ${RELEASE_VERSION}（build 与版本号一致）"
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

  # 打包成功后才递增版本号：失败时保持原值，不会白白跳号。
  if [ "$BUMP_VERSION" = "yes" ]; then
    local previous="$RELEASE_VERSION"
    local next
    next="$(printf '%s' "$RELEASE_VERSION" | awk -F. '{printf "%s.%s.%d", $1, $2, $3+1}')"
    printf '%s\n' "$next" > "$VERSION_FILE"
    # 同时刷新内存里的版本号：--both 模式下一次调用要打两个包，
    # 第二个包（精简包）必须用递增后的版本，否则文件名会与 Info.plist 不一致。
    RELEASE_VERSION="$next"
    log "版本号已递增：$previous → ${next}（下次打包生效）"
  fi
}

case "$MODE" in
  --full) pack "完整版·含 game/ 资源" no ;;
  --lite) pack "精简版·资源放 Documents" yes ;;
  --both)
    pack "完整版·含 game/ 资源" no
    pack "精简版·资源放 Documents" yes
    ;;
  *) die "未知参数：${MODE}（可用：--full / --lite / --both）" ;;
esac

rm -rf "$WORK"
log "完成。产物目录：$DIST"
ls -lh "$DIST"/*.ipa
