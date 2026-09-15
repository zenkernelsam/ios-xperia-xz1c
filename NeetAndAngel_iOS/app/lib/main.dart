import 'dart:async';
// 只为给 WebView 注入 UserScript 时构造不可变列表
import 'dart:collection';
// 只为解析引擎状态探测的 JSON 结果
import 'dart:convert';
// 只为启动自检里的 HttpClient（本工程仅构建 iOS，无 Web 目标，可安全引入）
import 'dart:io';

import 'package:flutter/foundation.dart';
import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import 'package:flutter_inappwebview/flutter_inappwebview.dart';

import 'debug_log.dart';
import 'game_inventory.dart';
import 'game_root.dart';
import 'local_server.dart';
import 'native_video.dart';
import 'resource_provisioner.dart';

/// 首选监听端口，固定为 8123。
///
/// localStorage 按 origin 隔离，而 origin 含端口号；端口固定才能让
/// 「存档 / 读档」跨启动可见（交接文档 §7.4 / §11 的头号坑）。
const int kPreferredPort = 8123;

/// 是否总是显示右上角的资源管理入口。
///
/// 调试阶段取 true：出问题时入口必须拿得到（白屏时尤其如此）。
/// 将来想让游戏画面完全干净，改成 false 即可——那时退化为
/// “仅在跑包内资源、或引擎没起来时显示”。
const bool kAlwaysShowPanelEntry = true;

Future<void> main() async {
  WidgetsFlutterBinding.ensureInitialized();
  // 日志尽早初始化：后面每一步都要往里写。真机上出问题时，用户可以直接用
  // 「文件」App 把这个日志拷出来，不必依赖 Xcode / Safari 远程调试。
  await DebugLog.init();
  // 让日志自报构建标识：否则无法判断一份日志来自修复前还是修复后。
  DebugLog.append('App 版本   : ${await appVersionLabel() ?? '查询失败'}');
  // 原生视频通道：必须尽早挂上，否则第一条播放结束事件会丢。
  await NativeVideo.install();
  // 全局异常兜底：只要有任何未捕获异常，日志里一定留下痕迹，
  // 这样“白屏”时至少有据可查，而不是只能猜。
  FlutterError.onError = (details) {
    FlutterError.presentError(details);
    DebugLog.append('❌ FlutterError: ${details.exception}\n${details.stack}');
  };
  PlatformDispatcher.instance.onError = (error, stack) {
    DebugLog.append('❌ 未捕获异步异常: $error\n$stack');
    return true; // 已处理，避免重复上报
  };
  // 《NeetAndAngel》是 1280x720 的横屏 galgame，直接锁死横屏并隐藏状态栏。
  await SystemChrome.setPreferredOrientations(const [
    DeviceOrientation.landscapeLeft,
    DeviceOrientation.landscapeRight,
  ]);
  await SystemChrome.setEnabledSystemUIMode(SystemUiMode.immersiveSticky);
  runApp(const NeetAndAngelApp());
}

class NeetAndAngelApp extends StatelessWidget {
  const NeetAndAngelApp({super.key});

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      title: 'NeetAndAngel',
      debugShowCheckedModeBanner: false,
      theme: ThemeData(
        useMaterial3: true,
        brightness: Brightness.dark,
        scaffoldBackgroundColor: Colors.black,
        colorScheme: ColorScheme.fromSeed(
          seedColor: const Color(0xFFE4A0B7),
          brightness: Brightness.dark,
        ),
      ),
      home: const GameShell(),
    );
  }
}

enum _Stage { resolving, provisioning, ready, failed }

/// 应用外壳：解析资源 → 起本地服务 → 用 WKWebView 打开游戏。
///
/// 三个阶段各自对应一个明确的首屏状态，避免真机上只看到一片白/黑时
/// 完全无从判断卡在哪一步（这是本类刻意做得比交接文档示例更啰嗦的原因）。
class GameShell extends StatefulWidget {
  const GameShell({super.key});

  @override
  State<GameShell> createState() => _GameShellState();
}

class _GameShellState extends State<GameShell> with WidgetsBindingObserver {
  _Stage _stage = _Stage.resolving;
  LocalServer? _server;
  String? _failure;

  /// 顶部非阻断提示（例如端口退化为随机端口）。
  /// 无动作时全程不拦截触摸；带动作时（如「迁移内置资源」）才可点击。
  String? _notice;
  VoidCallback? _noticeAction;
  Timer? _noticeTimer;

  /// 资源迁移进度；非空表示正在迁移。
  ProvisionProgress? _provision;
  bool _cancelProvision = false;

  /// 本次启动使用的资源根。用它判断「当前跑的是包内资源还是 Documents 资源」。
  GameRoot? _root;

  /// 自动抓图的序号（文件名递增，便于按时间排序）。
  int _shotIndex = 0;

  /// 是否用原生播放器播视频（实现见 native_video.dart）。
  ///
  /// **默认关闭**，原因很重要：在全部视频转成 H.264 之后，现场已经出现
  /// 「不再黑屏」的结果。此时把一条未经充分验证的新播放链路默认打开，等于
  /// 用未验证的改动去替换一个已经有效的方案。所以它只在开关显式打开时生效，
  /// 供对比与备用；不放开关文件时它不会干扰任何现有行为。
  bool _nativeVideoEnabled = false;
  File? _nativeVideoFlag;

  /// 平台视图的内边距。平时为 0；“恢复画面”时临时改成 1 再改回来，
  /// 用来强制 Flutter 重新布置并重新合成平台视图。
  double _webViewInset = 0;

  /// App 版本号（来自原生通道，即打包时写入 Info.plist 的那个），供面板显示。
  String? _appVersion;

  /// WebView 控制器。仅用于向页面查询 localStorage 占用来展示，
  /// 不参与任何播放逻辑。
  InAppWebViewController? _controller;

  /// 资源管理面板是否展开。
  bool _panelOpen = false;

  /// 占用统计与「是否需要迁移」。
  ///
  /// 按需统计（展开面板时才跑）：遍历六千多个文件不该放在启动路径上，
  /// 否则每次启动都要白等一遍。
  GameInventory? _inventory;
  bool _measuring = false;
  bool _needsProvisioning = false;

  /// 包内资源与 Documents 那份是否明显不一致。
  ///
  /// 为什么必须检测：迁移逻辑看到 Documents「已就绪」就会直接跳过，
  /// 所以当**包内资源被更新过**（例如视频全部转成 H.264 之后），
  /// 只靠原来的迁移按钮**永远更新不了 Documents 里那份旧资源**。
  /// 必须显式提示，并允许强制覆盖。
  bool _resourcesDiffer = false;

  /// 迁移完成后的逐文件比对结果。
  /// 
  /// 这是用户切换精简包之前唯一一次确认 Documents 副本真的完整的机会，
  /// 所以结果要显式展示，而不是只打一行日志。
  TreeDiff? _migrationDiff;

  /// 每次重新启动本地服务都会 +1，用作 WebView 的 key。
  ///
  /// 这一点对“迁移后白屏”很关键：InAppWebView 的 `initialUrlRequest`
  /// **只在创建时生效**，如果 Flutter 复用了旧的 element（widget 类型相同、
  /// 只是 URL 变了），它不会重新加载，页面就会停在旧的（服务已停的）状态上。
  /// 用 key 强制换实例，服务一重启就必定拿到一个全新的 WebView。
  int _webViewGeneration = 0;

  /// 调试日志的末尾片段，供面板在设备上直接查看（不必连电脑）。
  String? _logTail;

  /// 引擎是否没起来（探测到 `TYRANO` 未挂上）。
  ///
  /// 用它把设置入口在“出问题时”也显出来：否则单跑精简包时入口是隐藏的，
  /// 一旦白屏，用户就既看不到日志、也点不到「重新加载游戏」。
  bool _engineLooksBroken = false;

  /// 网页内容进程被系统回收的次数。
  ///
  /// WKWebView 的网页内容跑在**独立进程**里，iOS 在内存吃紧时会直接把它杀掉，
  /// 而宿主 App 毫无感觉——表现就是「玩着玩着画面突然黑了，但 Flutter
  /// 界面（例如右上角入口）仍然正常」。这时页面已经死了，只能重新加载。
  int _contentProcessDeaths = 0;

  /// 定期现场探测的计时器。
  ///
  /// 黑屏往往是「没报错、只是停住了」，而初次那三次探测之后就再没有
  /// 任何可见性了。用它每 15 秒把引擎与视频现场写进日志。
  Timer? _probeTimer;

  @override
  void initState() {
    super.initState();
    WidgetsBinding.instance.addObserver(this);
    unawaited(_loadAppVersion());
    unawaited(_loadNativeVideoFlag());
    NativeVideo.onEvent = (reason, payload) {
      unawaited(_onNativeVideoEvent(reason, payload));
    };
    unawaited(_boot());
  }

  /// 取一次版本号供面板显示（通道不可用时保持 null，面板显示“未知”）。
  Future<void> _loadAppVersion() async {
    final label = await appVersionLabel();
    if (mounted && label != null) setState(() => _appVersion = label);
  }

  /// 读取「是否用原生播放器播视频」的开关。
  ///
  /// 为什么放在 Documents 下的一个文本文件里：在手机的「文件」App 里改一行
  /// 就能 A/B 对比，不必为了改一个开关重新打包。这是一个替换核心播放链路的
  /// 改动，必须能随时退回去。
  Future<void> _loadNativeVideoFlag() async {
    try {
      final sites = await gameRootSites();
      final flag = File('${sites.shared.path}/native-video.flag');
      _nativeVideoFlag = flag;
      if (!flag.existsSync()) {
        DebugLog.append('原生播放开关：未设置，默认关闭（用引擎原生 <video> 路径）');
        return;
      }
      final text = flag.readAsStringSync().trim().toLowerCase();
      // 只有显式写 on 才开启。写其它任何值（包括 off、空、乱填）都保持关闭——
      // 这是“默认安全”的方向：这个开关会改变核心播放链路。
      final enabled = text == 'on';
      DebugLog.append('原生播放开关：读到 "$text" ⇒ ${enabled ? '开启' : '关闭（用引擎原路径）'}');
      if (mounted) setState(() => _nativeVideoEnabled = enabled);
    } catch (error) {
      DebugLog.append('读取原生播放开关失败（保持默认关闭）: $error');
    }
  }

  /// 切换开关：写文件 + 立即同步到页面（不需要刷新就能生效）。
  Future<void> _setNativeVideoEnabled(bool value) async {
    setState(() => _nativeVideoEnabled = value);
    DebugLog.append('原生播放开关已设为: $value');
    try {
      _nativeVideoFlag?.writeAsStringSync(value ? 'on' : 'off');
    } catch (error) {
      DebugLog.append('写入原生播放开关失败: $error');
    }
    final controller = _controller;
    if (controller != null) {
      await controller.evaluateJavascript(source: 'window.__naUseNativeVideo = $value;');
    }
  }

  /// 原生播放结束/失败 → 回到页面里让引擎推进剧情。
  ///
  /// 刻意不在原生侧直接推进：引擎的 `nextOrder()` 必须在页面里调用，
  /// 否则 TAG 队列与状态机会错乱。
  Future<void> _onNativeVideoEvent(String reason, Map<Object?, Object?> payload) async {
    DebugLog.append('原生视频事件: $reason $payload');
    final controller = _controller;
    if (controller == null) return;
    await controller.evaluateJavascript(
      source: 'window.__naMovieFinish && window.__naMovieFinish("$reason");',
    );
  }

  /// 把引擎请求的 storage 解析成真实路径并交给原生播放器。
  Future<void> _playNativeVideo(String storage, double? volume, bool muted) async {
    final root = _root?.directory;
    if (root == null) {
      DebugLog.append('原生播放：资源根未就绪，忽略 $storage');
      await _failNativeVideo('no-root');
      return;
    }
    final file = NativeVideo.resolveMediaFile(root, storage);
    if (file == null) {
      DebugLog.append('原生播放：找不到文件 $storage（换扩展名也找不到）');
      await _failNativeVideo('missing-file');
      return;
    }
    final result = await NativeVideo.play(
      path: file.path,
      volume: (volume != null && volume >= 0) ? volume : null,
      muted: muted,
    );
    DebugLog.append('原生播放 ${file.path} ⇒ $result');
    if (result['ok'] != true) {
      await _failNativeVideo('${result['error']}');
    }
  }

  /// 原生播放失败时的兜底：不再自己扛，直接让引擎继续推进。
  ///
  /// 取舍：看不到视频总比整段剧情卡死好。用同一个 finish 函数，
  /// 所以不会重复推进。
  Future<void> _failNativeVideo(String reason) async {
    DebugLog.append('原生播放失败，回退让引擎推进（$reason）');
    await _onNativeVideoEvent('native-fail', {'reason': reason});
  }

  @override
  void dispose() {
    WidgetsBinding.instance.removeObserver(this);
    _noticeTimer?.cancel();
    _probeTimer?.cancel();
    // 服务端随组件生命周期销毁，避免热重启后端口残留被占用。
    unawaited(_server?.stop());
    super.dispose();
  }

  @override
  void didChangeAppLifecycleState(AppLifecycleState state) {
    // 前后台切换一定要记：切后台会暂停 <video>，回来若没能恢复，
    // 引擎就会一直等那个视频——表现就是黑屏。时间点能对上就能定性。
    DebugLog.append('App 生命周期: $state');
    // 从后台回来时探活一次监听：iOS/LiveContainer 会静默回收空闲的
    // loopback 套接字，不探活的话表现是「回前台后所有资源都读不到」。
    if (state == AppLifecycleState.resumed) {
      unawaited(_server?.onAppResumed());
      // 回前台必须推一下可能被卡住的影片，理由见 _resumePausedVideos。
      unawaited(_resumePausedVideos());
    }
  }

  /// 回到前台时，把停在 `<movie>` 图层里、被暂停却该继续播的视频重新推动。
  ///
  /// 为什么必须做：引擎的 `<movie>` 是**等视频的 `ended` 事件才推进剧情**的
  /// （见 kag.tag_ext.js 的 playVideo）。切后台时 iOS 会暂停视频，而回来时
  /// 不一定自动恢复；一旦没恢复，`ended` 永远不会触发，画面就永远停在那个
  /// 黑底视频图层上——这正是“有时候一直加载不出来”的形态。
  ///
  /// 只动 `#tyrano_base` 里、已暂停且未播完、且数据已就绪的视频，
  /// 不碰其它任何元素，避免干扰引擎自己的播放逻辑。
  Future<void> _resumePausedVideos() async {
    final controller = _controller;
    if (controller == null) return;
    try {
      final result = await controller.evaluateJavascript(source: '''
(function () {
  var videos = document.querySelectorAll('#tyrano_base video');
  var resumed = [], repaired = [], broken = 0;
  for (var i = 0; i < videos.length; i++) {
    var v = videos[i];
    // 先判断管线是不是被 iOS 拆掉了：元素还在、但 readyState 归零、
    // 时长无效或已带 error。这种情况 play() 是没用的，必须重建。
    var isBroken = (v.readyState < 2) || !isFinite(v.duration) || v.error;
    if (isBroken && v.getAttribute('src')) {
      broken++;
      if (window.__naRepairVideo && window.__naRepairVideo(v, '回到前台检查')) {
        repaired.push((v.currentSrc || v.src || '?').split('/').pop());
      }
      continue;
    }
    if (v.paused && !v.ended && v.readyState >= 3) {
      try {
        var p = v.play();
        if (p && p.catch) { p.catch(function () {}); }
        resumed.push((v.currentSrc || v.src || '?').split('/').pop());
      } catch (e) {}
    }
  }
  return JSON.stringify({ found: videos.length, broken: broken, repaired: repaired, resumed: resumed });
})();
''');
      DebugLog.append('回前台检查影片: $result');
    } catch (error) {
      DebugLog.append('回前台检查影片失败: $error');
    }
  }

  Future<void> _boot() async {
    setState(() {
      _stage = _Stage.resolving;
      _failure = null;
    });

    LocalServer? server;
    try {
      final root = await resolveGameRoot();
      DebugLog.append('资源解析结果: $root');
      // 先确保上一个实例已释放，否则重试时 8123 会「被自己占用」而退化端口。
      await _server?.stop();
      server = LocalServer(root.directory, logger: DebugLog.append);
      final port = await server.start(preferredPort: kPreferredPort);
      DebugLog.append('本地服务已启动，端口 $port'
          '${server.usedFallbackPort ? '（$kPreferredPort 被占用，已退化）' : ''}');
      if (!mounted) {
        await server.stop();
        return;
      }

      // 启动自检：不能只看「端口绑定成功」就认为可用，必须真的能取到
      // index.html。绑定成功但取不到内容的情形（路径错、只存在空壳目录）
      // 在真机上表现为 WebView 一片空白，很难定位，所以提前卡在这里。
      final checkFailure = await _selfCheck(port);
      if (checkFailure != null) {
        throw StateError('本地服务已在端口 $port 启动，但自检失败：$checkFailure');
      }

      DebugLog.append('资源根目录 : $root');
      DebugLog.append('本地服务   : http://127.0.0.1:$port');
      DebugLog.append('存档 origin: http://127.0.0.1:$port（须跨启动稳定）');
      DebugLog.append('启动自检   : index.html 可正常获取');

      setState(() {
        _server = server;
        _root = root;
        // 新服务 ⇒ 新一代 WebView。必须递增，理由见 _webViewGeneration 注释。
        _webViewGeneration += 1;
        _stage = _Stage.ready;
      });
      if (server.usedFallbackPort) {
        _showNotice(
          '端口 $kPreferredPort 被占用，已改用 $port。'
          '本次存档 origin 与上次不同，可能读不到旧存档。',
        );
      } else if (root.isBundled) {
        // 资源来自 App 包内 ⇒ 趁现在提醒迁移。
        //
        // 必须是「趁现在」：覆盖安装会整体替换 App 包，包内的 game/ 会随
        // 旧包一起消失。因此「先装全资源包、之后用小体积包更新」这个流程，
        // 只有在**还装着全资源包时**把资源搬到 Documents 才能成立。
        // （失败页放迁移入口是救不了的：那时源已经没了。）
        unawaited(_offerProvisioning());
      }
    } catch (error, stackTrace) {
      DebugLog.append('❌ 启动失败: $error\n$stackTrace');
      await server?.stop();
      if (!mounted) return;
      setState(() {
        _server = null;
        _stage = _Stage.failed;
        _failure = error is GameRootNotFoundException
            ? error.toString()
            : '$error\n\n$stackTrace';
      });
    }
  }

  /// 显示顶部提示。[action] 非空时提示可点击（否则全程不拦截触摸）。
  void _showNotice(String text, {VoidCallback? action, int seconds = 8}) {
    _noticeTimer?.cancel();
    setState(() {
      _notice = text;
      _noticeAction = action;
    });
    _noticeTimer = Timer(Duration(seconds: seconds), () {
      if (mounted) {
        setState(() {
          _notice = null;
          _noticeAction = null;
        });
      }
    });
  }

  /// 判断是否需要、并提示把内置资源迁移到 Documents。
  Future<void> _offerProvisioning() async {
    try {
      final sites = await gameRootSites();
      final provisioner = ResourceProvisioner(
        source: sites.bundled,
        target: sites.shared,
      );
      if (!await provisioner.needed) return;
      final total = await provisioner.plan();
      if (!mounted || _notice != null) return;
      _showNotice(
        '当前使用内置资源。点此迁移到 Documents（约 '
        '${ProvisionProgress.humanBytes(total.bytes)}），'
        '之后可用小体积更新包覆盖安装而不丢资源',
        action: _startProvisioning,
        seconds: 12,
      );
    } catch (_) {
      // 提示属于可选增强，失败不影响游戏运行。
    }
  }

  /// 执行「内置资源 → Documents」迁移。
  ///
  /// [force] 为 true 时**不考虑 Documents 是否已就绪**，直接覆盖——
  /// 这是包内资源更新后唯一能刷新 Documents 的途径。
  Future<void> _startProvisioning({bool force = false}) async {
    _noticeTimer?.cancel();
    setState(() {
      _notice = null;
      _noticeAction = null;
      _provision = null;
      _cancelProvision = false;
      _stage = _Stage.provisioning;
    });

    try {
      // 迁移期间先停掉本地服务：避免一边拷贝一边被 WebView 读取。
      await _server?.stop();
      final sites = await gameRootSites();
      final provisioner = ResourceProvisioner(
        source: sites.bundled,
        target: sites.shared,
      );
      final result = await provisioner.run(
        onProgress: (progress) {
          if (mounted) setState(() => _provision = progress);
        },
        shouldCancel: () => _cancelProvision,
        force: force,
      );

      if (!mounted) return;
      if (result == null) {
        // 取消：已复制部分留在暂存目录，再点一次会接着跑（不从头来）。
        setState(() {
          _stage = _Stage.failed;
          _provision = null;
          _failure = '迁移已取消。已复制的部分保留在\n'
              '${provisioner.staging.path}\n'
              '再次点击「迁移内置资源」会接着之前继续，不必从头再来。';
        });
        return;
      }

      debugPrint(
        '[NeetAndAngel] 资源迁移完成: ${result.files} 个文件 / '
        '${ProvisionProgress.humanBytes(result.bytes)} -> ${result.target.path}',
      );
      _provision = null;

      // 迁移后立刻做一次逐文件比对。
      // 为什么必须在“换精简包”之前做：一旦覆盖安装把包内那份替掉，
      // Documents 就是唯一副本了，那时才发现文件缺失就只剩重装一条路。
      final sitesAfter = await gameRootSites();
      final diff = await compareTrees(sitesAfter.bundled, sitesAfter.shared);
      debugPrint('[NeetAndAngel] 迁移后逐文件比对: $diff');

      // 重新解析一遍：这次应当命中 Documents。
      await _boot();
      if (!mounted) return;
      setState(() {
        _migrationDiff = diff;
        _panelOpen = true; // 直接把校验结果与下一步指引摊开给用户看
      });
      unawaited(_refreshInventory());
    } catch (error, stackTrace) {
      debugPrint('[NeetAndAngel] 资源迁移失败: $error\n$stackTrace');
      if (!mounted) return;
      setState(() {
        _stage = _Stage.failed;
        _provision = null;
        _failure = '资源迁移失败：$error\n\n$stackTrace';
      });
    }
  }

  /// 注入到每个文档开头的调试钩子：把 JS 侧的异常与 console 输出转发到 Dart。
  ///
  /// 为什么需要它：引擎起不来时线索往往只在 JS 侧，而 WKWebView 的控制台在
  /// 真机上不方便看。转发过来就能写进 Documents 里的日志文件。
  static final UserScript _debugUserScript = UserScript(
    injectionTime: UserScriptInjectionTime.AT_DOCUMENT_START,
    source: '''
(function () {
  function send(level, text) {
    try {
      window.flutter_inappwebview.callHandler('debugLog', level + ' | ' + text);
    } catch (e) { /* 桥还没就绪就算了，绝不能因此再抛一次 */ }
  }
  window.addEventListener('error', function (e) {
    send('JS-ERROR', (e.message || '') + ' @ ' + (e.filename || '?') + ':' + (e.lineno || 0) +
      (e.error && e.error.stack ? ' | stack: ' + e.error.stack : ''));
  });
  window.addEventListener('unhandledrejection', function (e) {
    send('JS-REJECT', String(e.reason));
  });
  var originalError = console.error;
  console.error = function () {
    send('console.error', Array.prototype.map.call(arguments, String).join(' '));
    return originalError.apply(console, arguments);
  };

  // ── 视频生命周期 ───────────────────────────────────────────
  // 黑屏十有八九卡在 <video> 上：TyranoScript 的 <movie> 默认会等视频的
  // ended 事件，视频一旦没播完，引擎就永远等下去，画面停在黑色的视频图层。
  // 所以把每个 video 元素的关键事件都转发出来，一眼能看出断在哪一步。
  function attachVideo(v) {
    if (!v || v.__naHooked) return;
    v.__naHooked = true;
    window.__naVideosCreated = (window.__naVideosCreated || 0) + 1;

    // ── 视频管线被 iOS 拆掉后的自愈 ──────────────────────────
    // 现场证据：异常时刻都紧贴 App 前后台切换；出错时元素的
    // opacity/display/visibility 全部正常（op=1、block、visible），
    // 但 readyState 掍到 0、duration 变成 -1，甚至报
    // errCode=3 "Media failed to decode"。也就是说**元素还在、画面却是黑的**，
    // 因为底层媒体管线已被 iOS 销毁且没有再建。
    // 而引擎只会等 ended 事件，永远不会自己恢复——只能在这里救。
    // 注意：这里曾经给 video 加过 translateZ(0) 强制独立合成层，
    // 现已移除——它从未被证明有效，反而让每个视频多占一张合成层，
    // 而“整块 WebView 变黑（连对话框都没有）”的症状指向的是合成层被回收，
    // 给元素们额外加合成层只会加重这一问题。

    function tag() {
      try { return (v.currentSrc || v.src || '?').split('/').pop(); } catch (e) { return '?'; }
    }
    ['loadedmetadata', 'loadstart', 'loadeddata', 'canplay', 'playing', 'waiting', 'stalled', 'pause', 'ended', 'error', 'abort', 'emptied']
      .forEach(function (type) {
        v.addEventListener(type, function () {
          var extra = '';
          if (type === 'error' && v.error) {
            extra = ' errCode=' + v.error.code + ' msg=' + (v.error.message || '');
          } else if (type === 'loadedmetadata' || type === 'playing' || type === 'ended' || type === 'pause' || type === 'canplay') {
            // vw/vh 是最关键的一项：**videoWidth 为 0 就意味着解码器还没出帧，
            // 屏幕就是黑的**。用它可以在日志里“看见”黑屏，而不靠用户描述。
            extra = ' t=' + (v.currentTime || 0).toFixed(2) +
                    '/' + (isFinite(v.duration) ? v.duration.toFixed(2) : '?') +
                    ' ready=' + v.readyState + ' paused=' + v.paused +
                    ' vw=' + (v.videoWidth || 0) + ' vh=' + (v.videoHeight || 0);
          }
          send('VIDEO', type + ' ' + tag() + extra);
        });
      });

    // 出错就试一次重建（同一元素最多 3 次，避免与破坏它的因素对打死循环）。
    v.addEventListener('error', function () {
      var code = v.error ? v.error.code : 0;
      var msg = v.error ? (v.error.message || '') : '';
      send('VIDEO', '触发自愈（error code=' + code + ' msg=' + msg + '） ' + tag());
      repairVideo(v, 'error code=' + code);
    });

    // ★ 帧到底有没有被“呈现”：这是区分“解码了但没上屏”与“根本没解”的唯一可靠手段。
    // requestVideoFrameCallback 只在帧真正被呈现时回调，所以
    // “playing 事件 → 首次回调”的间隔就是黑屏时长。
    var playAt = 0;
    v.addEventListener('playing', function () {
      if (!playAt) playAt = (window.performance && performance.now) ? performance.now() : Date.now();
    });
    if (v.requestVideoFrameCallback) {
      var firstFrameLogged = false;
      var onFrame = function (now, meta) {
        if (!firstFrameLogged) {
          firstFrameLogged = true;
          var dt = playAt ? Math.round(now - playAt) : -1;
          send('VIDEO', '★首帧呈现 ' + tag() + ' 播放→画面 ' + dt + 'ms mediaTime=' + (meta && meta.mediaTime ? meta.mediaTime.toFixed(2) : '?'));
        }
        v.requestVideoFrameCallback(onFrame);
      };
      v.requestVideoFrameCallback(onFrame);
    }
  }
  var createElement = document.createElement.bind(document);
  document.createElement = function (tagName) {
    var element = createElement(tagName);
    if (String(tagName).toLowerCase() === 'video') {
      send('VIDEO', '创建 video 元素');
      setTimeout(function () { attachVideo(element); }, 0);
    }
    return element;
  };

  // ── 重建被拆掉的视频管线 ─────────────────────────────────
  // 只重建「确实坏了」的元素：readyState<2、时长无效、或已有 error。
  // 重建时尽量保留播放位置与播放状态，让剧情接得上。
  var repairCount = {};
  function repairVideo(v, why) {
    if (!v || !v.getAttribute('src')) return false;
    var broken = (v.readyState < 2) || !isFinite(v.duration) || v.error;
    if (!broken) return false;
    var name = '';
    try { name = (v.currentSrc || v.src || '?').split('/').pop(); } catch (e) { name = '?'; }
    repairCount[name] = (repairCount[name] || 0) + 1;
    if (repairCount[name] > 3) {
      send('VIDEO', '放弃自愈 ' + name + '（已尝试 ' + (repairCount[name] - 1) + ' 次）');
      return false;
    }
    var resumeAt = 0, wasPlaying = false, wasMuted = false;
    try {
      resumeAt = isFinite(v.currentTime) ? v.currentTime : 0;
      wasPlaying = !v.paused && !v.ended;
      wasMuted = v.muted;
    } catch (e) {}
    send('VIDEO', '自愈 ' + name + '（' + why + '）第 ' + repairCount[name] +
         ' 次，从 ' + resumeAt.toFixed(2) + 's 继续');
    try {
      v.load();
      var onReady = function () {
        v.removeEventListener('loadedmetadata', onReady);
        try { if (resumeAt > 0.05) v.currentTime = resumeAt; } catch (e) {}
        if (wasPlaying && !wasMuted) {
          var pr = v.play();
          if (pr && pr.catch) pr.catch(function () {});
        }
      };
      v.addEventListener('loadedmetadata', onReady);
    } catch (e) {
      send('VIDEO', '自愈失败 ' + name + ': ' + e);
      return false;
    }
    return true;
  }
  // 暴露出去，供 Dart 侧在“回到前台”时逐个检查并修复。
  window.__naRepairVideo = repairVideo;
  document.addEventListener('DOMContentLoaded', function () {
    Array.prototype.forEach.call(document.querySelectorAll('video'), attachVideo);
  });

  // ── 引擎 tag 执行追踪 ───────────────────────────────────
  // 为什么需要它：取图只花了 43ms、图片解码约 100ms、视频解码也是毫秒级，
  // 三个都不慢，屏幕却可以黑好几秒。这说明时间花在**两个 tag 之间的等待**上，
  // 而不是花在某个资源上。所以这里包装引擎的 tag 执行：
  //   · 关键 tag（图/音/视频/等待/转场）一律记下；
  //   · 两个 tag 之间出现 >500ms 空档时，直接记下“空档多久 + 前一个 tag + 后一个 tag”。
  // 黑屏就能直接被指认到具体是哪一步等了。
  var INTERESTING = {
    bg: 1, chara: 1, movie: 1, bgmovie: 1, wait_bgmovie: 1, stop_bgmovie: 1,
    playse: 1, stopse: 1, playbgm: 1, stopbgm: 1, wait: 1, trans: 1,
    clearfix: 1, freeimage: 1, cm: 1, layopt: 1, dialog: 1, close: 1, position: 1
  };
  var lastTag = '(无)';
  var lastTagTime = 0;
  setInterval(function () {
    if (!(window.TYRANO && TYRANO.kag && TYRANO.kag.ftag)) return;
    var ftag = TYRANO.kag.ftag;
    if (ftag.__naHooked) return;
    ftag.__naHooked = true;
    var orig = ftag.startTag;
    ftag.startTag = function (name, pm) {
      var now = (window.performance && performance.now) ? performance.now() : Date.now();
      var gap = lastTagTime ? Math.round(now - lastTagTime) : 0;
      if (gap > 500) {
        send('TAG', '★空档 ' + gap + 'ms：前=' + lastTag + ' 后=' + name);
      }
      if (INTERESTING[name]) {
        var detail = '';
        try { detail = JSON.stringify(pm).slice(0, 110); } catch (e) { detail = '(无法序列化)'; }
        send('TAG', name + ' ' + detail);
      }
      lastTag = name;
      lastTagTime = now;
      return orig.apply(this, arguments);
    };
    send('TAG', 'tag 执行追踪已挂上');

    // ── 用原生播放器接管全屏过场视频 ─────────────────────────
    // 为什么必须换掉：WKWebView 的 <video> 在这个环境里只渲染出一块恒定黑框
    // （硬证据：页面里存在 <video> 时 takeSnapshot 恒为同一张 218 KB 全黑图，
    // 不存在时是 4.5~5.2 MB 的真实画面），而音频照常播放。translateZ(0)、
    // will-change、自愈重建媒体管线均已实测无效。
    //
    // 只接管全屏 <movie>；<bgmovie>（bgmode）有循环与队列，行为复杂，
    // 先原样交回引擎，不要一次性把风险搬过来。
    // 是否启用看 window.__naUseNativeVideo（Dart 侧注入，便于手机上直接 A/B）。
    //
    // 注意：这段 JS 里**刻意不使用 jQuery 的美元符号写法**——注入脚本是
    // Dart 三引号字符串，美元符号会被当成插值，已经因此踩过坑。
    if (tyrano.plugin.kag.tag.movie && !tyrano.plugin.kag.tag.movie.__naNative) {
      var tagMovie = tyrano.plugin.kag.tag.movie;
      var origPlayVideo = tagMovie.playVideo;
      tagMovie.__naNative = true;
      tagMovie.playVideo = function (pm) {
        if (!window.__naUseNativeVideo || String(pm.bgmode) === 'true') {
          return origPlayVideo.apply(this, arguments);
        }
        var that = this;
        var storage = String(pm.storage || '');
        var finished = false;
        function finish(reason) {
          if (finished) return;
          finished = true;
          var skipper = window.__naMovieSkip;
          if (skipper) {
            document.removeEventListener('click', skipper, true);
            document.removeEventListener('touchstart', skipper, true);
            window.__naMovieSkip = null;
          }
          window.__naMovieFinish = null;
          send('TAG', '原生视频结束(' + reason + ')：' + storage + '，推进剧情');
          try {
            window.flutter_inappwebview.callHandler('nativeVideoStop');
          } catch (e) {}
          that.kag.ftag.nextOrder();
        }
        window.__naMovieFinish = finish;
        var volume = -1;
        if (pm.volume !== '' && pm.volume !== undefined && pm.volume !== null) {
          var parsed = parseInt(pm.volume, 10);
          if (!isNaN(parsed)) volume = parsed / 100;
        }
        send('TAG', '交给原生播放：' + storage + ' volume=' + volume);
        try {
          window.flutter_inappwebview.callHandler(
            'nativeVideoPlay', storage, volume, String(pm.mute) === 'true');
        } catch (e) {
          send('TAG', '原生播放桥接失败，直接推进：' + e);
          finish('bridge-error');
          return;
        }
        // 引擎的 <movie skip>：点一下就跳过（原生图层不拦截触摸，点击会透到这里）
        if (String(pm.skip) === 'true') {
          var skipper = function () { finish('skip'); };
          window.__naMovieSkip = skipper;
          document.addEventListener('click', skipper, true);
          document.addEventListener('touchstart', skipper, true);
        }
      };
      send('TAG', '已接管全屏 movie 标签（待开关决定是否生效）');
    }
  }, 500);

  send('boot', 'JS 钩子已装 | UA=' + navigator.userAgent);
})();
''',
  );

  /// 页面加载后分几次探引擎状态，写进日志。
  ///
  /// 这是定位「白屏」最有价值的一条数据，因为它能把故障层一刀切开：
  ///   · TYRANO 根本没挂上 ⇒ 引擎脚本没跑起来（脚本 404 / JS 报错）；
  ///   · 挂上了但没画面   ⇒ 问题在渲染或后续资源加载。
  /// 两种情况排查方向完全不同，所以先把这一条拿到手。
  /// 探一次引擎与视频状态并写进日志。
  ///
  /// [periodic] 为 true 时是定期探测（每 15 秒一次，见 _startPeriodicProbe）。
  Future<void> _probeEngineState(
    InAppWebViewController controller, {
    bool periodic = false,
  }) async {
    final points = periodic ? const <int>[0] : const <int>[3, 10, 20];
    var elapsed = 0;
    for (final point in points) {
      if (point > 0) {
        await Future<void>.delayed(Duration(seconds: point - elapsed));
        elapsed = point;
      }
      if (!mounted) return;
      final label = periodic ? '定期' : '${point}s';
      try {
        final result = await controller.evaluateJavascript(source: '''
(function () {
  var out = {};
  out.url = location.href;
  out.title = document.title;
  out.tyrano = typeof window.TYRANO;
  out.bodyChildren = document.body ? document.body.children.length : -1;
  out.bodyHtmlLength = document.body ? document.body.innerHTML.length : -1;
  var base = document.getElementById('tyrano_base');
  out.baseChildren = base ? base.childElementCount : -1;
  try {
    if (window.TYRANO && TYRANO.kag) {
      out.scenario = TYRANO.kag.stat ? TYRANO.kag.stat.current_scenario : null;
      out.layer = TYRANO.kag.layer ? 'ok' : 'missing';
      // is_wait 是引擎自己的“正在等待”标志：它 + 一个没在播的 video
      // 就等于“引擎在等视频，视频没播”这个黑屏形态。
      out.waiting = TYRANO.kag.stat ? TYRANO.kag.stat.is_wait : null;
    }
  } catch (e) { out.error = String(e); }
  // 视频现场：把当前页面里所有 <video> 的状态带上。
  // vw/vh 为 0 ⇒ 解码器没出帧（屏幕是黑的）；
  // created/attached/detached 用来验证“解码器会话累积”这个假设。
  try {
    var videos = document.querySelectorAll('video');
    out.videos = [];
    for (var i = 0; i < videos.length && i < 6; i++) {
      var v = videos[i];
      var cs = null;
      try { cs = window.getComputedStyle(v); } catch (e) {}
      out.videos.push({
        src: (v.currentSrc || v.src || '?').split('/').pop(),
        paused: v.paused,
        ended: v.ended,
        ready: v.readyState,
        t: Number((v.currentTime || 0).toFixed(2)),
        dur: isFinite(v.duration) ? Number(v.duration.toFixed(2)) : -1,
        vw: v.videoWidth || 0,
        vh: v.videoHeight || 0,
        // 以下三项是“有声音但黑屏”的关键：元素本身是否可见。
        op: cs ? cs.opacity : '?',
        disp: cs ? cs.display : '?',
        vis: cs ? cs.visibility : '?',
        // 解码/丢帧计数（WebKit 私有属性）：解了却没展示时两者相等。
        dec: (v.webkitDecodedFrameCount === undefined ? -1 : v.webkitDecodedFrameCount),
        drop: (v.webkitDroppedFrameCount === undefined ? -1 : v.webkitDroppedFrameCount),
        err: v.error ? v.error.code : 0
      });
    }
    out.videoCount = videos.length;
    out.videoCreatedTotal = window.__naVideosCreated || 0;
  } catch (e) { out.videoProbeError = String(e); }
  // 资源取用耗时：用来把“取图慢”和“解码/绘制慢”分开。
  // fetch 很快但画面还是黑的 ⇒ 卡在解码/绘制，不是网络；
  // fetch 本身就要好几秒 ⇒ 是服务端/传输问题。
  try {
    var entries = performance.getEntriesByType('resource');
    var imgs = [];
    for (var k = 0; k < entries.length; k++) {
      var r = entries[k];
      // 刻意不用正则：正则里的美元号和反斜杠在 Dart 字符串里都有转义语义
      // （这段 JS 本身就在 Dart 的三引号字符串里），用 indexOf 最稳。
      var low = r.name.toLowerCase();
      if (low.indexOf('.png') < 0 && low.indexOf('.jpg') < 0 &&
          low.indexOf('.jpeg') < 0 && low.indexOf('.webp') < 0) continue;
      imgs.push({
        n: r.name.split('/').pop(),
        ms: Math.round(r.duration),
        kb: Math.round((r.transferSize || 0) / 1024)
      });
    }
    imgs.sort(function (a, b) { return b.ms - a.ms; });
    out.imageCount = imgs.length;
    out.slowestImages = imgs.slice(0, 6);
  } catch (e) { out.resourceProbeError = String(e); }
  // 音频上下文状态：iOS 上 WebAudio 必须先解锁才能播，
  // 一旦卡在“等音频”上，表现就是画面停住。
  try {
    if (window.Howler) {
      out.howlerContext = Howler.ctx ? Howler.ctx.state : 'no-ctx';
    }
  } catch (e) { out.howlerError = String(e); }
  // 屏幕上到底是谁在最上面？这是“帧在呈现、但画面是黑的”唯一能给出答案的问法。
  // 背景：所有视频的 requestVideoFrameCallback 都在 0~20ms 内回调（帧确实送到了
  // 合成器），元素的 opacity/display/visibility 也都正常，可画面依旧是黑的。
  // 而截图里对话框可见（它的 z-index 远低于视频的 199999）—— 如果视频真在那个
  // 层级，对话框就该被盖住。这个矛盾指向：视频不是被盖了，就是不在它该在的位置。
  try {
    var cxe = Math.round(window.innerWidth / 2);
    var cye = Math.round(window.innerHeight / 2);
    var topEl = document.elementFromPoint(cxe, cye);
    if (topEl) {
      var tcs = window.getComputedStyle(topEl);
      out.centerElement = {
        tag: topEl.tagName,
        id: topEl.id || '',
        cls: (typeof topEl.className === 'string' ? topEl.className : '').slice(0, 50),
        z: tcs.zIndex,
        op: tcs.opacity,
        bg: (tcs.backgroundColor || '').slice(0, 28)
      };
    }
    // 视频的实际几何 + 祖先链的可见性：自己 opacity=1 不代表祖先没被隐藏或移出屏。
    var vids2 = document.querySelectorAll('#tyrano_base video');
    out.videoGeometry = [];
    for (var g = 0; g < vids2.length && g < 3; g++) {
      var vv = vids2[g];
      var rect = vv.getBoundingClientRect();
      var vcs = window.getComputedStyle(vv);
      var chain = [];
      var par = vv.parentNode;
      var depth = 0;
      while (par && par.nodeType === 1 && depth < 6) {
        var pcs = window.getComputedStyle(par);
        chain.push((par.id || par.tagName) + ':op=' + pcs.opacity + ',disp=' + pcs.display + ',vis=' + pcs.visibility);
        par = par.parentNode;
        depth++;
      }
      out.videoGeometry.push({
        src: (vv.currentSrc || '').split('/').pop(),
        rect: [Math.round(rect.left), Math.round(rect.top), Math.round(rect.width), Math.round(rect.height)],
        z: vcs.zIndex,
        pos: vcs.position,
        op: vcs.opacity,
        // transform 用来确认「强制合成层」到底有没有生效——
        // 没有这一项就无法区分“补丁没生效”与“补丁生效但没解决问题”。
        tf: (vcs.transform || '').slice(0, 40),
        ancestors: chain
      });
    }
    out.viewport = [window.innerWidth, window.innerHeight];
  } catch (e) { out.geometryError = String(e); }
  return JSON.stringify(out);
})();
''');
        DebugLog.append('引擎状态($label): $result');
        // 引擎状态探测结果同时用来判断“引擎到底起没起来”。
        // 这是自己判断、不依赖用户描述的“白屏”检测。
        // 注：入口现在常显了，这个标志不再是入口的开关条件，但探测本身
        // 仍然是最有价值的诊断数据，所以保留。
        if (result is String) {
          try {
            final decoded = jsonDecode(result) as Map<String, dynamic>;
            final tyrano = decoded['tyrano']?.toString() ?? '';
            final broken = tyrano != 'object';
            if (mounted && broken != _engineLooksBroken) {
              setState(() => _engineLooksBroken = broken);
            }
          } catch (_) {
            // 解析失败不影响“已记下原文”这件事
          }
        }
      } catch (error) {
        DebugLog.append('引擎状态($label) 探测失败: $error');
      }
    }
  }

  /// 启动定期探测。
  ///
  /// 定期探测会带上引擎的 is_wait 标志与所有 <video> 元素的状态，
  /// 正好覆盖「引擎在等视频、视频却没在播」这个黑屏形态。
  void _startPeriodicProbe(InAppWebViewController controller) {
    _probeTimer?.cancel();
    _probeTimer = Timer.periodic(const Duration(seconds: 15), (_) {
      if (!mounted) return;
      unawaited(_probeEngineState(controller, periodic: true));
      // 同时抓一张当前画面。
      // 黑屏往往发生在两次“视频首帧”之间，只靠首帧事件触发会刚好错过。
      // 定期抓 + 只留最近 8 张，相当于一直带着最近两分钟的现场。
      unawaited(_captureShot('定期'));
      unawaited(_logMemory());
    });
  }

  /// 每轮定期探测顺带记一次内存占用。
  ///
  /// “整块 WebView 变黑、但音频与 JS 照常”很像平台视图的合成图面被内存压力
  /// 回收，而 JS 侧拿不到任何内存数字，只能由原生上报。把内存曲线与黑屏时刻
  /// 对齐，就能证实或推翻这条猜测——否则又只能靠猜。
  Future<void> _logMemory() async {
    final label = await memoryLabel();
    if (label != null) DebugLog.append('内存占用: $label');
  }

  /// 首个视频帧呈现时抓一张画面存进 Documents/shots/。
  ///
  /// 为什么需要它：日志能算出「帧何时送达合成器」，却**永远量不出
  /// “屏幕上到底有没有画面”**——现场两次遇到“帧已呈现、屏幕却是黑的”，
  /// 日志无法判定，只能靠人描述。
  ///
  /// WKWebView 的 takeSnapshot 抓的是**网页内容进程渲染出的结果**（含视频图层），
  /// 所以这是唯一能直接回答“用户到底看到什么”的手段。
  /// 只在每个视频的首帧触发一次（由 JS 侧的 ★首帧呈现 日志驱动），
  /// 并且只保留最近 [kMaxShots] 张，避免把 Documents 写满。
  static const int kMaxShots = 8;

  Future<void> _captureShot(String label) async {
    final controller = _controller;
    if (controller == null) return;
    try {
      // 稍等片刻，让刚呈现的帧真的画到屏幕上再抓。
      await Future<void>.delayed(const Duration(milliseconds: 350));
      if (!mounted) return;
      final bytes = await controller.takeScreenshot();
      if (bytes == null || bytes.isEmpty) {
        DebugLog.append('截图失败：takeScreenshot 返回空');
        return;
      }
      final sites = await gameRootSites();
      final dir = Directory('${sites.shared.path}/shots');
      await dir.create(recursive: true);
      _shotIndex += 1;
      final name = 'shot-${_shotIndex.toString().padLeft(3, '0')}.png';
      final file = File('${dir.path}/$name');
      await file.writeAsBytes(bytes);
      DebugLog.append('已截图 $name（${bytes.length ~/ 1024} KB）触发原因: $label');
      // 只保留最近 N 张，老的删掉。
      final shots = dir
          .listSync()
          .whereType<File>()
          .where((File f) => f.path.endsWith('.png'))
          .toList()
        ..sort((File a, File b) => a.path.compareTo(b.path));
      while (shots.length > kMaxShots) {
        final File oldest = shots.removeAt(0);
        try {
          oldest.deleteSync();
        } catch (_) {
          // 删不掉就算了，下一轮再试。
        }
      }
    } catch (error) {
      DebugLog.append('截图失败: $error');
    }
  }

  /// 强制 Flutter 重新布置并重新合成平台视图（“画面变黑时点这里”）。
  ///
  /// 症状：整个 WebView 变黑（连对话框都没有），但 JS 与音频一切正常——
  /// 说明网页侧在跑，只是**平台视图这一层没被画出来**。这类问题多半是
  /// 它背后的合成图面被系统回收/失效，重画一次通常就能恢复。
  /// 这里用“改 1px 内边距再改回来”触发重新布置；**刻意不换 key**，
  /// 因为换 key 会重建整个 WebView 并重新加载页面，进度就没了。
  Future<void> _nudgePlatformView() async {
    DebugLog.append('尝试恢复画面：微调平台视图尺寸以强制重新合成');
    setState(() => _webViewInset = 1);
    await Future<void>.delayed(const Duration(milliseconds: 150));
    if (!mounted) return;
    setState(() => _webViewInset = 0);
    DebugLog.append('已触发重新合成');
  }

  /// 返回标题画面。
  ///
  /// 用引擎自己的 `jump`——游戏本体的 first.ks 里就是 `@jump storage="title.ks"`，
  /// 这里不另造机制。调用前由面板弹确认，避免误触丢掉未存档的进度。
  Future<void> _returnToTitle() async {
    final controller = _controller;
    if (controller == null) {
      DebugLog.append('返回标题：WebView 尚未就绪，忽略');
      return;
    }
    DebugLog.append('用户触发返回标题，跳转 title.ks');
    try {
      final result = await controller.evaluateJavascript(source: '''
(function () {
  try {
    if (!(window.TYRANO && TYRANO.kag && TYRANO.kag.ftag)) return 'engine-not-ready';
    TYRANO.kag.ftag.startTag('jump', { storage: 'title.ks' });
    return 'ok';
  } catch (e) { return 'error: ' + e; }
})();
''');
      DebugLog.append('返回标题结果: $result');
    } catch (error) {
      DebugLog.append('返回标题失败: $error');
    }
  }

  /// 把完整日志复制到剪贴板。
  ///
  /// 比起让用户在小小的选区里长按全选，一下点完直接粘贴要实用得多——
  /// 日志动辄上千行，手选在手机上几乎不可行。
  Future<void> _copyLogToClipboard() async {
    final text = await DebugLog.readAll();
    await Clipboard.setData(ClipboardData(text: text));
    DebugLog.append('已把日志（${text.length} 字符）复制到剪贴板');
    if (mounted) {
      _showNotice('日志已复制（${text.length} 字符）。直接粘贴到聊天/备忘录即可发出。', seconds: 6);
    }
  }

  /// 手动重新加载游戏（面板里的逃生口：白屏时不必重装 App）。
  Future<void> _reloadGame() async {
    DebugLog.append('用户手动触发重新加载游戏');
    final controller = _controller;
    if (controller == null) {
      // WebView 还没建起来：直接重跑一次启动流程。
      await _boot();
      return;
    }
    await controller.reload();
    unawaited(_probeEngineState(controller));
  }

  /// 重新统计占用与「是否需要迁移」。只在展开面板时调用。
  Future<void> _refreshInventory() async {
    if (_measuring) return;
    setState(() => _measuring = true);
    try {
      final saveBytes = await _measureSaveBytes();
      final inventory = await collectInventory(saveBytes: saveBytes);
      final sites = await gameRootSites();
      final needed = await ResourceProvisioner(
        source: sites.bundled,
        target: sites.shared,
      ).needed;
      final logTail = await DebugLog.read(maxCharacters: 3000);
      if (!mounted) return;
      setState(() {
        _inventory = inventory;
        _needsProvisioning = needed;
        _logTail = logTail;
        // 两边都有内容、且体积差得超过 2% ⇒ 包内那份已经换过，Documents 是旧的。
        // 阈值取 2% 是为了避开统计噪音，不把正常的小差异当成需要覆盖。
        final bundledBytes = inventory.bundled.bytes;
        final sharedBytes = inventory.shared.bytes;
        _resourcesDiffer = bundledBytes > 0 &&
            sharedBytes > 0 &&
            (bundledBytes - sharedBytes).abs() > bundledBytes * 0.02;
      });
    } catch (error) {
      debugPrint('[NeetAndAngel] 统计资源占用失败: $error');
    } finally {
      if (mounted) setState(() => _measuring = false);
    }
  }

  /// 向页面询问 localStorage 占用。
  ///
  /// Dart 侧读不到 WKWebView 的存储（它在 WebKit 自己的数据目录里），
  /// 所以只能问页面。取不到就返回 null，面板上显示「—」，不影响其它数据。
  Future<int?> _measureSaveBytes() async {
    final controller = _controller;
    if (controller == null) return null;
    try {
      final result = await controller.evaluateJavascript(
        source: '''
        (function () {
          var chars = 0;
          for (var i = 0; i < localStorage.length; i++) {
            var key = localStorage.key(i);
            chars += (localStorage.getItem(key) || '').length;
          }
          return chars * 2;
        })();
        ''',
      );
      if (result is num) return result.toInt();
      return null;
    } catch (error) {
      debugPrint('[NeetAndAngel] 读取存档占用失败: $error');
      return null;
    }
  }

  Future<void> _openPanel() async {
    setState(() => _panelOpen = true);
    await _refreshInventory();
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: Colors.black,
      body: Stack(
        children: [
          // SafeArea 保证刘海/圆角区域不遮挡画面；游戏自身的
          // ScreenRatio=fix 会在其中居中留黑边，属预期行为。
          SafeArea(
            child: switch (_stage) {
              _Stage.resolving => const _LoadingScreen(),
              _Stage.provisioning => _ProvisioningScreen(
                progress: _provision,
                onCancel: () => _cancelProvision = true,
              ),
              _Stage.failed => _FailureScreen(
                message: _failure ?? '未知错误',
                onRetry: _boot,
              ),
              _Stage.ready => Padding(
                padding: EdgeInsets.all(_webViewInset),
                child: _buildWebView(_server!.port),
              ),
            },
          ),
          if (_notice != null)
            Positioned(
              top: 8,
              left: 0,
              right: 0,
              child: Center(
                child: _noticeAction == null
                    // 纯提示：绝不拦截触摸。
                    ? IgnorePointer(child: _NoticeBanner(text: _notice!))
                    // 可操作提示：只有这一小块区域可点，其余照常传给游戏。
                    : _NoticeBanner(
                        text: _notice!,
                        onTap: () {
                          final action = _noticeAction;
                          _noticeTimer?.cancel();
                          setState(() {
                            _notice = null;
                            _noticeAction = null;
                          });
                          action?.call();
                        },
                      ),
              ),
            ),
          // 资源管理入口。
          //
          // 现在**常显**：调试阶段入口藏起来反而碍事（尤其单跑精简包、引擎又正常时
          // 原来会隐藏，一旦出问题就既看不到日志也点不到重载）。
          // 想回到“干净全屏”时把 kAlwaysShowPanelEntry 改为 false 即可，
          // 那时会退化为“仅在跑包内资源或引擎没起来时显示”。
          if (_stage == _Stage.ready &&
              (kAlwaysShowPanelEntry ||
                  (_root?.isBundled ?? false) ||
                  _engineLooksBroken))
            Positioned(
              top: 6,
              right: 8,
              child: SettingsPill(onTap: _openPanel),
            ),
          if (_panelOpen)
            Positioned.fill(
              child: ResourcePanel(
                inventory: _inventory,
                measuring: _measuring,
                migrationDiff: _migrationDiff,
                needsProvisioning: _needsProvisioning,
                resourcesDiffer: _resourcesDiffer,
                nativeVideoEnabled: _nativeVideoEnabled,
                onToggleNativeVideo: (value) => unawaited(_setNativeVideoEnabled(value)),
                logTail: _logTail,
                appVersion: _appVersion,
                onRefresh: _refreshInventory,
                onReload: () => unawaited(_reloadGame()),
                onRecover: () => unawaited(_nudgePlatformView()),
                onCopyLog: _copyLogToClipboard,
                onReturnToTitle: () => unawaited(_returnToTitle()),
                onMigrate: () {
                  setState(() => _panelOpen = false);
                  unawaited(_startProvisioning());
                },
                onForceMigrate: () {
                  setState(() => _panelOpen = false);
                  unawaited(_startProvisioning(force: true));
                },
                onClose: () => setState(() => _panelOpen = false),
              ),
            ),
        ],
      ),
    );
  }

  /// 从 Dart 侧真实请求一次 index.html。
  ///
  /// 返回 null 表示自检通过，否则返回失败原因。
  Future<String?> _selfCheck(int port) async {
    final client = HttpClient()..connectionTimeout = const Duration(seconds: 3);
    try {
      final request = await client.getUrl(
        Uri.parse('http://127.0.0.1:$port/index.html'),
      );
      final response = await request.close().timeout(const Duration(seconds: 8));
      final bytes = await response.fold<int>(0, (sum, chunk) => sum + chunk.length);
      if (response.statusCode != HttpStatus.ok) {
        return 'index.html 返回 HTTP ${response.statusCode}';
      }
      if (bytes < 100) {
        return 'index.html 只有 $bytes 字节，内容不像一个正常页面';
      }
      return null;
    } catch (error) {
      return '$error';
    } finally {
      client.close(force: true);
    }
  }

  Widget _buildWebView(int port) {
    // key 绑定到 _webViewGeneration：服务一重启就换代，强制新建一个
    // InAppWebView。理由见 _webViewGeneration 的字段注释。
    return InAppWebView(
      key: ValueKey<int>(_webViewGeneration),
      initialUrlRequest: URLRequest(
        url: WebUri('http://127.0.0.1:$port/index.html'),
      ),
      // 把 JS 侧的错误转发到 Dart 日志（细节见 _debugUserScript 的注释）。
      initialUserScripts:
          UnmodifiableListView<UserScript>(<UserScript>[_debugUserScript]),
      onWebViewCreated: (controller) {
        _controller = controller;
        controller.addJavaScriptHandler(
          handlerName: 'debugLog',
          callback: (arguments) {
            final String text = arguments.isEmpty ? '' : '${arguments.first}';
            DebugLog.append('🌐 $text');
            // 视频首帧呈现的瞬间自动抓一张图。
            // 这是唯一能证明“用户到底看到什么”的手段——日志再详细也只能说明
            // 帧送到了合成器，而“屏幕是黑的”这类问题恰恰卡在这一点之后。
            if (text.contains('★首帧呈现')) {
              unawaited(_captureShot(text));
            }
            return null;
          },
        );
        // 页面请求播放 / 停止原生视频。
        // 注意：这些回调只负责把命令转给原生播放器，**不推进剧情**——
        // 推进由播放结束事件回到页面里按引擎自己的流程走。
        controller.addJavaScriptHandler(
          handlerName: 'nativeVideoPlay',
          callback: (arguments) {
            final storage = arguments.isNotEmpty ? '${arguments[0]}' : '';
            final rawVolume = arguments.length > 1 ? arguments[1] : null;
            final volume = rawVolume is num ? rawVolume.toDouble() : null;
            final muted = arguments.length > 2 && arguments[2] == true;
            unawaited(_playNativeVideo(storage, volume, muted));
            return null;
          },
        );
        controller.addJavaScriptHandler(
          handlerName: 'nativeVideoStop',
          callback: (arguments) {
            unawaited(NativeVideo.stop());
            return null;
          },
        );
        DebugLog.append(
          'WebView 已创建（第 $_webViewGeneration 代），准备加载 '
          'http://127.0.0.1:$port/index.html',
        );
      },
      initialSettings: InAppWebViewSettings(
        javaScriptEnabled: true,
        // localStorage 存档必需（Config.tjs 的 configSave 已改为 webstorage）。
        domStorageEnabled: true,
        // 下面两条缺一不可，否则 BGM / 语音 / 过场视频会被 iOS
        // 的自动播放策略拦下，表现是画面正常但完全没有声音。
        mediaPlaybackRequiresUserGesture: false,
        allowsInlineMediaPlayback: true,
        // 刻意**不**设 useShouldOverrideUrlLoading。
        //
        // 它会让 iOS 把导航交给 WKNavigationDelegate 的 decidePolicyFor 分支，
        // 而本工程并没有实现 shouldOverrideUrlLoading 回调。这个组合会让首次
        // 导航被拦掉，症状恰好是「Flutter 界面正常、WebView 一片白、
        // 且没有任何错误回调」——不设它就走默认放行，也不需要这个能力。
        supportZoom: false,
        verticalScrollBarEnabled: false,
        horizontalScrollBarEnabled: false,
        disableContextMenu: true,
        // iOS 16.4+ 可让 Safari「开发 → [设备] → 页面」直接连上控制台。
        isInspectable: true,
      ),
      onLoadStart: (controller, url) {
        DebugLog.append('页面开始加载: $url');
      },
      onLoadStop: (controller, url) async {
        DebugLog.append('页面加载完成: $url');
        // 把「是否用原生播放器」告诉页面。
        // 放在这里注入：页面已加载完、而游戏的第一条影片还在后面，
        // 能保证播放之前开关就已经就位。
        await controller.evaluateJavascript(
          source: 'window.__naUseNativeVideo = $_nativeVideoEnabled;',
        );
        // 探引擎状态：判断“白屏是引擎没起来还是渲染没出来”靠的就是它。
        unawaited(_probeEngineState(controller));
        // 并且从现在开始每 15 秒报一次现场，直至页面被换掉。
        _startPeriodicProbe(controller);
      },
      onProgressChanged: (controller, progress) {
        // 只记 25% 的台阶，避免刷屏。
        if (progress > 0 && progress % 25 == 0) {
          DebugLog.append('加载进度: $progress%');
        }
      },
      onConsoleMessage: (controller, message) {
        // 全部记入文件日志（原来只在 kDebugMode 打控制台）：
        // “没声音/黑屏”的线索往往只在 JS 侧，而真机上控制台不方便看。
        DebugLog.append('[web/${message.messageLevel}] ${message.message}');
      },
      onReceivedError: (controller, request, error) {
        DebugLog.append(
          '❌ 请求失败 ${request.url} :: ${error.type} :: ${error.description}',
        );
        // 主框架（也就是 index.html 本身）加载失败是致命的：画面会停在
        // 一片空白，而日志在真机上不容易看。这里把它转成一个带排查指引的
        // 错误页，把「静默白屏」变成「看得懂的报错」。
        //
        // 典型成因：资源目录没找到（见错误页列出的搜索路径）、
        // 或者 ATS 拦截了 http://127.0.0.1 的本地请求。
        if ((request.isForMainFrame ?? false) && mounted) {
          final port = _server?.port;
          setState(() {
            _stage = _Stage.failed;
            _failure = '游戏页面（http://127.0.0.1:$port/index.html）加载失败。\n\n'
                '错误：${error.description}\n'
                '类型：${error.type}\n\n'
                '排查方向：\n'
                '  1. 资源目录是否完整——上面已列出所有搜索过的路径；\n'
                '  2. 若路径正常，可能是 App Transport Security 拦住了本地明文请求，\n'
                '     需确认 Info.plist 的 NSAppTransportSecurity 配置生效。';
          });
        }
      },
      onReceivedHttpError: (controller, request, errorResponse) {
        // 404 是这里最有价值的信号：多半是某个 .m4a 没转出来，
        // 或 .webm 的 MIME 不对（后者通常连报错都没有）。
        DebugLog.append(
          '❌ HTTP ${errorResponse.statusCode} ${request.url}'
          '${(request.isForMainFrame ?? false) ? '（主文档！）' : ''}',
        );
      },
      // 画面“突然变黑”的头号原因：iOS 在内存吃紧时直接终止网页内容进程。
      // 宿主 App 不会收到任何 error 回调，只能靠这个专用回调发现。
      onWebContentProcessDidTerminate: (controller) {
        _contentProcessDeaths += 1;
        DebugLog.append(
          '⚠️ 网页内容进程被系统回收（第 $_contentProcessDeaths 次）。'
          'iOS 在内存吃紧时会直接终止它，宿主 App 不会收到 error 回调。',
        );
        if (_contentProcessDeaths <= 3) {
          DebugLog.append('→ 自动重新加载页面以期恢复');
          unawaited(_recoverFromContentProcessDeath(controller));
          return;
        }
        // 连续多次被杀说明这台设备上确实撑不住。此时再自动重载只会把用户
        // 困在“黑屏 → 重载 → 又黑屏”的循环里，所以改成显式告知并停手。
        if (mounted) {
          setState(() {
            _stage = _Stage.failed;
            _failure = '游戏画面反复被系统回收（已 $_contentProcessDeaths 次）。\n\n'
                '原因：iOS 在内存吃紧时会直接终止网页内容进程。本作素材以全屏图片为主，\n'
                '连续浏览多个场景后容易触发。\n\n'
                '可以这样做：\n'
                '  1. 勤用游戏内的「存档」；被回收后用「继续游戏」接着玩；\n'
                '  2. 关掉后台其它 App 再重开本游戏；\n'
                '  3. 详细记录见 Documents/NeetAndAngel-debug.log。';
          });
        }
      },
    );
  }

  /// 内容进程被回收后的恢复：先 reload，失败则重新加载入口 URL。
  Future<void> _recoverFromContentProcessDeath(
    InAppWebViewController controller,
  ) async {
    try {
      await controller.reload();
    } catch (error) {
      DebugLog.append('自动重载失败（$error），改为重新加载入口 URL');
      final port = _server?.port ?? kPreferredPort;
      try {
        await controller.loadUrl(
          urlRequest: URLRequest(
            url: WebUri('http://127.0.0.1:$port/index.html'),
          ),
        );
      } catch (secondError) {
        DebugLog.append('重新加载入口 URL 也失败: $secondError');
      }
    }
  }
}

/// 资源管理入口。
///
/// 只在「当前跑的是包内资源」时出现——也就是真的存在「包内 + Documents
/// 两份重复」的时候。换成精简包后包内资源不再存在，这个入口会自然消失，
/// 游戏界面就重新变回干净的全屏播放。
class SettingsPill extends StatelessWidget {
  const SettingsPill({super.key, required this.onTap});

  final VoidCallback onTap;

  @override
  Widget build(BuildContext context) {
    return Opacity(
      // 压到半透明：这是管理入口，不该抢游戏的视觉重心。
      opacity: 0.45,
      child: Material(
        color: Colors.white10,
        shape: const CircleBorder(),
        child: InkWell(
          customBorder: const CircleBorder(),
          onTap: onTap,
          child: const SizedBox(
            width: 34,
            height: 34,
            child: Icon(Icons.settings_outlined, size: 17, color: Colors.white),
          ),
        ),
      ),
    );
  }
}

/// 资源管理面板：**只读展示占用**，并给出迁移与「换成精简包」的指引。
///
/// 刻意不提供「删除包内资源」：iOS 的 App 包在正常安装下是只读的，
/// 即使写得到（LiveContainer 的容器里），删完也会让包内内容与签名不符，
/// 下次启动可能直接失败。所以“省空间”这件事改成引导用户覆盖安装精简包
/// ——覆盖安装是系统层面安全地替换整个包，不会碰签名。
class ResourcePanel extends StatelessWidget {
  const ResourcePanel({
    super.key,
    required this.inventory,
    required this.measuring,
    required this.migrationDiff,
    required this.needsProvisioning,
    required this.resourcesDiffer,
    required this.nativeVideoEnabled,
    required this.onToggleNativeVideo,
    required this.logTail,
    required this.appVersion,
    required this.onRefresh,
    required this.onReload,
    required this.onRecover,
    required this.onCopyLog,
    required this.onReturnToTitle,
    required this.onForceMigrate,
    required this.onMigrate,
    required this.onClose,
  });

  final GameInventory? inventory;
  final bool measuring;
  final TreeDiff? migrationDiff;
  final bool needsProvisioning;

  /// 包内资源与 Documents 那份是否明显不一致（不一致时必须让用户覆盖一次）。
  final bool resourcesDiffer;

  /// 是否用原生播放器播视频（默认关闭，见 main.dart 里的说明）。
  final bool nativeVideoEnabled;
  final ValueChanged<bool> onToggleNativeVideo;

  /// 调试日志的末尾片段。直接显示在面板里，这样在手机上不用连电脑
  /// 也能看到发生了什么（也可以去「文件」App 把整个日志文件拷出来）。
  final String? logTail;

  /// App 版本号（打包时写入 Info.plist 的那个），直接显示在面板上，
  /// 这样一眼就能看出手机上装的是哪一版。
  final String? appVersion;

  final Future<void> Function() onRefresh;
  final VoidCallback onReload;

  /// “画面变黑时点这里”：强制平台视图重新合成。
  final VoidCallback onRecover;

  /// 把完整日志复制到剪贴板。
  final VoidCallback onCopyLog;

  /// 返回标题画面（跳 title.ks）。
  final VoidCallback onReturnToTitle;

  /// 强制用包内资源覆盖 Documents（包内更新过、Documents 是旧的时候用）。
  final VoidCallback onForceMigrate;

  final VoidCallback onMigrate;
  final VoidCallback onClose;

  @override
  Widget build(BuildContext context) {
    final data = inventory;
    final diff = migrationDiff;
    // 提升到局部变量：Dart 的字段提升只对「私有 final」字段生效，
    // 公开字段经过 null 检查后仍不会被提升，直接用会报类型错误。
    final log = logTail;
    return ColoredBox(
      color: Colors.black.withValues(alpha: 0.72),
      child: Center(
        child: ConstrainedBox(
          constraints: const BoxConstraints(maxWidth: 560, maxHeight: 540),
          child: Container(
            margin: const EdgeInsets.all(20),
            padding: const EdgeInsets.all(18),
            decoration: BoxDecoration(
              color: const Color(0xFF16181C),
              borderRadius: BorderRadius.circular(12),
              border: Border.all(color: Colors.white24),
            ),
            child: SingleChildScrollView(
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                mainAxisSize: MainAxisSize.min,
                children: [
                  Row(
                    children: [
                      const Text(
                        '资源管理',
                        style: TextStyle(
                          fontSize: 16,
                          fontWeight: FontWeight.w600,
                          color: Colors.white,
                        ),
                      ),
                      const Spacer(),
                      TextButton(
                        onPressed: measuring ? null : () => unawaited(onRefresh()),
                        child: Text(measuring ? '统计中…' : '重新统计'),
                      ),
                      TextButton(
                        onPressed: onReload,
                        child: const Text('重新加载游戏'),
                      ),
                      TextButton(
                        onPressed: () => unawaited(_confirmReturnToTitle(context)),
                        child: const Text('返回标题'),
                      ),
                      TextButton(onPressed: onClose, child: const Text('关闭')),
                    ],
                  ),
                  const SizedBox(height: 3),
                  Text(
                    '版本 ${appVersion ?? '未知'}',
                    style: const TextStyle(fontSize: 11.5, color: Colors.white54),
                  ),
                  if (resourcesDiffer) ...[
                    const SizedBox(height: 8),
                    Container(
                      padding: const EdgeInsets.all(10),
                      decoration: BoxDecoration(
                        color: const Color(0x33FFB300),
                        borderRadius: BorderRadius.circular(8),
                        border: Border.all(color: const Color(0x66FFB300)),
                      ),
                      child: Column(
                        crossAxisAlignment: CrossAxisAlignment.start,
                        children: [
                          const Text(
                            '包内资源与 Documents 不一致',
                            style: TextStyle(
                              fontSize: 12.5,
                              fontWeight: FontWeight.w600,
                              color: Color(0xFFFFD479),
                            ),
                          ),
                          const SizedBox(height: 4),
                          const Text(
                            '迁移逻辑看到 Documents「已就绪」就会跳过，所以只点普通的迁移按钮'
                            '永远更新不了 Documents 那份。这里必须显式覆盖一次。',
                            style: TextStyle(fontSize: 11, color: Colors.white70, height: 1.5),
                          ),
                          const SizedBox(height: 8),
                          FilledButton.icon(
                            onPressed: () => unawaited(_confirmForceMigrate(context)),
                            icon: const Icon(Icons.sync, size: 18),
                            label: const Text('重新迁移（覆盖 Documents）'),
                          ),
                        ],
                      ),
                    ),
                  ],
                  const SizedBox(height: 6),
                  const Divider(height: 1, color: Colors.white24),
                  const SizedBox(height: 10),
                  // 放在最显眼的位置：这是黑屏（整个 WebView 一片黑）时
                  // 用户最需要的一个按钮，不该埋在角落。
                  FilledButton.icon(
                    onPressed: onRecover,
                    icon: const Icon(Icons.refresh, size: 18),
                    label: const Text('画面变黑时点这里（尝试恢复）'),
                  ),
                  const SizedBox(height: 8),
                  // 默认关闭：这是替换核心播放链路的实验特性，只在你主动打开时生效。
                  // 放在这里是为了随时能 A/B 对比，不必重新打包。
                  Row(
                    children: [
                      const Expanded(
                        child: Column(
                          crossAxisAlignment: CrossAxisAlignment.start,
                          children: [
                            Text(
                              '视频改用原生播放器（实验）',
                              style: TextStyle(fontSize: 12.5, color: Colors.white),
                            ),
                            SizedBox(height: 2),
                            Text(
                              '默认关闭。打开后过场视频由 iOS 原生播放器播放，'
                              '可用来对比是否还有黑屏。',
                              style: TextStyle(fontSize: 10.5, color: Colors.white54),
                            ),
                          ],
                        ),
                      ),
                      Switch(
                        value: nativeVideoEnabled,
                        onChanged: onToggleNativeVideo,
                      ),
                    ],
                  ),
                  const SizedBox(height: 12),
                  _usageRow(
                    'App 包内置',
                    '覆盖安装后会消失的那一份',
                    data?.bundled,
                    highlight: data?.isDuplicated ?? false,
                  ),
                  const SizedBox(height: 8),
                  _usageRow(
                    'Documents',
                    '跨更新保留，游戏实际使用的那一份',
                    data?.shared,
                  ),
                  const SizedBox(height: 8),
                  _plainRow(
                    '存档',
                    'localStorage',
                    data?.saveBytes == null
                        ? '—'
                        : ProvisionProgress.humanBytes(data!.saveBytes!),
                  ),
                  const SizedBox(height: 12),
                  const Divider(height: 1, color: Colors.white24),
                  const SizedBox(height: 10),
                  Text(
                    data == null
                        ? '正在统计…'
                        : '估算合计：${ProvisionProgress.humanBytes(data.totalBytes)}'
                              '${data.isDuplicated ? '；去掉重复可省 ${ProvisionProgress.humanBytes(data.reclaimableBytes)}' : ''}',
                    style: const TextStyle(fontSize: 12.5, color: Colors.white, height: 1.5),
                  ),
                  if (needsProvisioning) ...[
                    const SizedBox(height: 14),
                    FilledButton.icon(
                      onPressed: onMigrate,
                      icon: const Icon(Icons.download_outlined, size: 18),
                      label: const Text('迁移内置资源到 Documents'),
                    ),
                  ],
                  if (diff != null) ...[
                    const SizedBox(height: 14),
                    const Divider(height: 1, color: Colors.white24),
                    const SizedBox(height: 10),
                    Text(
                      diff.isComplete ? '迁移校验：通过 ✅' : '迁移校验：发现问题 ❌',
                      style: TextStyle(
                        fontSize: 13.5,
                        fontWeight: FontWeight.w600,
                        color: diff.isComplete ? const Color(0xFF8BD98B) : const Color(0xFFFF8A8A),
                      ),
                    ),
                    const SizedBox(height: 6),
                    Text(
                      '逐文件比对 ${diff.matchedFiles} 个文件 / '
                      '${ProvisionProgress.humanBytes(diff.matchedBytes)}：'
                      '缺 ${diff.missingInTarget.length}、'
                      '多 ${diff.extraInTarget.length}、'
                      '大小不符 ${diff.sizeMismatch.length}',
                      style: const TextStyle(fontSize: 12, color: Colors.white70, height: 1.5),
                    ),
                    if (!diff.isComplete) ...[
                      const SizedBox(height: 6),
                      ...diff.missingInTarget.take(5).map(
                            (item) => Text(
                              '缺 $item',
                              style: const TextStyle(fontSize: 11, color: Color(0xFFFFB4B4)),
                            ),
                          ),
                      ...diff.sizeMismatch.take(5).map(
                            (item) => Text(
                              '大小不符 $item',
                              style: const TextStyle(fontSize: 11, color: Color(0xFFFFB4B4)),
                            ),
                          ),
                      const SizedBox(height: 8),
                      const Text(
                        '先不要换成精简包：请再点一次「迁移内置资源」\n'
                        '（会断点续跑补齐缺失项），或手工把上面列出的文件补进 Documents。',
                        style: TextStyle(fontSize: 12, color: Colors.white70, height: 1.6),
                      ),
                    ] else ...[
                      const SizedBox(height: 10),
                      const Text(
                        '现在是安全的：Documents 里的副本与包内逐文件一致。'
                        '想省下重复占用的那份，按下面做：\n'
                        '  1. 用 NeetAndAngel-lite.ipa（约 18MB，构建号更高）覆盖安装本 App；\n'
                        '  2. 覆盖安装会替换整个 App 包，包内那份资源随之消失；\n'
                        '  3. Documents 里的资源与存档都不受影响，启动后自动用 Documents 启动。\n'
                        '完成后这个入口会自己消失（因为包内已经没有资源了）。',
                        style: TextStyle(fontSize: 12, color: Colors.white70, height: 1.7),
                      ),
                    ],
                  ],
                  if (log != null) ...[
                    const SizedBox(height: 14),
                    const Divider(height: 1, color: Colors.white24),
                    const SizedBox(height: 10),
                    const Text(
                      '调试日志',
                      style: TextStyle(
                        fontSize: 12.5,
                        fontWeight: FontWeight.w600,
                        color: Colors.white,
                      ),
                    ),
                    const SizedBox(height: 4),
                    SelectableText(
                      '文件位置：${DebugLog.path}\n'
                      '（也可在「文件」App → 本 App 的文件夹里直接拷出）',
                      style: const TextStyle(fontSize: 10.5, color: Colors.white54, height: 1.4),
                    ),
                    const SizedBox(height: 8),
                    // 一下点完直接粘贴，比在手机上手动长按全选实用得多。
                    OutlinedButton.icon(
                      onPressed: onCopyLog,
                      icon: const Icon(Icons.copy_all_outlined, size: 16),
                      label: const Text('复制完整日志'),
                    ),
                    const SizedBox(height: 10),
                    Container(
                      width: double.infinity,
                      constraints: const BoxConstraints(maxHeight: 190),
                      padding: const EdgeInsets.all(8),
                      decoration: BoxDecoration(
                        color: Colors.black38,
                        borderRadius: BorderRadius.circular(6),
                      ),
                      child: SingleChildScrollView(
                        child: SelectableText(
                          log,
                          style: const TextStyle(
                            fontSize: 10,
                            height: 1.35,
                            fontFamily: 'Menlo',
                            color: Colors.white70,
                          ),
                        ),
                      ),
                    ),
                  ],
                ],
              ),
            ),
          ),
        ),
      ),
    );
  }

  /// 返回标题前弹确认：那是不可逆的（未存档进度会丢）。
  Future<void> _confirmReturnToTitle(BuildContext context) async {
    final confirmed = await showDialog<bool>(
      context: context,
      builder: (dialogContext) => AlertDialog(
        backgroundColor: const Color(0xFF1B1E23),
        title: const Text('返回标题画面？'),
        content: const Text('未存档的进度会丢失。游戏内存过的档不受影响。'),
        actions: [
          TextButton(
            onPressed: () => Navigator.of(dialogContext).pop(false),
            child: const Text('取消'),
          ),
          FilledButton(
            onPressed: () => Navigator.of(dialogContext).pop(true),
            child: const Text('返回标题'),
          ),
        ],
      ),
    );
    if (confirmed == true) onReturnToTitle();
  }

  /// 覆盖迁移前弹确认：它会替换 Documents 里现有的游戏资源。
  ///
  /// 存档**不受影响**——存档在浏览器的 localStorage 里，不在 game/ 目录下。
  Future<void> _confirmForceMigrate(BuildContext context) async {
    final confirmed = await showDialog<bool>(
      context: context,
      builder: (dialogContext) => AlertDialog(
        backgroundColor: const Color(0xFF1B1E23),
        title: const Text('用包内资源覆盖 Documents？'),
        content: const Text(
          'Documents 里现有的游戏资源会被替换成包内这份。\n\n'
          '存档不受影响（它在浏览器的存储里，不在游戏资源目录下）。\n'
          '过程是先拷贝到暂存目录再整体替换，中途失败会保留原样。',
        ),
        actions: [
          TextButton(
            onPressed: () => Navigator.of(dialogContext).pop(false),
            child: const Text('取消'),
          ),
          FilledButton(
            onPressed: () => Navigator.of(dialogContext).pop(true),
            child: const Text('覆盖'),
          ),
        ],
      ),
    );
    if (confirmed == true) onForceMigrate();
  }

  Widget _usageRow(
    String title,
    String subtitle,
    ResourceUsage? usage, {
    bool highlight = false,
  }) {
    final summary = usage == null
        ? '…'
        : !usage.exists
            ? '不存在'
            : '${usage.files} 个文件 / ${usage.humanBytes}';
    return _plainRow(title, subtitle, summary, highlight: highlight);
  }

  Widget _plainRow(
    String title,
    String subtitle,
    String summary, {
    bool highlight = false,
  }) {
    return Row(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        SizedBox(
          width: 96,
          child: Text(
            title,
            style: TextStyle(
              fontSize: 12.5,
              fontWeight: FontWeight.w600,
              color: highlight ? const Color(0xFFFFD479) : Colors.white,
            ),
          ),
        ),
        Expanded(
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              Text(
                summary,
                style: TextStyle(
                  fontSize: 12.5,
                  color: highlight ? const Color(0xFFFFD479) : Colors.white,
                ),
              ),
              Text(
                subtitle,
                style: const TextStyle(fontSize: 11, color: Colors.white54, height: 1.4),
              ),
            ],
          ),
        ),
      ],
    );
  }
}

class _LoadingScreen extends StatelessWidget {
  const _LoadingScreen();

  @override
  Widget build(BuildContext context) {
    return const Center(
      child: Column(
        mainAxisSize: MainAxisSize.min,
        children: [
          SizedBox(
            width: 34,
            height: 34,
            child: CircularProgressIndicator(strokeWidth: 2.5, color: Colors.white70),
          ),
          SizedBox(height: 16),
          Text('正在准备游戏资源…', style: TextStyle(color: Colors.white70, fontSize: 13)),
        ],
      ),
    );
  }
}

/// 失败页：把「查过哪些路径、缺什么」完整摊开，并提供重试。
class _FailureScreen extends StatelessWidget {
  const _FailureScreen({required this.message, required this.onRetry});

  final String message;
  final Future<void> Function() onRetry;

  @override
  Widget build(BuildContext context) {
    return Center(
      child: SingleChildScrollView(
        padding: const EdgeInsets.symmetric(horizontal: 24, vertical: 16),
        child: Column(
          mainAxisSize: MainAxisSize.min,
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            Row(
              children: [
                Icon(Icons.folder_off_outlined,
                    color: Theme.of(context).colorScheme.error, size: 26),
                const SizedBox(width: 10),
                const Text('游戏资源未就绪',
                    style: TextStyle(fontSize: 16, fontWeight: FontWeight.w600)),
                const Spacer(),
                FilledButton.icon(
                  onPressed: () => unawaited(onRetry()),
                  icon: const Icon(Icons.refresh, size: 18),
                  label: const Text('重试'),
                ),
              ],
            ),
            const SizedBox(height: 14),
            const SelectableText(
              '若走「文件共享」方式，请把完整的 game 文件夹（约 6.9GB）'
              '通过 文件App / Finder 文件共享 拷入本 App 的 Documents 目录。',
              style: TextStyle(fontSize: 12.5, color: Colors.white70, height: 1.6),
            ),
            const SizedBox(height: 10),
            const SelectableText(
              '如果你曾经「先装全资源包、再用精简包覆盖安装」，那这次失败是预期的：\n'
              '  覆盖安装会整体替换 App 包，包内的 game/ 会随旧包一起消失。\n'
              '正确做法：\n'
              '  1. 重新装回全资源包；\n'
              '  2. 游戏能正常进入后，点顶部出现的「迁移到 Documents」提示（只做一次，约 6.9GB）；\n'
              '  3. 之后再用精简包覆盖安装就不会丢资源了（存档也一直保留）。',
              style: TextStyle(fontSize: 12.5, color: Colors.white70, height: 1.7),
            ),
            const SizedBox(height: 14),
            Container(
              width: double.infinity,
              padding: const EdgeInsets.all(12),
              decoration: BoxDecoration(
                color: Colors.white10,
                borderRadius: BorderRadius.circular(8),
              ),
              // 用 SelectableText 方便连电脑时直接复制路径去排查。
              child: SelectableText(
                message,
                style: const TextStyle(
                  fontSize: 11.5,
                  height: 1.5,
                  fontFamily: 'Menlo',
                  color: Colors.white,
                ),
              ),
            ),
          ],
        ),
      ),
    );
  }
}

class _NoticeBanner extends StatelessWidget {
  const _NoticeBanner({required this.text, this.onTap});

  final String text;

  /// 非空时整条提示可点击（用于「迁移内置资源」这类可操作提示）。
  final VoidCallback? onTap;

  @override
  Widget build(BuildContext context) {
    final banner = Container(
      constraints: const BoxConstraints(maxWidth: 560),
      margin: const EdgeInsets.symmetric(horizontal: 16),
      padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 8),
      decoration: BoxDecoration(
        color: Colors.black.withValues(alpha: onTap == null ? 0.78 : 0.9),
        borderRadius: BorderRadius.circular(999),
        border: onTap == null
            ? null
            : Border.all(color: Colors.white24, width: 1),
      ),
      child: Text(
        text,
        textAlign: TextAlign.center,
        style: const TextStyle(fontSize: 12, color: Colors.white, height: 1.4),
      ),
    );
    if (onTap == null) return banner;
    return GestureDetector(onTap: onTap, child: banner);
  }
}

/// 资源迁移进度页。
///
/// 刻意把「支持续跑」写出来：6.9GB 的拷贝在手机上要几分钟，
/// 玩家中途切后台或被系统回收都很正常，得让他们知道点取消不会白干。
class _ProvisioningScreen extends StatelessWidget {
  const _ProvisioningScreen({required this.progress, required this.onCancel});

  final ProvisionProgress? progress;
  final VoidCallback onCancel;

  @override
  Widget build(BuildContext context) {
    final current = progress;
    return Center(
      child: ConstrainedBox(
        constraints: const BoxConstraints(maxWidth: 480),
        child: Padding(
          padding: const EdgeInsets.symmetric(horizontal: 24),
          child: Column(
            mainAxisSize: MainAxisSize.min,
            children: [
              const Text(
                '正在把内置资源迁移到 Documents…',
                style: TextStyle(fontSize: 15, fontWeight: FontWeight.w600),
              ),
              const SizedBox(height: 10),
              const Text(
                '这一步只需做一次。完成后就能用小体积更新包覆盖安装，'
                '资源与存档都会保留。\n'
                '中途取消不会白干：已复制的部分会保留，再点一次接着跑。',
                textAlign: TextAlign.center,
                style: TextStyle(fontSize: 11.5, color: Colors.white70, height: 1.7),
              ),
              const SizedBox(height: 20),
              LinearProgressIndicator(
                value: current?.fraction,
                minHeight: 6,
                backgroundColor: Colors.white12,
              ),
              const SizedBox(height: 10),
              Text(
                current == null
                    ? '正在统计文件…'
                    : '${current.copiedFiles}/${current.totalFiles} 个文件 · '
                        '${ProvisionProgress.humanBytes(current.copiedBytes)} / '
                        '${ProvisionProgress.humanBytes(current.totalBytes)}',
                style: const TextStyle(fontSize: 12, color: Colors.white70),
              ),
              const SizedBox(height: 20),
              OutlinedButton(
                onPressed: onCancel,
                child: const Text('取消（保留已复制部分）'),
              ),
            ],
          ),
        ),
      ),
    );
  }
}
