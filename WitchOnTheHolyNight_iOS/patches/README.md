# 引擎侧补丁

本目录存放**对引擎（KrKr2-Next）源码的本地修改**，以标准 `git diff` 补丁形式保存。
`patches/vcpkg/` 子目录存放 **vcpkg 工作区（`_ref/vcpkg`）** 的补丁——那是另一个
git 仓库，补丁绝不能混放，否则 `fetch_engine.sh` 会在引擎树上 `git apply` 失败而死。

## 目录布局与应用者

| 位置 | 应用到哪个仓库 | 谁负责应用 |
|---|---|---|
| `patches/*.patch` | `_ref/KrKr2-Next`（引擎） | `tools/fetch_engine.sh`（幂等：已应用跳过，打不上报错） |
| `patches/vcpkg/*.patch` | `_ref/vcpkg`（vcpkg 工作区） | `tools/build_engine.sh ios` 里的 `apply_vcpkg_patch`（按 marker 幂等） |

注意：0008/0009（overlay 端口）虽然文件内容在 `vcpkg/ports/...` 下，但那是
**引擎仓库内**的 overlay 目录，所以仍在顶层、由 fetch_engine 应用到引擎树。
判据永远是「`git apply` 在哪个仓库根跑」。

## 为什么用补丁文件，而不是直接改 `_ref/` 里的源码

`_ref/KrKr2-Next` 是**生成物**（由 `tools/fetch_engine.sh` 按钉死的提交拉取），
本身不入库。如果只在里面手改，会出现两个问题：

1. 重新拉取（换提交、清目录重来）时改动**无声消失**，而且很难发现；
2. 别人克隆本仓库后无法复现你的构建 —— 这在本工程里尤其致命，
   因为「能不能出中文」取决于引擎侧有没有那段注册字体的代码。

所以：**改动一律落在本目录的 `.patch` 里**，由 `tools/fetch_engine.sh` 幂等应用
（已应用的会跳过；上游变了导致打不上会直接报错，不会静默跳过）。

## 命名与写法约定

- 命名：`NNNN-简短描述.patch`（如 `0001-register-cjk-font.patch`），按序应用；
- 每个补丁只做一件事，文件头注释写清**为什么**（现象、证据、影响面）；
- 生成方式：在 `_ref/KrKr2-Next` 里改完后
  ```bash
  cd _ref/KrKr2-Next
  git diff > ../../patches/0001-xxx.patch
  git checkout .          # 恢复工作区，保持「补丁是唯一真相」
  ```
- 应用验证：
  ```bash
  ./tools/fetch_engine.sh     # 会自动应用，并打印「已应用/跳过」
  ```

## 编号缺口说明（0011~0024 是合集）

`0011-ios-fixes-bundle-0011-0024.patch` 是补丁 0011~0024 的**合集导出**：
历任 Agent 在 `_ref` 工作区手改而没即时导出，到 0020 才统一沉淀，
工作区累积 diff 已无法无损拆回「一号一补丁」。每个 hunk 内的
`[WitchOnTheHolyNight patch NNNN]` / `[0023]` 注释保留了原始编号归属，
读代码以注释为准。合集内容清单见该补丁的文件头注释。

生成方式（可复现）：`git worktree` 建基线 = HEAD + 应用 0001~0010 并提交，
把工作区全部变更文件拷贝进基线，`git diff --cached` 即合集。

后续新补丁从 **0024** 起编号，回到「一号一补丁、改完即导出」。

## vcpkg 侧补丁

| 编号 | 目的 | 现状 |
|---|---|---|
| 0006 | `vcpkg_configure_make.cmake` Apple 分支改用 `--host=<arch>-apple-ios`，否则 autotools 端口在 iOS 交叉编译时**编译并运行**目标二进制 → 内核态卡死（kill -9 无效） | 已应用，build_engine.sh ios 分支幂等兜底 |
| 0007 | `ports/libiconv/portfile.cmake` 预设 `gt_cv_locale_en_utf8` 跳过同款「编译并运行」检查 | **惰性残留**：versioning 模式下 vcpkg 不读工作区 ports/，真正生效的是顶层 0008 overlay 端口；本补丁保留只为与工作区状态一致 |

vcpkg 的 `scripts/vcpkg-tools.json` cmake 版本修正**不是补丁**——由
`tools/setup_toolchain.sh` 第 4 节动态改写（对齐系统 cmake 版本，跳过 ~200MB
工具包下载）。工作区里 `vcpkg-tools.json` 显示 modified 是预期，不是丢补丁。

## 计划中的补丁

| 编号 | 目的 | 状态 |
|---|---|---|
| 0001 | **注册 CJK 字体**：启动早期把 `font/DroidSansFallback.ttf` 注册进字体系统（等价 `System.addFont`），否则中文整屏方框（依据见 `docs/P0_PROBE_REPORT.md` §6.2） | ✅ 已在 0011 合集内 |
| 0002 | 为 iOS 补 `engine_set_render_target_iosurface`（零拷贝帧通路） | ✅ 0021/0022 落地，真机已跑通（attach id=403）；0023 修首转场冻结 |
