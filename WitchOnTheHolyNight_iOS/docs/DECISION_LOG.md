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
