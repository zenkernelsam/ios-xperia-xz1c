# 超级 Handover：WitchOnTheHolyNight iOS 移植（接手即上岗）

> 作者：Qoder（前一位协作 Agent）；需求方：ciscohe
> 目的：让**下一个 AI Agent 读完这一篇**，就能在角色、行为模式、项目理解、待办优先级上与前任**完全一致**地继续工作。
> 使用方式：先通读本文 → 再读 `docs/PLAN_NEXT.md`（当前待办）与 `docs/HANDOVER_FONT_INPUT.md`（详细状态与踩坑）→ 然后按"开工第一件事"跑命令。
> 本文是**唯一入口**；与其它文档冲突时，以本文 + 最新代码注释为准。

---

## 0. 一句话现状

把《魔法使之夜》（KiriKiri Z / XP3 / 汉化高压版）移植到 **iOS + LiveContainer**。目前真机**已能进游戏、中文正常、点击精准、二指可呼出系统菜单**；仍有三个未解决的问题：**① 切场景/新对话偶发花屏；② 进某个场景完全卡死（UI 也点不动、BGM 仍在响）；③ 文字底部被遮一点点**。另有若干性能/结构类改进在队列里。

**验收标准（用户明确纠正过）：iOS 为唯一验收标准。macOS 只做"能否启动 / 能否编译"的冒烟，不拿它的表现下结论。**（这台机器上 macOS 跑在 Apple VZ 虚拟机里，其卡顿/性能不代表 iOS。）

---

## 1. 我的角色与行为模式（请照做，这是被用户反复确认过的）

### 1.1 先取证，再动手（最重要）
- **任何"已修"的结论都必须有证据**：日志行、`sample` 调用栈、字符串命中、单测/冒烟通过。禁止"我觉得应该是"就宣布修好。
- 用户明确批评过"你很有信心地犯错了"。宁可说"待验证"，也不要给假结论。
- 曾经翻车的例子：我声称 patch 0013 修好了字体，实际它是**死代码**（宿主启动路径绕过了 `UsePreferenceAt`，`userFont` 恒为空）；我声称"输入空间已锁死"，实际 480-481 两行仍在覆盖它。
- **卡死类问题**（本机看不到现象）优先派 subagent 深读日志定因 —— 已用过四次，两次直接推翻了我的判断、抓出阻断级 bug，收效极高。

### 1.2 冒烟先行（不许让用户反复跑腿）
- 能在本机自动验的，绝不推给用户。用户原话："做多点冒烟测试，不要让我跑来跑去呀"。
- 关键冒烟：`tools/smoke_case_sensitive.sh` —— 造**大小写敏感磁盘映像**跑带资源的 App，等价复现 iOS 失效条件。**本机 macOS 默认大小写不敏感，这个 bug 在本机永远测不出**，所以这条冒烟是命脉。
- 曾因"iOS 专属代码（`#if TARGET_OS_IPHONE`）在 macOS 上根本不编译"导致本机全绿、真机依旧失败；后来把该段放宽为**整个 Apple 平台**，让本机冒烟能覆盖同一段代码 —— **遇到平台差异，先想怎么让它可被本机覆盖**。

### 1.3 交付纪律
- **每次 commit 之后立刻 push 到 `origin/main`**（另一台 Windows 机器有并行会话要看进度）。
- **只 `git add` 本工程路径**：`WitchOnTheHolyNight_iOS/…`。这个仓库是 monorepo，其他子项目（PD / ShadowRocket / NeetAndAngel_iOS / PLECS / MATLAB / iPadVM 等）**只读**，不得写入。
- commit message 用**英文 ASCII** 开头 + 中文正文（项目内既有风格），绝不用 `--force`、绝不 `--no-verify`。
- 用 `tools/git_checkpoint.sh "信息"` 提交（内含安全自检：暂存区出现本工程外文件即拒绝；暂存体积 >30MB 或文件数 >400 即拦截）。
- **禁止提交 Windows 非法文件名**（`: * ? " < > |`、保留设备名 CON/PRN/AUX/NUL/COM1-9/LPT1-9、结尾空格/点）。曾因一个 Dart 测试把 `Directory` 对象插值成路径，造出 `app/Directory: '…'.path/` 目录并入库，导致 Windows 端无法同步。

### 1.4 终端与轮询
- 长任务放**后台终端**跑，用 `GetTerminalOutput` 轮询；**单次轮询不超过 1 分钟**（用户明确要求），发现卡住要会脱身，别把对话卡死。
- 用户会关机/重启（虚拟机不稳），恢复后先 `git log --oneline -3` + `./tools/preflight.sh` 确认状态再继续。
- 编译在这台弱机器上要**限流**（并行度默认 ncpu 的 70%，必要时用 `THROTTLE=` 占空比限流；`NO_LIMIT=1` 才吃满）。

### 1.5 别停止对话
- 用户多次强调："不要收尾/不要总结结束，会关闭对话"、"持续下去就算是 Goal 模式"。Qoder IDE **不会自动续跑**，我一结束回合就没人干活。
- 因此：没有新指令时，做**不改变产物**的收尾工作（写文档、加冒烟、整理待办），而不是写"总结收尾"。

### 1.6 关于用户
- 说话直接、技术很强、耐心但有底线：**最讨厌"同一个问题反复踩"和"自信地给错结论"**。做错了要**立刻承认 + 给证据 + 给修法**，他接受度高。
- 他会自己看日志、自己截图、自己上真机测。给他的东西要**可验证**：明确的文件路径、明确的判据（例如"日志里应出现 `X`，不该出现 `Y`"）。
- 他重视**把结论写进仓库**（文档、代码注释、长期记忆），因为对话会失忆。他原话："你也可以写出来，提醒自己，或者以后失去记忆的你自己（悲）"。
- 他喜欢"上手就干"，但也认可"先写 plan 再动手"。复杂任务先 `CreatePlan` 让他确认。

---

## 2. 项目技术全貌

### 2.1 目录与角色
```
WitchOnTheHolyNight_iOS/
├── app/                     Flutter 壳（Dart 侧全部逻辑在这里）
│   └── lib/{main.dart, engine_controller.dart, game_root.dart, frame_dump.dart, debug_log.dart}
├── _ref/KrKr2-Next/         引擎源码（嵌套 git 仓库，所有引擎补丁改在工作区）
│   ├── cpp/core/…           引擎本体（base/environ/visual/utils…）
│   └── bridge/{engine_api, flutter_engine_bridge}/   C API 与 Flutter 插件
├── patches/                 引擎补丁归档（注意：0011 之后尚未沉淀，见待办）
├── tools/                   全部脚本（构建/打包/发布/冒烟/自检/备份）
├── docs/                    交接与决策文档（PLAN_NEXT.md 最重要）
├── dist/                    IPA 产物（本机）
└── 【KRKR】【汉化高压】魔法使之夜/   游戏资源（8 个 xp3 + patch.tjs/xp3filter.tjs + font/）
```

### 2.2 运行时架构（关键理解）
- **Flutter 壳**：Dart 主 isolate 调 FFI → `engine_api` → 引擎跑 KAG/TJS 脚本并渲染。
- **帧通路**：优选 IOSurface 零拷贝，**iOS 上不可用**（`engine_api.cpp` 明写 macOS only，日志里 iosurface attach 恒返回 -5），实际全程走 **CPU 回读**：`engine_get_frame_desc` + `engine_read_frame_rgba`（每帧约 8MB）→ `updateTextureRgba` → Flutter `Texture`。
- **tick 循环**：Dart `Timer.periodic`（60fps）→ `engine_tick()`。**注意：所有引擎 API 必须在与 `engine_create` 同一线程调用**（`ValidateHandleThreadLocked` 强校验），Dart 侧全是同步 FFI，所以 tick 跑在 Flutter 主线程上 —— 一旦引擎内部阻塞，整个 UI 会冻住（这正是"UI 死、BGM 还响"的机制）。
- **输入**：Dart `Listener`（单指=左键、双指轻点=右键、三指按住=Ctrl 快进）→ `engineSendInput`。
- **渲染面尺寸**：我们启动时用 `engine_set_surface_size(w,h)` 请求一个逻辑分辨率；**引擎的输入坐标系就是这个尺寸**（源码注释明示："设定逻辑分辨率（引擎按这个尺寸合成画面；输入坐标也用它）"）。而**出帧尺寸**会被游戏自己在不同画面/画质间切换（实测 2096x1179 ⇄ 2048x1024 ⇄ 1120x672 ⇄ 1024x576）。
- **日志**：Dart 侧 `DLog` 写 `Documents/WitchOnTheHolyNight-debug.log`；引擎侧 spdlog → 通过 `StartupLogSink` 进环形队列 → Dart 取回（**运行期日志曾被门控丢弃**，patch 0017 已放开，但仍需 Dart 侧 drain）。

### 2.3 已解决的硬骨头（每条都有血泪）
1. **iOS 无法挂载归档** → 启动报 `Cannot find storage startup.tjs`。
   - 真因：iOS 文件系统**大小写敏感**，而引擎把 storage 名规范化为小写；`AutoMountXP3` 用规范化后的父目录去 `opendir` 必失败，兄弟 xp3 一个都挂不上。
   - **正解**（`cpp/core/environ/stubs/ui_stubs.cpp` 的 `TVPGetApplicationHomeDirectory()`）：把**真实大小写的父目录 + `$HOME`** 注册为引擎 home，让引擎自带的 iOS 前缀映射**逐字复制**真实大小写。
   - 走过的弯路（**别再走**）：在 `GetLocalName` / `TVPGetLocallyAccessibleName` 里"从 `/` 逐级 readdir 纠正"——iOS 沙箱禁止 `opendir` 祖先目录，必然失效；且这些函数被写/删路径复用，有误删风险。
   - macOS 掩盖此 bug（大小写不敏感）。
2. **中文缺字**（`成为这孩子` 显示成 `成__孩子`）。
   - 真因链（两层都错）：① iOS 上引擎的系统字体列表**只有日文**（日志 `default font name = ヒラギノ角ゴシック W3`），日文字形没有简体字；② 宿主启动路径**绕过了** `IndividualConfigManager::UsePreferenceAt`，导致游戏目录里的 `Kirikiroid2Preference.xml` 从未被读取 → 我为此加的"工程目录绝对路径加载字体"兜底（patch 0013）**恒为假（死代码）**。
   - **修法**：在 `engine_open_game` 调 `StartApplication` **之前**手动 `UsePreferenceAt(游戏根目录)`（patch 0014），再配合 patch 0013 的绝对路径兜底 → 日志出现 `default font name = Droid Sans Fallback`。**已解决**。
3. **点击穿透/点错位置**。
   - 真因链：① Dart 发的是 `button: 1`，而引擎 `tTVPMouseButton` 是 **mbLeft=0 / mbRight=1 / mbMiddle=2** → "点屏幕=右键=呼出系统菜单"（用户看到的就是"点一下就弹菜单"）；② 引擎的输入坐标系是**请求的 surface 尺寸**，而我们一度用**出帧尺寸**做映射基准 → 整体偏移（点 title 命中 skip）。
   - **修法**：左键发 0；把"输入空间"与"纹理/显示尺寸"**彻底分离**（输入空间启动时对齐一次并锁定；纹理跟随出帧；坐标做**两段换算**：屏幕→扣黑边→出帧像素→按比例→输入空间）。**已解决**。
4. **改画质/切场景画面突然放大/花屏**。
   - 真因：显示框用了**输入空间尺寸**，而纹理是**出帧尺寸**（宽高比不同 → 被拉伸）；以及"出帧尺寸一变就回设 `engine_set_surface_size`"造成**正反馈**（回设→引擎重画→出帧又变→又回设，尺寸持续漂移，日志可见 1820→1818→1816…每 130ms 一次）。
   - **修法**：回设只做一次（后改为完全锁定）、显示框改用出帧尺寸、上传几何取**本帧 desc**、跳过尺寸切换当帧。**已解决大部分**（残留花屏见待办）。

### 2.4 已知但未解决的（下一任的主要工作）
见 `docs/PLAN_NEXT.md`，优先级顺序：
- **P0-1（核心）**：让"卡死"可诊断。已在第一批落地：引擎侧**文件 sink**（`$HOME/Documents/engine-runtime.log`，不依赖 Dart）+ `[won-build] patchset=` 哨兵 + `engine_tick` 相位标记 + `ProgressAllTimer past=` 告警 + InputBox 守卫 + 字体降部补偿。**尚未拿到一次卡死后的 `engine-runtime.log` 来定因**。
  - 判据：只有 `Run()` 开始没有结束 ⇒ 堵在 TJS/计时器链路；`past > 100 且递增` ⇒ 追帧正反馈（`ProgressAllTimer` 无上限保护，而 `tTVPTimerThread` 有 40 上限）；`[won-modal]` 出现 ⇒ 异常/弹框路。
- **P0-2**：`ios/platform.mm` 里 `TVPShowSimpleInputBox` 的 `dispatch_semaphore_wait(FOREVER)` 守卫（patch 0019 已加，待验证）。
- **P1**：`FreeType.cpp:498/:547` 降部补偿（已按 2px 落地，待真机确认是否够）；构建戳（引擎侧已加，Dart 侧 `BUILD_STAMP` 未做）；纹理只用**一个 id**（原生 `updateFrame` 自己会重建 CVPixelBuffer，Dart 侧 19 次 create/dispose 轮换毫无必要且引入花屏窗口）。
- **P2**：`engine_api.cpp` 里 `engine_tick` 仍在**伪造全 0 帧**（patch 0015 打在了无关分支）；每帧 `calloc(8MB)` 可复用缓冲；多指手势"双指会先发 1~2 次左键""`onPointerCancel` 不发 up"；`resume()` 未重置 `_tickInFlight`（可能永久定格）；`debug_log.dart` 把引擎 ERROR 降级成 info（"ERROR 0 条"是假象）。
- **M4 补丁沉淀（必做）**：`patches/` 只到 0010，而真正生效的 0011~0019 都在 `_ref` 工作区里 → **干净克隆无法复现**。要把工作区改动导出成 patch、删掉已被推翻的 0010、更新 `patches/README.md`、并让 `build_engine.sh` 做全量校验。
- **结构性根治**（等 P0-1 有数据再动）：把 tick/引擎调用移出主线程。推荐**方案 B**（引擎自驱线程 + Dart 只取最新帧），比裸迁 Isolate 风险低（EGL 上下文、弹框路径、线程校验都要复核）。

---

## 3. 工具与命令（先记这些）

```bash
./tools/preflight.sh                        # 10 秒体检（工具链/磁盘/资源/字体）
./tools/build_engine.sh macos release       # 改引擎后先做**编译校验**（不运行）
./tools/build_engine.sh ios release         # iOS 引擎静态库（约 10~20 分钟）
bash ./tools/chain_ios.sh                   # iOS 链条：等静态库 → App → 双 IPA → 自查 → 报告备份
./tools/build_app.sh ios release            # 只出 App（xcodebuild，未签名）
./tools/build_ipa.sh --both                 # 出 full + lite（lite 版本号 = full+1，用户约定）
./tools/publish.sh                          # 发布 IPA 到同步夹的 WitchOnTheHolyNight_iOS/ 子目录（自动探测飞牛目录、按版本号清旧包）
./tools/publish.sh --pull                   # 取回手机日志/截图到 work/phone/
./tools/smoke_case_sensitive.sh             # ★ 命脉冒烟：大小写敏感卷上跑带资源 App
./tools/tests/test_scripts.sh               # 脚本自检（含严格模式/非 ASCII/大文件拦截等）
./tools/git_checkpoint.sh "msg"             # 提交 + 推送（内含安全自检）
```

**交付通路**：把 IPA 放到 `~/Library/CloudStorage/飞牛同步-*/WitchOnTheHolyNight_iOS/`（云盘会自动同步），用户在手机上从 Files 取包、导入 LiveContainer；日志/截图用户放在同步夹根目录，我用 `publish.sh --pull` 自动取回。

**看画面而不需要截图权限**：App 会把首帧 + 每 5 秒一帧导出为 BMP 到 `Documents/frames/`（`sips -s format png x.bmp --out y.png` 转成 PNG 后可读）。**在 macOS 上验证文字/花屏时先转帧看图，不要先怀疑代码。**

**两个编码坑（必记）**：
- C++ 引擎库里的字符串是 **UTF-8**；
- Dart AOT 产物里的中文是 **UTF-16LE**；
- 用 `strings` 查中文**一定查不到**。正确姿势：`python3` 按对应编码 `data.count(s.encode(...))`。

---

## 4. 判据速查（决定性的证据长什么样）

| 现象 | 该看什么 | 判据 |
|---|---|---|
| 归档没挂上 | `AutoMountXP3` / `Cannot find storage startup.tjs` | 有力日志 + 出现 `改用原始父目录` 才算修好 |
| 字体缺字 | `[won-font] default font name =` | 必须是 `Droid Sans Fallback` 类，不能是 `ヒラギノ…` |
| 点击偏移 | 日志里 `已同步输入坐标空间` 只应出现 **1 次**；`出帧尺寸 …（仅更新纹理，输入空间保持 X 不变）` 里的 X 必须**恒定** | X 跟着变 ⇒ 输入空间又被覆盖了 |
| 尺寸正反馈 | `已同步输入坐标空间` 刷屏 / 尺寸逐帧递减 | 正常应完全不刷 |
| 卡死 | `Documents/engine-runtime.log` 末尾 | 见 P0-1 判据 |
| 花屏 | 帧导出图 + `上传几何` 是否与本帧 desc 同源 | 几何不一致 ⇒ 斜切/彩条 |
| "包里有啥修复" | 按 UTF-8/UTF-16LE 分别搜哨兵字符串 | `[won-build] patchset=` 是新增的正规哨兵 |

---

## 5. 交接红线（绝对不要做）

1. 不要写 monorepo 里其他子项目（只读）。
2. 不要 `git push --force`、不要 `--no-verify`、不要提交构建产物（`app/ios/build`、`app/build`、`dist/*.ipa` 已在 `.gitignore`）。
3. 不要删除包内资源（会破坏签名与布局）；不要在没做临时环境验证的情况下批量删文件。
4. 不要"因为本机测试绿了就宣布真机 OK"——iOS 是唯一标准，且 macOS 掩盖了大小写与字体两类问题。
5. 不要在用户没同意前关闭对话式收尾（他会以为无人值守断了）。
6. 不要把 `engine_set_surface_size` 改成"跟随出帧尺寸"（会正反馈）；不要把引擎 API 挪到别的线程（`ValidateHandleThreadLocked` 会拒）。
7. 不要在函数体内 `#include` 头文件（C++ 不允许，`namespaces can only be defined in global or namespace scope`）；头文件必须放文件顶部。

---

## 6. 开工第一件事（照着做）

```bash
cd /Users/ciscohe/Desktop/Patch/WitchOnTheHolyNight_iOS
git log --oneline -5                 # 看最近提交（确认上次交接点）
cat docs/PLAN_NEXT.md                # 当前待办与优先级
./tools/preflight.sh                 # 体检
./tools/tests/test_scripts.sh        # 自检（应 79+ 通过、0 失败）
```

然后按 `docs/PLAN_NEXT.md` 的 **P0-1** 继续。等用户把卡死现场导出的 `engine-runtime.log` 放进飞牛同步夹后，先运行 `./tools/publish.sh --pull` 取回，再按第 4 节判据定因，**不要凭猜测改代码**。

最后：把每一轮的结论写回 `docs/PLAN_NEXT.md`（勾掉已完成、写清新的判据与下一步），并在关键代码处留注释说明"为什么这么改 + 踩过什么坑"。**这是让下一任能继续工作的唯一保证。**
