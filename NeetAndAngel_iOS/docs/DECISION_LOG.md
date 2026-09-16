# 决策记录 · NeetAndAngel → iOS

按交接文档 §0.5 第 5 条要求：「若确有必要偏离文档，必须在文档末尾 §13 之后追加
决策记录（决策 / 理由 / 被否方案）」。

本文件记录实施过程中**所有偏离交接文档原文的决定**，以及**文档未覆盖但必须补的**事项。
未列入本文件的部分均严格按文档执行。

---

## 决策 1 · 工作目录与资源落点

**决策**
主工作区取 `Patch/NeetAndAngel_iOS/`（而非文档 §4 的 `~/NeetAndAngel/`）；
解包产物落 `NeetAndAngel_iOS/game/`，用同目录下的 `.gitignore` 隔离。

**理由**
- 用户明确指定 `Patch/NeetAndAngel_iOS` 为主工作区，且允许把原版资源复制进来构建。
- `Patch` 是 Git 仓库、其余目录不得改动。把约 6.9GB 二进制放在仓库工作树内必须配套
  忽略规则，否则 `git add -A` 会把 7GB 推进版本库并撞上 GitHub 100MB 单文件限制。
- 自包含的好处：工程、资源、脚本、产物在同一目录，回滚/迁移只需搬一个文件夹。

**被否方案**
- 放 `~/NeetAndAngel/game`（文档原方案）：目录分散在仓库外，与用户指定的主工作区不一致。
- 用 Flutter `assets:` 打包资源：会把 6.9GB 复制进 `App.framework/flutter_assets`，
  且资源清单要登记 6000+ 条目，体积翻倍、构建更慢，还得改 `resolveGameRoot`。

---

## 决策 2 · 弃用 `npx @electron/asar extract`，自写 `tools/asar_tool.py`

**决策**
不使用交接文档 §4 给出的 `npx --yes @electron/asar extract`，改为自研
`tools/asar_tool.py`（显式 `int()` 转换 offset 后 seek）。

**理由**
新版 `@electron/asar` 会产出 **942 个「体积正确、内容全零」的伪文件**
（合计 4093 MB，包含 `index.html`、全部 `tyrano/*.js`、617 个 `.webm`），
且**退出码为 0、无任何报错**。

实测根因：本游戏的 asar 头部把每个条目的 `offset` **序列化成了字符串**
（老版本 asar 打包器的产物）：

```json
"offset": "12345"      // 而非数字 12345
```

新版解包器执行 `数据区起点 + offset`，在 JS 里字符串相加变成**拼接**
（`331992 + "12345"` → `"33199212345"`），随后拿这个天文数字当文件偏移去 read，
越过 EOF 读回 0 字节、写入失败；而目标文件早已被预分配成正确大小 ——
于是静默产出全零伪文件。

这个坑的危险性在于**常规检查完全发现不了**：
`du -sh` 显示 5.8G（与 asar 体积一致）、文件个数正确、文件大小正确。
第一轮我还误以为是「后台进程被后续命令抢走终端而中断」，重跑一次仍然是 942 个坏文件，
才转向用 raw 字节定位。

因此本工具同时提供 `verify` 子命令，做**逐文件 SHA-256 比对**而非大小比对。

**被否方案**
- 沿用 `@electron/asar` 并加后置校验：能发现问题但修不了问题。
- 换用 `update_tmp/node_modules/asar`（旧版 `asar@0.14`）：其 `extractFile` 读单个文件
  确实正确（会隐式把字符串转数字），但 `extractAll` 未验证，且依赖一个随游戏包附带的
  老依赖不够稳健。
- 用 `asar` 的 `--unpack` 等参数绕开：与本问题无关。

---

## 决策 3 · 弃用 `tools/transcode_audio.sh`，自写 `tools/transcode_audio.py`

**决策**
不使用交接文档 §5 附带、`tools/` 下已提供的 `transcode_audio.sh`，
改为自研 `tools/transcode_audio.py`。原 `.sh` 保留在 `tools/` 内仅作存档，
其文件头注释已说明在 macOS 上不可用。

**理由**
该脚本用 `find -print0 | xargs -0 -P N -I{}` 驱动并行转码，在 macOS 的 BSD xargs 下：

```
xargs: command line cannot be assembled, too long
```

已排除「替换串超过 255 字节」这一常见原因（本作最长 ogg 路径仅 47 字节），
用短模板跑 2953 个文件也完全正常（2953/2953，exit=0），说明是长模板 + 规模
组合下的另一处限制。

**致命之处**：脚本开头是 `set -euo pipefail`，xargs 一失败整条流水线立刻中止，
实测 **2953 个文件一个都没转成功，日志里只留一行报错**，
极易被误判成「已经跑过」。

替代脚本补齐了原脚本没有的能力：
- 可观测进度（完成数/速率/预计剩余时间）；
- 断点续跑（同名非空 .m4a 跳过，中断后重跑不从头再来）；
- 逐条失败定位 + 失败原因；
- 退出码可信（有失败返回 1，可直接做构建门禁）；
- 转码后自动核对 ogg↔m4a 一一对应，防止「转了一半」被当成完成。

**被否方案**
- 修 `.sh` 改用 `-n 1` 传参：能绕开 xargs 崩溃，但仍缺进度、续跑与失败定位，
  对 2953 个文件的 10 分钟长任务来说可观测性太差。
- 串行转码：约 3000 次 ffmpeg 串行，耗时约 6 倍，无必要。

---

## 决策 4 · 锁定 `path_provider_foundation: 2.4.1`

**决策**
在 `app/pubspec.yaml` 增加：

```yaml
dependency_overrides:
  path_provider_foundation: 2.4.1
```

**理由**
`path_provider_foundation 2.6.0`（`flutter pub add` 默认解析到的版本）会引入
`objective_c`，而 `objective_c` 的 **native-assets 构建钩子失败**：

```
Building assets for package:objective_c failed.
Unhandled exception:
Bad state: No element
  #1  firstLineOfStdout (objective_c-9.5.0/hook/build.dart:198:8)
  #2  sdkPath          (objective_c-9.5.0/hook/build.dart:189:10)
```

它让 `flutter assemble` 整体失败，Xcode 的 `Run Script` 阶段随之报
`Command PhaseScriptExecution failed with a nonzero exit code`。

**极具误导性的一点**：`flutter_tools` 会把这个失败**误报成签名问题**——

```
Building a deployable iOS app requires a selected Development Team with a
Provisioning Profile. ...
```

而实际上 `CODE_SIGNING_ALLOWED=NO` / `CODE_SIGNING_REQUIRED=NO` 都已正确传入
（已在 `flutter build -v` 日志中逐项确认），而错误文案在日志里只有一处，
正是 Flutter 自己打印的通用诊断，并非 xcodebuild 的原始报错。

锁定 2.4.1 后 `objective_c` 从依赖树中移除，构建一次通过。
本工程只用到 `getApplicationDocumentsDirectory()`，锁旧版无功能损失。

> 该处理与用户参考工程 `SchoolBox_Flutter` 的 pubspec 完全一致
> （其注释已记录同一问题：`path_provider` 新版本组件依赖 jni/objective_c）。

**被否方案**
- 升级 Flutter / 等 `objective_c` 修复：不可控，且不确定是否本机环境问题。
- 自己 fork 并修补 `objective_c` 的 hook：为一个只用一次 API 的传递依赖维护 fork，
  成本远高于收益。

---

## 决策 5 · `AppDelegate` 增加 `AVAudioSession` 类别设置（文档未覆盖）

**决策**
在 `app/ios/Runner/AppDelegate.swift` 的 `didFinishLaunchingWithOptions` 中设置
`AVAudioSession.sharedInstance().setCategory(.playback, mode: .default)`。

**理由**
交接文档未提及此项，但真机上会直接翻车：iOS 默认类别 `.soloAmbient`
**遵循侧边静音拨杆**——拨杆一开，WKWebView 内的 BGM、角色语音、过场视频声音
**全部静音，且控制台没有任何报错**，极易被误判成「转码失败」或「MIME 不对」。
`.playback` 声明这是内容型播放，从而忽略静音拨杆。

只设置类别、不主动 `setActive(true)`：类别决定行为，激活由 iOS 在首次播放时
自动完成，避免启动瞬间打断用户正在听的其它音频。

> 来源：参考工程 `SchoolBox_Flutter` 的 `AppDelegate.swift`（同一行写法）。
> 这是本项目从参考工程获益最直接的一处。

**被否方案**
- 不设置：真机大概率无声音，且排查方向会被误导到转码/MIME 上。
- 启动时同时 `setActive(true)`：会抢占音频焦点，对游戏非必需。

---

## 决策 6 · 增加原生「bundle 路径」通道（文档未覆盖）

**决策**
新增 `neetandangel/bundle` 的 `MethodChannel`，原生返回 `Bundle.main.bundlePath`，
Dart 侧把它作为**首选**候选根，其后才是 `Platform.resolvedExecutable` 与 Documents。

**理由**
目标运行环境是 **LiveContainer**，它把客 App 当作库加载进**宿主进程**里运行，
进程的可执行文件始终是宿主自己的。于是 `Platform.resolvedExecutable` 有可能
指向 LiveContainer 而非本 App，拼出来的 `Runner.app/game` 自然不存在
（交接文档 §7.3 的 `resolveGameRoot` 只用了 `resolvedExecutable`）。

`Bundle.main` 才是被 LiveContainer 按 guest 做过虚拟化的那个。

通道不可用时（单元测试环境等）静默回退到后续候选，不会因为一个诊断性通道
而让启动失败。

**被否方案**
- 只用 `resolvedExecutable`（文档原方案）：在 LiveContainer 下定位资源有实质风险。
- 直接用别的方式反推 bundle 路径（如 `Platform.environment`）：iOS 上不可靠。
- 加原生常量而不走通道：需要改 Info.plist，且拿不到 LiveContainer 虚拟化后的值。

---

## 决策 7 · ATS 同时配置 `NSAllowsLocalNetworking` 与 `127.0.0.1` 例外

**决策**
`NSAppTransportSecurity` 内同时给出 `NSAllowsLocalNetworking = true`
与 `NSExceptionDomains → 127.0.0.1 → NSExceptionAllowsInsecureHTTPLoads = true`。

**理由**
交接文档 §7.6 只给了 `NSAllowsLocalNetworking`。但不同 iOS 版本对回环地址是否
命中该键的判定并不完全一致，显式再列一条 `127.0.0.1` 例外的成本为零，
可消除一类「配置看起来对但请求被 ATS 拦掉」的不确定性。

**被否方案**
- 只给 `NSAllowsLocalNetworking`（文档原方案）：有概率在某些系统版本上不够。
- 直接 `NSAllowsArbitraryLoads = true`（文档的兜底建议）：全局关闭 ATS 过宽，
  且没必要——本地回环场景用精确例外即可。

---

## 决策 8 · 修正交接文档 §5 的预期值：`2954` → 实际 `2953` 组 1:1 配对

**决策**
不改动任何文件，仅在本工程的记录中修正该预期值。

**理由**
文档 §5 预期 `m4a produced ≈ 2954`（原 2953 + 包内已有的 1 个），
隐含假设包内那个 `data/bgm/music.m4a` 是**额外**文件。

实测：
- `data/bgm/music.ogg` **存在**；
- `ffprobe` 显示 `music.m4a` 本身是 `aac / 44100Hz / 2ch / 256kbps / 120.07s`，
  即**开发者随包提供的官方 iOS 成品**。

所以真实关系是 **2953 个 ogg ↔ 2953 个 m4a 完整 1:1 配对，无孤儿文件**。
按此预期验收，我的转码脚本核对结果为「缺 m4a 0 / m4a 为空 0 / 无对应 ogg 0」，通过。

**被否方案**
- 强行凑到 2954（例如给 `music.ogg` 再转一份覆盖官方 m4a）：
  只会让官方 256kbps 成品降级为 132kbps，是**倒退**，坚决不做。

---

## 决策 9 · Xcode 文件夹引用脚本化（替代图形界面拖拽）

**决策**
用 `tools/add_game_folder_reference.rb`（基于 `xcodeproj` gem）把 `game/`
以「文件夹引用」挂进 Runner target 的 Resources，取代交接文档 §7.3 方案 A 要求的
「在 `Runner.xcworkspace` 里把 game 文件夹拖进去，选 Create folder references」。

**理由**
文档明确说这一步需要手动操作 Xcode 图形界面。手工拖拽的问题：
- 无法复现、无法审阅、无法回滚；
- 6300 个文件若被误选成「Create groups」，pbxproj 会被撑成几万行；
- 后续要交接给别人就完全说不清。

脚本化后：`add` / `remove` / `status` 三个子命令，幂等，且 `remove` 可随时
摘掉资源引用以产出小体积包。改工程前已备份 `project.pbxproj`。

「文件夹引用」（蓝色文件夹）与「group」（黄色文件夹）的区别正是关键：
前者只登记一个目录，构建时整棵目录树原样拷进 `Runner.app/game/`，目录结构与磁盘
完全一致，正好匹配 Dart 侧按路径直接读文件的方式。

**被否方案**
- 手改 `project.pbxproj`：一个字节错位整个工程打不开，风险不可接受。
- 加 Run Script 构建阶段做拷贝：同样要改 pbxproj，且每次构建都重新拷贝，
  不如让 Xcode 用增量拷贝管理。

---

## 决策 10 · 追加产出「精简版 IPA」

**决策**
`tools/build_ipa.sh --both` 同时产出：
- `dist/NeetAndAngel.ipa` —— 6.2GB，含 `game/`；
- `dist/NeetAndAngel-lite.ipa` —— 18MB，不含 `game/`。

**理由**
同一份二进制，资源是否随包。交接文档 §7.3 把两条路线列为「二选一」，
但代码侧 `resolveGameRoot` 本就天然支持两级回退，所以让两条路线**同时可用**
的成本几乎为零（精简版只是 rsync 时排除一个目录）。

实用价值明确：
- 完整版免手动操作，但 6.2GB 导入 LiveContainer 很慢；
- 精简版导入只需几秒，适合先验证 App 本身能起来，再决定要不要拷 6.9GB 资源；
- 真机排障时用精简版迭代会快得多。

**被否方案**
- 只出完整版（文档方案 A）：迭代/排障时每次都要搬 6.2GB，代价过高。
- 只出精简版（文档方案 B）：违背用户「把原版资源复制到工程文件夹里构建」的要求。

---

## 决策 11 · 为本地 HTTP 服务补 14 项集成测试

**决策**
新增 `app/test/local_server_test.dart`（真实起 HTTP 监听 + 真实 HTTP 客户端），
覆盖 Range 三种区间、MIME、HEAD、416、路径规范化与目录穿越。

**理由**
交接文档未要求测试，但 §11 把「视频无声/黑屏但浏览器无报错」列在坑位表**第一位**，
根因正是 Range 或 MIME 处理不当。这类问题在真机上只表现为「没反应」，
靠肉眼极难定位，也不该在真机上反复试错——录成回归测试的成本远低于收益。

写测试过程中有两次失败是**测试本身写错**，且都很典型，值得记下：
1. 断言目录穿越返回 **403**，实际 404。原因：Dart 的 `Uri.parse` 在**客户端**
   就把 `..` 归一化掉了，请求根本没带着 `..` 到服务端。
2. 改用百分号编码的 `%2e%2e` 后仍得 404。原因：Dart 的 `HttpServer`/`Uri`
   在更早阶段就把点段归一化（连 `%2e%2e` 也先解码再折叠）。

结论：**该断言的是安全结果（不被放行、不泄露内容），而不是实现细节（具体状态码）**。
已相应把 HTTP 层用例改为结果断言，同时把路径规范化函数标 `@visibleForTesting`
做直接单测——否则那道守卫就是一段没人验证过的「摆设代码」。

**被否方案**
- 不写测试：把风险全部推到真机验收，与文档 §11 的重点提示不相称。
- 只测 `_contentType` 之类的纯函数：避开了真正的风险点（Range 语义）。

---

## 决策 12 · 用 `DEVELOPER_DIR` 而非 `sudo xcode-select`

**决策**
所有涉及 Xcode 的命令都显式带
`DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer`，
不执行 `sudo xcode-select -s ...`。

**理由**
本机 `xcode-select -p` 指向 `/Library/Developer/CommandLineTools`，
而 Xcode.app 已安装。切换全局 Xcode 路径需要 `sudo`（交互式密码），
且会改变整机状态、影响用户其他工程。
用 `DEVELOPER_DIR` 环境变量是**按命令生效、零副作用**的做法。

**被否方案**
- `sudo xcode-select -s`：需要密码，且改动全局状态超出本任务授权范围。
- 不处理：`xcodebuild` 直接报 `requires Xcode, but active developer directory ...`，
  构建无法进行。

---

## 决策 13 · 两个脚本内的具体坑（记录以免重踩）

### 13.1 `tools/build_ipa.sh`：shell 变量后紧跟全角字符必须用 `${var}`

原写法 `log "组装 Payload（$label）"` 报
`label<乱码>: unbound variable` —— `$label` 后紧跟全角括号 `）`，
bash 在多字节环境下把后续字节也当成了变量名的一部分。
改成 `${label}` 明确界定。

**通用教训**：变量插值后紧跟非 ASCII 字符时，一律写成 `${var}`。

### 13.2 `tools/build_ipa.sh`：`set -o pipefail` 下禁止 `cmd | grep -q`

原写法 `unzip -l "$ipa" | grep -q 'Payload/Runner.app/Info.plist' || die ...`
把**明明存在**的 `Info.plist` 报成「缺少」。

原因：`grep -q` 命中首个结果就立刻退出，上游 `unzip` 收到 SIGPIPE 并非零退出，
`pipefail` 于是把整条流水线判为失败，触发 `|| die`。

改为先把清单 `unzip -l > file` 落盘，再对文件 `grep -qE`（顺带避免对 6.6GB
压缩包重复列目录）。

**通用教训**：`pipefail` + `grep -q` 是经典陷阱；长输出宁愿落盘一次再匹配。

---

## 决策 14 · 把 `local_server.dart` 解耦为纯 Dart，并新增 `serve_game.dart`

**决策**
`local_server.dart` 原本 `import 'package:flutter/foundation.dart'`（只为拿
`@visibleForTesting`）。改为只依赖 `package:meta`，使该文件成为**纯 Dart**；
并新增 `app/tool/serve_game.dart` 把它单独拉起来当真实服务器。

**理由**
目标环境是真机，本机跑不了 App。但游戏引擎、资源改写、MIME、Range 这一整套
是可以在桌面浏览器里跑的——前提是服务端必须是**线上那一份 LocalServer**，
否则测的是仿制品。依赖 Flutter 时 `dart run` 拉不起来，测不成。
解耦后浏览器端到端测试能直接跑在真实服务端代码上（见验收报告 §7）。

**被否方案**
- 用 Python `http.server` 当测试服务端：MIME/Range 行为与线上不一致，
  测出来的结论不可用于判断真机。
- 写一份 Dart 副本模拟 LocalServer：同样会与线上代码漂移，违背测试初衷。

---

## 决策 15 · 增加启动自检与 WebView 主框架错误页

**决策**
1. `main.dart` 在绑定端口后，**额外从 Dart 侧真实 GET 一次 `/index.html`**
   并校验状态码与字节数；失败则直接进失败页。
2. WebView 的 `onReceivedError` 中，若失败的是**主框架**，则切到失败页并给出
   排查指引（资源路径 / ATS），而不是只打一行日志。

**理由**
这两条针对的都是**本机无法验证、且真机上表现为静默失败**的情形：

- 「端口绑定成功但取不到内容」（路径错、只拷了半个目录）
  → 真机上是一片白屏，没有任何提示，从零排查很痛苦；
- ATS 拦截本地明文请求
  → 同样是一片白屏，报错只在控制台，而真机上不方便看控制台。

把两者转成**带路径清单与排查方向的错误页**，等于把「首次真机运行可能的盲盒」
换成「看得懂的报错」。代价只是启动时多一个本地请求（毫秒级）。

**被否方案**
- 只打日志：真机上需要连电脑看日志，不符合“直接跑通”的目标。
- 预加 `NSAllowsArbitraryLoads`：Apple 规则是「当 `NSAllowsLocalNetworking`
  等新键存在时，`NSAllowsArbitraryLoads` 会被忽略」，同时写不生效，
  且全局放开 ATS 过宽；保留精准的 `NSAllowsLocalNetworking` + 回环例外即可。

---

## 决策 16 · 用实测数据裁定 `configSaveSlotNum` 保持 10（不改 `Config.tjs`）

**决策**
不改动 `configSaveSlotNum = 10`，但在验收报告中记录实测容量数据作为依据。

**理由**
读引擎源码后曾出现一个真实顾虑：

```js
$.setStorageWeb = function (key, val) {
    val = JSON.stringify(val);
    //localStorage.setItem(key, LZString.compress(escape(val)));   ← 压缩被注释掉了
    localStorage.setItem(key, escape(val));
};
```

即 `webstorage` 模式存的是**未压缩**内容，且 `escape()` 会把非 ASCII 膨胀成
`%uXXXX`；更要紧的是 `array_save.data[num] = data` 说明**全部槽位共用同一个 key**，
一旦超配额，`setItem` 抛异常后只 `console.error` 就 return——玩家侧表现为
「点了存档没反应」，而且**可能连带已有存档一起丢**。引擎自身也在注释里
建议 webstorage 下「槽位压到 5 个左右」。

但这只能靠实测裁定，不能靠推测。在浏览器侧用引擎自带的 `doSave(0)` 做了
一次真实存档并量出体积：

```
  1 档: 0.21 MiB  (占 5MiB 配额  2.1%)
 10 档: 2.13 MiB  (占 5MiB 配额 21.3%)
 20 档: 4.26 MiB  (占 5MiB 配额 42.6%)
```

（单档 111757 字符，含 19187 字符的真实缩略图 `img_data`。）

10 档仅占配额 21%，**余量充足，无需改动**。而改小槽位会改变玩家可见的游戏
内容（存档栏位变少），属于无必要的功能倒退。

**被否方案**
- 改成 `webstorage_compress`（压缩存储）：能进一步降体积，但引擎注明
  「存取变慢」，而实测表明根本不需要；且会偏离交接文档 §6 已锁定的 `webstorage`。
- 直接把槽位改成 5：属于在**未证实问题存在**的前提下削减功能。
- 改 `configThumbnail=false`：会丢失存档缩略图这一游戏功能。

**已知但未实现的替代方案（原文档 §7.7，特意记录以免随原件一起丢失）**
保持 `configSave = file`，并注入脚本重定义
`$.setStorageFile / $.getStorageFile / $.removeStorageFile`，
通过 `flutter_inappwebview` 的 `addJavaScriptHandler`
（如 `save_write / save_read / save_remove`）读写 Documents。

好处：存档写成**真实文件**，可复用既有的 `.sav`（桌面版/旧版存档），
且与 origin 无关——就不必再依赖「端口固定 8123」这条约束。

未做的原因：webstorage 已实测可用（写入 + 含真实缩略图 + 刷新后保留），
且 10 档仅占配额 21%，没有必须落到真实文件的驱动需求。
但若将来需要「存档可导出 / 可跳设备迁移」，这是一条现成的升级路径。
（`.sav` 旧存档已保留一份在 `../reference/bambiproject_*.sav`，
见 [`../reference/README.md`](../reference/README.md）。

---

## 决策 17 · 增加「内置资源迁移到 Documents」能力，并为打包脚本加 build number 控制

**决策**
1. 新增 `lib/resource_provisioner.dart`：把包内 `game/` 一次性复制到
   `Documents/game`，采用「暂存目录 + 原子 rename」且支持断点续跑。
2. 从内置资源启动时，顶部显示**可点击**提示来触发迁移
   （12 秒自动消失；无动作的提示仍然不拦截触摸）。
3. `tools/build_ipa.sh` 支持 `--build-number N`，在打包阶段改写
   `CFBundleVersion`（产物未签名，改写不破坏签名）。

**理由**
用户提出的流程是「先装全资源 IPA，之后修复装 lite 覆盖」。核实后发现该流程
有一个**必败点**：

- 两份 IPA 的 `CFBundleIdentifier` 相同（实测两份 `Info.plist` 逐字节一致），
  所以 LiveContainer 会按「覆盖」处理——用户这部分判断是对的；
- 但**全资源包的 `game/` 位于 App 包内**（`Runner.app/game/`），而覆盖安装会
  整体替换 App 包，包内资源随旧包一起消失。用户预期的「资源层面自我保留」
  **并不成立**——能跨更新保留的只有 Documents 与数据容器里的 localStorage。
- 因此第一次用 lite 覆盖后，`resolveGameRoot` 会依次找不到包内资源、也找不到
  Documents 资源，游戏直接无法启动。

要让该流程成立，资源必须在切到 lite **之前**就落到 Documents。两条途径：

- 手工拷（README 路线 A）：把 lite 当首装，一次拷 6.9GB。总磁盘占用最小。
- 迁移（路线 B，本决策新增）：全量包装着时由 App 自己拷一次，无需连电脑，
  代价是多占一份 6.9GB。

两条都提供，让用户按磁盘余量自选。

「暂存 + 原子 rename」与「断点续跑」不是锦上添花：6.9GB 在手机上要几分钟，
中途切后台或被系统回收都是常态；若直接往 `Documents/game` 里写，中断后会留下
一个**能通过锚点检查的半个 game/**，游戏启动后在剧情中途崩，报错点离真正原因
很远——半成品比没有更糟。

`--build-number` 的必要性：两份 IPA 默认 `CFBundleVersion` 相同，部分安装器
会把「同包名 + 同版本」当作无事可做而跳过，导致覆盖不生效。

**被否方案**
- 只在失败页提供「迁移内置资源」：**救不了**。装 lite 覆盖后包内资源已经不存在，
  没有源可迁。（第一版设计就是这个，自查后推翻。）
- 自动在首次启动时静默迁移：会在用户不知情时多占 6.9GB，磁盘紧张时可能直接写满。
  故做成可点击的显式提示。
- 迁移后删除包内资源以省磁盘：会破坏 App 包（签名校验/资源完整性），风险不可接受。
- 让 `resolveGameRoot` 优先 Documents 而非包内：包内资源总是与当前构建同时产出、
  必然最新；Documents 可能是旧副本。包内优先更安全。
- 为改版本号而重新构建：改 `CFBundleVersion` 只需在打包阶段改 `Info.plist`，
  产物未签名，无需为此重跑一次构建。

---

## 决策 18 · 资源瘦身：先删零风险项，再用服务端扩展名回退支持格式转换

**决策**
1. 新增 `tools/slim_game.py`（默认 dry-run、先验后删、可重复执行）与
   `tools/analyze_composition.py`、`tools/experiment_slim.py`（只读测量）。
2. 数据驱动地分成三档，**先做零风险的 Tier A，格式转换类做成可选**：
   - Tier A：删 `.ogg`(765 MiB) + Electron 残留(2.6 MiB) → 已执行
   - Tier B：背景图 PNG→JPEG（仅无 alpha 的图）
   - Tier C：视频重编码（只动码率异常的文件）
3. 为支持格式转换，`LocalServer` 增加**扩展名回退**（见决策 19）。

**理由**
数据先说清了重心：`data/video` 4.67 GiB 占 **75%**，`data/sound` 1008 MiB，
`data/bgimage` 314 MiB。而且视频码率分布极不均衡（平均 4336 kbps、最高 20000 kbps），
**≥5000 kbps 的 207 个文件就占了视频总量的 63.3%**。
这直接决定了策略：不是全量重编码，而是只动码率异常的那批——收益拿到大半，
画质风险与耗时都降到约 1/3。

Tier A 之所以零风险，是因为有两条实测证据：`node_modules`/`main.js`/`package.json`
是 Electron 主进程的东西（`index.html` 一个都不加载），`.ogg` 则是引擎在 Safari
分支会把全部 `.ogg` 请求改写成 `.m4a`。浏览器实测三类请求次数均为 0。

**取舍：本机只能软件编码**
实测 `h264_videotoolbox` / `hevc_videotoolbox` 在本机全部失败（虚拟机没有硬件
媒体引擎），只有 `libx264` / `libvpx-vp9` 可用，实测约 0.45× 实时速（2.57 小时
素材 → 数小时）。因此 Tier C 写成交接文档交 Windows 机用 NVENC 做。

**被否方案**
- 全量重编码 683 个：耗时翻三倍，且把本已在合理码率的 476 个文件也引入画质损失。
- 降分辨率（720p→540p）：游戏在手机上本来就把 720p 放大到约 2500px 宽显示，
  再降源分辨率会明显发軟，而收益不如直接调码率来得可控。
- 删 `.ogg` 但不做服务端回退：引擎一旦在某个未覆盖到的分支请求 `.ogg` 就会变成
  无声音，而这类问题很难定位。回退让这个操作从「应该安全」变成「安全」。

---

## 决策 19 · 服务端「扩展名回退」而不是改写游戏引用

**决策**
`LocalServer` 在精确命中失败时，按一张**明确枚举**的映射表尝试同基名的其它扩展名
（`.png↔.webp/.jpg`、`.ogg↔.m4a/.mp3`、`.webm↔.mp4`），服务的 MIME 取自**实际命中的文件**，
每次回退记一条日志。

**理由**
剧本里有 **229 处图片路径是 `[eval]` 动态拼接**的（共 995 处资源引用），
逐处改写扩展名风险极高；而把所有格式转换都堆到服务端一次解决，
游戏数据可以保持一字节不改。它同时是删 `.ogg` 的安全网（见决策 18）。

**关键实现细节：MIME 必须取自实际文件**
若按请求的扩展名回 `image/png`、`video/webm`，而实际内容是 JPEG/MP4，
解码器会因容器不符而失败——而这类失败往往**连报错都没有**。
已为此单独写了一条测试锁定该行为。

**被否方案**
- 用正则批量改写 `.ks` 里的扩展名：`[eval]` 拼接与动态变量会让改写漏掉，
  且无法静态验证，出问题可能发生在几十小时后的某个场景里。
- 只回退 `.ogg→.m4a` 这一项：视频/图片转换时还得再做一次，不如一次把机制做对。
- 任意扩展名猜测：会掩盖拼错的文件名。按表枚举 + 记日志才能在「兜住」与
  「不隐藏问题」之间取得平衡。

---

## 决策 20 · 回传结果用「校验式合并」而不是重建整套资源

**决策**
Windows 侧基于**原始资源**只处理视频，回传 `.mp4`；Mac 侧用
`tools/merge_incoming.py` 把它与现有资源树对位合并（同基名替换），
而不是用回传内容重建整套资源、也不是重跑一次全流程。

**理由**
合并之所以成立，靠的是一条可验证的前提：**任何瘦身步骤都没有改动过
`data/video`**（Tier A 只删了 `.ogg` 与 Electron 残留）。已用 SHA-256 与源
`app.asar` 逐一比对确认：207 个待替换视频**全部逐字节一致**。
既然现有视频与原始一致，回传结果就一定是同一份源编码出来的，合并即纯替换。

不重建的理由是成本：重跑要付出音频转码（约 10 分钟）与 Tier A 的时间，
而且回传量会从约 1 GiB 变成约 3.6 GiB。

但「合并」会真删文件，所以做成了带校验的工具而不是 copy+del：
非空校验、**时长与原文件一致**（拦截断）、**只替换不新增**（找不到同基名旧文件的
直接拒绝，以免无关文件被服务端的扩展名回退当成合法替代格式服务出去）、
先落位后删除（中断可重跑并自动补删）。

**一个被测试抓到的真 bug**
第一版把时长绝对容差定成 2.0 秒，结果 2 秒的源被 0.4 秒的截断文件替掉时
只差 1.6 秒、居然通过了。改为「绝对 0.5 秒 与 3% 取较大者」后能正确拦下，
同时仍宽容编码器正常的首尾帧差异（实测 0.1 秒量级）。
这正是为什么删除类操作必须先在临时目录把各种边界跑一遍。

**被否方案**
- 手工 copy+del：容易漏删旧文件，而一旦新旧并存，服务端「精确命中优先」
  会继续用旧的 `.webm`，表现得就像合并完全没生效。
- 让 Windows 侧重建整个 `game/`：没必要，且回传量翻三倍。
- 直接覆盖整个 `data/video` 目录：会连带把那 476 个未处理的视频也变成
  回传侧版本，万两侧资源版本不同就会静默混入。

---

## 决策 21 · Windows 端 NVENC 环境适配与 GPU 解码（本次视频瘦身任务）

**决策**
1. ffmpeg 采用本机 JianyingPro 自带、经实编码验证 `h264_nvenc` 可用的构建（`ffprobe` 用本机另一份 portable 构建），
   **未**执行交接文档 §3 的 `winget install Gyan.FFmpeg`。
2. 给 `tools/slim_game.py` 增加**向后兼容**的 `--gpu-decode` 开关（默认关闭）。
   Windows 全量跑的命令为：
   `py tools/slim_game.py <work> --video nvenc-h264 --crf 26 --gpu-decode --only-above-kbps 5000 --apply --jobs 4`。

**理由**
- 本机驱动 **596.49** 只提供 NVENC API **13.0**，而本机已有的 portable nightly ffmpeg
  （N-125084-20260617）要求 API **13.1**（驱动 610+），其 `*_nvenc` 一开就报
  `Driver does not support the required nvenc API version. Required: 13.1 Found: 13.0`。
  故改用一个与驱动匹配的构建：Jianying 自带 ffmpeg 经实编码验证
  （`h264_nvenc -preset p7 -tune hq -multipass fullres -rc vbr -cq 26` 退出码 0），
  且具备 aac 编码、VP9 解码、mp4+faststart，功能齐备。
- 交接文档 §7 已指出「瓶颈通常在解码」。实测单样本：CPU 解码 2.51s、GPU 解码(NVDEC) 2.10s；
  全量运行时 NVENC 引擎 88~96%、NVDEC 引擎 10~18% 同时工作，解码确实被卸到 GPU。
- 开关默认关闭，保证不改变文档原本的命令行语义；不用 `--gpu-decode` 即退化为原 CPU 软解。

**被否方案**
- `winget install Gyan.FFmpeg`（文档原方案）：winget 上的最新构建（Gyan 9.0.1 / BtbN 2026-06~08 分支）
  与 nightly 同源，大概率同样要求 API 13.1、与 596.49 驱动不匹配；为省一次不确定的下载而未采用。
- 升级 NVIDIA 驱动到 610+（文档 §9 的兜底建议）：改动整机状态且需重启，超出本任务授权。
- 纯 CPU 软解（不加 `--gpu-decode`）：解码留在 CPU，与用户「用 2080 加速」的诉求不符。

**验收（实测）**
- 207 个全部成功、0 失败；处理前 **2.954 GiB → 0.944 GiB**，省 **2.010 GiB（68.0%）**，平均压缩比 32.0%；
- 逐文件时长与源一致（0 不一致、0 未变小）；总耗时约 **4.2 分钟**；其余 476 个 `.webm` 原样保留。

---

## 决策 22 · 「释放包内资源」不做自删，改为引导覆盖安装精简包

**决策**
需求原话是「加一个设置，把资源拷到 Documents 后删掉包内那份，改用 Documents 启动」。
最终**不删任何东西**，而是提供三件东西：

1. 一个**只读**的「资源管理」面板（`ResourcePanel`）：分别显示包内资源、
   Documents 资源、存档各占多少，以及是否存在重复占用；
2. 迁移完成后做一次**逐文件比对**（`compareTrees`），只有通过才给出
   「现在是安全的」结论；不通过则明确阻止换包并列出问题。
3. 明确的操作指引：用**精简 IPA 覆盖安装**——覆盖安装本身就是系统层面安全地
   替换整个 App 包（也就移除了包内资源），不会碰签名。

**理由：字面实现会把 App 自己搞坏**
- **正常安装**下 App 包位于只读挂载点，删除直接失败（EROFS/EPERM），
  功能会“静默无效”。
- **LiveContainer** 把客 App 解包到自己的可写容器里，删除可能成功；
  但包内内容与签名不再一致，**下次启动可能直接失败**。
  一个「省空间」的功能带来「要重装」的代价，这个交易不划算。

而用户真正要的最终状态（设备上资源只占一份）恰好被覆盖安装天然满足：
装全量 → 迁移到 Documents → 用精简包覆盖 → 占用从约 ~7GB 降到约 ~3.5GB。
用户多走一步「重新装一次 18MB 的包」，换来的是不碰签名这个硬约束。

**为什么比对必须在“换包”之前做**
一旦覆盖安装把包内那份替掉，Documents 就是唯一副本了；那时才发现文件缺失，
就只剩「重新拷 3.4GB」或「重装全量包」两条路。所以把比对做在迁移刚结束时。

**被否方案**
- 真做自删：见上，风险不可接受。
- 迁移完成后只弹一句提示：不足以让人放心地换包——“比对通过”这个结论必须
  拿数据说话，而不是“应该没事”。
- 自动删暂存目录、自动清理多余文件：超出需求，且任何自动删除都是风险源。

**实现与测试**
新增 `lib/game_inventory.dart`（占用统计 + 逐文件比对，纯 Dart）与
`ResourcePanel` / `SettingsPill`（公开组件，便于 widget 测试）。
共新增 16 项测试：10 项逻辑层（统计、四种比对差异、派生量）
+ 6 项面板布局/文案（含最容易溢出的「校验不通过」分支）。

> 入口只在「当前跑的是包内资源」时出现；换成精简包后包内资源不再存在，
> 这个入口会自然消失，游戏界面重新变回干净的全屏播放。

---

## 决策 23 · 真机白屏的排查与修修：加文件日志 + WebView 换代

**现象**
真机（iOS 18 + LiveContainer）首次启动、并已把资源迁移到 Documents 后：
Flutter 界面正常（右上角入口能点、面板能开），**但 WebView 一片白**，
且没有走到失败页（说明 `_stage == ready`、自检也通过了）。

**两个最可能的病因**

1. **`useShouldOverrideUrlLoading: true` 但没有实现对应回调**
   这个设置会让 iOS 把导航交给 `WKNavigationDelegate` 的 `decidePolicyFor`
   分支，而本工程并没有实现 `shouldOverrideUrlLoading`。这个组合会让
   **首次导航被拦掉**，症状恰好是「Flutter 界面正常 + WebView 全白 +
   没有任何错误回调」。已移除该设置（本工程本来也不需要拦截导航）。
2. **迁移后 WebView 复用了旧实例**
   `_startProvisioning()` 会先 `_server?.stop()` 再迁移。而此时 `_boot()`
   重建 WebView 时，如果 Flutter 复用了旧的 element，
   **`initialUrlRequest` 不会重新生效**（它只在创建时用一次），页面就停在
   服务已停的状态上。已给 WebView 绑定 `_webViewGeneration` 作为 key，
   服务一重启就强制换新实例。

> 这两条都是**由推理得出、尚未经真机证实**的候选因。因此同时加了下面的
> 文件日志，用真实数据确认到底是不是它们，而不是直接宣布修好了。

**为什么要写文件日志（而不只是 debugPrint）**
「白屏」的全部线索都在启动那几秒，而真机上不方便连电脑看控制台。
写入 `Documents/NeetAndAngel-debug.log` 后，用户可以用「文件」App 直接把
日志拷出来发过来；面板里也直接显示了末尾部分，不必连电脑。

日志覆盖的层：
- 启动每一步（资源解析结果、端口、自检、全局未捕获异常）；
- **服务端每一次 404/403/500 与扩展名回退**（引擎拉不到哪个文件一目了然）；
- WebView 全生命周期（创建/开始加载/进度/完成/请求失败/HTTP 错误/控制台）；
- **JS 侧异常**：注入 `UserScript` 钩 `window.onerror` / `unhandledrejection` /
  `console.error`，转而调 `addJavaScriptHandler('debugLog')` 写进同一个文件；
- **引擎状态探测**（加载后 3/10/20 秒各一次）：这能把故障层一刀切开——
  `TYRANO` 没挂上 ⇒ 引擎脚本没跑起来；挂上了但没画面 ⇒ 渲染或资源加载问题。

**同时加的逃生口**
面板里新增「重新加载游戏」（`controller.reload()`），白屏时不必重装 App。

**一次被发现的验证盲区（记下来避免重犯）**
之前的“端到端验证”只断言了**引擎状态**（JS 变量、剧本推进、HTTP 状态），
**从没人工看过截图里的画面**。这次回看 `dist/smoke/boot.png` 才确认
Chromium 里标题画面渲染是正常的——也就是说之前那些“通过”并不能排除
“引擎跑了但画面是白”的可能。以后涉 UI 的验证要**看图**，不能只看数值。

---

## 决策 24 · App 图标用游戏自带 icon.png，脚本化生成整套尺寸

游戏自带 `game/data/icon.png`（400×400，**带透明圆角的 RGBA**）。

**为什么要脚本而不是直接拷一张图**
1. **iOS 图标不能带 alpha**：系统会套自己的圆角遮罩，透明像素会被判不合规。
   所以先把透明区合成到浅暖底色（`0xFFF0E0`，取自源图左右边缘的背景色）
   再转 `rgb24`。
2. 图标集要 15 个文件（20@1x 到 1024@1x），手改容易漏。

`tools/make_app_icons.sh`：压底 → 按尺寸表逐个生成（lanczos）。
1024 是唯一需要**放大**的（源图只有 400px），额外加了一道轻度锐化。

**已被否的做法**
- 直接拿 400×400 当 1024 用：尺寸不符，actool 会报错。
- 不压底直接缩放：保留 alpha，不合规。
- 把生成脚本的结果反向存成“母图”放仓库：图标集目录里多出未声明的文件会
  让 Xcode 告警；母图是可从 `game/data/icon.png` 重现的，不必存。

---

## 决策 25 · 日志一直没写出来的真因（`File.length()` 会抛异常）+ 黑屏的内容进程回收

**真机反馈**：能进游戏了，但（1）看多了场景会黑屏；（2）Documents 里**没有日志**。

### 日志为什么不在
`debug_log.dart` 的 `_flush()` 里先做 `await file.length()` 判断大小上限：

```dart
if (await file.length() > maxBytes) { ... }
```

而 Dart 的 **`File.length()` 在文件不存在时会抛异常**。异常被下面的 `catch`
吞掉后直接 `return`，于是**第一批日志就被丢弃、文件永远建不出来**——每次 append
都重复这个失败，真机上的表现就是“功能都正常，但根本没有日志文件”。

修：先 `await file.exists() ? await file.length() : 0`。

> 这个文件**第一版漏了测试**，所以 bug 一直没被拦住。补了 6 项测试
> （首写建文件、多条落盘与时间戳、init 环境信息、read 截断、clear 后还能写、
> 目录不可写不抛）——修前 6 项里挂 5 项，修后全过。
> **教训：凡是“把结果写到某处”的功能，一定要有一条“写完真的出现在目标位置”
> 的断言，否则静默失败会一路潜伏到真机。**

### 黑屏：WebView 内容进程被系统回收
WKWebView 的网页内容跑在**独立进程**里，iOS 在内存吃紧时会直接把它杀掉，
而宿 App **收不到任何 error 回调**——表现恰好是「玩着玩着突然黑了，
但 Flutter 界面（右上角入口）仍然正常」，而“看多了一些场景才黑”
正是内存累积的特征。

修：监听 `onWebContentProcessDidTerminate`（插件里有这个专用回调），
记录并自动 `reload()` 恢复。

**为什么带次数上限**：连续被杀超过 3 次说明这台设备上确实撑不住，
此时再自动重载只会把用户困在「黑屏→重载→又黑屏」里，
所以改成显式告知（并提示勤用游戏内存档）。

### 顺带：入口常显 + 一键复制日志
用户要求把右上角入口加回来。原设计是“引擎正常就隐藏”以保持画面干净，
但**调试阶段入口藏起来反而碍事**，所以改为常显，
并留了 `kAlwaysShowPanelEntry` 开关——以后想恢复干净全屏改一个常量即可。

日志区新增「**复制完整日志**」：一下点完把整份日志放进剪贴板，
直接粘到聊天/备忘录就行。比让用户在手机上长按全选实用得多
（日志动辄上千行，手选几乎不可行）。

---

## 决策 26 · 第三轮视频重压：定档 CQ21 + 修正 VMAF 测量方法

**决策**
1. 把全部 **683** 个视频**从原版 `app.asar` 重新取源**（绝不拿现有 mp4 再转），
   以 `--video nvenc-h264 --crf 21 --gpu-decode --cap-factor 2.0 --jobs 4` 重压，
   修复上一轮 CQ26 的「画面发软」。
2. 在交接文档要求「等 Mac 侧定档」的前提下，**由 Windows 侧依试跑数据定为 CQ21**
   （用户明确要求「一次做到底」）。
3. **修正交接文档 §4.3 的 VMAF 测量命令**：跨容器比较前必须先归一化时间戳。

**试跑数据（8 样本，覆盖 402~20244 kbps）**

| CQ | 体积比 Σout/Σsrc | VMAF min | VMAF mean |
|---|---|---|---|
| 18 | 1.007× | 96.27 | 97.24 |
| **21** | **0.722×** | **95.31** | 96.73 |
| 24 | 0.486× | 94.02 | 95.96 |

目标带是「体积 0.60~0.81× **且** VMAF ≥ 95」——**只有 CQ21 同时满足**。

**理由（VMAF 那口坑）**

交接文档 §4.3 给的命令

```
ffmpeg -i 产物.mp4 -i 样本源.webm -lavfi libvmaf -f null -
```

会**错配帧**：WebM 用**毫秒**时间戳、MP4 用**精确时间基**，两条流直接进 `framesync` 会配错，
分数被**严重低估**。证据链：

1. 拿**无损**重编码去比，得到 VMAF 72.5 / PSNR 28 dB；
2. 但 `framemd5` 逐帧比对显示：无损产物与原版 **151/151 帧完全相同**（像素一致）——
   无损若解码一致，PSNR 必须是 inf，所以这个 28 dB 是**比较本身**的错；
3. 加 `setpts=N/24/TB` 归一化后，同一无损文件立刻变成 **PSNR=inf / VMAF 99.96**，
   CQ18 也从 89.4 变成 99.86。

修正后的命令：

```
ffmpeg -i 产物.mp4 -i 样本源.webm \
  -lavfi "[0:v]setpts=N/24/TB,format=yuv420p[a];[1:v]setpts=N/24/TB,format=yuv420p[b];[a][b]libvmaf" \
  -f null -
```

> **后果**：上一轮报的「VMAF 93.9~95.8」与本次初测的「71~89」**都不可信**（方法错）。
> 凡跨 WebM/MP4 做 VMAF/PSNR，都必须先统一时间基。

**被否方案**
- 照文档 §4.3 原命令定档：分数被低估约 10~28 分，会把本已达标的档误判为不达标。
- 选 CQ18：体积 1.007×（外推 4.70 GiB），超目标；CQ24：min 94.02 <95 且体积 0.486× 低于目标。
- 严格等 Mac 定档再跑全量：与本轮用户「一次做到底」的指令不符；
  改为 Windows 侧定档并在交付说明里写明依据。

**验收（实测）**
- **683/683 成功、0 失败**；4.667 GiB → **3.650 GiB（0.782×，−21.8%）**，落在 2.79~3.79 GiB；
- 逐文件时长与源一致（**0 不一致**）；耗时 **11.1 分钟**；
- 输出统一为 H.264 High / yuv420p / 1280×720 / AAC-LC 128k / MP4 `+faststart`。

**通用教训**
跨容器（WebM↔MP4）做 VMAF/PSNR 前**必须先统一时间基**，否则 `framesync` 错配帧会给出假低分。
最快的自检判据：拿「无损重编码」当对照，**若它都拿不到 PSNR=inf，就说明比较本身不可信**。

---

## 附：未偏离但值得记录的实测结论

- **交接文档 §1.4 的机制逐字成立**（已在 §1.4 原文核对，见验收报告）。
  WKWebView → `$.getBrowser()` 返回 `safari` → 引擎自动把 `.ogg` 改写成 `.m4a`。
  这是整个方案「不转视频、只转音频」成立的基石。
- **asar 数据区完全连续**（缺口 0 字节、无 `unpacked` 条目），
  所以「体积之和 = asar 体积 − 头部开销」可作为快速完整性判据。
- 交接文档 §2 所述 `update_tmp/`（719MB，「引擎+视频副本」）**确实可以忽略**：
  asar 内的引擎文件是完好的真实内容，无需用它覆盖。
  （第一轮因伪文件问题一度怀疑需要用它修补，确认 asar 完整后已排除。）
