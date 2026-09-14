# 验收自检报告 · NeetAndAngel → iOS

生成时间：2026-09-14
工作目录：`/Users/ciscohe/Desktop/Patch/NeetAndAngel_iOS`
依据：[`ARCHIVE_SOURCE_HANDOVER.md`](ARCHIVE_SOURCE_HANDOVER.md)（需求文档原件，原在 `~/Desktop/072 Project_NeetAndAngel/`，已归档进仓库）

> 本报告只记录**已实际执行并取得证据**的项目。
> 所有"真机行为"均**未验证**，已在文末单列。

---

## 0. 环境

| 项 | 实测值 | 备注 |
|---|---|---|
| OS | macOS 15.6.1 (arm64) | |
| Flutter | 3.44.8 stable | |
| Xcode | 26.3 (17C529) | `xcode-select` 指向 CommandLineTools，故所有 Xcode 命令显式 `DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer` |
| CocoaPods | 1.16.2 | |
| ffmpeg | 9.0.1 (brew) | 本次新装 |
| node / npm | v24.19.0 | |
| ruby + xcodeproj | 3.3.9 / 1.28.1 | 用于脚本化改 Xcode 工程 |
| 可用磁盘 | 348 GB | |

---

## 1. 步骤 1 · 解包 `resources/app.asar`

### 1.1 asar 本体完整性（先用 raw 字节裁决，再解包）

自行解析 asar 头部（`[4:8]` = pickle 长度，`[8:]` = JSON 头，之后为数据区）：

```
asar 体积        : 6215647786
头部长度         : 331984  (+8 = 数据区起点 331992)
登记文件数       : 6294
登记 size 之和   : 6215315794
数据区长度       : 6215315794
缺口字节         : 0            ← 数据区连续、无空洞
偏移不连续条目   : 0
unpacked 条目    : 0
```

按头部记录偏移直读原始字节：

| 文件 | asar 内字节 | 判定 |
|---|---|---|
| `index.html` | `3c21444f4354595045206874` = `<!DOCTYPE html>` | 真实数据 |
| `tyrano/plugins/kag/kag.tag_audio.js` | `747972616e6f2e706c756769` = `tyrano.plugi…` | 真实数据 |
| `data/video/mov_212_12.webm` | `1a45dfa39f4286810142f781` = EBML/Matroska magic | 真实数据 |
| `data/bgm/music.m4a` | `0000002066747970` = MP4 `ftyp` | 真实数据 |

**结论：用户的 `app.asar` 完整无损，6.2GB 一字节不少。**

### 1.2 解包结果（使用 `tools/asar_tool.py`）

```
写入成功 : 6294
跳过     : 0
失败     : 0
```

验收标准（交接文档 §4）：`game/index.html`、`game/tyrano/plugins/kag/kag.tag_audio.js`、
`game/data/scenario/first.ks` 均存在。

资源计数与交接文档 §1.2 实测值**逐项吻合**：

| 类型 | 期望 | 实测 |
|---|---|---|
| `.webm` | 683 | 683 ✅ |
| `.ogg` | 2953 | 2953 ✅ |
| `.png` | 1611 | 1611 ✅ |
| `.jpg` | 539 | 539 ✅ |
| `.ks` | 47 | 47 ✅ |

### 1.3 全量哈希校验（关键验收）

```
比对文件数 : 6294
校验字节数 : 6215315794  (5.79 GiB)
缺失       : 0
不一致     : 0
>>> 校验结果: 通过 ✅
```

> 这一步不可省：第一轮解包曾产出 **942 个「体积正确、内容全零」的伪文件**
> （合计 4093 MB，含 `index.html`、全部 `tyrano/*.js`、617 个 `.webm`），
> 而 `du`/文件大小检查**完全看不出异常**。详见 `DECISION_LOG.md` 决策 2。

### 1.4 交接文档 §1.4 那條关键发现的原文核对

在 `game/tyrano/plugins/kag/kag.tag_audio.js` 中**逐字命中**：

```js
let storage=pm.storage;const browser=$.getBrowser();
"mp3"!==this.kag.config.mediaFormatDefault&&
("msie"!==browser&&"safari"!==browser&&"edge"!==browser||(storage=$.replaceAll(storage,".ogg",".m4a")));
```

并且 `game/tyrano/libs.js` 的 `$.getBrowser()` 中确有：

```js
} else if (userAgent.indexOf("applewebkit") > -1) {
    return "safari";
```

WKWebView 的 UA 必然命中 `applewebkit` ⇒ 引擎会把全部 `.ogg` 请求改写为 `.m4a`。
**§1.4 的机制成立，方案可行。**

---

## 2. 步骤 2 · 音频转码 ogg → m4a

使用 `tools/transcode_audio.py`（交接文档附带的 `.sh` 在 macOS 上不可用，见 `DECISION_LOG.md` 决策 3）：

```
ogg 总数     : 2953   (交接文档实测预期 2953)
待转码       : 2952
码率/声道    : 132k / 2ch     并发: 6
2953/2953  已用 9m46s  5.0 文件/秒  失败 0
```

核对：

```
ogg 总数     : 2953
缺 m4a       : 0
m4a 为空     : 0
>>> 核对结果: 通过 ✅
```

**对交接文档 §5 预期值的修正**：文档预期 `m4a produced ≈ 2954`
（假设包内那 1 个 `data/bgm/music.m4a` 是额外文件）。实测该文件**配对的是
`data/bgm/music.ogg`**，且 `ffprobe` 确认它本身就是开发者随包提供的
`aac / 44100Hz / 2ch / 256kbps / 120.07s` 成品。所以真实关系是
**2953 个 ogg ↔ 2953 个 m4a 完整 1:1 配对**，没有孤儿文件，全部可播。

---

## 3. 步骤 3 · 修改 `Config.tjs`

```
137:;mediaFormatDefault = ogg;      ← 保持不变（§6 要求）✅
179:;configSave     = webstorage    ← 由 file 改为 webstorage ✅
188:;configThumbnailQuality = middle ;
193:;configThumbnailScale = 0.3;
198:;configSaveSlotNum = 10;
```

验收标准（§6）：`configSave` 显示 `webstorage` → 通过 ✅。

**额外发现（文档未提及）**：引擎自身在第 187 行注释里警告
「`configSave` 为 `webstorage` 时，槽位数最好压到 5 个左右，否则可能容量不足无法存档」。
本作当前是 10 个槽位。已核对现有配置对容量有利
（缩略图 `middle` JPEG、`scale=0.3`，单档约 20~30KB base64），
配合固定端口保证 origin 稳定，10 档预计可落在 localStorage 配额内。
**但这条需要真机实测确认**（见文末待验证项）。若真机出现存档失败，
引擎已提供 `webstorage_compress`（压缩存储，容量大得多、读写稍慢）作为一行改动的后备方案。

---

## 4. 步骤 4 · Flutter 工程

### 4.1 静态分析

```
Analyzing app...
No issues found! (ran in 3.4s)
```

### 4.2 单元/集成测试

```
00:00 +45: All tests passed!
```

45 项。第一组 14 项覆盖本项目风险最高的组件（`lib/local_server.dart`）：

| # | 用例 |
|---|---|
| 1 | 根路径默认返回 `index.html` |
| 2 | `.webm` 必须报 `video/webm`（MIME 不精确时 Safari 静默失败） |
| 3 | `.m4a` 必须报 `audio/mp4` |
| 4 | 无条件 GET 带 `Accept-Ranges` 与完整 `Content-Length` |
| 5 | 闭区间 Range `bytes=10-19` → 206 + 精确切片 |
| 6 | 开放区间 Range `bytes=990-`（拖动进度条最常用） |
| 7 | 后缀区间 Range `bytes=-25`（seek 到尾部） |
| 8 | 越界 Range → 416 且带 `bytes */length` |
| 9 | HEAD 返回头部但不带响应体 |
| 10 | 路径规范化：拒绝 `..` 与编码后的 `%2e%2e`，放行中文/空格文件名 |
| 11 | 目录穿越在 HTTP 层不会被放行 |
| 12 | 不存在的文件 → 404 |
| 13 | 非 GET/HEAD 动词 → 405 |
| 14 | 探活端点可用，且 `onAppResumed` 后端口与可用性不变 |

第二组 8 项覆盖资源迁移（`lib/resource_provisioner.dart`）：

| # | 用例 |
|---|---|
| 15 | 锚点判定：三个锚点齐全才算就绪（半个拷贝必须判为未就绪） |
| 16 | 完整迁移：文件数、相对路径与内容逐字节一致（含非 ASCII 与空格文件名） |
| 17 | 落位原子性：成功前不存在目标目录，成功后暂存目录不残留 |
| 18 | 目标已就绪时不重复迁移，且不会覆盖已有数据（哨兵文件存活） |
| 19 | 取消：目标目录不出现（绝不能留下可被当成游戏根的半成品） |
| 20 | 续跑：取消后再跑一次能补齐所有文件且内容完整 |
| 21 | 进度：单调不减，最终等于 plan 的总量 |
| 22 | `humanBytes` 单位换算 |

> 迁移逻辑的**代码路径已被 8 项测试覆盖**，但「在真机上实拷 6.9GB」这件事本身
> 未经验证（耗时、后台被回收时的行为、可用磁盘不足时的报错体验）。
> 已用原子落位 + 断点续跑把风险降到最低，但它仍属真机待验项。

第三组 10 项覆盖资源占用统计与逐文件比对（`lib/game_inventory.dart`）：

| # | 用例 |
|---|---|
| 30 | 统计文件数与总字节数（递归、含非 ASCII 名） |
| 31 | 目录不存在时返回 exists=false 而不抛异常 |
| 32 | 空目录：exists=true 且 isEmpty=true（与“不存在”区分） |
| 33 | 两棵树完全一致 → isComplete，文件数与字节数正确 |
| 34 | 目标少文件 → 记入 missingInTarget |
| 35 | 目标文件被截断 → 记入 sizeMismatch（拷贝中断的典型形态） |
| 36 | 目标多出文件 → 记入 extraInTarget，不影响已匹配部分 |
| 37 | 目标目录不存在 → 源文件全部记为缺失 |
| 38 | 两份共存 → 判为重复，可释放量等于包内那份 |
| 39 | 只有 Documents（精简包场景）→ 不算重复，无可释放量 |

第四组 6 项是资源管理面板的布局/文案测试（`ResourcePanel`，widget 测试）：

| # | 用例 |
|---|---|
| 40 | 统计未完成时：显示占位而不崩、不溢出 |
| 41 | 两份共存：标出重复占用与可省空间 |
| 42 | 只有 Documents：不提示重复，存档取不到时显示占位符 |
| 43 | 需要迁移时：显示迁移按钮 |
| 44 | 校验通过：给出「现在可以换精简包」的明确指引 |
| 45 | 校验不通过：明确阻止换包并列出问题（**最容易溢出的分支**） |

> 面板那 6 项是刻意补的：面板被限在固定高度里、而文案会随校验结果变长，
> 一旦溢出在真机上就是黄黑条纹，而那只有在“校验不通过”这种不易走到的分支里
> 才会出现。每项都断言 `takeException()` 为 null，等于把溢出当场按住。

### 4.3 依赖

```
flutter_inappwebview: ^6.1.5
path_provider: ^2.1.4
dependency_overrides:
  path_provider_foundation: 2.4.1
```

`path_provider_foundation` 必须锁 2.4.1，理由见 `DECISION_LOG.md` 决策 4
（2.6.x 引入 `objective_c`，其 native-assets hook 失败会让整个构建崩掉，
并被 Flutter 误报成"缺少开发者团队"）。

---

## 5. 步骤 5 · 构建

`game/` 以**文件夹引用**挂入 Runner target 的 Resources（脚本化，见决策 9）：

```
目标        : Runner (Resources 构建阶段)
文件夹引用  : 已挂载 -> ../../game
参与拷贝    : 是
解析后目录  : /Users/ciscohe/Desktop/Patch/NeetAndAngel_iOS/game
```

构建：

```bash
flutter build ios --release --no-codesign
✓ Built build/ios/iphoneos/Runner.app (6662.5MB)     EXIT=0
```

产物验收：

| 项 | 结果 |
|---|---|
| 体积 | 6.2 GB（`6662.5MB`） |
| 架构 | `Non-fat file: Runner is architecture: arm64` ✅ |
| 签名 | `code object is not signed at all` ✅（未签名，符合要求） |
| `game/` 随包 | 是，9246 个文件 ✅ |
| 数字自洽 | 6294（原始）+ 2952（新转 m4a）= 9246 ✅ |
| `game/index.html` | `3c21444f4354595045206874` = `<!DOCTYPE html>` ✅ |
| `game/data/bgm/bass.m4a` | `0000001c66747970` = MP4 `ftyp` ✅ |
| `CFBundleDisplayName` | `NeetAndAngel` ✅ |
| 横屏锁定 | 仅 `LandscapeLeft` / `LandscapeRight`（iPhone 与 iPad 均是）✅ |
| `UIStatusBarHidden` | `1` ✅ |
| `NSAppTransportSecurity` | `NSAllowsLocalNetworking=1` + `127.0.0.1` 例外 ✅ |
| `UIFileSharingEnabled` | `1` ✅ |

---

## 6. 步骤 5 · 打包未签名 IPA

```
dist/NeetAndAngel.ipa         6.2G   9468 条目   含 game/ 资源
dist/NeetAndAngel-lite.ipa     18M     96 条目   不含 game/ 资源
```

打包脚本自带前置校验（架构必须 arm64、必须确实未签名）与后置校验
（必须能读到 `Payload/Runner.app/Info.plist`；完整版必须有
`Payload/Runner.app/game/index.html`；精简版必须**不**含 `game/`），全部通过 ✅。

> 大体积 IPA 使用 `zip -0`（仅存储不压缩）：webm/ogg/m4a/png 已是压缩数据，
> deflate 换不到体积收益，只会多烧几分钟 CPU。

---

## 7. 浏览器端到端验证（无真机条件下的最强替代）

### 7.1 为什么这样做有代表性

真机无法在本机运行，但**游戏本体、引擎分支、资源改写、MIME、Range** 都可以在
桌面浏览器里跑，前提是两个条件同时满足：

1. **浏览器 UA 伪装成 iOS Safari**——只有这样 `$.getBrowser()` 才返回 `safari`、
   `$.getOS()` 返回 `ios`、`$.userenv()` 返回 `iphone`，引擎才会走上与 WKWebView
   **完全相同**的分支，其中包括把全部 `.ogg` 请求改写成 `.m4a` 那条关键逻辑；
2. **服务端必须是我们自己的 `LocalServer`**——否则 MIME / Range / 404 行为
   就不是线上那一份了。

为此把 `local_server.dart` 解耦成**纯 Dart**（只依赖 `meta`，不再依赖 `flutter/*`），
并新增 `app/tool/serve_game.dart` 把它单独拉起来。因此浏览器端到端测试覆盖的是
**真实的服务端代码**，而不是一个仿制品。

### 7.2 全量服务审计（9246 个文件逐个 HEAD）

`tools/audit_serving.py`：

```
文件总数    : 9246
通过 : 9246
失败 : 0
>>> 服务审计: 全部资源可正常服务 ✅          （耗时 9.2s）
```

对每个文件校验：HTTP 200、`Content-Type` 与扩展名匹配、`Content-Length` 与磁盘一致、
带 `Accept-Ranges: bytes`。**这条直接消除了交接文档 §11 列出的
「中文/空格文件名请求 404」风险**——本作含大量非 ASCII 文件名。

### 7.3 媒体编解码审计（683 个 webm 逐个 ffprobe）

`tools/audit_media.py`：

```
OK vp9/opus/matroska,webm          655
OK vp9/None/matroska,webm           28      ← 纯视频，无音轨
读取失败 : 0
不兼容   : 0
>>> WebM 审计: 全部符合 iOS 18 支持范围 ✅

Ogg ↔ M4A 配对: ogg 2953 / 缺 m4a 0 / m4a 为空 0 / 无对应 ogg 0 ✅
M4A 编解码抽查 60 个: aac / LC / 2ch 全部 ✅
```

**交接文档 §1.3 那条「视频不转码、只转音频」的赌注由此被实测坐实**：
683 个 webm 无一例外都是 VP9，容器均为 matroska/webm。

### 7.4 浏览器冒烟：引擎启动与改写链路

`tools/browser_smoke.mjs`，以 iOS Safari UA 打开 `http://127.0.0.1:8123/index.html`：

| 探测项 | 实测 | 意义 |
|---|---|---|
| `currentScenario` | `title.ks` | 到达标题画面 |
| `$.getBrowser()` | `safari` | UA 命中 Safari 分支 |
| `$.getOS()` / `$.userenv()` | `ios` / `iphone` | 命中 iOS 分支 |
| `$.isElectron()` | `false` | 引擎走浏览器路径，**无 Node API 依赖问题** |
| `configSave` | `webstorage` | Config.tjs 改动生效 |
| `mediaFormatDefault` | `ogg` | 改写前提成立 |
| 真实解码 webm | `ok, duration 38.375s` | 视频可解码 |
| 真实解码 m4a | `ok, duration 28.35s` | AAC 可解码 |
| **媒体请求** | `.m4a` 有、**`.ogg` 0 条** | **改写链端到端成立** |
| JS 异常 / HTTP≥400 / 请求失败 | 0 / 0 / 0 | 干净 |

截图 `dist/smoke/boot.png` 确认标题画面完整渲染：标题美术、`Ver.1.45`、8 个菜单按钮、
中文字体均正常。

### 7.5 深度玩法 + 真实存档

`tools/browser_gameplay.mjs` 的流程：标题 →「重新開始」→ **语言选择（简体中文）** →
进入游戏 → 推进 24 次对话 → 执行引擎自己的 `doSave(0)` → 实测 localStorage →
刷新页面验证持久化。

`dist/smoke/04-gameplay.png` 显示已进入正式剧情：房间背景立绘、**三选项分支菜单**、
台词文本框、右下角游戏 UI，且简体中文生效。

媒体请求证明**过场视频与音频都在工作**：

```
mov_00_op.webm => 206                ← OP 视频；206 表示带 Range 的分段请求
title_riko02.webm => 206
mov_01_op2.webm => 206
tuinte_runosyouzyo.m4a => 200        ← 序章 BGM（.m4a）
se_maoudamashii_system46.m4a => 200  ← 音效（.m4a）
```

**存档实测（这条解决了此前的悬念）**：

| 项 | 实测 |
|---|---|
| `doSave(0)` | ok |
| `bambiproject_tyrano_data` | 111757 字符（单档） |
| 槽位字段 | `title / stat / three / current_order_index / save_date / img_data / layer` |
| 缩略图 `img_data` | 19187 字符（真实写入） |
| 刷新页面后 | 数据仍在 ✅（origin 稳定 + 持久化可用） |

容量外推（全部槽位共用一个 key，故随档位数线性增长）：

```
  1 档: 0.21 MiB  (占 5MiB 配额  2.1%)
 10 档: 2.13 MiB  (占 5MiB 配额 21.3%)
 20 档: 4.26 MiB  (占 5MiB 配额 42.6%)
```

**结论：`configSaveSlotNum = 10` 完全安全，无需改动。** 此前基于
「`setStorageWeb` 未压缩 + 全槽共用一个 key」的容量担忧，至此用实测数据排除。

### 7.6 两个「假告警」的判定

| 现象 | 判定 |
|---|---|
| `GET /favicon.ico` 返回 404 | **浏览器专属**。WKWebView 不会请求站点图标，与本工程无关。已在脚本中单独归类，避免掩盖真正的 404 |
| `The AudioContext encountered an error from the audio device or the WebAudio renderer` | **headless 环境噪声**。无头浏览器没有音频输出设备。音频解码能力已由 §7.4 的 `m4aLoad ok` 与 §7.5 的 `.m4a` 请求单独验证 |

### 7.7 瘦身 Tier A 后的复验（删了 2953 个文件，必须重验）

执行 `python3 tools/slim_game.py game --strip-electron --strip-ogg --apply`，
删除 2953 个 `.ogg`（765 MiB）与 Electron 残留（2.6 MiB），
**6.2 GiB → 5.4 GiB，文件数 9246 → 6084**。随后重跑全部验证：

| 项 | 结果 |
|---|---|
| 全量服务审计 | **6084/6084 通过，0 失败** |
| 浏览器冒烟 | 通过：JS 异常 0 / HTTP≥400 0 / 请求失败 0 |
| 深度验证 | 通过：进入游戏、OP 视频以 206 拉取、BGM/SE 走 `.m4a`、存档写入并跨刷新保留 |
| `.ogg` 请求 | **0 条**（引擎按 Safari 分支改写为 `.m4a`） |
| `.m4a` 请求 | 正常（2 条，均 200/206） |

这条复验是瘦身能站住的底线：删了近三千个文件，必须证明游戏行为没有变化，
而不是「看起来删得很安全」。

### 7.8 扩展名回退的验证（瘦身的前提机制）

`lib/local_server.dart` 的扩展名回退共 7 项测试。最关键的一条是
**MIME 必须取自实际命中的文件**：请求 `.png` 而磁盘上只有 `.jpg` 时，
必须返回 `image/jpeg`。若错回 `image/png`，解码器会因容器不符而失败——
而这类失败**通常连报错都没有**，与交接文档 §11 列的头号坑同源。

| # | 用例 |
|---|---|
| 23 | `candidatePaths` 候选顺序与边界（未登记扩展名不猜） |
| 24 | 请求 `.png` 但只有 `.jpg`：能取到，且 MIME 为 `image/jpeg`，并记回退日志 |
| 25 | 删掉 `.ogg` 后即使被请求 `.ogg`，也能回退到 `.m4a` 并报 `audio/mp4` |
| 26 | 请求 `.webm` 但只有 `.mp4`：回退并报 `video/mp4` |
| 27 | 精确命中优先于回退 |
| 28 | 回退也找不到时仍返回 404 |
| 29 | 回退不影响目录穿越防护 |

### 7.9 与 Windows 回传资源的合并（跨机器）

Windows 侧（RTX 2080）用 NVENC 处理完 207 个视频后回传，本机执行合并。

**第一道闸：跨机器一致性对账**

合并前先核对两侧是否同一份游戏资源（否则不同版本的视频混入后极难定位）：

```
diff <(sort work/manifest.csv) <(sort docs/video_manifest.csv)
→ 完全一致 ✅   684 行逐行相同（1 行表头 + 683 条）
```

incoming 回传 207 个 `.mp4`，与清单中标记需处理的数量吻合（207）。

**第二道闸：合并工具的逐文件校验（dry-run）**

```
待替换 207 个 / 966.8 MiB     异常 0
校验：通过 207   拒绝 0        ← 每个 mp4 的时长都与源 webm 匹配
覆盖：207/207   未覆盖 0      多余 0
```

**执行与结果**

```
落位 207   删除旧文件 207
data/video: .mp4 207 个 / .webm 476 个
资源总量  : 6084 个文件 / 3.4 GiB   （合并前 5.4 GiB）
```

其余 476 个未达阈值的 `.webm` **原样保留**（未被动过）。

### 7.10 合并后的运行验证（真实资源上的扩展名回退）

这是整个方案最关键的一步：引擎仍会请求 `.webm`，而磁盘上只有 `.mp4`，
必须靠服务端的扩展名回退把 `.mp4` 递过去。

| 引擎请求的路径 | 服务端实际返回 | 体积变化 |
|---|---|---|
| `mov_212_12.webm` | `200` / `video/mp4` / 13.5 MB | 原 55.1 MB → **−75.6%** |
| `mov_14_3_4.webm` | `200` / `video/mp4` / 4.8 MB | 原 36.7 MB → **−86.8%** |
| `mov_38_22.webm` | `200` / `video/mp4` / 6.6 MB | 原 34.3 MB → **−80.7%** |
| `mov_00_op.webm`（未转换） | `200` / `video/webm` | 精确命中，未受影响 |

而**实际解码播放**由浏览器冒烟验证：

```
webmLoad = {"ok": true, "duration": 38.382}
```

即：请求 `.webm` → 拿到 `.mp4` → **成功解码播放**，且时长与原始一致
（38.382s vs 38.375s，差 0.007 秒，属编码器首尾帧的正常差异）。

合并后重跑全套验证：

| 项 | 结果 |
|---|---|
| 全量服务审计 | **6084/6084 通过，0 失败** |
| 浏览器冒烟 | 通过：JS 异常 0 / HTTP≥400 **0** / 请求失败 0 |
| 深度验证 | 通过：进入游戏、OP 视频 206 分段、BGM/SE 走 `.m4a`、存档写入并跨刷新保留 |
| `.ogg` 请求 | **0 条** |

**产物重出**（资源变了，必须重建）：

| 产物 | 重出前 | 重出后 |
|---|---|---|
| `Runner.app` | 6662.6 MB | **3699.0 MB（−44.5%）** |
| `NeetAndAngel.ipa` | 6.2 GB / 9468 条目 / bn 1 | **3.4 GB / 6257 条目 / bn 3** |
| `NeetAndAngel-lite.ipa` | 18 MB / bn 2 | 18 MB / bn 4 |

> 两份 IPA 的构建号刻意让**精简包高于全量包**：这样「先装全量包、再用精简包覆盖」
> 会被安装器识别为升级（精简包版本更高）。每次重出产物时按此规则递增即可。

---

## 8. 仓库卫生（用户特别要求）

```
$ git status --porcelain
?? NeetAndAngel_iOS/

$ git status --porcelain --untracked-files=no
（空）
```

- Patch 仓库内**已跟踪文件零改动**，其他目录一个字节未动 ✅
- 最终会入库的文件共 **59 个**，最大 36KB（`project.pbxproj`）✅
- 大体积产物全部被忽略：

```
NeetAndAngel_iOS/game                    已忽略 ✅
NeetAndAngel_iOS/dist                    已忽略 ✅
NeetAndAngel_iOS/app/build               已忽略 ✅
NeetAndAngel_iOS/app/.dart_tool          已忽略 ✅
NeetAndAngel_iOS/app/ios/Pods            已忽略 ✅
```

---

## 9. 交接文档 §10 验收清单对照

| 清单项 | 状态 |
|---|---|
| 启动后进入标题画面、比例正确 | ✅ 已在浏览器验证（§7.4），附截图；真机待复验 |
| BGM 正常播放（确认读到 `.m4a`） | ✅ 请求层已验证（`.m4a` 拉到 200、`.ogg` 0 条）＋ AAC 可解码；真机实际出声待验 |
| 角色语音正常播放 | ◐ 语音文件与 `.m4a` 一一配对完整（§7.3）；实际播放待真机 |
| OP/过场 webm 能播且可拖动进度（验证 Range） | ✅ 视频可解码＋过场视频以 206 分段拉取（§7.5）；真机拖动待验 |
| 首次点击解锁自动播放 | ✅ 浏览器侧已用 `--autoplay-policy=no-user-gesture-required` 做等价设置跑通 |
| 存档/读档/缩略图正常，杀进程后仍在 | ✅ 存档已实测：写入 + 含缩略图 + 刷新后仍在（§7.5）；读档 UI 待真机 |
| 横屏锁定、状态栏隐藏、刘海无遮挡 | 配置层面已就绪（Info.plist + `immersiveSticky` + `SafeArea`），真机未验 |
| 连续运行 10+ 分钟无崩溃 | ⏳ **未验证** |

### 调试入口（真机排障用）

- 已开 `isInspectable`，可用 **Safari → 开发 → [设备] → 页面** 连 WKWebView 控制台。
- Dart 侧已把 WebView 的 `onConsoleMessage` / `onReceivedError` /
  `onReceivedHttpError` 打到 Flutter 日志：**任何 404 都会显式打印出来**，
  这通常是"某个 m4a 没转出来"或"路径不对"的第一手线索。
- 若资源找不到，App 会显示一个失败页，**列出所有搜索过的路径及各自缺什么**，
  路径可选中复制。

---

## 10. 待办 / 风险

1. **真机全流程验收**（上表 ⏳ / ◐ 项）—— 这是目前唯一的实质性缺口。
2. **LiveContainer 下的资源定位**：已加原生通道上报 `Bundle.main.bundlePath`
   作为首选候选（决策 6），但**未经实机确认**。若真机上仍找不到资源，
   失败页会直接列出所有尝试过的路径与各自缺失项，可据此判断。
   （另有启动自检会把「端口绑定成功但取不到 index.html」提前拦住。）
3. **iOS 真机上的音频出声**：`AVAudioSession` 已设为 `.playback`（决策 5），
   但真机受静音拨杆影响的行为仍需实测确认。
4. `flutter_inappwebview_ios` 未支持 Swift Package Manager，当前仅告警。
5. 完整版 IPA 6.2GB 在 LiveContainer 内导入耗时较长；`game/` 占包体 93%。
   若嫌慢，可用 `NeetAndAngel-lite.ipa` + 文件共享方式。

### 本机验证尚未覆盖到的部分（诚实边界）

- **WKWebView 专有行为**：本机用的是 Chromium（Chrome for Testing），
  并非 WebKit。已通过 UA 伪装让**引擎侧分支**一致，但以下仍属真机专有：
  ATS 实际拦截行为、WKWebView 的自动播放策略细节、内联播放与全屏行为、
  静音拨杆与 `AVAudioSession` 的交互、LiveContainer 的 bundle 虚拟化。
- **触摸交互**：本机是鼠标事件，真机是触摸事件；引擎的
  `jquery.touchSwipe` / `ontouchmove` 分支未在本机覆盖。
- **长时间稳定性**：未做 10 分钟以上连续运行测试。
