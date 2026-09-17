#!/bin/bash
# =============================================================================
# WitchOnTheHolyNight iOS · Git 备份检查点（定时备份用）
# -----------------------------------------------------------------------------
# 作者：Qoder（AI 协作），需求方：ciscohe
# 变更：初版 —— 无人值守期间定时备份，且只备份本工程。
#
# 为什么需要专用脚本而不是直接 git add -A
# -------------------------------------
#   Patch 是多个工程共存的 monorepo。实测踩过：`git add -A` 把用户并行修改的
#   NeetAndAngel_iOS/tools/version.txt 扫进了本工程的提交，造成**改动归属错误**。
#   所以这里硬编码「只 add 本工程目录」，不提供任何全量选项。
#
# 用法
#   ./tools/git_checkpoint.sh "提交信息"           # 备份（无改动则静默跳过）
#   ./tools/git_checkpoint.sh --file msg.txt      # 从文件读提交信息（含反引号时用这个）
#   ./tools/git_checkpoint.sh --no-push "信息"     # 只本地提交
#
# 注意：提交信息里**不要放反引号** —— 在 bash 双引号里反引号会被当成命令替换
# （实测把 `open -n` 真执行了一遍）。含反引号/多行时请用 --file。
# =============================================================================
set -uo pipefail
# 允许非 -e：备份脚本要跑完 add/commit/push 三步并报告各自结果，而不是中途退出。

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PROJECT_REL="WitchOnTheHolyNight_iOS"

MESSAGE=""
MESSAGE_FILE=""
PUSH="yes"
while [ $# -gt 0 ]; do
  case "$1" in
    --file) shift; [ $# -gt 0 ] || { echo '--file 需要一个路径' >&2; exit 2; }; MESSAGE_FILE="$1" ;;
    --file=*) MESSAGE_FILE="${1#*=}" ;;
    --no-push) PUSH="no" ;;
    *) MESSAGE="$1" ;;
  esac
  shift
done

if [ -n "$MESSAGE_FILE" ]; then
  # 先绝对化再做其它事：本脚本后面要 cd 到仓库根，相对路径会失效（实测踩到：
  # 传 work/logs/x.txt 会变成“找不到文件”）。先按当前目录找，找不到再按工程根找。
  if [ ! -f "$MESSAGE_FILE" ] && [ -f "$ROOT/$MESSAGE_FILE" ]; then
    MESSAGE_FILE="$ROOT/$MESSAGE_FILE"
  fi
  [ -f "$MESSAGE_FILE" ] || { echo "找不到提交信息文件：${MESSAGE_FILE}" >&2; exit 2; }
  MESSAGE_FILE="$(cd "$(dirname "$MESSAGE_FILE")" && pwd)/$(basename "$MESSAGE_FILE")"
elif [ -z "$MESSAGE" ]; then
  echo '用法：./tools/git_checkpoint.sh "提交信息" | --file msg.txt | --no-push "信息"' >&2
  exit 2
fi

cd "$ROOT/.."   # 仓库根

# 只 add 本工程：这是本脚本存在的唯一理由
git add "$PROJECT_REL" || { echo 'git add 失败' >&2; exit 1; }

# 安全检查：暂存区里若出现本工程以外的文件，立刻停下（宁可漏备份也不误提交）
FOREIGN="$(git diff --cached --name-only | grep -v "^${PROJECT_REL}/" || true)"
if [ -n "$FOREIGN" ]; then
  echo '⚠ 暂存区出现本工程以外的文件，已取消提交以保护改动归属：' >&2
  printf '%s\n' "$FOREIGN" >&2
  exit 1
fi

# 安全检查（实测踩到的坑）：暂存区里若混进了大量构建产物，立刻停下。
# 为什么需要：曾经因为 .gitignore 漏了 app/ios/build/，把 1281 个文件、约 200MB 的
# dSYM/中间件提交了进去，结果 git push 被 GitHub 以 **HTTP 408** 反复拒绝 ——
# 看上去像网络问题，实际是包太大。这里用「文件数 + 体积」两道阈值提前拦住。
STAGED_COUNT="$(git diff --cached --name-only | wc -l | tr -d ' ')"
STAGED_BYTES="$(git diff --cached --name-only | while IFS= read -r f; do
  [ -f "$f" ] && stat -f%z "$f" 2>/dev/null || echo 0
done | awk '{s+=$1} END {print s+0}')"
STAGED_MB=$(( ${STAGED_BYTES:-0} / 1048576 ))
if [ "$STAGED_COUNT" -gt 400 ] || [ "$STAGED_MB" -gt 30 ]; then
  echo "⚠ 暂存区看起来混进了构建产物：${STAGED_COUNT} 个文件、约 ${STAGED_MB} MB —— 已取消提交。" >&2
  echo '  可先看看： git diff --cached --name-only | grep -E "ios/build|Pods|\.dSYM|build/" | head' >&2
  echo '  修法：（1）把它们加进 .gitignore；（2）git rm -r --cached <目录>' >&2
  echo '  若确实是正常提交，请显式设 WON_ALLOW_BIG_COMMIT=1 再跑。' >&2
  [ "${WON_ALLOW_BIG_COMMIT:-0}" = "1" ] || exit 1
fi

if git diff --cached --quiet; then
  echo "（无改动，跳过提交）"
  # 仍尝试推一次：可能上一次因网络失败而没推成。
  # 但**不能把失败吞掉**（审查指出过）：无人值守的定时备份若静默失败，
  # 等发现时后面几轮也都没落上去。
  if [ "$PUSH" = "yes" ]; then
    BRANCH="$(git rev-parse --abbrev-ref HEAD)"
    if git push -q origin "$BRANCH"; then
      echo '已推送（或无需推送）'
    else
      echo '⚠ 无改动但推送失败（稍后重试）' >&2
      exit 1
    fi
  fi
  exit 0
fi

if [ -n "$MESSAGE_FILE" ]; then
  git commit -q -F "$MESSAGE_FILE" || { echo 'git commit 失败' >&2; exit 1; }
else
  git commit -q -m "$MESSAGE" || { echo 'git commit 失败' >&2; exit 1; }
fi
echo "已提交：$(git log --oneline -1)"

if [ "$PUSH" = "yes" ]; then
  BRANCH="$(git rev-parse --abbrev-ref HEAD)"
  if git push -q origin "$BRANCH"; then
    echo "已推送到 origin/${BRANCH}"
  else
    echo "⚠ 推送失败（本地提交已保住，稍后可重试）" >&2
    exit 1
  fi
fi
