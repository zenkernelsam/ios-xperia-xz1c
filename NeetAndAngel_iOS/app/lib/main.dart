import 'dart:async';
// 只为启动自检里的 HttpClient（本工程仅构建 iOS，无 Web 目标，可安全引入）
import 'dart:io';

import 'package:flutter/foundation.dart';
import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import 'package:flutter_inappwebview/flutter_inappwebview.dart';

import 'game_root.dart';
import 'local_server.dart';
import 'resource_provisioner.dart';

/// 首选监听端口，固定为 8123。
///
/// localStorage 按 origin 隔离，而 origin 含端口号；端口固定才能让
/// 「存档 / 读档」跨启动可见（交接文档 §7.4 / §11 的头号坑）。
const int kPreferredPort = 8123;

Future<void> main() async {
  WidgetsFlutterBinding.ensureInitialized();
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

  @override
  void initState() {
    super.initState();
    WidgetsBinding.instance.addObserver(this);
    unawaited(_boot());
  }

  @override
  void dispose() {
    WidgetsBinding.instance.removeObserver(this);
    _noticeTimer?.cancel();
    // 服务端随组件生命周期销毁，避免热重启后端口残留被占用。
    unawaited(_server?.stop());
    super.dispose();
  }

  @override
  void didChangeAppLifecycleState(AppLifecycleState state) {
    // 从后台回来时探活一次监听：iOS/LiveContainer 会静默回收空闲的
    // loopback 套接字，不探活的话表现是「回前台后所有资源都读不到」。
    if (state == AppLifecycleState.resumed) {
      unawaited(_server?.onAppResumed());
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
      // 先确保上一个实例已释放，否则重试时 8123 会「被自己占用」而退化端口。
      await _server?.stop();
      server = LocalServer(root.directory, logger: debugPrint);
      final port = await server.start(preferredPort: kPreferredPort);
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

      debugPrint('[NeetAndAngel] 资源根目录 : $root');
      debugPrint('[NeetAndAngel] 本地服务   : http://127.0.0.1:$port');
      debugPrint('[NeetAndAngel] 存档 origin: http://127.0.0.1:$port（须跨启动稳定）');
      debugPrint('[NeetAndAngel] 启动自检   : index.html 可正常获取');

      setState(() {
        _server = server;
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
      debugPrint('[NeetAndAngel] 启动失败: $error\n$stackTrace');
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
  Future<void> _startProvisioning() async {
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
      // 重新解析一遍：这次应当命中 Documents。
      await _boot();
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
              _Stage.ready => _buildWebView(_server!.port),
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
    return InAppWebView(
      initialUrlRequest: URLRequest(
        url: WebUri('http://127.0.0.1:$port/index.html'),
      ),
      initialSettings: InAppWebViewSettings(
        javaScriptEnabled: true,
        // localStorage 存档必需（Config.tjs 的 configSave 已改为 webstorage）。
        domStorageEnabled: true,
        // 下面两条缺一不可，否则 BGM / 语音 / 过场视频会被 iOS
        // 的自动播放策略拦下，表现是画面正常但完全没有声音。
        mediaPlaybackRequiresUserGesture: false,
        allowsInlineMediaPlayback: true,
        useShouldOverrideUrlLoading: true,
        supportZoom: false,
        verticalScrollBarEnabled: false,
        horizontalScrollBarEnabled: false,
        disableContextMenu: true,
        // iOS 16.4+ 可让 Safari「开发 → [设备] → 页面」直接连上控制台。
        isInspectable: true,
      ),
      onLoadStop: (controller, url) {
        debugPrint('[NeetAndAngel] 页面加载完成: $url');
      },
      onConsoleMessage: (controller, message) {
        // 保留 JS 控制台输出：很多「没声音/黑屏」的线索只在 JS 侧。
        if (kDebugMode) {
          debugPrint('[web/${message.messageLevel}] ${message.message}');
        }
      },
      onReceivedError: (controller, request, error) {
        debugPrint('[NeetAndAngel] 请求失败 ${request.url} :: ${error.description}');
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
        debugPrint(
          '[NeetAndAngel] HTTP ${errorResponse.statusCode} ${request.url}',
        );
      },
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
