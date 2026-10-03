# 决策记录 · WitchOnTheHolyNight iOS

> 记录「为什么这么选」。每条都写清**依据**（可复现的证据，不是印象）、
> **影响**，以及**被否掉的备选与原因** —— 后续推翻某个决定时，
> 先读这里，避免重复走一遍已经排除的路。

---

## 决策 1 · 引擎选 krkr2 系（KrKr2-Next），不选 krkrsdl2

**结论**：以 [reAAAq/KrKr2-Next](https://github.com/reAAAq/KrKr2-Next) 为引擎基座。

**依据**（三条独立证据，都指向同一结论）

1. **依赖清单直接对上本作的资源格式**：`vcpkg.json` 里同时有 `libwebp`、
   `libvorbis`、`opusfile`、`ffmpeg`、`oniguruma`、`uchardet`、`spdlog`，
   并且为 `osx | ios` 选了带 `metal` 特性的 `angle`。
2. **源码级能力核验**（`docs/P0_PROBE_REPORT.md` §6）：
   - `.tft` 预渲染字体：`core/visual/PrerenderedFont.cpp:43` 逐字比对本作实测到的
     魔数 `"TVP pre-rendered font\x1a"`，并有 `MapPrerenderedFont()`；
   - WebP（本作大量 `.png` 实为 WebP）：`core/visual/LoadWEBP.cpp`；
   - TLG5/6：`core/visual/tvpgl.cpp`；Ogg Vorbis：`core/sound/VorboseWaveDecoder*`；
   - UTF-16LE 脚本：`core/base/TextStream.cpp` 识别 BOM；
   - XP3 提取滤镜 TJS API：`plugins/xp3filter.cpp`。
3. **本作资源是为 Kirikiroid2 的能力集定制的**：`patch.tjs` 把 Win32 插件全部
   打桩、`Plugins.link("kirikiroid2.dll")`，而 KrKr2-Next 正是基于 krkr2
   （Kirikiroid2 开源版）重构，README 明说阶段目标是「与 Z 大闭源版兼容性持平」。

**影响**：iOS/Android 两条通路同源，安卓上已验证可跑的本作，在 iOS 上的主要
不确定性收敛到「平台层（渲染/音频/文件路径）」而不是「脚本与解码」。

**被否掉的备选**
- `krkrsdl2`：引擎质量最好，但官方明写**不支持未修改的商用游戏**，且新版**删掉了
  Ogg Vorbis**、只吃 Unicode、没有 `kirikiroid2.dll` 等价物 → 本作会撞上
  多个硬伤。留作「未来想要更干净的引擎」时的候选。
- `krkr2`(2468785842) 自加 iOS 平台层：兼容性最贴近安卓，但**无 iOS 目标**，
  要自己写平台层，工作量最大。
- Android 模拟器 / Wine：LiveContainer 下不可行，直接排除。

---

## 决策 2 · 引擎提交钉死，不跟 main

**结论**：`ENGINE_PINNED_REF=1abd1ed4e8aec7abd5d2524c3a9ad7886880602f`，
写死在 `tools/fetch_engine.sh`。

**依据**：引擎处于活跃开发阶段（README 自述「尚未发布稳定版本」，iOS 通路还在
「修复 OpenGL 渲染」）。跟 main 会出现「昨天能编、今天编不过」——这类问题最难查。

**影响**：要升级时改一个变量 + 在本文档追加一条记录。

---

## 决策 3 · 插件用符号链接，不复制进本仓库

**结论**：`app/pubspec.yaml` 依赖 `plugins/flutter_engine_bridge`，该路径是
`tools/fetch_engine.sh` 创建的符号链接，指向引擎仓库里的同一目录。

**依据**：插件与引擎 C API（`bridge/engine_api/include/engine_api.h`）必须**同版本**。
复制一份必然漂移（比如新增了 `createSurfaceTexture` 而 Pub 侧没有）。
符号链接在 `git` 里不入库（`app/plugins/` 已 ignore），因为它是生成物 ——
入库会让新克隆的人得到悬空链接。

---

## 决策 4 · 先 macOS 验证，再上 iOS

**结论**：先在 macOS 上用同一份游戏数据跑通，再处理 iOS 平台层。

**依据**：两端**引擎代码相同**，差别只在渲染/音频/文件路径的平台层。
而真正未知的是「本作的数据能否被这套引擎吃下」（解码器、字体、脚本）。
在 macOS 上验证这件事，成本最低（引擎仓库自述 macOS 进度最靠前），
且能拿到可复制的截图证据；反过来先在 iOS 黑盒里试，会同时面对两类问题。

**影响**：`tools/build_engine.sh macos` 是第一步；`build_engine.sh ios` 排在后面。

---

## 决策 5 · iOS 帧通路：先试 IOSurface，失败自动降级 CPU 回读

**结论**：`lib/engine_controller.dart` 先尝试 `createIOSurfaceTexture` +
`engineSetRenderTargetIOSurface`；只要任一步失败，就**明确记日志**并降级到
`createTexture` + `engineReadFrameRgba` + `updateTextureRgba`。

**依据**：引擎 C API 注释写着 `engine_set_render_target_iosurface` 是
"Platform: macOS only"，`engine_api.cpp:1906` 会回 `"IOSurface render target is
only supported on macOS"`；而插件的 iOS Swift 侧**已经实现了** IOSurface 纹理创建
（`EngineIOSurfaceTexture`）。也就是说：iOS 零拷贝可能只差引擎侧那一小段。

**影响**：
- CPU 回读能跑但很重（1080p RGBA 每帧约 8 MB，60fps ≈ 480 MB/s 内存搬运），
  所以「要不要给 iOS 补 IOSurface 通路」是个值得做的优化 —— 
  日志里那条降级原因就是判断依据。
- 先有可用画面，再谈性能。帧通路状态（`FramePath`）在面板里可见。

---

## 决策 6 · 资源双路径 + full/lite 双 IPA；迁移方向 fixed → Documents

**结论**：与 NeetAndAngel_iOS 完全同构：
- `full` IPA：资源随包（`Runner.app/game/`），启动后可在面板里「迁移资源到 Documents」；
- `lite` IPA：不含资源，资源放 Documents —— **日常 debug 构建用它**（出包快）；
- 两者同 `CFBundleIdentifier`，是**同一个 App**，覆盖安装保留数据容器。

**依据**：
1. 资源 1.04 GiB，每次出包都打包进去太慢（且 LiveContainer 导入也慢）；
2. 覆盖安装会**整体替换 App 包**，包内 `game/` 会随旧包消失 ——
   所以「趁还装着 full 包」把资源迁进 Documents 是唯一安全时机；
3. 存档与日志本来就写在 Documents，迁移后资源与存档同处一个能跨更新存活的地方。

**被否掉的备选**：把资源做 Flutter `assets`。会让打包器把 1.04 GiB 再复制一份并
登记进 AssetManifest，且引擎本来就需要**真实文件路径**（它按 storage 名读文件，
不认 Flutter 的 asset 通道）。

---

## 决策 7 · 中文出字靠「宿主机 CJK 字体」，不靠 `.tft`

**结论**：新增 `tools/prepare_cjk_font.sh`，从游戏自带的 Kirikiroid2 APK 里取出
`assets/DroidSansFallback.ttf`（7.2 MB，Apache-2.0）放进资源目录的 `font/`，
并在引擎启动早期注册进字体系统。

**依据**（实测，见 `docs/P0_PROBE_REPORT.md` §6.2）：
- 游戏确实在用预渲染字体（`override/kagwindow.override.tjs` 调 `.mapPrerenderedFont`）；
- 但那 30 个 `.tft` 是**原版日文字形集**：30 个文件字形数完全一致 = 2870
  （CJK 表意 2422 + 假名 177 + ASCII 95 + …），中文样本里 `为/这/孩/谧/发` 缺失；
- 游戏自带的 8 个 `.xp3` 里**没有任何字体文件**（逐归档确认）；
- 安卓能显示中文，是因为 Kirikiroid2 的 APK 内置了那个 CJK TTF。

**影响**：**不做就是整屏方框**，属 P0。`patch.tjs` 里把 `mapPrerenderedFont`
置空正好与此吻合 —— 汉化组是在**强制走 TTF**。

**遗留**：引擎侧的注册动作（`System.addFont` 等价调用或 `--cjk-font` 选项）
需要一段引擎补丁，放在 `patches/`，由 `tools/fetch_engine.sh` 幂等应用。

---

## 决策 8 · 离线解密作为地基，并坚持「不改剧本，只增删资源」

**结论**：`tools/xp3_tool.py` 全部为**只读**；任何瘦身/转码只允许「增删资源文件、
不改剧本与引擎脚本」。

**依据**：本作的加密完全在 TJS 层（`xp3filter.tjs`），离线可 100% 复现
（8908/8908 条目 adler32 自校验通过）。而剧本里有大量 `[eval]` 动态拼接路径
（NeetAndAngel 里同类情况有 229 处），逐处改写风险极高。

**影响**：需要换格式时（例如将来真要转码 WebP/OGG），走「同名不同扩展名回退」
或「同名替换」策略 —— 由壳层或引擎按 magic 嗅探解决，不碰剧本。

---

## 决策 9 · 依赖裁剪：先记下，暂不动

**结论**：`vcpkg.json` 里的 `bullet3` 在本工程**零引用**（CMake 与代码里都搜不到
`bullet`/`btCollision`/`bullet/bt`），属历史遗留；但**本次不删**。

**依据**：删它需要改上游 manifest（升级时会冲突），而当时 vcpkg 已经在下载依赖，
重启会丢掉已下的部分，净收益≈0。

**影响**：等某次需要重建时再一起处理；`libgdiplus` 则**不能删** ——
它是 Apple/Linux 上 `plugins/layerex_draw` 的真实依赖（非 Windows 分支
`find_package(libgdiplus CONFIG REQUIRED)`）。

---

## 决策 11 · 先 macOS 验证、再 iOS；但 iOS 引擎可在 macOS 编完后并行开跑

**结论**：先用 macOS 跑通「这份游戏数据能否被引擎吃下 + 中文是否出字」，再把 iOS 引擎构建拉起来。

**依据（成本对比）**

| | macOS | iOS |
|---|---|---|
| 依赖 | 与 iOS 同一批包，编一次即可 | 另一个 triplet（`arm64-ios`），126 个包**全部重编**，数小时 |
| 迭代代价 | 改完重跑几分钟 | 编引擎 → 出 IPA → 导入 LiveContainer，一轮很久 |
| 证据强度 | 有界面/截图（像素级） | 只能看日志 |

而两端**引擎代码相同**，差异只在平台层；所以「脚本/解码/字体」这些真正的未知在
macOS 上能等价验证。

**关键前提（决定了可以并行）**：中文方案是**资源/配置层**改动（`font/` +
`Kirikiroid2Preference.xml` 的 `default_font`），**不是引擎改动** —— 所以就算验证结果
要求调字体，也不需要重编 iOS 引擎。因此 macOS 引擎一编完，iOS 引擎就可以并行开跑。

---

## 决策 12 · 宿主工具缺失统一前置体检（pkg-config、autotools 两课）

**结论**：`build_engine.sh` 开跑前硬校验 pkg-config / autoconf / automake / libtoolize；
`preflight.sh` 把这些当作 FAIL 项；PATH 里固定带上 libtool 的 gnubin 目录。

**依据（两次真实踩坑，都在“烧掉一小时后”）**
1. `zlib` 在 fixup 阶段报 `Could not find pkg-config`（vcpkg 不会自己下载它）；
2. `gperf` 报缺 `autoconf/automake/autoconf-archive`；而且 **libtoolize 特别容易漏** ——
   Apple 只提供 `libtool`，Homebrew 的 `libtoolize` 在 `/opt/homebrew/opt/libtool/libexec/gnubin`。

**影响**：同类问题以后在 10 秒体检里暴露，而不是等一小时。

---

## 决策 13 · 无人值守：后台终端托管 + 流水线自愈 + 定时备份

**结论**：长任务一律用 **Qoder 后台终端**托管（有 terminal_id，可随时查、不会丢）；
流水线每分钟确认「构建进程是否还活着」；每个有意义的小结都 git 提交并推送。

**依据**
- Qoder IDE **不会**自动续跑对话：一旦我结束回合，无人值守就断在那里 —— 所以必须持续保持推进；
- 实测发生过：构建因 gperf 失败退出，而流水线**仍在空等到 8 小时超时**（盲点）；
- 备份脚本曾把推送失败静默吞掉（已修）。

**影响**：`tools/unattended_night.sh` 现在会在构建死掉且无产物时自动重启（限 3 次）；
`tools/git_checkpoint.sh` 只 add 本工程目录，并拒绝提交外来文件。

---

## 决策 15 · XP3 必须与工程目录**同级**（引擎只扫父目录）；App 层用符号链接垫片兼容「自然放法」

**结论**：资源布局定为 `…/game/`（松散脚本/字体/偏好/plugin）+ `…/*.xp3`（工程目录的同级）；
同时 App 层提供 `prepareEngineRoot()`，对「一个文件夹装所有 xp3」这种自然放法自动建符号链接垫片。

**依据（实测血泪，花了一小时定位）**：
引擎的 `AutoMountXP3` 只扫**工程目录的父目录**里的 `*.xp3`，并跳过与工程目录同名的
那一个（`core/base/impl/StorageImpl.cpp:1523-1545`）。而所有人自然的放法（包括本工程
最初的脚本、以及用户把资源拖进 Documents 的做法）都是「xp3 放在工程目录**里面**」——
那样一个归档都不会被挂载，表现是启动失败：
```
[won-exception] 启动/运行异常：Cannot find storage startup.tjs
```
（`startup.tjs` 就在 `data.xp3` 里，所以“找不到它”的真实含义是“一个归档都没挂载”。）

**为何两层都要（不能只做一层）**：
- 脚本层（`build_app.sh` / `build_ipa.sh` / `verify_ipa.sh` 三处必须一致）：随包资源可控，
  直接放成引擎要的布局；
- App 层：用户把资源放进 Documents 时**不可能要求他手动把 xp3 挑到上一级**，
  所以用垫片 —— `staging/project → 工程目录` + `staging/*.xp3 → 各归档`，
  **不搬 1 GiB 文件、只建符号链接**，然后把 `staging/project` 交给引擎。

**代价/边界**：多一层间接；垫片建在缓存目录（可清）；若两处都没 xp3 则保持原状并告警，
让失败页去说原因（不掩盖问题）。

---

## 决策 14 · 构建产物与缓存全部落在工作区内

**结论**：`VCPKG_DEFAULT_BINARY_CACHE` 固定为 `<repo>/_ref/vcpkg-cache`；
依赖源码/编译树/安装树都在 `_ref/` 与引擎的 `out/` 下。

**依据**：vcpkg 默认把二进制缓存写到 `~/.cache/vcpkg`（实测 322MB，已在工作区之外）。
明确「删 `_ref/` 就等于完全清干净」这个边界，避免往用户主目录里累积东西。

**已知的、必要的工作区外写入**（如实记录）：
- Homebrew 包：`pkgconf`、`autoconf`、`automake`、`autoconf-archive`、`libtool`
  （缺它们 vcpkg 编不过；可用 `brew uninstall` 移除）；
- App 的沙箱容器 `~/Library/Containers/com.local.witchontheholynight`（运行调试日志）。

---

## 决策 10 · 日志：分级 + 落 Documents + 可自愈 + 原生异常并入同一文件

**结论**：见 `app/lib/debug_log.dart` 与 `app/ios/Runner/AppDelegate.swift`。

**依据**：本作在 iOS 上的失败几乎全是**静默**的（黑屏/白屏/方框/画面不动），
排查发生在**真机 + LiveContainer** 里。因此：
- 分级（`trace` 给每帧/每次输入，`debug` 给生命周期）—— 默认 debug，
  面板里可临时提级复现细节；
- 单文件 1 MiB 自动轮转（不能写满磁盘，也不能丢掉启动期日志）；
- **写盘前检查文件存在性**：LiveContainer 重签名/迁容器会让文件消失而父目录还在，
  直接 append 会静默失败；
- 原生侧未捕获异常（NSException）**追加到同一文件** —— 闪退也要留线索；
- 明确**不使用依赖进程身份的 API**（SchoolBox 实测：在 LiveContainer 里按宿主身份
  创建 background URLSession 会抛 ObjC 异常并杀掉宿主）。

---

## 决策 15（patchset=0020）· 真机卡死定因与修复包

**取证**：`work/phone/WitchOnTheHolyNight-debug.log` 两局（19:26:10→39、
19:27:05→25）死亡模式一致——反复「出帧尺寸稳定为 1024x576（连续 8 帧）→
采纳并重建纹理」连击（一局 17 次），最后一行停在「采纳 2048x1024」，
之后 Dart 静默 ~26s → 进程重启（iOS 看门狗杀）。

**根因 A（帧尺寸基准错位，Dart 侧）**：`engine_controller.dart` 拿
`_surfaceWidth/_surfaceHeight`（锁定**输入空间** 2096x1179）当「已采纳出帧
尺寸」基准。凡出帧≠输入空间的界面（系统菜单 2048x1024 等），每 8 帧
重新采纳→重建纹理→跳帧，部分路径还触发 `engine_set_surface_size` 改输入
空间，构成正反馈。修复：独立 `_adoptedFrameWidth/Height` 做采纳基准；
输入空间只在首组稳定尺寸≠请求值时同步一次；**纹理全程单 id**
（原生 `EngineHostTexture.updateFrame` 自己 resize CVPixelBuffer）。

**根因 B（追帧无上限，引擎侧）**：`TVPTimer::ProgressAllTimer()` 按墙钟
逐槽补跑 onTimer 且无上限（`tTVPTimerThread::Execute` 有 `n>40` 丢弃）。
CPU 回读慢路径上一次拖慢 → past 增大 → 补跑更多 → 更拖慢的正反馈，
`engine_tick` 同步 FFI 永不返回 = 主线程冻死 → iOS 杀进程。已加 40-cap
快进丢弃（`TVPTimer.cpp:127`）。

**修复包清单（0020）**：
- 引擎：`[won-hang]` 看门狗线程（create 起/destroy 停，只读原子量+主线程
  CPU 增量，不碰 impl->mutex）；`WonApiScope` 相位标记推广到
  tick/send_input/get_frame_desc/set_surface_size/read_frame_rgba；
  删 `engine_tick` 里「读帧失败→伪造全 0 帧」兜底；patchset 哨兵升到
  0020 并在 HOME 缺失时告警。
- Dart：Bug A；手势重写（`_PointerTrack` 按 pointer 存 button/位置/
  downSent；单指 down 延迟 100ms 判定窗；双指=右键仅抬起后一次；
  三指=Ctrl；cancel 补 up）；`resume()` 复位 `_tickInFlight`；
  tick 每 120 帧 drain 引擎日志；`DLog.block` 按行前缀分流级别；
  启动/stop 时把 `$HOME/Documents/engine-runtime.log` 镜像到 App
  Documents 的 `engine-runtime.prev.log`（native sink 会截断）。
- FFI(dart)：`readFrameRgba*` 复用常驻原生缓冲（原每帧 ~8MB
  calloc/free → 60fps ≈480MB/s 分配颠簸）。
- 工程化：M4 补丁沉淀完成——`patches/0011-ios-fixes-bundle-0011-0020.patch`
  合集 + `patches/vcpkg/`（0006/0007）归位，修了 fetch_engine.sh 对
  vcpkg 补丁会 die 的隐患（子目录隔离）。

**验证（本机）**：`build_engine.sh macos release` ✓（产物含
`patchset=0020`/`won-hang` 字符串）；`flutter analyze` 0 issue；
`smoke_case_sensitive.sh` 5/5；`test_scripts.sh` 79/79。
**iOS 真机验证未做——不能宣布卡死已修**，验证清单见 PLAN_NEXT P0 节。

**遗留嫌疑**：`Application->Run()` 在 `impl->mutex` 内执行；若 0020 包
仍卡死，`[won-hang]` 的 API 名 + CPU 增量会区分「锁等待」与「忙等」，
据此决定是否把 Run() 挪出锁。

---

### 0021（2026-10-01 夜）：真机二报 —— iOS 零拷贝通路打通 + 变形闪回修复

**新日志取证（20:53 会话，0020 包）**：
- **无 [won-hang]**：引擎没有卡在某个 API >3s —— 不是锁死。
- **卡死定因**：`past≈32` 稳态贯穿全程 = 每个 engine_tick 耗时 ~32ms。
  CPU 回读每 tick 要搬 ~8MB×3（glReadPixels 同步停顿 + FFI 拷贝 +
  MethodChannel 拷贝 + vImage BGRA 转换），60fps 目标下主线程被完全打满
  （实测只有 ~31fps 余量），触摸/系统事件挤不进主线程 → iOS 看门狗
  ~20s 杀进程 = 「画面冻住→闪退」。
- **变形闪回定因**：`engine_get_frame_desc` 报的「出帧尺寸」实际是当帧
  末尾的 `GL_VIEWPORT`——引擎内部渲染时切到过渡层（1120x672/2048x1024/
  24x24）会让 desc 跟着变。单指点对话时引擎短暂出 1120x672 ~265ms
  （日志 20:53:31 实测），旧代码 pending 期（<8帧）**照常上屏并把
  _frameWidth 同步过去** → 显示框随过渡尺寸抖 = 用户看到的「突然放大」。

**修复（patchset=0021）**：
1. `krkr_egl_context.cpp`：摘掉 `AttachIOSurface` 的 `TARGET_OS_OSX` 门 ——
   iOS ANGLE Metal 库已编译 `IOSurfaceSurfaceMtl`/`eglCreatePbufferFrom-
   ClientBuffer`/`eglBindTexImage`（nm 实证），podspec 已链 IOSurface。
   iOS SDK 无 umbrella header → 用 `<IOSurface/IOSurfaceRef.h>`。
   若真机 attach 仍失败会照旧降级 CPU 回读（Dart 侧 331-367 有完整降级链）。
2. `engine_api.cpp`：iosurface 模式下 `engine_get_frame_desc` 恒报
   IOSurface 尺寸（不再读 viewport）→ desc 恒定 → Dart 永不换档；
   attach 即写 `frame.width/height/stride/ready`。
3. `engine_controller.dart`：过渡尺寸 pending 期**不上屏**（保留上一帧
   ~130ms 定格，凑满 8 帧一次切到位）；`desc==adopted` 时复位 pending
   （防交替分批凑满 8 帧误采纳）；新增 `_unstableSizeTicks>=90` 病态
   兜底强制采纳（防永久冻结）。
4. `TVPTimer.cpp`：`past` 告警阈值 8→96（稳态 32 不再每 tick 刷 warn，
   日志 I/O 本身曾是拖慢因素之一）。

**验证**：iOS release 编译链接通过；`patchset=0021` 字符串在合并库内；
`AttachIOSurface`/`IOSurfaceLookup`/`eglCreatePbufferFromClientBuffer`
符号齐备；flutter analyze 0 issue / test 46/46；合集补丁重新生成
（顺带修正：旧 bundle 混入了 0005 等编号补丁的 hunk，可能造成双重应用）。
**iOS 真机验证未做——装包后看 `帧通路=IOSURFACE 零拷贝` 日志行确认通路。**

## patchset=0022（2026-10-02 凌晨）—— 零拷贝真机打通 + 全屏铺满 + exitgame 干净退出

**0021 包真机三报**（新 WitchOnTheHolyNight-debug.log + engine-runtime.log +
IMG_6858/6859）：「可以流畅加载游戏了」，但：
- 日志 `帧通路=CPU 回读` + `AttachIOSurface: FBO incomplete: 0x0` —— 零拷贝
  在真机 attach 失败，0021 只是摘了编译门还不够。
- 默认窗口模式两侧大黑边，游戏内「全屏模式」按钮点了没反应。
- 点 exitgame → `TVPTerminated` → tick 恒返 -2 空转 → `FlutterWindowLayer::
  Close` → 插件 deinit 期 SIGSEGV（栈：本插件 + _Block_release + Flutter）。

**逐项定因与修法**：

1. **FBO status=0x0 的根因**：`AttachIOSurface` 在 Dart 调用线程执行，而
   EGL 上下文由 `engine_open_game_async` 的启动 worker 创建并 current ——
   EGL current 是**线程私有**状态。Dart 线程上 `glGenTextures`/
   `eglBindTexImage`/`glCheckFramebufferStatus` 全部打到空上下文 →
   status 返回 0x0（非法值而非 0x8CD5 等合法不完整码）。
   **修法**：Attach 开头 `MakeCurrent()`（已有现成方法，会自动选
   WindowSurface/Pbuffer）。真机若仍失败，日志会给出真实的 FBO status。
2. **全屏按钮无效**：`iWindowLayer::SetFullScreenMode`/`GetFullScreenMode`
   在 `TVPWindow.h` 是**非虚**内联空桩——`Form`（iWindowLayer*）静态派发
   永远打不到 `FlutterWindowLayer`。改 virtual + 派生类实现：
   手机单表面平台的「全屏」语义 = cover 铺满（无第二显示器可切）。
   配套：`tTVPScreen::GetWidth/Height` 改报真实表面尺寸（原来恒 2048x1152
   → 游戏「适应显示器」选项算错）；`TVPEnumerateAllDisplayModes` 非 Win32
   分支返回当前表面为唯一模式（否则游戏全屏候选列表为空）。
   `UpdateDrawBuffer` cover 实现 = viewport 负偏移/超界让 GPU 光栅裁
   （不动 shader）；垂直**底对齐裁顶**（VN 文本框贴底，裁底会裁没对白）。
   另有 FFI `engine_set_fill_mode` + 运行面板「填充」循环按钮直达同一
   全局 `g_won_fill_mode` —— 即使游戏内按钮因 KAG 侧禁用点不动，用户
   也能从面板铺满。
3. **exitgame 冻住**：`TVPTerminated` 后 tick 恒返 -2 "runtime has been
   terminated"，原实现只每 120 tick 刷 warn 继续跑 → 画面冻住、BGM 残留。
   **修法**：Dart tick 检测到 `terminated` → `_terminateAndExit()` =
   `stop()`（幂等销毁+镜像日志）+ `exit(0)`（LiveContainer 即回启动器）。
4. **deinit SIGSEGV**：进程拆卸期插件 dealloc → `registrar.textures()
   .unregisterTexture` 调进已释放对象。**修法**：deinit 只清字典不碰
   registrar（注册表随 Flutter 引擎一并回收；正常路径走显式 dispose）。

**验证**：macOS/iOS release 编译链接过；`patchset=0022`、`engine_set_fill_mode`、
`SetFullScreenMode({}`、`MakeCurrent failed` 均实证在 libengine_project.a；
flutter analyze 0 / test 46/46 / test_scripts 79/79 / smoke 5/5；
合集补丁重生成并在干净 worktree 验证逐字节一致（0011-0022）。
**真机待验证**：`帧通路=IOSURFACE 零拷贝`、全屏按钮、exitgame 干净退出。

## 决策 16（patchset=0023）· 零拷贝首转场冻结：取证 + 疏解

**0022 真机证据**（22:25 会话，两份日志同源）：
- `AttachIOSurface: success (id=403, 2556x1179, fbo=2, tex=36)`、
  `帧通路=IOSURFACE 零拷贝` —— 0022 的 MakeCurrent 修复实证有效。
- 加载/前两场景流畅；日志在 `@trans rule=crossfade time=2000 nowait=1`
  （22:25:38.983）处戛然而止，双日志同时静默，**无 [won-hang]**。
- 含义：没有任何单一 FFI API 卡 >3s（watchdog 未触发），BGM 活着
  （独立音频线程）→ 冻结点在 Dart isolate 侧而非引擎内。
- 唯一与 Dart↔平台同步相关的每帧 await 是 `notifyFrameAvailable`
  （MethodChannel → 平台线程 → textureFrameAvailable）。平台线程若被
  合成器/GPU 拖住（首个重负载 crossfade 恰好是触发点），回执永不返回
  → `_tickInFlight` 永久为真 → tick 循环整体假死。完全吻合现场。

**改动**：
1. `engine_controller.dart` iosurface 路：`notifyFrameAvailable` 改
   **fire-and-forget**（unawaited + .then 回执计时 + `_pendingNotifies`
   积压计数，>60/每300 告警）。发出即走，Dart 循环不再依赖平台线程
   回执。帧看门狗移到回执里重武装——回执断了 5s 内留「无新帧」。
2. `engine_api.cpp`：`[won-hb]` 心跳——watchdog 线程每 5s 写
   `alive tick=N (+Δ) api=X`（`g_won_tick_count` 在 tick 末尾 ++）。
   下次冻结后三类死因一行区分：tick 不涨 api=engine_tick=引擎内；
   tick 涨+debug 停=Dart 死；tick 涨+积压涨=平台线程死。
3. `WonApiScope` 补挂 `engine_pause/resume/destroy`（拆卸期可观测）。
4. iosurface/pbuffer 路 `glFlush→glFinish`（engine_api.cpp 与
   ui_stubs.cpp 两处）：写完先等 GPU 完成再交 Flutter 读同一
   IOSurface，消除 ANGLE Metal 队列与 Flutter raster 队列间无隐式
   同步的读写竞争。**风险自知**：若 glFinish 自身在 Metal 侧互等，
   新日志会显示 [won-hang] api=engine_tick + CPU 增量≈0 → 届时退回
   glFlush 并改 IOSurface 双缓冲轮换。

**验证**：macOS/iOS release 编译链接过；analyze 0 / test 46/46。
**真机待验证**：见 PLAN_NEXT P0 清单的三类死因判读表。

## 决策 17（patchset=0024）· 全 UI 冻结：tick 挪工作线程 + 超时锁；迁移漏拷同级 xp3

**0023 真机证据**（23:0x 会话）：
- 流畅度大幅改善，跑到 tick=8400+；`notifyFrameAvailable 耗时 326ms`
  说明平台线程仍会被偶发拖住（fire-and-forget 已让循环不依赖回执）。
- 但厚重场景仍整屏冻结、连 Flutter 自带按钮都点不动 —— Dart isolate
  本身被堵死。根因：engine_tick 仍在 Dart 线程跑并持有 impl->mutex，
  引擎内部（glFinish/Metal 提交/TJS 追帧）一旦长阻塞，Dart 每帧的
  FFI 调用随之冻结，UI 线程同 isolate 一并饿死。
- 迁移事故实证：旧 migrator 只递归拷 game/ 内文件（49 个松散文件），
  而 xp3 归档在包内是 game/ 的**同级**（Runner.app 根）→ Documents
  端一个归档都没有 → `Cannot find storage startup.tjs`；且把
  `game/模拟器/Kirikiroid2_1.3.9.apk` 一并拷走。

**改动**：
1. engine_tick 拆两段：Dart 侧变 60ms 有界派发器；真实 tick 在专用
   原生工作线程跑（EngineTickWorkerMain + EngineTickLocked）。
2. impl->mutex 全量改超时 try-lock：engine_get_frame_desc /
   read_frame_rgba / get_frame_rendered_flag / set_fill_mode /
   set_surface_size / destroy / get_last_error —— 引擎卡住时这些
   调用返回 BUSY/降级值而不是跟着死。flag 读超时返回 0 不刷屏。
3. WonEglScope：MakeCurrent/ReleaseCurrent RAII —— tick 工作线程、
   attach、surface resize 各自取用上下文、用完即还，杜绝跨线程
   上下文归属串扰；AttachIOSurface 末尾显式 ReleaseCurrent。
4. engine_destroy 先停工作线程（500ms join、卡死 detach 交给进程
   退出清理）再清资源。
5. GameMigrator：枚举 game/ 同级 .xp3 → 拷到 Documents 根（与引擎
   AutoMountXP3 的父目录扫描布局一致）；松散文件仍进 game/；
   排除 模拟器//*.apk//*.exe//.DS_Store/Thumbs.db/desktop.ini 并记日志。
6. GameRootResolver：候选目录自身或父目录须存在 ≥1 个非零 xp3 才算
   命中（残缺迁移目录不再伪装完整）；测试 fixture 补 dummy xp3。
7. build_ipa.sh / build_app.sh：rsync 排除同上垃圾清单；
   全量包打包前断言至少一个 xp3。

**验证**：analyze 0 / test 47/47（新增同级 xp3 + 垃圾排除回归用例）/
脚本全过 / smoke 5/5；macOS+iOS release 编译链接过；合集补丁
0011-0024 重生成并在干净 worktree 逐字节核对。
**真机待验证**：厚重场景 Flutter UI 全程可点；[won-hb] 若在引擎卡时
继续报 api=engine_tick(worker) 即证明隔离成功；迁移→装 lite→启动链路。

## 决策 18（patchset=0025）· 极度卡顿：glFinish 排空 GPU + 派发等回执堵 Dart

**0024 真机证据**（00:03 会话，两份日志同源）：
- 隔离生效（设置钮可调出、UI 不再陪葬），但**全界面极度卡顿**：
  `[won-hb] alive tick=75 (+2)` —— 工作线程每 5s 只完成 2 个 tick
  （每 tick ~2.5s）；Dart 侧 47s 只数到 tick=600（~13Hz）。
- `api=engine_tick:Run`、`追帧超限 past=65` 稳态 ⇒ Run() 本体 ~65ms，
  **剩下 ~2.4s 耗在 tick 末尾的 glFinish**——ANGLE/Metal 上它把整条
  命令队列排空到秒级，且 GPU 长占让 Flutter raster 一同挨饿。
- 第二病灶：0024 派发器的 `cv_done.wait_for(60ms)` 在**同步 FFI** 里
  等回执——引擎慢时每帧堵满预算，Dart isolate 只有 ~20% 时间片 →
  设置钮/滑动/界面元素全卡。这就是「整个 flutter 都卡顿」的机制。

**改动**：
1. `glFinish → glFlush`（engine_api tick 末 + ui_stubs 呈现路两处）：
   回到 0022 真机验证无撕裂的形态；单缓冲读写重叠若再现，正解是
   IOSurface 双缓冲轮换，不是 CPU 等 GPU 排空。
2. `engine_tick` 派发改**纯 fire-and-forget**：删 cv_done 等待，
   返回**上一帧**的 last_result——TERMINATED 晚 ~16ms 传达
   （exitgame 链路经 impl->last_error 句柄级错误仍可达，无损）。
   Dart isolate 从此不再被 FFI 内部等待堵死。
3. `ProgressAllTimer 追帧超限` 日志限流（120 次/条）：慢设备上
   past≈65 是稳态，每 tick 一条 warn 的文件 I/O 本身加剧拖慢。

**验证**：macOS/iOS release 编译链接过；合集补丁 0011-0025 重生成
（改用临时 commit 差集法，杜绝编号补丁内容重复混入）并在干净
worktree 逐字节核对。
**真机待验证**：帧率恢复 0022 水平、UI 全程流畅、exitgame 仍干净退出；
若仍慢看 `[won-hb]` 新相位 `engine_tick:present`/`Run` 耗时分布。

## 决策 19（patchset=0025 追加）· 50s Run() 单帧：探针风暴 + 段缓存扩容

**0025 首轮真机证据**（14:00 会话）：
- `tick#1107 Run() 耗时 50656ms` —— 双指呼出系统菜单那一帧 Run() 直接
  跑 50 秒；稳态 tick 也已退化到 0.25~1.5s。
- 现场日志构成：5125 行中 **~86% 是 GetLocallyAccessibleName 探针日志**
  （每次探测 = 逐级 opendir/readdir 大小写纠正 + 3~5 行 debug 写盘）。
  菜单/存档界面打开时按扩展名回退批量探测 → 目录扫描风暴。
- 次要病灶：`XP3段缓存=87430B` —— 原版配额 **总额 1MB**（2006 年 PC 时代
  的默认值），一张大立绘/背景段就挤爆 → 每次读取重新 解密+解压 全程。

**改动**：
1. `tTVPFileMedia::GetLocallyAccessibleName` 拆成缓存包装 +
   `GetLocallyAccessibleNameUncached`：8192 项上限的窄串 key 结果缓存
   （路径解析结果会话内不变——游戏资源只读）；缓存命中时零磁盘访问、
   零日志。超限整体清空防内存无限涨。
2. `TVP_SEGCACHE_TOTAL_LIMIT` 1MB→32MB、`ONE_LIMIT` 1MB→4MB：
   iOS 设备内存充裕，用已解压字节换真 CPU 时间。
3. 观测性补强：`[won-hb]` 拆 **api=（Dart 侧相位）/ wapi=（worker 相位）**
   双通道——修掉「worker 卡 Run() 而 Dart 短 FFI 一进一出把相位冲成 -」
   的盲区；worker 线程注册 mach port，won-hang 采样 worker 真实 CPU
   增量而非 Dart 线程。
4. `smoke_macos.sh`：`open` → 直接 exec 二进制。本机 VM（Apple
   Paravirtual GPU）上 LaunchServices 拉起的进程 eglGetDisplay 恒失败
   （环境限制，非引擎回归；同一 dylib dlopen 裸调与直接 exec 均正常）。

**验证**：macOS/iOS release 编译链接过；冒烟 10/10（IOSurface 零拷贝、
启动成功、首帧上屏）；flutter analyze 0 / test 47/47；合集补丁
0011-0025 重生成并干净 worktree 逐字节核对；IPA 内嵌实证
patchset=0025 + wapi={} + engine_tick(worker)。
**真机待验证**：菜单/切场 Run() 不再出现秒级单帧；稳态 tick 回到 ~16ms；
`[won-hb]` wapi 在若仍慢时直接给出卡相位（Run/drawscene/present）。
