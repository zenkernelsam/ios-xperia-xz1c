> ## ⚠️ 归档说明（本段为归档时新增，不属原文）
>
> 这是任务最初的需求文档**原件**，从 `~/Desktop/072 Project_NeetAndAngel/` 归档进来，
> 以保证工程自包含、可追溯（README 与验收报告均以它为依据）。**以下正文一字未改。**
>
> **但原文中有几处已被实测推翻或已被有意偏离，请勿照做：**
>
> | 原文位置 | 问题 | 现行做法 |
> |---|---|---|
> | §4 | `npx @electron/asar extract` 会产出「**体积正确、内容全零**」的伪文件（942 个 / 4093 MB），因为本 asar 头部的 `offset` 是**字符串**，相加变成了字符串拼接 | 改用 `tools/asar_tool.py`，见决策 2 |
> | §5 | 附带的 `tools/transcode_audio.sh` 在 macOS 的 BSD xargs 下直接失败，且因 `set -e` 整条流水线中止——**实测 0 个文件被转码**却只留一行报错 | 改用 `tools/transcode_audio.py`，见决策 3 |
> | §5 | 预期 m4a ≈2954 有误（把包内自带的 `music.m4a` 当成了额外文件） | 实际是 **2953 组 1:1 配对**，见决策 8 |
> | §7.2 | `path_provider` 2.6.x 会引入 `objective_c`，其 native-assets 钩子失败会把构建报成「缺开发者团队」 | 锁 `path_provider_foundation: 2.4.1`，见决策 4 |
> | §7.3 | 只描述了两种部署路线，未指出「覆盖安装会清掉包内资源」 | 增加资源迁移能力，见决策 17 |
> | §7.4 | 本地服务未提扩展名回退 | 已增加，见决策 19 |
> | §11 | 「不要转码 `.webm`」是就「iOS 能否播放」而言的 | 本项目**为了减体积**对码率异常的部分有意重编码，见决策 18 与 `HANDOVER_WINDOWS_VIDEO_SLIM.md` |
> | §2 | 称 `update_tmp/` 可忽略 | 已核实：确实可忽略 |
>
> 当前的实现、全部偏离与理由见 [`DECISION_LOG.md`](DECISION_LOG.md)；
> 逐项验收证据见 [`VERIFICATION_REPORT.md`](VERIFICATION_REPORT.md)。

---

# NeetAndAngel → iOS 移植 · Handover 文档

> 交给 Mac 上的 AI Agent 执行。本文件是**自包含**的：所有已确认的事实、参数、代码、脚本都在这里，**不需要重新调研**。请按顺序执行，遇到与本文件冲突的情况以本文件为准。

---

## 0. 一句话目标

把一款 **TyranoScript V5.20 制作的 HTML5 Galgame（《NeetAndAngel》）** 封装成一个 **Flutter iOS App（内嵌 WKWebView + 本地 HTTP 服务器）**，打包成**未签名 .ipa**，用于在 **iOS 18 + SideStore + LiveContainer（JIT-Less）** 上离线运行。

来源平台是 Windows 上的 Electron 桌面版，游戏资源打包在 `resources/app.asar`（6.2GB）。

---

## 0.5 【给 Mac 上 AI 的启动指令】

> 把下面整段**原样复制**到 Mac 上 AI（编码 Agent）的对话框，作为第一条消息。工作目录需已包含本文件与 `resources/app.asar`。

```text
你是运行在 macOS 上的编码 Agent。当前工作目录里有一份自包含的交接文档
`iOS_Handover_NeetAndAngel.md`，以及游戏资源 `resources/app.asar`（约 6.2GB）。

【任务】
把《NeetAndAngel》（TyranoScript V5.20 制作的 HTML5 Galgame）封装成一个 Flutter iOS App
（内嵌 WKWebView + 本地 HTTP 服务器），并打包成**未签名 .ipa**，用于在
**iOS 18 + SideStore + LiveContainer（JIT-Less）** 上离线运行。

【执行要求】
1. 先完整通读 `iOS_Handover_NeetAndAngel.md`，然后严格按 §4 → §9 的顺序执行：
   解包 app.asar → 音频 ogg→m4a 转码 → 修改 Config.tjs → 创建 Flutter 工程
   （含支持 Range 的 local_server.dart、main.dart、Info.plist 配置）→ 打包未签名 IPA。
2. 文档 §1 的技术事实**已确认，不要重新调研**；§1.4、§6、§7 中的架构决策
   （视频不转码、音频转 m4a、必须本地 HTTP+Range、存档 webstorage+固定端口 8123、
   纯 WebView 不需 JIT）**已锁定，不要更改**。
3. 每完成一步，对照文档中该步的「验收」标准自检，并向我简报：做了什么、结果、
   是否通过验收、下一步。
4. 环境缺失（Xcode / Flutter / CocoaPods / ffmpeg）按 §3 安装；若某步必须由我手动
   操作（如 Xcode 图形界面拖拽文件夹引用、真机授权），请明确告诉我怎么做。
5. 遇到文档未覆盖的歧义：**先问我再继续**；若确有必要偏离文档，必须在文档末尾
   §13 之后追加「决策记录（决策 / 理由 / 被否方案）」。
6. 音频转码脚本已提供于 `tools/transcode_audio.sh`（可直接使用）。

【最终交付物】
- `build/NeetAndAngel.ipa`（未签名）
- Flutter 工程 `app/`（可编译）
- 一份简要构建日志/自检报告

现在开始：先读文档，然后给我一个分步执行计划，等我确认后逐步执行。
```

> 若要更省事，也可只对 Mac 上的 AI 说一句：
> **“读 `iOS_Handover_NeetAndAngel.md`，按 §4–§9 逐步执行到产出未签名 IPA，每步对照验收标准，有歧义先问我。”**

---

## 1. 已确认的技术事实（请勿再从头调研）

### 1.1 引擎
- 引擎：**TyranoScript V5.20**（纯 HTML + JS + CSS，MIT）
- 工程根：`index.html` + `tyrano/`（引擎）+ `data/`（资源）
- 分辨率：1280×720，`Config.tjs` 中 `ScreenRatio = fix`
- 安装包形态：Electron 桌面 App（`main.js` 用 BrowserWindow 加载 `index.html`）

### 1.2 资源体积与编码（实测）
| 类型 | 数量 | 体积 | 编码 |
|---|---|---|---|
| `.webm` 视频 | 683 | 4778 MB | **VP9 视频 + Opus 音频** |
| `.ogg` 音频 | 2953 | 765 MB | **Ogg Vorbis** |
| `.png` | 1611 | 350 MB | — |
| `.jpg` | 539 | 18 MB | — |
| `.ks` 剧本 | 47 | 0.9 MB | — |

> 全部 ogg 位于 `data/bgm/` 与 `data/sound/{riko,rina,sizue,sakurako,se}/`。

### 1.3 iOS 18 兼容性结论
- **WebM(VP9+Opus) 视频：iOS 17.4 起完整支持 → iOS 18 原生可播，视频无需转码。**
- **Ogg Vorbis 音频：iOS 18 不支持（要 iOS 26 才支持）→ 必须转成 M4A(AAC)。**

### 1.4 ★关键发现：引擎自带 Safari「.ogg → .m4a」自动改写★
文件 `tyrano/plugins/kag/kag.tag_audio.js` 中（压缩后的）源码：

```js
const browser = $.getBrowser();
"mp3" !== this.kag.config.mediaFormatDefault && (
    "msie" !== browser && "safari" !== browser && "edge" !== browser ||
    (storage = $.replaceAll(storage, ".ogg", ".m4a"))
);
```

含义：**当 `mediaFormatDefault` 不为 `mp3` 且浏览器为 Safari 时，引擎会把所有 `.ogg` 请求自动改成 `.m4a`。**

而 `tyrano/libs.js` 中：
- `$.getBrowser()`：UA 含 `applewebkit` 即返回 `"safari"` → **WKWebView 天然命中**
- `$.getOS()`：UA 含 `iphone/ipad` 返回 `"ios"`
- `$.userenv()`：iOS 返回 `"iphone"`（引擎的视频预加载也有对应分支）

⇒ **结论：只需要为每个 `.ogg` 提供同名的 `.m4a`，iOS 上引擎自动读 `.m4a`，PC/Android 继续读 `.ogg`。不需要改引擎代码。**

其他要点：
- 视频播放（`kag.tag_ext.js` 的 `playVideo`）已设置 `video.setAttribute("playsinline","1")`，并有点击解锁机制（`click.movie`）→ iOS 内联播放可行。
- 存档：`Config.tjs` 现为 `configSave = file`，其实现 `$.setStorageFile` 使用 `require("fs")`（**仅 Electron/Node 有效**），在 WebView 会失败 → **必须改成 `webstorage`**（或用原生桥，见 §7.4）。

---

## 2. 需要带到 Mac 的文件

从 Windows 机器的工作区 `c:\Users\Cisco He\Desktop\072 Project_NeetAndAngel\` 拷贝：

| 文件 | 说明 | 必需 |
|---|---|---|
| `resources/app.asar` | 游戏本体（6.2GB，含引擎+全部资源） | ✅ 必需 |
| `bambiproject_sf.sav` | 旧存档数据（可选，用于迁移） | ⭕ 可选 |
| `bambiproject_tyrano_data.sav` | 旧系统变量（可选） | ⭕ 可选 |

> `update_tmp/` 是更新补丁（引擎+视频副本），**可忽略**，其内容已包含在 asar 中。
> `resources/app.asar` 很大，建议用移动硬盘/局域网传输。

---

## 3. 环境准备（Mac）

```bash
# 1) Xcode + 命令行工具（从 App Store 装 Xcode，然后）
xcode-select --install
sudo xcodebuild -license accept

# 2) CocoaPods
sudo gem install cocoapods

# 3) Flutter（stable）
brew install --cask flutter
flutter doctor          # 确保 iOS toolchain 全绿

# 4) ffmpeg（转码音频）
brew install ffmpeg
```

目标设备：**iOS 18**（WebM 需要 ≥ 17.4，iOS 18 满足）。

---

## 4. 步骤 1：解包 app.asar

```bash
mkdir -p ~/NeetAndAngel && cd ~/NeetAndAngel
# 把 app.asar 放到这里，命名 game.asar
npx --yes @electron/asar extract game.asar game
# 解包后结构：game/index.html, game/tyrano/..., game/data/...
```

**验收**：`game/index.html`、`game/tyrano/plugins/kag/kag.tag_audio.js`、`game/data/scenario/first.ks` 存在。

---

## 5. 步骤 2：音频转码 ogg → m4a（AAC）

把 2953 个 `.ogg` 转为同名 `.m4a`（AAC-LC，立体声 132kbps）。**保持同名同目录**，引擎会自动切换。

> 脚本已随工作目录提供：`tools/transcode_audio.sh`（内容如下，可直接使用）。

```bash
#!/bin/bash
set -euo pipefail
ROOT="${1:-game}"                     # 指向解包后的 game 目录
JOBS="$(sysctl -n hw.ncpu)"

echo "count ogg: $(find "$ROOT" -type f -name '*.ogg' | wc -l)"

find "$ROOT" -type f -name '*.ogg' -print0 | \
xargs -0 -P "$JOBS" -I{} bash -c '
  f="{}"; o="${f%.ogg}.m4a"
  if [ ! -f "$o" ]; then
    ffmpeg -hide_banner -loglevel error -y -i "$f" -vn -c:a aac -b:a 132k -ac 2 "$o" || echo "FAIL: $f"
  fi
'
echo "m4a produced: $(find "$ROOT" -type f -name '*.m4a' | wc -l)"
```

运行：
```bash
chmod +x tools/transcode_audio.sh
./tools/transcode_audio.sh game
```

**验收**：`m4a produced` 数量 ≈ **2954**（原 2953 + 原包内已有的 1 个 m4a）。
> 可选：iOS 构建里可删除 `.ogg` 以节省 765MB（引擎在 Safari 只读 m4a）。但建议保留原文件以便跨平台。

---

## 6. 步骤 3：修改 Config.tjs

编辑 `game/data/system/Config.tjs`，把存档方式由 `file` 改为 `webstorage`：

```
把：  ;configSave     = file
改成：;configSave     = webstorage
```

**必须保持** `;mediaFormatDefault = ogg;` **不变**（不能是 `mp3`，否则 §1.4 的 ogg→m4a 自动改写会失效）。

**验收**：`grep -n "configSave" game/data/system/Config.tjs` 显示 `webstorage`。

---

## 7. 步骤 4：创建 Flutter 工程

### 7.1 初始化
```bash
cd ~/NeetAndAngel
flutter create --platforms=ios --org com.local --project-name neet_and_angel app
cd app
```

### 7.2 `pubspec.yaml` 依赖
```yaml
dependencies:
  flutter:
    sdk: flutter
  flutter_inappwebview: ^6.1.5
  path_provider: ^2.1.4
```

### 7.3 游戏资源目录（二选一）

**方案 A（PoC 推荐，简单）：** 把 `game/` 作为**文件夹引用**加入 iOS 工程，构建后位于 `Runner.app/game/`。
- 在 `ios/Runner.xcworkspace` 里，把 `game` 文件夹拖进 Runner 工程，选 **Create folder references**（蓝色文件夹，不要 Create groups）。
- 注意：6GB，构建与打包会慢，但可行。

**方案 B（体积友好）：** 不打包资源，改为 `Documents/game`。用 **Files App / iTunes 文件共享**把 `game/` 拷进去。
- 已在 §7.5 的 Info.plist 打开 `UIFileSharingEnabled`。

Dart 统一解析根目录（优先 bundle，其次 Documents）：

```dart
// lib/game_root.dart
import 'dart:io';
import 'package:path_provider/path_provider.dart';

Future<Directory> resolveGameRoot() async {
  // 方案A：随 App 打包，位于 Runner.app/game
  final exeDir = File(Platform.resolvedExecutable).parent; // .../Runner.app
  final bundled = Directory('${exeDir.path}/game');
  if (await bundled.exists()) return bundled;

  // 方案B：Documents/game（Files App 拷贝进来）
  final docs = await getApplicationDocumentsDirectory();
  final inDocs = Directory('${docs.path}/game');
  if (await inDocs.exists()) return inDocs;

  throw StateError('game resources not found');
}
```

### 7.4 本地 HTTP 服务器（**必须支持 Range**）

> 为什么需要它：引擎用 XHR 加载 `.ks`/CSV/`$.getScript`，`file://` 会被 WKWebView 的 CORS 拦截；`<video>` 需要 HTTP Range 才能边播边拖动。

`lib/local_server.dart`：

```dart
import 'dart:io';

class LocalServer {
  LocalServer(this.root);
  final Directory root;
  HttpServer? _server;
  int port = 0;

  Future<int> start({int preferredPort = 8123}) async {
    _server = await HttpServer.bind(InternetAddress.loopbackIPv4, preferredPort);
    port = _server!.port;
    _server!.listen(_handle);
    return port;
  }

  Future<void> stop() async => _server?.close(force: true);

  static const _mime = <String, String>{
    '.html': 'text/html; charset=utf-8',
    '.js': 'text/javascript; charset=utf-8',
    '.css': 'text/css; charset=utf-8',
    '.json': 'application/json',
    '.png': 'image/png',
    '.jpg': 'image/jpeg', '.jpeg': 'image/jpeg',
    '.gif': 'image/gif', '.webp': 'image/webp', '.svg': 'image/svg+xml',
    '.webm': 'video/webm',   // ★ 必须精确，否则 Safari 静默失败
    '.mp4': 'video/mp4',
    '.m4a': 'audio/mp4',
    '.mp3': 'audio/mpeg',
    '.ogg': 'audio/ogg',
    '.wav': 'audio/wav',
    '.ks': 'text/plain; charset=utf-8',
    '.csv': 'text/csv; charset=utf-8',
    '.ttf': 'font/ttf', '.woff': 'font/woff', '.woff2': 'font/woff2',
  };

  String _ext(String p) { final i = p.lastIndexOf('.'); return i < 0 ? '' : p.substring(i).toLowerCase(); }

  Future<void> _handle(HttpRequest req) async {
    try {
      var rel = Uri.decodeComponent(req.uri.path);
      if (rel.startsWith('/')) rel = rel.substring(1);
      if (rel.isEmpty) rel = 'index.html';

      final file = File('${root.path}/$rel');
      if (!file.absolute.path.startsWith(root.absolute.path)) { // 防目录穿越
        req.response.statusCode = HttpStatus.forbidden; await req.response.close(); return;
      }
      if (!await file.exists()) {
        req.response.statusCode = HttpStatus.notFound; await req.response.close(); return;
      }

      final len = await file.length();
      req.response.headers.set('Content-Type', _mime[_ext(rel)] ?? 'application/octet-stream');
      req.response.headers.set('Accept-Ranges', 'bytes');
      req.response.headers.set('Access-Control-Allow-Origin', '*');
      req.response.headers.set('Cache-Control', 'no-cache');

      final range = req.headers.value(HttpHeaders.rangeHeader);
      if (range != null && range.startsWith('bytes=')) {
        final p = range.substring(6).split('-');
        var start = p[0].isEmpty ? 0 : int.parse(p[0]);
        var end = (p.length > 1 && p[1].isNotEmpty) ? int.parse(p[1]) : len - 1;
        if (end >= len) end = len - 1;
        if (start > end) start = 0;
        final chunk = end - start + 1;
        req.response.statusCode = HttpStatus.partialContent;
        req.response.headers.set('Content-Range', 'bytes $start-$end/$len');
        req.response.headers.set('Content-Length', '$chunk');
        await req.response.addStream(file.openRead(start, end + 1));
      } else {
        req.response.statusCode = HttpStatus.ok;
        req.response.headers.set('Content-Length', '$len');
        await req.response.addStream(file.openRead());
      }
      await req.response.close();
    } catch (_) {
      try { req.response.statusCode = 500; await req.response.close(); } catch (_) {}
    }
  }
}
```

### 7.5 `lib/main.dart`

```dart
import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import 'package:flutter_inappwebview/flutter_inappwebview.dart';
import 'game_root.dart';
import 'local_server.dart';

Future<void> main() async {
  WidgetsFlutterBinding.ensureInitialized();
  await SystemChrome.setPreferredOrientations(
      [DeviceOrientation.landscapeLeft, DeviceOrientation.landscapeRight]);
  await SystemChrome.setEnabledSystemUIMode(SystemUiMode.immersiveSticky);
  runApp(const App());
}

class App extends StatefulWidget { const App({super.key}); @override State<App> createState() => _AppState(); }

class _AppState extends State<App> {
  LocalServer? _server;
  int? _port;

  @override
  void initState() { super.initState(); _boot(); }

  Future<void> _boot() async {
    final root = await resolveGameRoot();
    final s = LocalServer(root);
    final p = await s.start(preferredPort: 8123); // 固定端口：保证 localStorage origin 稳定
    _server = s;
    setState(() => _port = p);
  }

  @override
  void dispose() { _server?.stop(); super.dispose(); }

  @override
  Widget build(BuildContext context) {
    if (_port == null) return const ColoredBox(color: Colors.black,
        child: Center(child: CircularProgressIndicator()));
    return MaterialApp(
      debugShowCheckedModeBanner: false,
      home: Scaffold(
        backgroundColor: Colors.black,
        body: SafeArea(
          child: InAppWebView(
            initialUrlRequest: URLRequest(url: WebUri('http://127.0.0.1:$_port/index.html')),
            initialSettings: InAppWebViewSettings(
              javaScriptEnabled: true,
              domStorageEnabled: true,                 // localStorage 存档必需
              mediaPlaybackRequiresUserGesture: false, // ★ 允许音视频自动播放
              allowsInlineMediaPlayback: true,          // ★ iOS 内联播放
              useShouldOverrideUrlLoading: true,
              supportZoom: false,
              verticalScrollBarEnabled: false,
              horizontalScrollBarEnabled: false,
              disableContextMenu: true,
              isInspectable: true,                      // 便于 Safari 调试
            ),
          ),
        ),
      ),
    );
  }
}
```

### 7.6 `ios/Runner/Info.plist` 增加/覆盖

```xml
<key>UISupportedInterfaceOrientations</key>
<array>
  <string>UIInterfaceOrientationLandscapeLeft</string>
  <string>UIInterfaceOrientationLandscapeRight</string>
</array>
<key>UIStatusBarHidden</key><true/>
<key>UIViewControllerBasedStatusBarAppearance</key><false/>
<key>NSAppTransportSecurity</key>
<dict>
  <key>NSAllowsLocalNetworking</key><true/>
</dict>
<key>UIFileSharingEnabled</key><true/>
<key>LSSupportsOpeningDocumentsInPlace</key><true/>
```

> 若走 §7.3 方案 A（打包资源），可忽略文件共享项。若连 `NSAllowsLocalNetworking` 仍报 ATS 错误，再临时加 `NSAllowsArbitraryLoads=true`。

### 7.7 （可选·进阶）原生存档桥
若希望存档写成真实文件（复用旧 `.sav`、origin 无关），可保持 `configSave = file` 并注入脚本重定义：
`$.setStorageFile / $.getStorageFile / $.removeStorageFile`，通过 `flutter_inappwebview` 的 `addJavaScriptHandler`（如 `save_write/save_read/save_remove`）读写 Documents。
PoC 阶段建议先用 `webstorage`（§6），本条按需再实现。

---

## 8. 步骤 5：打包未签名 IPA

```bash
cd ~/NeetAndAngel/app
flutter build ios --release --no-codesign
# 产物：build/ios/iphoneos/Runner.app

mkdir -p build/ipa/Payload
rm -rf build/ipa/Payload/*
cp -R build/ios/iphoneos/Runner.app build/ipa/Payload/
cd build/ipa
zip -qry ../NeetAndAngel.ipa Payload
echo "IPA: $(du -h ../NeetAndAngel.ipa | cut -f1)"
```

**验收**：`build/NeetAndAngel.ipa` 生成；内含 `Payload/Runner.app/`（方案 A 时其中应有 `game/`）。

---

## 9. 步骤 6：部署到 iOS 18（SideStore + LiveContainer）

1. 用 **SideStore** 安装 **LiveContainer**（官方源）。
2. LiveContainer 设置里 **从 SideStore 导入证书**，运行 **JIT-Less 模式诊断** 直到通过。
3. LiveContainer → 「通过 IPA 文件安装」→ 选择 `NeetAndAngel.ipa`。
4. 启动 App。
   - 本 App 是纯 WKWebView 外壳，**不需要 JIT**，无需 `带 JIT 启动`。

---

## 10. 验收测试清单（真机 iOS 18）

- [ ] 启动后进入标题画面，画面比例正确、无黑边错位（`ScreenRatio=fix` 会加黑边属正常）
- [ ] BGM 正常播放（确认读到的是 `.m4a`）
- [ ] 角色语音正常播放
- [ ] OP / 过场 `.webm` 视频能播放，且**可以拖动进度**（验证 Range）
- [ ] 首次点击能解锁自动播放（引擎 `click.movie` 机制）
- [ ] 存档 / 读档 / 缩略图正常；杀进程后重开存档仍在
- [ ] 横屏锁定、状态栏隐藏、刘海区域无遮挡
- [ ] 连续运行 10+ 分钟无崩溃、无明显卡顿

调试建议：macOS 上用 **Safari → 开发 → [设备] → 页面** 连接 WKWebView 控制台看报错（已开 `isInspectable`）。

---

## 11. 已知坑与对策

| 坑 | 对策 |
|---|---|
| 视频无声/黑屏，但浏览器无报错 | MIME 必须精确：`.webm → video/webm`；Range 必须支持 |
| 存档丢失 | 本地服务器**端口固定**（8123），保证 `http://127.0.0.1:8123` origin 稳定；或改用原生桥 |
| 音频无声 | 确认 `mediaFormatDefault` 仍为 `ogg`（非 `mp3`）；确认同名 `.m4a` 已生成 |
| 自动播放被拦 | `mediaPlaybackRequiresUserGesture=false` + `allowsInlineMediaPlayback=true` + 引擎点击解锁 |
| 中文/空格文件名请求 404 | 服务器已 `Uri.decodeComponent`；如需再处理多种编码 |
| iOS 16 及以下无法播 WebM | 超出范围（本项目目标 iOS 18）。若必须支持旧版，视频需转 H.264 MP4 |
| 6GB IPA 导入慢 | 可接受；或改 §7.3 方案 B（资源放 Documents） |
| 误去转码视频 | **不要**转码 `.webm`，iOS 18 原生支持，纯属浪费 |
| `require("fs")` 报错 | 引擎相关调用都在 `isElectron()` 分支内，WebView 中不会触发；无需处理 |

---

## 12. 证据附录（引擎源码定位）

供你核对，避免误改：

- 音频 Safari 自动改写：`game/tyrano/plugins/kag/kag.tag_audio.js` 中
  `"mp3"!==this.kag.config.mediaFormatDefault&&("msie"!==browser&&"safari"!==browser&&"edge"!==browser||(storage=$.replaceAll(storage,".ogg",".m4a")))`
- `$.getBrowser`：`game/tyrano/libs.js`（UA 含 `applewebkit` → 返回 `"safari"`）
- `$.getOS`：同文件（含 `iphone/ipad` → `"ios"`）
- `$.userenv`：同文件（含 `iPhone/iPad` → `"iphone"`）
- 视频播放 + playsinline：`game/tyrano/plugins/kag/kag.tag_ext.js` 的 `playVideo` / `bgmovie`
- 存档 file 模式实现：`game/tyrano/libs.js` 的 `$.setStorageFile/getStorageFile`（`require("fs")`）

---

## 13. 交付物

1. `NeetAndAngel.ipa`（未签名）——可导入 LiveContainer 运行
2. Flutter 工程 `app/`（含 `local_server.dart` / `game_root.dart` / `main.dart`）
3. 构建日志 / 自检报告

> 已随工作目录提供（无需再创建）：
> - `iOS_Handover_NeetAndAngel.md`（本文件，含 §0.5 启动指令）
> - `tools/transcode_audio.sh`（音频转码脚本）
> - `resources/app.asar`（游戏本体）

---

*如需变更架构（如改用 WKURLSchemeHandler、或外部数据方案），请在本文件基础上记录决策与原因。*
