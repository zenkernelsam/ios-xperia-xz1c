# ⚠️ Windows 检出阻断事故记录（✅ 已修复）：仓库内曾存在 Windows 非法路径

> **面向**：Mac 端（`WitchOnTheHolyNight_iOS` 工程）的开发者 / AI Agent
> **目的**：让 Windows 端能正常 clone / pull 本 monorepo
> **状态**：✅ **已修复** —— Mac 端提交 `d2de4d4a` 已清除非法路径（2026-09-20，Windows 端复测通过）
> 本文自此保留为**事故记录 + 防复发规范**，供同类问题参考。

### 修复确认（2026-09-20 Windows 端实测）

Mac 端提交 `d2de4d4a`（`WitchOnTheHolyNight_iOS: 清除 Windows 非法文件名（含冒号的垃圾目录），修复无法同步`）推送后，Windows 端复测：

| 项目 | 修复前 | 修复后 |
| --- | --- | --- |
| `origin/main` 上的非法路径 | 2 个 | **0 个**（全仓库已无任何符号链接） |
| `git ls-files` | 崩溃（`0xC0000005`） | **exit 0**（21025 条） |
| `git submodule update --recursive` | **exit 139（SIGSEGV）** | **exit 0** |
| GitHub Desktop「Pull origin」 | 弹 Error（段错误） | **正常快进，无报错** |
| `WitchOnTheHolyNight_iOS/` 在 Windows | 不出现（sparse 排除） | 不出现（行为不变） |

→ **Windows 端已完全恢复正常。** 下文保留完整现场，供同类问题参考。

---

## 1. 现象

Windows 端执行 `git pull` / GitHub Desktop 拉取**整体失败**，96 个提交一个都拿不到：

```
error: invalid path 'WitchOnTheHolyNight_iOS/app/Directory: '/var/folders/97/83r3p_4153jfbj6yl7j7g08c0000gn/T/won_layout_test_n8JDcF/engine_layout'.path/bg.xp3'
error: invalid path 'WitchOnTheHolyNight_iOS/app/Directory: '/var/folders/97/83r3p_4153jfbj6yl7j7g08c0000gn/T/won_layout_test_n8JDcF/engine_layout'.path/data.xp3'
```

git 无法把这些路径落到 NTFS 上 → 检出中断 → **整个 pull 失败**（不是网络/认证问题）。

**复测（2026-09-20）：GitHub Desktop 弹 Error，git 段错误崩溃。** 在 Windows 端用 sparse-checkout 绕过检出后，GitHub Desktop 的「Pull origin」仍会弹出 Error 框：

```
hint: The sparse index is expanding to a full index, a slow operation.
error: invalid path 'WitchOnTheHolyNight_iOS/app/Directory: '/var/folders/97/.../engine_layout'.path/bg.xp3'
.../git/mingw64/libexec/git-core/git-submodule: line 273: 2046 Segmentation fault      git ... submodule--helper update ...
```

注意：**这次 pull 本身其实成功了**（分支已快进到 `d6a6a616`），报错来自紧随其后的 `git submodule update` 步骤。

## 2. 证据（已逐项确认）

| 项 | 内容 |
| --- | --- |
| 引入提交 | `21e0d0d`（2026-09-17，`WitchOnTheHolyNight_iOS:【里程碑】macOS 端到端跑通…`） |
| 当前 tip | `d6a6a616`（2026-09-20 18:29）—— 截至复测时**问题仍存在，从未被清理** |
| 对象类型 | **符号链接**（mode `120000`，blob 仅 90 / 92 字节） |
| 路径 1 | `WitchOnTheHolyNight_iOS/app/Directory: '/var/folders/97/83r3p_4153jfbj6yl7j7g08c0000gn/T/won_layout_test_n8JDcF/engine_layout'.path/bg.xp3` |
| 路径 2 | 同上，末段为 `data.xp3` |
| 链接目标 | `/var/folders/97/83r3p_4153jfbj6yl7j7g08c0000gn/T/won_layout_test_n8JDcF/bundle/game/{bg,data}.xp3` |
| 违规点 | 目录名 `Directory: '` 含**冒号 `:`**（NTFS 保留字符）与单引号；且目标是 **macOS 临时目录的绝对路径**，换任何机器都是死链 |

全仓库扫描结论（对最新 tip `d6a6a616` 的 **21023** 个文件重新逐段扫描）：**仅这 2 个路径非法**，其余 21021 个全部正常；最长路径 167 字符，无 Windows 超长路径问题。

### 为什么「本地绕行」这条路走不通（重要）

Windows 端曾用 `git sparse-checkout`（cone + sparse-index）排除整个 `WitchOnTheHolyNight_iOS/`，暂时绕过了**检出**。
但 GitHub Desktop 的 pull **固定带 `--recurse-submodules`**，会执行 `git submodule update --recursive`；
该命令需要把 sparse 索引**展开成完整索引**，于是又读到那个非法路径 —— 直接**段错误崩溃**：

```
hint: The sparse index is expanding to a full index, a slow operation.
error: invalid path 'WitchOnTheHolyNight_iOS/app/Directory: '/var/folders/.../engine_layout'.path/bg.xp3'
.../git-core/git-submodule: line 273: 2046 Segmentation fault      git ... submodule--helper update ...
```

Windows 端实测（可复现）：

| 命令 | 结果 |
| --- | --- |
| 系统 git 2.54 `git submodule update --recursive` | **exit 139（SIGSEGV）** |
| GitHub Desktop 自带 git 2.53 `git submodule update --recursive` | 失败（同一处） |
| 系统 git 2.54 `git ls-files` | 崩溃（`0xC0000005`） |
| 系统 git 2.54 `git status` / `log` / `diff` / `pull --ff-only` | 正常 |

另已验证：**关闭 sparse-index 会让检出直接失败**（`exit 128`），所以这条也走不通。

→ **只要 HEAD 的 tree 里还存在这个非法路径，Windows 端就有崩溃点；唯一的解法是在 `main` 上删掉它。**

## 3. 根因判断

目录名形态 `Directory: '<绝对路径>'.path`，正是 **Dart `Directory` 对象的 `toString()` 结果**（`Directory: '/path'`）后面被拼上了字面量 `.path`。典型成因是插值笔误：

```dart
// ❌ $dir 只取标识符，'.path' 会变成字面量 → 生成一个叫 "Directory: '...'" 的目录/文件名
final p = '$dir.path';

// ✅ 正确写法
final p = '${dir.path}';
```

调用链指向"引擎布局垫片"这段逻辑：

- `app/lib/game_root.dart:283-296` — `prepareEngineRoot()`：建 `engine_layout`，再创建 `project` / `xp3` 符号链接
- `app/test/core_test.dart:149-201` — 布局测试，临时沙箱前缀 `won_layout_test_`，**正是路径里那一串**

⚠️ 但需注意：`21e0d0d` 与当前 tip 的 `game_root.dart:284` 都已经是正确写法（`final stagingPath = staging.path;`），所以**畸形目录未必由库代码直接产生**，可能来自测试代码、`tools/*.sh` 脚本、或当时的中间版本。请按下节方式定位真正的写入点。

定位建议：

```bash
git log -p -S"Directory: '"                                  # 找出写入过该字符串的提交
git log --diff-filter=A -- "WitchOnTheHolyNight_iOS/app/Directory:*"
grep -rn "\.path" app/lib app/test tools | grep -v '\${'      # 找 '$x.path' 类插值笔误
```

## 4. 需要 Mac 端做的事

### 4.1 必修（唯一解法；不修则 Windows 端持续崩溃，已确认无本地绕行方案）

1. 删除这 2 个垃圾软链接并推送到 `main`：

```bash
git rm -r -- "WitchOnTheHolyNight_iOS/app/Directory: '"
git commit -m "chore(WitchOnTheHolyNight_iOS): 删除误提交的非法软链接（路径含冒号，阻断 Windows 检出）"
git push origin main
```

> 无需改写历史；只要 **tip 上不再有这两个路径**，Windows 端就能正常 pull。
>
> 备选：Windows 端也随时可以代推一个**完全等价**的提交（已验证只删除这 2 个文件、其余零改动），但本地已按你的安排交给 Mac 端执行。

2. 定位并修掉生成它的代码 / 脚本（见 §3），确保不再出现 `'$obj.path'` 这类笔误。
3. 定下规矩：**不得提交指向 `/var/folders/...`、`/Users/...` 等绝对路径的软链接**；测试产物不得落在 cwd（`flutter test` 时 cwd = `WitchOnTheHolyNight_iOS/app/`，这次垃圾就是这样落进 `app/` 的）。

### 4.2 防复发（强烈建议）

新增 `tools/check_windows_paths.sh`：

```bash
#!/usr/bin/env bash
# 仓库内一旦出现 Windows 无法检出的路径，Windows 端 git pull 会整体失败
set -uo pipefail
fail=0
while IFS= read -r -d '' p; do
  # 1) Windows 保留字符 < > : " | ? *
  printf '%s' "$p" | grep -qE '[<>:"|?*]' && { echo "❌ 含 Windows 保留字符: $p"; fail=1; }
  # 2) 任一路径段：尾随空格/点、或保留设备名
  printf '%s' "$p" | awk -F/ '{for(i=1;i<=NF;i++) if($i ~ /[ .]$/ || toupper($i) ~ /^(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(\..*)?$/) f=1} END{exit f?0:1}' \
    && { echo "❌ 尾随空格/点 或 保留设备名: $p"; fail=1; }
  # 3) 指向仓库外的绝对路径软链接（跨机器必为死链）
  if [ "$(git ls-files -s -- "$p" | cut -d' ' -f1)" = "120000" ]; then
    t="$(git cat-file -p "HEAD:$p" 2>/dev/null || true)"
    case "$t" in /*) echo "❌ 绝对路径软链接: $p -> $t"; fail=1;; esac
  fi
done < <(git ls-files -z)
[ "$fail" -eq 0 ] || { echo "=> 存在 Windows 不兼容路径，请修正后再提交"; exit 1; }
echo "✅ 所有路径均可在 Windows 检出"
```

接入 pre-commit 与 CI：

```bash
mkdir -p .githooks
printf '#!/usr/bin/env bash\nexec "$(git rev-parse --show-toplevel)/tools/check_windows_paths.sh"\n' > .githooks/pre-commit
chmod +x .githooks/pre-commit tools/check_windows_paths.sh
git config core.hooksPath .githooks     # 钩子随仓库分发，Mac/其他克隆都生效
```

```yaml
# .github/workflows/win-path-guard.yml
name: win-path-guard
on: [push, pull_request]
jobs:
  check:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - run: bash tools/check_windows_paths.sh
```

## 5. 澄清：这里说的"兼容 Windows"指什么

**不是**要把 iOS / macOS 构建链移植到 Windows，而是：

> 本 monorepo（`PD` / `PLECS` / `MATLAB` / `Simetrix` / `WitchOnTheHolyNight_iOS` 等多个子项目）需要能被 Windows 端**整体 clone / pull**，因此**任何一次提交的路径都必须是 Windows 可检出的**。

即：**命名规范 + 提交前拦截**，与构建产物、编译流程无关。

## 6. 修复后如何验证

在任何 Linux / macOS / Windows 机器上：

```bash
git fetch origin
git ls-tree -r --name-only origin/main | grep -nE '[<>:"|?*]'   # 期望：无输出
git ls-files > /dev/null                                          # 期望：exit 0（Windows 上不再崩溃）
git submodule update --recursive                                  # 期望：exit 0（不再段错误）
git pull --ff-only                                              # 期望：成功
```

## 7. 附：Windows 端现状与「修复后」的事前验证

### 7.1 现状（绕行已失效）

Windows 端仍用 `git sparse-checkout`（cone + sparse-index）排除整个 `WitchOnTheHolyNight_iOS/`：

- 好处：该工程在 Windows 上不可见（符合预期，Windows 不参与此事），普通 `git pull` 能完成
- 坏处：**绕行已失效** —— 任何「展开 sparse 索引」的操作都会崩溃，GitHub Desktop 的 pull 因此必弹 Error
- **其他 Windows 克隆若不做同样排除，连 pull 都拉不动**

### 7.2 修复后的事前实测（Windows 端已做过，结论可靠）

Windows 端在本地构造了一个「只删这 2 个软链接、其余完全不动」的提交并实测：

- `git diff --stat`：**只有 2 个文件被删除**，`21023 → 21021`，其余零改动
- 修复后逐项复测：

| 命令 | 修复前 | 修复后 |
| --- | --- | --- |
| `git ls-files` | 崩溃（`0xC0000005`） | **exit 0** |
| `git submodule update --recursive` | **exit 139（SIGSEGV）** | **exit 0** |
| `git status` / `git log` / `git diff` | 正常 | 正常 |
| GitHub Desktop「Pull origin」 | 弹 Error（段错误） | 预期正常 |
| `WitchOnTheHolyNight_iOS/` 出现在 Windows | 否（sparse 排除） | 否（sparse 排除，行为不变） |

→ **只要 Mac 端在 `main` 上删掉这 2 个路径，所有 Windows 机器立即恢复正常，且本工程在 Windows 上依旧不出现。**
