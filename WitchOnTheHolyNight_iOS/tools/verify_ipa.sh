#!/bin/bash
# =============================================================================
# WitchOnTheHolyNight iOS · IPA 产物校验（出包后立刻自查）
# -----------------------------------------------------------------------------
# 作者：Qoder（AI 协作），需求方：ciscohe
# 变更：初版 —— 把「这个 IPA 到底能不能装、装完有没有引擎、资源在不在」
#        变成一条命令，而不是等导入 LiveContainer 才知道。
#
# 为什么需要
# ---------
#   build_ipa.sh 只保证「打出了包」，但下面这些问题它不查（而我们真机上踩过或预判过）：
#     · 包被误签名 → LiveContainer 导入后闪退（且原因极难看出）；
#     · 主程序不是 arm64 → 真机直接拒装；
#     · 引擎静态库没链进主二进制（FFI 起不来）→ 表现是「App 能开、但永远说引擎不可用」；
#     · 资源没随包（full 版）或漏了 font/Kirikiroid2Preference.xml
#       → 中文方框或整屏找不到资源；
#     · Info.plist 少了 UIFileSharingEnabled → lite 包那套「资源放 Documents」根本没法用。
#
#   这些都可在 mac 上用一条命令查完，所以放在这里作为出包后的必经关卡。
#
# 用法
#   ./tools/verify_ipa.sh dist/WitchOnTheHolyNight_1.0.1.ipa
#   ./tools/verify_ipa.sh --expect-lite dist/WitchOnTheHolyNight-lite_1.0.2.ipa
# 退出码：0 = 全部通过；1 = 有 FAIL
# =============================================================================
set -uo pipefail
# 允许非 -e：校验脚本要把所有检查项跑完再汇总，而不是第一项不合格就退出。

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
IPA=""
EXPECT_LITE="no"

while [ $# -gt 0 ]; do
  case "$1" in
    --expect-lite) EXPECT_LITE="yes" ;;
    --expect-full) EXPECT_LITE="no" ;;
    -*) echo "未知参数：$1（可用：<ipa 路径> / --expect-lite / --expect-full）" >&2; exit 2 ;;
    *) IPA="$1" ;;
  esac
  shift
done

PASS=0
FAIL=0
WARN=0
ok()   { PASS=$((PASS + 1)); printf '  \033[32m✓\033[0m %s\n' "$1"; }
bad()  { FAIL=$((FAIL + 1)); printf '  \033[31m✗\033[0m %s\n' "$1"; [ $# -gt 1 ] && printf '      %s\n' "$2"; }
warn() { WARN=$((WARN + 1)); printf '  \033[33m!\033[0m %s\n' "$1"; }
group(){ printf '\n\033[1m%s\033[0m\n' "$1"; }

if [ -z "$IPA" ]; then
  # 没给路径就自动挑 dist 下最新的一个
  IPA="$(ls -t "$ROOT"/dist/*.ipa 2>/dev/null | head -1)"
  [ -n "$IPA" ] || { echo '用法：./tools/verify_ipa.sh <ipa 路径>（dist 下没有找到 ipa）' >&2; exit 2; }
  printf '（未指定路径，自动选用最新的：%s）\n' "$IPA"
fi
[ -f "$IPA" ] || { echo "找不到 IPA：${IPA}" >&2; exit 2; }

case "$(basename "$IPA")" in
  *-lite*) DETECTED_LITE="yes" ;;
  *) DETECTED_LITE="no" ;;
esac
printf '\n\033[1m校验：%s\033[0m\n' "$(basename "$IPA")"
printf '体积：%s\n' "$(du -h "$IPA" | cut -f1)"
printf '形态（按文件名判断）：%s\n' "$([ "$DETECTED_LITE" = "yes" ] && echo 'lite（不含资源）' || echo 'full（资源随包）')"

# --- 解包到临时目录（只读校验，不改动 IPA）-------------------------------------
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
if ! unzip -q "$IPA" -d "$WORK" 2>/dev/null; then
  bad 'IPA 无法解压（文件损坏或不是 zip）'
  printf '\n\033[31m校验失败：%d 项\033[0m\n' "$FAIL"
  exit 1
fi

APP="$WORK/Payload/Runner.app"
group '结构'
if [ -d "$APP" ]; then ok '存在 Payload/Runner.app'; else bad '缺少 Payload/Runner.app'; fi
PLIST="$APP/Info.plist"
if [ -f "$PLIST" ]; then ok '存在 Info.plist'; else bad '缺少 Info.plist'; fi

if [ ! -f "$PLIST" ]; then
  printf '\n\033[31m缺少 Info.plist，后续检查无法进行\033[0m\n'
  exit 1
fi

# --- 主程序与引擎 -------------------------------------------------------------
group '主程序与引擎'
BIN="$APP/Runner"
if [ -f "$BIN" ]; then
  ok '存在主程序 Runner'
  ARCH="$(lipo -info "$BIN" 2>/dev/null | sed 's/.*: //')"
  if [ "$ARCH" = "arm64" ]; then
    ok "架构为 arm64（真机可装）"
  else
    bad "架构异常：${ARCH}（真机只接受 arm64）"
  fi

  # 引擎符号的**位置取决于 Podfile 是否用 use_frameworks!**：
  #   use_frameworks!（本工程） → 静态库链进 flutter_engine_bridge.framework，
  #   Runner 本体里查不到（实测：Runner=0、flutter_engine_bridge=1）。
  # 所以必须遍历 App 内所有 Mach-O，只看 Runner 会**误报**「引擎没链进来」。
  found_engine="no"
  # 工程用 use_frameworks! → 静态库链进 flutter_engine_bridge.framework，
  # Runner 本体里查不到（实测 Runner=0、framework=1）；所以两个都查。
  # 注意写法：这里**不能**直接用 `cmd | grep -q` 组合 —— 本脚本开了 pipefail，
  # 而 nm/strings 读大二进制时可能返回非 0，会把“匹配成功”也判成失败（实测踩到）。
  for bin in "$APP/Runner" "$APP/Frameworks/flutter_engine_bridge.framework/flutter_engine_bridge"; do
    [ -f "$bin" ] || continue
    hit="$(strings -a "$bin" 2>/dev/null | grep -m1 engine_open_game_async || true)"
    if [ -z "$hit" ]; then
      hit="$(nm -g "$bin" 2>/dev/null | grep -m1 engine_open_game_async || true)"
    fi
    if [ -n "$hit" ]; then
      found_engine="$(basename "$bin")"
      break
    fi
  done
  if [ "$found_engine" != "no" ]; then
    ok "App 内找到引擎符号 engine_open_game_async（在 ${found_engine}）"
  else
    bad 'App 内找不到引擎符号 —— FFI 会起不来（表现：App 能开但一直说引擎不可用）'
  fi
else
  bad '缺少主程序 Runner'
fi

group '签名（必须是未签名，交给 LiveContainer 处理）'
if codesign -dv "$APP" >/dev/null 2>&1; then
  bad '检出二进制签名 —— 未签名 IPA 才能给 SideStore/LiveContainer 处理，带签名的导入后会闪退'
else
  ok '确认未签名'
fi

group 'Info.plist 关键键'
plist_get() { plutil -extract "$1" raw -o - "$PLIST" 2>/dev/null; }
check_plist_string() {
  local key="$1" expect="$2" desc="$3" got
  got="$(plist_get "$key")"
  if [ "$got" = "$expect" ]; then ok "${desc}（${key}=${got}）"
  else bad "${desc}" "期望 ${key}=${expect}，实际=${got:-未设置}"; fi
}
check_plist_string CFBundleIdentifier "com.local.witchontheholynight" '包名与两个形态一致（覆盖安装不丢数据容器）'
check_plist_string UIFileSharingEnabled "true" 'Documents 对文件 App 可见（lite 包资源放置的前提）'
check_plist_string LSSupportsOpeningDocumentsInPlace "true" '支持原地打开 Documents 文件'
check_plist_string UIRequiresFullScreen "true" '禁用 iPad 多任务缩放（避免画面被改成非 16:9）'

# 版本号必须存在且形如 X.Y.Z
VERSION="$(plist_get CFBundleShortVersionString)"
case "$VERSION" in
  [0-9]*.[0-9]*.[0-9]*) ok "版本号合法：${VERSION}" ;;
  *) bad "版本号异常：${VERSION:-未设置}" ;;
esac

# 横屏锁定：orientation 数组里不应出现 Portrait
ORIENT="$(plutil -extract UISupportedInterfaceOrientations raw -o - "$PLIST" 2>/dev/null | tr -d '\n' | tr -s ' ')"
if printf '%s' "$ORIENT" | grep -q "Portrait"; then
  warn "包含竖屏方向（预期仅横屏）：${ORIENT}"
else
  ok "仅横屏方向"
fi

# --- 资源 ---------------------------------------------------------------------
group '资源'
GAME="$APP/game"
if [ "$EXPECT_LITE" = "yes" ] || [ "$DETECTED_LITE" = "yes" ]; then
  if [ -d "$GAME" ]; then
    bad 'lite 形态却包含了 Runner.app/game（会把包撑大且与预期不符）'
  else
    ok 'lite 形态未夹带资源（符合预期）'
  fi
else
  if [ -d "$GAME" ]; then
    ok "资源随包：Runner.app/game（工程目录）"
    for must in xp3filter.tjs patch.tjs; do
      if [ -f "$GAME/$must" ]; then ok "  game/${must} 存在"
      else bad "  game/${must} 缺失（引擎/滤镜必需）"; fi
    done
    # 实测关键点：xp3 必须在**工程目录的同级**（包根），因为引擎的 AutoMountXP3
    # 只扫工程目录的父目录（core/base/impl/StorageImpl.cpp:1523-1545）。
    XP3_N=0
    for _x in "$APP"/*.xp3; do
      [ -f "$_x" ] || continue
      XP3_N=$((XP3_N + 1))
    done
    if [ "$XP3_N" -gt 0 ]; then
      ok "  包根有 ${XP3_N} 个 xp3（工程目录同级 —— 引擎只从这里挂载）"
    else
      bad '  包根没有 xp3 —— 引擎不会挂载任何归档，启动会报 Cannot find storage startup.tjs'
    fi
    if [ -f "$GAME/data.xp3" ]; then
      warn '  game/ 里还有 data.xp3（多余副本；引擎只看包根那份，会白占 1 GB）'
    fi
    if [ -f "$GAME/font/DroidSansFallback.ttf" ]; then
      ok '  game/font/DroidSansFallback.ttf 存在（中文出字依赖它）'
    else
      warn '  缺少 game/font/DroidSansFallback.ttf —— 中文会显示成方框（跑 tools/prepare_cjk_font.sh）'
    fi
    if [ -f "$GAME/Kirikiroid2Preference.xml" ] \
       && grep -q 'default_font' "$GAME/Kirikiroid2Preference.xml"; then
      ok '  game/Kirikiroid2Preference.xml 已把 default_font 指过去'
    else
      warn '  缺少 default_font 偏好项 —— 引擎不会知道用哪个默认字体（同样方框）'
    fi
    SIZE_MB="$(du -sm "$APP" | cut -f1)"
    if [ "$SIZE_MB" -ge 900 ]; then
      ok "  Runner.app 体积 ${SIZE_MB} MB（与预期 1.04 GiB 相符）"
    else
      warn "  Runner.app 体积仅 ${SIZE_MB} MB —— 疑似资源不全"
    fi
  else
    bad 'full 形态却没有 Runner.app/game（资源未随包）'
  fi
fi

# --- 汇总 ---------------------------------------------------------------------
printf '\n\033[1m结果：%d 通过，%d 失败，%d 警告\033[0m\n' "$PASS" "$FAIL" "$WARN"
if [ "$FAIL" -gt 0 ]; then
  echo '有必须修复的问题，先别导入 LiveContainer。'
  exit 1
fi
echo '可以导入 LiveContainer ✓'
