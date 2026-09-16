# NeetAndAngel · Flutter iOS 移植工程

把 **TyranoScript V5.20** 制作的 HTML5 Galgame《NeetAndAngel》封装成一个
**Flutter iOS App（内嵌 WKWebView + 本地 HTTP 服务器）**，产出**未签名 IPA**，
用于 **iOS 18 + SideStore + LiveContainer（JIT-Less）** 离线运行。

- 权威依据：需求文档**原件已归档**为 [`docs/ARCHIVE_SOURCE_HANDOVER.md`](docs/ARCHIVE_SOURCE_HANDOVER.md)
  （原件所在的 `~/Desktop/072 Project_NeetAndAngel/` 已清理；归档页头列明了
  原文中已被实测推翻、勿照做的几处。从原分发包抢救出来的小文件见 [`reference/`](reference/README.md)）
- 本工程的实现细节、与交接文档的**偏离及理由**：见 [`docs/DECISION_LOG.md`](docs/DECISION_LOG.md)
- 逐步验收证据：见 [`docs/VERIFICATION_REPORT.md`](docs/VERIFICATION_REPORT.md)

---

## 目录结构

```
NeetAndAngel_iOS/                 ← 主工作区（Patch 仓库内，其余目录不受影响）
├── app/                          Flutter 工程（iOS only）
│   ├── lib/
│   │   ├── game_root.dart        游戏资源根目录解析（随包内置 / 文件共享 双支持）
│   │   ├── local_server.dart     本地 HTTP 服务，完整 Range 语义（**纯 Dart**，可独立运行）
│   │   └── main.dart             WebView 外壳（横屏锁定、自动播放、启动自检、错误页）
│   ├── tool/serve_game.dart      验收用：单独拉起真实 LocalServer 供浏览器测试
│   ├── test/local_server_test.dart  14 项 Range/MIME/安全集成测试
│   └── ios/Runner/               Info.plist + AppDelegate（音频会话、bundle 通道）
├── game/                         【gitignore】解包后的游戏本体（约 6.9GB）
├── tools/
│   ├── asar_tool.py              asar 精确解包 / 全量哈希校验
│   ├── transcode_audio.py        ogg → m4a 并行转码（断点续跑）
│   ├── transcode_audio.sh        交接文档原版脚本（macOS 上不可用，仅存档）
│   ├── add_game_folder_reference.rb  脚本化挂载/摘除 game/ 文件夹引用
│   ├── build_ipa.sh              打包未签名 IPA（含打包前产物校验）
│   ├── analyze_composition.py    体积构成分析（为瘦身决策提供数据）
│   ├── experiment_slim.py        瘦身方案实验台（各编码器体积/耗时对比）
│   ├── slim_game.py              资源瘦身（默认 dry-run；先验后删）
│   ├── merge_incoming.py         合并另一台机器回传的替换文件（带校验，默认 dry-run）
│   ├── audit_serving.py          全量服务审计（逐个文件 HEAD）
│   ├── audit_media.py            媒体编解码审计（webm 逐个 ffprobe + m4a 配对）
│   ├── browser_smoke.mjs         浏览器冒烟（iOS Safari UA + 引擎状态探测）
│   └── browser_gameplay.mjs      深度验证（真玩 + 真存档 + 刷新持久化）
├── dist/                         【gitignore】IPA 产物 + 验证截图
├── docs/                         决策记录、验收报告、构建日志
└── HANDOVER_WINDOWS_VIDEO_SLIM.md  交 Windows 机做视频重编码的交接文档
```

## 资源瘦身

游戏资源解包后 6.19 GiB，重心极其集中：`data/video` 占 **75%**。

| 阶段 | 体积 | 做法 | 状态 |
|---|---|---|---|
| 解包后 | 6.19 GiB | — | — |
| **Tier A** | **5.4 GiB** | 删 `.ogg`（765 MiB，引擎在 Safari 只读 `.m4a`）+ Electron 残留（2.6 MiB） | ✅ 已完成 |
| **Tier C** | **3.4 GiB** | 视频重编码：只动码率 ≥5000 kbps 的 **207 个**，NVENC H.264 CQ26，2.954→0.944 GiB（−68%） | ✅ 已完成（Windows/RTX 2080） |
| Tier B | ~3.2 GiB | 背景图 PNG→JPEG q92（仅无 alpha 的 623 张，约可再省 247 MiB） | ⬜ 可选 |
| **Tier D** | **2.6 GiB** | 把剩下 **476 个** VP9 也统一转成 H.264（**为兼容性**，非为体积） | ✅ 已完成（Windows/RTX 2080） |
| **Tier E** | **4.4 GiB** | 全部 **683 个**以**高画质**重压（NVENC CQ21，VMAF mean 96.7 min 95.3）：修 Tier C/D 码率砍太狠导致的「画面发软」 | ✅ 已完成（Windows/RTX 2080） |

即：**从 6.19 GiB 降到 3.4 GiB（约 55%），而游戏数据里的引用一个字节都没改。**
随后 Tier D 再降到 2.6 GiB；而 Tier E 为了修画质**又回到 4.4 GiB**——
这是有意识的取舍：码率砍到源的 0.41× 时画面明显发软，现场肉眼可见，
所以按「VMAF ≥ 95 / 资源总量 3.5~4.5 GiB」重压一遍（实测 0.782× 源）。

> **Tier D 是为什么做的**：iOS 的原生播放器（AVFoundation）**不支持 VP9/WebM**。
> 当前视频全部由 WKWebView 的 `<video>` 播放，而它在 iOS 上会出现
> 「声音正常、画面长时间黑着不出」的合成问题（轻量手段如 `translateZ(0)`、
> `will-change`、管线自愈均已试过且无效）。要改到原生播放器上播放，
> 就必须先把所有视频统一成 H.264/MP4。
> 任务文档：[`HANDOVER_WINDOWS_VP9_TO_H264.md`](HANDOVER_WINDOWS_VP9_TO_H264.md)

**为什么不需要改游戏数据**：剧本里有 229 处图片路径是 `[eval]` 动态拼接的，
逐处改写风险极高。因此 `local_server.dart` 增加了「同基名换扩展名」回退：
请求 `x.webm` 但磁盘上只有 `x.mp4` 时，直接服务 `x.mp4` 并返回 `video/mp4`。
所以瘦身**只增删资源文件，绝不碰剧本与引擎**。

```bash
# 看体积构成与可省估算
python3 tools/analyze_composition.py game

# 各编码器的实际体积/耗时对比（只读，不改文件）
python3 tools/experiment_slim.py game --seconds 6

# 瘦身（默认 dry-run，加 --apply 才真改）
python3 tools/slim_game.py game --video h264 --only-above-kbps 5000 --limit 2 --apply
```

> 视频重编码（Tier C）已完成：因本机是**无硬件媒体引擎的虚拟机**，
> 软件编码太慢，实际做法是交 Windows(RTX 2080) 用 NVENC 跑，
> 再回传合并（见 [`HANDOVER_WINDOWS_VIDEO_SLIM.md`](HANDOVER_WINDOWS_VIDEO_SLIM.md)
> 与 [`docs/DECISION_LOG.md`](docs/DECISION_LOG.md) 决策 18/20/21）。
>
> **第二批（Tier D）**：把剩下 476 个 VP9 也统一成 H.264，
> 目的是让视频能改由原生播放器播放。任务文档：
> [`HANDOVER_WINDOWS_VP9_TO_H264.md`](HANDOVER_WINDOWS_VP9_TO_H264.md)。
> 精确工作清单：[`docs/video_todo_h264.csv`](docs/video_todo_h264.csv)。
>
> **第三批（Tier E）**：上一轮为了省体积，码率砍得过狠（合计降到源的
> **0.41×**），现场反馈**画面明显发软**。第三批是为了**修画质**而重压：
> 全部 683 个从原始 VP9 重转，目标 VMAF ≥ 95、视频总量回到源的
> **0.60~0.81×**（资源总量 3.5~4.5 GiB）。
> 任务文档：[`HANDOVER_WINDOWS_H264_HIGH_QUALITY.md`](HANDOVER_WINDOWS_H264_HIGH_QUALITY.md)。
> 精确工作清单：[`docs/video_all_683.csv`](docs/video_all_683.csv)。
>
> 注意：三批之间**不存在链式二次压缩**——每批都是从原始 VP9 转的，
> 每个文件的有损世代是 2（原始编码 + 一次转码）。模糊的成因是码率砍得过狠，
> 不是「压了第三次」。

### 与另一台机器回传结果的合并

Windows 侧基于**原始资源**处理完回传 `.mp4` 后，不需要重建整套资源——
那边只处理视频，本机已完成的部分（音频转 m4a、删 .ogg、删 Electron 残留）
完全可以保留。合并就是「用同名的 `.mp4` 替换掉对应的 `.webm`」：

```bash
# 先看计划（dry-run，不动文件）
python3 tools/merge_incoming.py game /path/to/incoming

# 确认后执行，并核对是否覆盖了清单里全部待处理项
python3 tools/merge_incoming.py game incoming --apply \
    --expect-manifest docs/video_manifest.csv
```

这一步会**删除文件**，所以工具不是简单的 copy+del，而是带校验的：
非空、时长与原文件一致（拦截断）、只做替换不做新增（找不到旧文件的直接拒绝）、
先落位后删除（中断可重跑并自动补删）。默认 dry-run。

> 合并的安全性建立在一条已实测的前提上：**任何瘦身步骤都没改动过 `data/video`**。
> 已用 SHA-256 与源 `app.asar` 逐一比对确认（207 个待替换视频全部逐字节一致）。

合并后建议重跑验证：

```bash
python3 tools/audit_serving.py game --port 8123   # 全量服务审计
node tools/browser_smoke.mjs --port 8123          # 浏览器端到端验证
```

## 产物

| 文件 | 体积 | 说明 |
|---|---|---|
| `dist/NeetAndAngel.ipa` | **3.4 GB** | 含 `game/` 资源，导入即玩，无需任何手动操作 |
| `dist/NeetAndAngel-lite.ipa` | **18 MB** | 不含资源，`game/` 需自行拷入 App 的 Documents |

两者是**同一份二进制**，只是资源是否随包。App 会在运行时按
`Bundle.main/game` → `Documents/game` 的顺序自动找资源，所以两个包都能用。

## 部署（iOS 18 + SideStore + LiveContainer）

两份 IPA 的 **`CFBundleIdentifier` 完全相同**（`com.local.neetAndAngel`），
所以它们是**同一个 App**：覆盖安装不会新建 App，也不会丢掉数据容器
（Documents 目录与 localStorage 存档都在数据容器里，会保留）。

区别只有一处：完整包把 `game/` 放在 **App 包内**，精简包没有。

> 这一点决定了更新流程：**覆盖安装会整体替换 App 包，包内的 `game/` 会随旧包一起消失。**
> 真正能跨更新活下来的只有两处：**App 的 Documents 目录**和 **localStorage 存档**。

### 路线 A：精简包 + 一次性拷资源（推荐，磁盘占用少一半）

1. LiveContainer →「通过 IPA 文件安装」→ `dist/NeetAndAngel-lite.ipa`（18MB，几秒完成）。
2. 把本目录的 `game/` 整个文件夹拷进 App 的 Documents：
   Finder → 设备 → 文件共享（或 文件App → 我的 iPhone → NeetAndAngel）。
   `UIFileSharingEnabled` 已在 Info.plist 打开，该目录可见。
3. 启动即玩。之后每次更新只装精简包（18MB），资源与存档都保留。

### 路线 B：先装完整包，再让它自己迁移（无需连电脑）

1. 装 `dist/NeetAndAngel.ipa`（3.4GB），启动即玩。
2. 游戏正常进入后，屏幕顶部会出现一条提示：
   **「当前使用内置资源。点此迁移到 Documents…」** —— 点它。
   迁移约 3.4GB，几分钟，只需做一次；中途取消不会白干（支持续跑）。
3. 右上角会多出一个**半透明的设置入口**（只在「包内还有资源」时出现），
   点开是「资源管理」面板：分别显示包内资源、Documents 资源、存档的占用，
   并给出迁移完成后的**逐文件校验结果**。
4. 校验通过后，再用精简包覆盖安装就不会丢资源。

> **必须「趁现在」迁移**：只有全资源包还装着的时候，包内才有源可拷。
> 一旦先用精简包覆盖上去，包内资源已随旧包消失，就无可挽回了。

### 关于「释放包内那份重复占用的资源」

App **不会**去删自己包内的资源，这是故意的：iOS 上 App 包在正常安装下是只读的，
而在 LiveContainer 的容器里即使删得掉，也会让包内内容与签名不一致，
**下次启动可能直接失败** —— “省空间”变“要重装”不划算。

正确做法是靠**覆盖安装**（系统层面安全地替换整个包）：

```
装全量（~3.4GB）→ 迁移到 Documents → 用精简包覆盖安装
→ 设备占用从约 ~7GB 降到约 ~3.5GB
```

资源管理面板会在迁移后做**逐文件比对**，只有全部一致才告诉你“现在是安全的”；
不一致会明确列出缺哪些/哪些大小不符，并阻止你直接换包。

> 换成精简包后包内资源不再存在，右上角那个设置入口会**自动消失**，
> 游戏界面重新变回干净的全屏。

### 调试日志（真机排查用）

App 运行期日志写到 **`Documents/NeetAndAngel-debug.log`**：

- **手机上直接看**：右上角设置入口（**常显示**）→ 面板底部就是日志末尾；
- **一键发出去**：面板里点「**复制完整日志**」→ 直接粘到聊天/备忘录；
- **拷出文件**：用「文件」App → 本 App 的文件夹 → 长按日志文件 → 拷贝；
- 连电脑时 `flutter logs` 也能看到同样内容（两边都打）。

> 想回到“完全干净的全屏”，把 `main.dart` 里的 `kAlwaysShowPanelEntry` 改为
> `false` 即可，那时只在“跑包内资源”或“引擎没起来”时显示入口。

日志覆盖：启动每一步、**服务端每个 404/403/500 与扩展名回退**、
WebView 全生命周期、**JS 侧异常**（注入 UserScript 钩 `window.onerror` /
`unhandledrejection` / `console.error`），以及**引擎状态探测**
（加载后 3/10/20 秒各报一次 `TYRANO` 是否挂上）。

> 最后一条是排查「白屏」最有价值的数据，它能把故障层一刀切开：
> **引擎没起来**（脚本 404 / JS 报错）vs **起来但没渲染**（资源或样式问题）——
> 两者的排查方向完全不同。

日志单文件上限 1 MiB，超了自动重建；面板里还有个「重新加载游戏」按钮，
白屏时不必重装 App 就能重试。

### 画面突然变黑？

WKWebView 的网页内容跑在**独立进程**里，iOS 在内存吃紧时会直接把它杀掉，
而 App **收不到任何错误回调**。本作素材以全屏图片为主，连续浏览多个场景后
可能触发，表现就是「画面突然黑了，但右上角入口仍然点得动」。

App 已监听 `onWebContentProcessDidTerminate`：会让日志里留下明确记录，
并自动重新加载页面（回到标题画面）。若连续被杀超过 3 次则不再自动重试，
改为提示——避免把你困在「黑屏 → 重载 → 又黑屏」的循环里。

**应对**：勤用游戏内的「存档」，被回收后用「继续游戏」接着玩；
或关掉后台其它 App 再重开。

### App 图标

图标取自游戏自带的 `game/data/icon.png`，用脚本生成整套 15 个尺寸：

```bash
./tools/make_app_icons.sh            # 默认压底色 0xFFF0E0
./tools/make_app_icons.sh 0xFFF0E0   # 也可指定压底色
```

> 源图是 400×400 的 **RGBA（带透明圆角）**，而 **iOS 图标必须不带 alpha**
> （系统会套自己的圆角遮罩）。所以脚本先把透明区合成到浅暖底色再转
> `rgb24`，最后按尺寸逐个 lanczos 缩放。1024 是唯一需要放大的
> （源图只有 400px），额外加了一道轻度锐化。

### 出更新包时递增 build number

完整包与精简包的 `CFBundleVersion` 默认相同。部分安装器会把
「同包名 + 同版本」当成无事可做而跳过，所以每次要覆盖安装时递增一次：

```bash
cd app && flutter build ios --release --no-codesign && cd ..
./tools/build_ipa.sh --lite --build-number 3    # 每次 +1
```

打包脚本会打印每份 IPA 的「标识 / 版本 / 构建号」，便于确认两份是同一个 App。

### 注意：如果游戏资源本身有更新

`game/` 是内容数据，一般只改代码（Dart / 原生）而不改资源。
但若确实换了资源，Documents 里的旧副本会拦住新资源：需要**删除
Documents/game 后重新迁移**，或改用全资源包安装。

### 其他

- 本 App 是纯 WKWebView 外壳，**不需要 JIT**，无需「带 JIT 启动」。
- 若资源找不到，App 会显示失败页并**列出所有搜索过的路径与各自缺失项**。

## 从零重建

```bash
# 0) 环境：Flutter / Xcode / CocoaPods / ffmpeg
#    本机 Xcode 的 xcode-select 指向 CommandLineTools，
#    因此所有涉及 Xcode 的命令都需要显式指定 DEVELOPER_DIR：
export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer

# 1) 解包游戏本体（约 6.9GB 落到 game/）
#    注意：不要用 `npx @electron/asar extract`，理由见 docs/DECISION_LOG.md
ASAR="<存放 app.asar 的路径>/app.asar"   # 约 5.8GB，游戏数据的唯一原始来源
python3 tools/asar_tool.py info    "$ASAR"
python3 tools/asar_tool.py extract "$ASAR" game --force
python3 tools/asar_tool.py verify  "$ASAR" game

# 2) 音频转码 ogg → m4a（约 10 分钟；可中断重跑）
python3 tools/transcode_audio.py game --jobs 6

# 3) 存档方式已改为 webstorage（game/data/system/Config.tjs，已在本目录内改好）

# 4) 挂载资源文件夹引用（幂等）
ruby tools/add_game_folder_reference.rb add

# 5) 构建 + 打包
cd app && flutter build ios --release --no-codesign && cd ..
./tools/build_ipa.sh --both
```

## 本机验证（无真机）

全部可重复执行；浏览器部分需要先单独拉起真实 LocalServer。

```bash
export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
cd app

# 1) 静态分析 + 单元/集成测试
flutter analyze && flutter test

# 2) 拉起真实 LocalServer（另开一个终端；端口写入 /tmp/neetandangel_serve_port）
dart run tool/serve_game.dart ../game 8123
```

```bash
# 3) 全量服务审计（逐文件 HEAD，验 MIME/长度/Range）
python3 tools/audit_serving.py game --port 8123

# 4) 媒体编解码审计（webm 逐个 ffprobe + ogg↔m4a 配对）
python3 tools/audit_media.py game

# 5) 浏览器冒烟（iOS Safari UA；验引擎启动、改写链路、编解码）
#    需 playwright-core：mkdir -p /tmp/pw && cd /tmp/pw && npm i playwright-core
node tools/browser_smoke.mjs --port 8123

# 6) 深度验证（真玩 + 真存档 + 刷新持久化；约 2 分钟）
node tools/browser_gameplay.mjs --port 8123
```

验证结果与诚实边界见 [`docs/VERIFICATION_REPORT.md`](docs/VERIFICATION_REPORT.md)。
截图产物在 `dist/smoke/`。

## 为什么需要这些"额外"的东西

| 组件 | 不这么做会怎样 |
|---|---|
| **本地 HTTP 服务** | 引擎用 XHR 读 `.ks`/CSV，`file://` 下被 WKWebView 同源策略拦掉，游戏直接起不来 |
| **完整 Range 语义** | `<video>` 无法边播边拖，表现是**黑屏/无声且控制台零报错** |
| **固定端口 8123** | localStorage 按 origin 隔离，端口一变存档就"凭空消失" |
| **音频转 m4a** | iOS 18 不支持 Ogg Vorbis，BGM/语音全哑（引擎会自动把 `.ogg` 改写成 `.m4a`） |
| **AVAudioSession = .playback** | 默认类别遵循侧边静音拨杆，拨杆一开全部无声且无任何报错 |
| **横屏锁定与状态栏隐藏** | 竖屏会拉伸变形，旋转会触发 WKWebView 重排 |
| **启动自检 + 主框架错误页** | 真机上的静默白屏（资源路径错 / ATS 拦截）无法远程排查，变成可见报错 |

## 已知限制

- **未经真机验证**。本目录内所有验收均为构建期/静态/单元测试层面，
  iOS 18 真机行为（SideStore + LiveContainer 导入、实际音视频播放、
  存档持久化）仍需按交接文档 §10 的清单逐项走一遍。
- `flutter_inappwebview_ios` 尚未支持 Swift Package Manager，构建时会有
  一条警告（当前不影响，未来 Flutter 版本会变成错误）。
- 6.2GB 的完整 IPA 在 LiveContainer 里导入较慢；`game/` 占 `Runner.app`
  的 93%，属于网页游戏打包的固有成本。
- 本工程只构建 iOS；未创建 Android / 桌面 / Web 平台目录。
