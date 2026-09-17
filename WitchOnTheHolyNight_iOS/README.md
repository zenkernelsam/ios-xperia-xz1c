# WitchOnTheHolyNight_iOS · 魔法使之夜 XP3 技术栈 iOS 移植工程

把 **KiriKiri Z（吉里吉里Z）+ Type-Moon 定制 KAG3** 制作的《魔法使之夜》
（`【KRKR】【汉化高压】` 中文重打包版）搬到 **iOS（LiveContainer，JIT-Less）** 上运行。

| 文档 | 内容 |
|---|---|
| [`docs/P0_PROBE_REPORT.md`](docs/P0_PROBE_REPORT.md) | P0 实测报告：XP3 加密可逆性、资源格式普查、引擎能力源码级核验 |
| [`docs/DECISION_LOG.md`](docs/DECISION_LOG.md) | 决策记录：为什么选这个引擎/这条路，被否掉的备选及原因 |

---

## 现状

**已跑通，并且已产出可导入 LiveContainer 的双 IPA。**

| 环节 | 状态 |
|---|---|
| XP3 解密 | ✅ 8908/8908 条目全部解出，逐条 adler32 自证（`tools/xp3_tool.py`） |
| 引擎能力核验 | ✅ `.tft` / WebP / TLG / Ogg Vorbis / UTF-16LE / XP3 滤镜 全部在源码里找到 |
| **macOS 端到端** | ✅ **启动成功、持续出帧、中文正常出字**（证据帧 `docs/evidence_chinese_renders.png`） |
| **iOS 引擎与 App** | ✅ 静态库（27 MB + 200 MB）→ `Runner.app`（arm64、未签名，用 xcodebuild 出包） |
| **双 IPA** | ✅ `dist/WitchOnTheHolyNight_1.0.0.ipa`（1166 MB，资源随包）与 `dist/WitchOnTheHolyNight-lite_1.0.1.ipa`（62 MB）—— `verify_ipa.sh` 自查 19/0 与 13/0 |
| 中文出字 | ✅ **实测正常**：走宿主机 CJK 字体（macOS 为冬青黑体，iOS 预期苹方），`[won-font]` 会把结果打出来 |
| 引擎补丁 | ✅ 9 个（见 `patches/`），`build_engine.sh` 会对它们做幂等兜底 |

**不需要 JIT**：TJS2 是 C++ 解释器，Flutter release 走 AOT —— LiveContainer 的
JIT-Less 模式天然够用。

### 版本号约定（与 NeetAndAngel 一致）

完整包用当前版本号、**lite 包用版本号 + 1**（例如 full `1.0.0` / lite `1.0.1`），
便于一眼区分形态。两个包必须**同 Bundle Identifier**（`com.local.witchontheholynight`），
覆盖安装才不会丢 Documents 里的资源与存档。

### 中断/断电后如何续跑

```bash
./tools/preflight.sh                     # 10 秒体检（工具链/磁盘/资源/字体）
./tools/build_engine.sh macos release    # 续跑引擎（已编好的包不重编）
bash ./tools/chain_ios.sh                # iOS 链条：等静态库 → App → 双 IPA → 自查 → 报告备份
./tools/verify_ipa.sh dist/xxx.ipa       # 单独复验某个包
```

真机排查靠两样（**都不需要屏幕录制权限**）：
- 日志 `Documents/WitchOnTheHolyNight-debug.log`（含引擎自身日志与 `[won-font]`）
- 帧导出 `Documents/frames/*.bmp`（首帧 + 之后每 5 秒一张）

---

## 目录结构

```
WitchOnTheHolyNight_iOS/
├── app/                          Flutter 壳（iOS + macOS 双端）
│   ├── lib/
│   │   ├── debug_log.dart        分级日志 → Documents，1MiB 轮转，可自愈
│   │   ├── game_root.dart        资源定位（包内/Documents 多候选）+ 可续跑迁移
│   │   ├── engine_controller.dart 引擎生命周期 + 帧通路（IOSurface→CPU 回退）+ 输入
│   │   └── main.dart             单游戏壳（失败页列候选路径、常驻日志面板）
│   ├── test/core_test.dart       10 项单测（资源定位边界 + 日志行为）
│   └── ios/Runner/               Info.plist（Files 可见/横屏）、AppDelegate（音频/崩溃日志）
├── tools/
│   ├── xp3_tool.py               【只读】XP3 解包/自校验/编码探针/格式普查/.tft 解析
│   ├── setup_toolchain.sh        工作区内自建 ninja + 部署 vcpkg + 宿主工具体检
│   ├── fetch_engine.sh           按钉死提交拉引擎 + 建插件符号链接 + 应用补丁
│   ├── build_engine.sh           macos/ios 编译引擎（iOS 侧合并静态库 + 产物自检）
│   ├── build_app.sh              flutter 构建 + 平台差异（macOS 拷 dylib/重签名）
│   ├── build_ipa.sh              双形态 IPA（full/lite）
│   ├── verify_ipa.sh             出包后自查（结构/arm64/未签名/引擎符号/资源与字体）
│   ├── prepare_cjk_font.sh       取出 CJK 字体 + 写 default_font 偏好（中文出字必需）
│   ├── preflight.sh              构建前置体检（10 秒内查完主机/工具链/资源/字体）
│   ├── test_all.sh               一键跑三套测试
│   ├── smoke_macos.sh            端到端冒烟：自动启动 → 断言启动里程碑 → 截图
│   ├── git_checkpoint.sh         定时备份（只 add 本工程，拒绝外来文件）
│   ├── unattended_night.sh       无人值守流水线（等构建 → 装 App → 冒烟 → 报告 → 备份）
│   └── tests/                    脚本测试与 XP3 工具测试
├── docs/                         P0 报告 / 决策记录 / 无人值守记录（夜跑结果）
├── patches/                      引擎侧补丁（由 fetch_engine.sh 幂等应用）
├── work/                         【gitignore】日志/中间产物
├── dist/                         【gitignore】IPA 产物
├── _ref/                         【gitignore】引擎源码/ninja/vcpkg
└── 【KRKR】【汉化高压】魔法使之夜/    游戏本体（1.04 GiB，**gitignore**）
```

---

## 测试与体检

两件事分开：**开工前先体检**（避免烧了几小时才失败），**改完就跑测试**（把已踩过的坑钉住）。

```bash
./tools/preflight.sh          # 构建前置体检：主机/Xcode/工具链/vcpkg/磁盘/资源/字体
./tools/test_all.sh           # 一键跑全部测试（Python 抽样 400 条/归档，约 2 分钟）
./tools/test_all.sh --full-data   # Python 做全量校验（8908 条 / 1.04 GiB，较慢）
./tools/test_all.sh --fast        # 只跑不依赖真实数据的部分

# 端到端冒烟（需要先建好 macOS 产物）：自动启动 → 断言启动里程碑 → 截图
./tools/smoke_macos.sh            # 默认等 45 秒；--wait 90 可加长
```

| 套件 | 项数 | 覆盖什么（均针对**已真实踩过**的失败类型） |
|---|---|---|
| `tools/tests/test_scripts.sh` | 45 | 静态守门（语法/变量后跟非 ASCII/bash 3.2 兼容/严格模式）、6 个脚本的参数拒绝路径、补丁幂等判定、`prepare_cjk_font.sh` 在沙箱里的功能与幂等 |
| `tools/tests/test_xp3_tool.py` | 14 | P0 三条地基事实（XP3 可逆 / 脚本是 UTF-16LE / `.tft` 是 2870 字形日文集）、解密语义回归（重复查表那个坑）、magic 嗅探与编码探测 |
| `app/test`（Flutter） | 35 | 资源定位（6 种候选路径）、迁移（可续跑/只增不删/先落位后校验）、日志（分级/轮转/自愈/多行续行）、坐标换算（留黑边/退化尺寸/不越界）、引擎启动顺序与**帧通路降级**（假桥注入） |

> 体检脚本会明确告诉你「缺 pkg-config 该跑哪条命令」这类事 —— 这些坑当初都是在
> 编到一半（例如 zlib）才暴露的，白等过时间（见 `docs/DECISION_LOG.md`）。

## 复现命令

```bash
cd WitchOnTheHolyNight_iOS

# 0) 先体检（10 秒，能避免几小时白等）
./tools/preflight.sh

# 1) 工具链（全部装在工作区内，不动系统）
./tools/setup_toolchain.sh

# 2) 取引擎（钉死提交；同时建好 app/plugins 的符号链接）
./tools/fetch_engine.sh

# 3) 中文出字所需的字体（从游戏自带的安卓 APK 里取）
./tools/prepare_cjk_font.sh

# 4) 先编译 macOS 引擎并跑起来（第一次会触发 vcpkg 编译 126 个依赖，很久）
./tools/build_engine.sh macos
./tools/build_app.sh macos --with-game      # 资源随包，直接能跑
open app/build/macos/Build/Products/Release/*.app

# 5) iOS：编译引擎 → 构建 App → 出双 IPA
./tools/build_engine.sh ios
./tools/build_app.sh ios release
./tools/build_ipa.sh --both                 # dist/ 下得到 full 与 lite
```

### 关于首次构建的耗时（诚实说明）

vcpkg 要现场编译 **126 个包**（ffmpeg / opencv4 / angle(metal) / boost 全家桶 / libwebp /
libvorbis / …）。本机是 8 核虚拟机，实测：依赖阶段数小时量级，成功后会写入 vcpkg 的
binary cache，重复构建不再重编。`./tools/preflight.sh` 用来保证「不要白等」。

> 本机 `xcode-select` 指向 CommandLineTools，所有涉及 Xcode 的命令都要
> `export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer`（脚本里已默认带上）。

### 两个 IPA 怎么用（导入 LiveContainer）

| 形态 | 体积 | 用法 |
|---|---|---|
| `WitchOnTheHolyNight_x.y.z.ipa` | ≈1.1 GiB | **full**：导入即玩；首次启动后在面板里点「迁移资源到 Documents」 |
| `WitchOnTheHolyNight-lite_x.y.z.ipa` | ≈几十 MB | **lite**：先把资源拷进 App 的 Documents（`game/`），再启动；**日常 debug 用这个** |

两者 `CFBundleIdentifier` 相同 → 是**同一个 App**，覆盖安装不会丢数据容器。
**顺序很重要**：必须先装 full → 迁移 → 再用 lite 覆盖；反过来包内资源就没了。

资源放置（lite 路线）：文件 App → 我的 iPhone → 本应用 → 直接拖入 `game` 文件夹，
使其与 `data.xp3`、`patch.tjs`、`xp3filter.tjs`、`plugin/`、`font/` 同级。

### 排查（真机上不连电脑）

日志写在 **`Documents/WitchOnTheHolyNight-debug.log`**，原生侧未捕获异常也追加进同一文件。

- 手机上看：右上角半透明面板入口 → 状态/帧通路/资源路径 + 日志尾部；
- 一键发出来：面板里「复制完整日志」；
- 需要更细：面板里「打开 trace」（会把每帧与每次输入的坐标都记下来）。

---

## 关于「中文出字」（本工程最容易白忙一场的地方）

结论来自实测（详见 P0 报告 §6.2）：**中文不靠 `.tft` 出字，靠宿主机 CJK 字体**。

- 游戏确实在用预渲染位图字体（`override/kagwindow.override.tjs` 里调
  `.mapPrerenderedFont("筑紫明朝d.tft")`）；
- 但那 30 个 `.tft` 是**原版日文字形集**（30 个文件字形数完全一致 = 2870，
  中文样本 `为/这/孩/谧/发` 缺失）；
- 游戏自带的 8 个 `.xp3` 里**没有任何字体文件**；
- 安卓能显示，是因为 Kirikiroid2 的 APK 里内置了 `assets/DroidSansFallback.ttf`。

所以本工程 `tools/prepare_cjk_font.sh` 把同一个字体取出来放进 `font/`，
**引擎侧还需要在启动早期把它注册进字体系统**（`System.addFont` 等价调用或
`--cjk-font` 选项），否则整屏方框。注册补丁放在 `patches/`。

---

## 入库边界

游戏数据（8 个 `.xp3` + 安卓 APK，约 1.04 GiB）、引擎源码与 vcpkg（`_ref/`）、
构建产物（`app/build`、`dist/`、`work/`）、插件符号链接（`app/plugins/`，生成物）
一律**不入库**。见 [`.gitignore`](.gitignore)。

## 下一步

1. 等 vcpkg 依赖编译完 → 跑 macOS 端到端，**截图确认中文出字**；
2. 按结果决定：若中文为方框 → 写引擎侧字体注册补丁（`patches/`）；
3. 评估是否给 iOS 补 IOSurface 零拷贝通路（判断依据是面板里记录的降级原因）；
4. iOS 出包 → LiveContainer 验收（音频/存档/长时段稳定性）。
