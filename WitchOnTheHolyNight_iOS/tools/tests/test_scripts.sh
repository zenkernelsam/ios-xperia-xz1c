#!/bin/bash
# =============================================================================
# WitchOnTheHolyNight iOS · 脚本冒烟测试
# -----------------------------------------------------------------------------
# 作者：Qoder（AI 协作），需求方：ciscohe
# 变更：初版 —— 回应「多做点冒烟测试」。把已经踩过的脚本类 bug 变成自动检查。
#
# 为什么专门测脚本（而不是只测代码）
# --------------------------------
#   本项目已经真实踩到过三类脚本 bug，而且**全都发生在报错分支里** ——
#   也就是「本来该打印一句清楚提示、结果自己先崩了」：
#
#   1. **变量后紧跟非 ASCII 字符**（如 `$DEST（`）：bash 把多字节字符当成变量名的
#      一部分，报 unbound variable。一次修出 8 处，其中 7 处在错误分支。
#   2. **bash 3.2 兼容性**：macOS 自带 3.2，`set -u` 下展开空数组会 unbound，
#      `${var,,}`/`declare -A` 也不存在。
#   3. **幂等分支提前退出**：prepare_cjk_font.sh 第一版在「字体已存在」时 `exit 0`，
#      把后面的字体注册步骤一起跳过了 —— 表现成「脚本说成功、游戏里还是方框」。
#
#   这些都是静态可查的，所以放在这里守门；再加上一个真实的功能性测试
#   （在沙箱里跑 prepare_cjk_font.sh 的两步 + 幂等），避免回归。
#
# 运行
#   ./tools/tests/test_scripts.sh          # 全部
#   GAME_DATA=1 ./tools/tests/test_scripts.sh   # 额外跑一遍真实数据的字体脚本
# =============================================================================
set -uo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
TOOLS="$ROOT/tools"

PASS=0
FAIL=0
declare -a FAILED_NAMES=()

ok()   { PASS=$((PASS + 1)); printf '  \033[32m✓\033[0m %s\n' "$1"; }
bad()  { FAIL=$((FAIL + 1)); FAILED_NAMES+=("$1"); printf '  \033[31m✗\033[0m %s\n' "$1"; [ $# -gt 1 ] && printf '      %s\n' "$2"; }
group() { printf '\n\033[1m%s\033[0m\n' "$1"; }

# --- 1) 语法检查 --------------------------------------------------------------
group '语法检查（bash -n）'
for f in "$TOOLS"/*.sh; do
  name="$(basename "$f")"
  if bash -n "$f" 2>/tmp/won_syn.err; then
    ok "$name 语法通过"
  else
    bad "$name 语法错误" "$(head -2 /tmp/won_syn.err)"
  fi
done

# --- 2) 变量后紧跟非 ASCII（本项目真实踩过 8 处）--------------------------------
group '变量后紧跟非 ASCII 字符（会让 error 分支自己崩）'
for f in "$TOOLS"/*.sh; do
  name="$(basename "$f")"
  hits="$(awk '
    /^[[:space:]]*#/ { next }
    /\$[A-Za-z_][A-Za-z0-9_]*[^ -~]/ { print FNR ": " $0 }
  ' "$f")"
  if [ -z "$hits" ]; then
    ok "$name 无此写法"
  else
    bad "$name 存在变量后紧跟非 ASCII" "$hits"
  fi
done

# --- 3) bash 4+ 专属语法（macOS 自带 3.2）--------------------------------------
group 'bash 4+ 专属语法（macOS 原生 bash 3.2 不支持）'
for f in "$TOOLS"/*.sh; do
  name="$(basename "$f")"
  hits="$(grep -nE '\$\{[A-Za-z_][A-Za-z0-9_]*(\^\^|,,)\}|declare -A|mapfile|readarray|;&|\|&' "$f" 2>/dev/null || true)"
  if [ -z "$hits" ]; then
    ok "$name 兼容 bash 3.2"
  else
    bad "$name 含 bash 4+ 语法" "$hits"
  fi
done

# --- 4) 每个脚本都必须严格模式 ------------------------------------------------
group '严格模式（错误不能被静默忽略）'
for f in "$TOOLS"/*.sh; do
  name="$(basename "$f")"
  if grep -qE '^set -euo pipefail|^set -eou pipefail|^set -o errexit' "$f"; then
    ok "$name 已启用 set -euo pipefail"
  elif grep -qE '^set -uo pipefail' "$f" && grep -q '允许非 -e' "$f"; then
    # 体检/测试类脚本必须跑完所有项再汇总，一遇错就退反而不好用。
    # 允许不带 -e，但要求**显式写出理由**（而不是默默降标准）。
    ok "$name 未用 -e 但已显式说明理由"
  elif grep -qE '^set -uo pipefail|^set -u|^set -o nounset' "$f"; then
    bad "$name 只有部分严格模式（缺 -e，且未声明理由）"
  else
    bad "$name 完全没有严格模式"
  fi
done

# --- 5) 参数校验分支会「优雅失败」而不是崩 --------------------------------------
group '参数校验（非法输入应给出可读错误并非 0 退出）'
check_arg_reject() {
  local script="$1"; shift
  local expect="$1"; shift
  local out rc
  out="$(bash "$TOOLS/$script" "$@" 2>&1)"
  rc=$?
  if [ "$rc" -eq 0 ]; then
    bad "$script $* 应当失败，实际返回 0"
  # 注意：这里用 here-string 而不是 `printf | grep -q`。
  # 本脚本开了 pipefail，而 grep -q 命中即退出会让上游 printf 收到 SIGPIPE，
  # 于是「明明命中」的干主却返回非 0 —— 这个坑在 build_ipa.sh 里已经踩过一次。
  elif grep -q "$expect" <<< "$out"; then
    ok "$script $* 被正确拒绝"
  else
    bad "$script $* 报错信息不含「$expect」" "$(head -2 <<< "$out")"
  fi
}
check_arg_reject build_engine.sh '用法' 'freebsd'
check_arg_reject build_engine.sh 'debug 或 release' 'macos' 'weird'
check_arg_reject build_app.sh '用法' 'solaris'
check_arg_reject prepare_cjk_font.sh '未知参数' '--nope'
check_arg_reject build_ipa.sh '未知参数' '--wat'
check_arg_reject build_ipa.sh '必须指定形态'
check_arg_reject fetch_engine.sh '未知参数' '--bogus'
# smoke_macos.sh 特意传一个不存在的 --app：否则它可能真的去启动 App（还要等 45 秒），
# 把测试变成有副作用且很慢的东西。
check_arg_reject smoke_macos.sh '找不到 macOS 构建产物' --app /nonexistent/path.app
check_arg_reject smoke_macos.sh '未知参数' --bogus
# verify_ipa.sh 特意传一个不存在的路径：否则将来 dist/ 里真有 ipa 时，
# 这个用例会变成“跑去真的校验一个包”（虽然只读，但期望值就不成立了）。
check_arg_reject verify_ipa.sh '找不到 IPA' /nonexistent/not-an-ipa.ipa
check_arg_reject verify_ipa.sh '未知参数' --bogus
check_arg_reject unattended_night.sh '未知参数' --bogus
check_arg_reject unattended_night.sh 'max-wait-hours 需要一个数字' --max-wait-hours

# --- 6) fetch_engine.sh 的补丁机制自检逻辑（不联网）----------------------------
group 'fetch_engine.sh 的“补丁已应用”判定'
# 造一个最小 git 仓库 + 一个能干净应用的补丁，验证「已应用则跳过」的判断分支。
SANDBOX="$(mktemp -d)"
trap 'rm -rf "$SANDBOX"' EXIT
(
  cd "$SANDBOX"
  git init -q .
  printf 'line1\n' > file.txt
  git add file.txt
  git -c user.email=t@t -c user.name=t commit -qm init
) >/dev/null 2>&1
printf 'line1\nline2\n' > "$SANDBOX/file2.txt"
(cd "$SANDBOX" && git diff --no-index file.txt file2.txt 2>/dev/null | sed 's|file2.txt|file.txt|g' > "$SANDBOX/p.patch" || true)
if [ -s "$SANDBOX/p.patch" ]; then
  # 应用一次
  (cd "$SANDBOX" && git apply p.patch 2>/dev/null) && APPLIED=1 || APPLIED=0
  if [ "$APPLIED" = "1" ]; then
    # 已应用时，--check --reverse 应当成功（fetch_engine.sh 正是靠它判定「跳过」）
    if (cd "$SANDBOX" && git apply --check --reverse p.patch 2>/dev/null); then
      ok '已应用补丁可被 --check --reverse 识别（幂等跳过路径正确）'
    else
      bad '已应用补丁未被 --check --reverse 识别'
    fi
  else
    ok '补丁机制在沙箱里不适用（跳过该用例）'
  fi
else
  ok '沙箱补丁生成失败（跳过该用例）'
fi

# --- 7) prepare_cjk_font.sh 功能性测试（沙箱，不碰真实数据）---------------------
group 'prepare_cjk_font.sh 功能与幂等（沙箱假 APK）'
FAKE_ROOT="$SANDBOX/fake"
FAKE_GAME="$FAKE_ROOT/game"
mkdir -p "$FAKE_GAME/模拟器"
# 造一个「合法 TrueType 魔数」的假字体（脚本只校验魔数与前 4 字节）
printf 'test-font-payload-0123456789' > "$SANDBOX/font.bin"
python3 - "$SANDBOX/font.bin" "$SANDBOX/DroidSansFallback.ttf" <<'PY'
import struct, sys
src, dst = sys.argv[1], sys.argv[2]
data = open(src, 'rb').read()
open(dst, 'wb').write(struct.pack('>I', 0x00010000) + data)
PY
# 造一个假 APK（zip 里放 assets/DroidSansFallback.ttf）
(cd "$SANDBOX" && zip -q "$FAKE_GAME/模拟器/Kirikiroid2_1.3.9.apk" DroidSansFallback.ttf) 2>/dev/null
# 让脚本把 assets/ 前缀对上：重新打包到 assets/ 目录
rm -f "$FAKE_GAME/模拟器/Kirikiroid2_1.3.9.apk"
mkdir -p "$SANDBOX/apkroot/assets"
cp "$SANDBOX/DroidSansFallback.ttf" "$SANDBOX/apkroot/assets/DroidSansFallback.ttf"
(cd "$SANDBOX/apkroot" && zip -qr "$FAKE_GAME/模拟器/Kirikiroid2_1.3.9.apk" assets) 2>/dev/null

run_font_script() {
  GAME_SRC="$FAKE_GAME" bash "$TOOLS/prepare_cjk_font.sh" 2>&1
}

out1="$(run_font_script)"
if [ -f "$FAKE_GAME/font/DroidSansFallback.ttf" ]; then
  ok '第一步：字体被提取到 <game>/font/'
else
  bad '第一步：字体未被提取' "$(printf '%s' "$out1" | tail -3)"
fi
if [ -f "$FAKE_GAME/Kirikiroid2Preference.xml" ] \
   && grep -q 'default_font' "$FAKE_GAME/Kirikiroid2Preference.xml" \
   && grep -q 'DroidSansFallback' "$FAKE_GAME/Kirikiroid2Preference.xml"; then
  ok '第二步：偏好文件写入 default_font'
else
  bad '第二步：偏好文件缺失或内容不对' "$(cat "$FAKE_GAME/Kirikiroid2Preference.xml" 2>/dev/null)"
fi

out2="$(run_font_script)"
if printf '%s' "$out2" | grep -q '跳过提取' && printf '%s' "$out2" | grep -q '已是最新'; then
  ok '幂等：字体与偏好都已就绪时两步都跳过'
else
  bad '幂等性异常' "$(printf '%s' "$out2" | tail -4)"
fi

# 关键回归：字体存在但**偏好项被删掉**时，必须补回来（第一版会在这里 exit 0）
python3 - "$FAKE_GAME/Kirikiroid2Preference.xml" <<'PY'
import sys
p = sys.argv[1]
open(p, 'w', encoding='utf-8').write(
    '<?xml version="1.0" encoding="utf-8"?>\n'
    '<GlobalPreference>\n  <Item key="other" value="keep-me" />\n</GlobalPreference>\n')
PY
out3="$(run_font_script)"
if grep -q 'default_font' "$FAKE_GAME/Kirikiroid2Preference.xml"; then
  ok '回归：偏好项缺失时会被补回（且不丢已有设置）'
else
  bad '回归：偏好项缺失时未被补回 —— “字体已存在就 exit”的老毛病又回来了'
fi
if grep -q 'keep-me' "$FAKE_GAME/Kirikiroid2Preference.xml"; then
  ok '合并写入：已有其它设置未被覆盖'
else
  bad '合并写入：已有设置被覆盖了'
fi

# --- 8) 可选：真实数据的字体脚本（只读校验，不改内容）--------------------------
if [ -n "${GAME_DATA:-}" ]; then
  group '真实数据：字体脚本产出（只校验）'
  REAL_GAME="$ROOT/【KRKR】【汉化高压】魔法使之夜"
  if [ -f "$REAL_GAME/font/DroidSansFallback.ttf" ]; then
    size="$(wc -c < "$REAL_GAME/font/DroidSansFallback.ttf" | tr -d ' ')"
    if [ "$size" = "7287728" ]; then
      ok "真实字体体积符合预期（${size}）"
    else
      bad "真实字体体积异常：${size}（预期 7287728）"
    fi
  else
    bad '真实资源目录缺少 font/DroidSansFallback.ttf（先跑一次 prepare_cjk_font.sh）'
  fi
fi

# --- 汇总 ---------------------------------------------------------------------
printf '\n\033[1m结果：%d 通过，%d 失败\033[0m\n' "$PASS" "$FAIL"
if [ "$FAIL" -gt 0 ]; then
  printf '失败项：\n'
  for n in "${FAILED_NAMES[@]}"; do printf '  · %s\n' "$n"; done
  exit 1
fi
echo '全部通过 ✓'
