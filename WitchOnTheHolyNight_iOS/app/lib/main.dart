// WitchOnTheHolyNight iOS · 单游戏运行壳
//
// 作者：Qoder（AI 协作），需求方：ciscohe
// 变更：初版 —— 一个游戏、一条生命周期、一份可带走的日志。
//
// 设计取舍（都为了「真机上出问题能自己查」）
// ----------------------------------------
//   1. **资源目录找不到时不做静默兜底**，而是把「找过的每一处 + 各自缺了什么」
//      逐条列在屏幕上。真机上最常见的情况就是把 lite 包装好却忘了拷资源。
//   2. **面板常驻但不碍事**：右上角一个半透明入口，点开有引擎状态、帧通路、
//      日志尾部、以及「复制完整日志 / 重新加载 / 迁移资源」。
//      出问题时你不用连电脑就能把日志发出来。
//   3. **full 包给一次性迁移入口**：在还装着内置资源的包时把它拷进 Documents，
//      之后才能安全地换 lite 包（覆盖安装会整体替换 App 包，包内资源会消失）。
//   4. **横屏锁定 + 隐藏状态栏**：VN 是横向画面，竖屏会拉伸，旋转会触发重排。

import 'dart:async';
import 'dart:io';

import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import 'package:path_provider/path_provider.dart';

import 'debug_log.dart';
import 'engine_controller.dart';
import 'game_root.dart';

/// 构建戳：由 tools/build_app.sh 经 `DART_DEFINES`（base64）注入，
/// 形如 `<git短哈希>-<yymmddHHMM>`。裸 `flutter build` / 不走脚本的
/// 构建得到 'dev'，不影响功能。
const String _kWonBuildStamp =
    String.fromEnvironment('WON_BUILD_STAMP', defaultValue: 'dev');

Future<void> main() async {
  WidgetsFlutterBinding.ensureInitialized();

  // 横屏 + 沉浸式：先做，避免启动瞬间出现竖屏重排
  await SystemChrome.setPreferredOrientations([
    DeviceOrientation.landscapeLeft,
    DeviceOrientation.landscapeRight,
  ]);
  await SystemChrome.setEnabledSystemUIMode(SystemUiMode.immersiveSticky);

  // 日志落 Documents：LiveContainer 下同样适用，且 Files App 里能看到
  String documentsPath = '';
  try {
    final docs = await getApplicationDocumentsDirectory();
    documentsPath = docs.path;
    await DLog.init(directory: documentsPath, minLevel: DLogLevel.debug);
  } catch (err) {
    // 日志系统本身起不来也要让 App 跑（这里只能打到 stdout）
    debugPrint('DLog 初始化失败：$err');
  }

  runApp(WitchApp(documentsPath: documentsPath));
}

class WitchApp extends StatelessWidget {
  const WitchApp({super.key, required this.documentsPath});

  final String documentsPath;

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      title: '魔法使之夜',
      debugShowCheckedModeBanner: false,
      theme: ThemeData(
        colorScheme: ColorScheme.fromSeed(
          seedColor: const Color(0xFF2A2B4A),
          brightness: Brightness.dark,
        ),
        fontFamily: 'Hiragino Sans',
      ),
      home: GameShell(documentsPath: documentsPath),
    );
  }
}

class GameShell extends StatefulWidget {
  const GameShell({super.key, required this.documentsPath});

  final String documentsPath;

  @override
  State<GameShell> createState() => _GameShellState();
}

class _GameShellState extends State<GameShell> with WidgetsBindingObserver {
  // 注意：不能写成字段初始化器 —— `widget` 在初始化器里不可访问（Dart 规则）。
  late final EngineController _engine;

  GameRoot? _root;
  bool _panelOpen = false;
  // 多指手势支持：按 pointer 记录各自状态（按钮按各自按下时刻记，
  // 不再共享 _currentButton —— 之前指 2 落地会覆盖指 1 的按钮位，
  // 抬起时就把错误的按钮号发给了引擎）。
  // 引擎的 tTVPMouseButton：mbLeft=0 / mbRight=1 / mbMiddle=2。
  final Map<int, _PointerTrack> _pointers = <int, _PointerTrack>{};
  bool _twoFingerGesture = false;
  bool _ctrlHeld = false;
  // 单指左键 down 的“延迟判定窗”：手指落地不立刻发左键，等
  // _kTapDecideWindow 内看有没有第二指 —— 实测教训（真机日志）：
  // 指 1 先落地就把左键 down 发给引擎，指 2 落地再补右键 →
  // 系统菜单/设置界面里**两次真左键先落在手指底下的按钮上**
  // （存档槽/开关被误点），随后右键菜单才到 —— “想开菜单却先点了别的”。
  static const Duration _kTapDecideWindow = Duration(milliseconds: 100);
  Timer? _pendingLeftDownTimer;
  bool _booting = true;
  String _bootNote = '正在定位游戏资源…';
  String _migrateNote = '';
  double _migrateProgress = 0;
  // 画面填充档（0 信箱 / 1 铺满 / 2 拉伸）—— 引擎侧是唯一事实源，
  // 这里只是按钮显示用镜像；重启后回到引擎默认 0。
  int _fillMode = 0;

  @override
  void initState() {
    super.initState();
    _engine = EngineController(
      // 把前几帧导出到 Documents/frames/：真机/无人值守时没有截图权限、或根本没有
      // 可见窗口（iOS/LiveContainer）时，这是**唯一能看到“画出了什么”的途径**。
      frameDumpDir: '${widget.documentsPath}${Platform.pathSeparator}frames',
    );
    WidgetsBinding.instance.addObserver(this);
    _engine.addListener(_onEngineChanged);
    // 首帧之后再启动：需要拿到真实控件尺寸来告诉引擎逻辑分辨率
    WidgetsBinding.instance.addPostFrameCallback((_) => unawaited(_boot()));
  }

  @override
  void dispose() {
    WidgetsBinding.instance.removeObserver(this);
    _engine.removeListener(_onEngineChanged);
    unawaited(_engine.stop());
    super.dispose();
  }

  @override
  void didChangeAppLifecycleState(AppLifecycleState state) {
    // LiveContainer 里切后台会被挂起，恢复时引擎的 tick 必须续上，
    // 否则回来是「画面不动」而不是黑屏，很容易误判成资源问题。
    DLog.i('shell', '生命周期=$state');
    if (state == AppLifecycleState.resumed && _engine.startupSucceeded) {
      unawaited(_engine.resume());
    } else if (state == AppLifecycleState.paused && _engine.startupSucceeded) {
      unawaited(_engine.pause());
    }
  }

  void _onEngineChanged() {
    if (mounted) setState(() {});
  }

  Future<void> _boot() async {
    // 先把需要 context 的东西取完再做异步 —— 否则就是
    // 「BuildContext across async gaps」，而这里的 size 又正好是启动引擎的入参。
    final media = MediaQuery.of(context);
    final viewSize = Size(
      media.size.width * media.devicePixelRatio,
      media.size.height * media.devicePixelRatio,
    );
    DLog.i('shell', '启动流程开始（Documents=${widget.documentsPath}）');
    // 构建戳（P1-2）：build_app.sh 用 DART_DEFINES 注入「<git短哈希>-<时间>」。
    // 日志第一屏就能确认跑的是哪批代码 —— 「是不是新包」不再靠猜。
    DLog.i('shell', 'BUILD=$_kWonBuildStamp');
    // 先记「引擎库到底在不在」这个**一阶信号**。
    // 实测教训：资源缺失时我们会提前返回，导致整份日志里从来没有 FFI 状态 ——
    // 真机上就无法区分「只是没放资源」与「引擎静态库没链进来」。
    DLog.i(
      'shell',
      '引擎 FFI 可用=${_engine.isFfiAvailable}'
          '${_engine.isFfiAvailable ? '' : '，原因=${_engine.ffiInitializationError}'}',
    );
    // 注意：`Size` 直接插值会打成 `Instance of 'Size'`（实测踩到）—— 尺寸是排查
    // 坐标偏移的关键信息，必须打成可读的宽x高（并取整，避免 1600.0x900.0 这种噪声）。
    DLog.i('shell', '控件逻辑尺寸=${media.size.width.round()}x${media.size.height.round()} '
        'dpr=${media.devicePixelRatio} '
        '→ 引擎像素尺寸=${viewSize.width.round()}x${viewSize.height.round()}');
    final bundlePath = _bundlePath();
    DLog.i('shell', 'Bundle 路径=$bundlePath');

    final root = await GameRootResolver.resolve(
      bundlePath: bundlePath,
      documentsPath: widget.documentsPath,
    );
    if (!mounted) return;
    setState(() {
      _root = root;
      _bootNote = root.describe();
    });

    if (!root.found) {
      DLog.e('shell', '资源未找到，进入失败页');
      setState(() => _booting = false);
      return;
    }

    // 缓存目录：引擎展开归档等用途，放 Caches 不占备份体积
    String cachePath = widget.documentsPath;
    try {
      cachePath = (await getApplicationSupportDirectory()).path;
    } catch (err) {
      DLog.w('shell', '取 ApplicationSupport 失败，cache 退回 Documents：$err');
    }

    setState(() => _bootNote = '正在启动引擎…');
    // 关键一步（实测血泪）：引擎的 AutoMountXP3 只挂载**工程目录父目录**里的 xp3，
    // 而自然放法是「一个文件夹装所有 xp3」。prepareEngineRoot 会在必要时建一个
    // 符号链接垫片（不搬 1 GiB 文件），并把应当交给引擎的目录返回回来。
    final engineRootPath = await GameRootResolver.prepareEngineRoot(
      rootPath: root.path!,
      stagingParent: cachePath,
    );
    if (!mounted) return;
    final ok = await _engine.start(
      root: root,
      engineRootPath: engineRootPath,
      documentsPath: widget.documentsPath,
      cachePath: cachePath,
      viewSize: viewSize,
    );
    if (!mounted) return;
    setState(() {
      _booting = false;
      _bootNote = ok ? '运行中' : '引擎启动失败';
    });
  }

  /// LiveContainer 会虚拟化 Bundle.main，所以这里能拿到包内路径。
  String _bundlePath() {
    final executable = Platform.resolvedExecutable;
    final marker = '.app/';
    final index = executable.indexOf(marker);
    if (index > 0) return executable.substring(0, index + marker.length - 1);
    return Directory.current.path;
  }

  Future<void> _migrate() async {
    final root = _root;
    if (root == null || root.path == null) return;
    setState(() {
      _migrateNote = '迁移中…';
      _migrateProgress = 0;
    });
    final ok = await GameMigrator.migrate(
      from: root.path!,
      documentsPath: widget.documentsPath,
      onProgress: (path, progress) {
        if (!mounted) return;
        setState(() {
          _migrateProgress = progress;
          _migrateNote = '迁移中 ${(progress * 100).toStringAsFixed(0)}%  $path';
        });
      },
    );
    if (!mounted) return;
    setState(() {
      _migrateNote = ok
          ? '迁移完成且逐文件校验通过 —— 现在可以安全换精简包了'
          : '迁移未完成（可重跑续传，见日志）';
      _migrateProgress = 1;
    });
  }

  /// 「重新加载」—— 在同一个进程里**做不到**，这里只能把原因说清楚。
  ///
  /// 实测结论（引擎源码 bridge/engine_api/src/engine_api.cpp）：全局标志
  /// g_runtime_started_once 只在启动时置 true，engine_destroy() **不复位**它，
  /// 于是第二次 engine_open_game_async 直接返回 NOT_SUPPORTED：
  ///   "runtime restart is not supported yet; restart process to open another game"
  ///
  /// 危害：以前这里会真的走 stop→start，结果是「打开返回非 0 → 等启动状态 30 秒超时 →
  /// 报『引擎启动失败』」—— 而真因（不支持同进程重开）只在前一行日志里。
  /// 无人值守/真机排查时这是一种典型的错诊。所以改成直接告知 + 留日志。
  Future<void> _reload() async {
    DLog.e('shell', '引擎不支持同进程重开游戏（runtime restart is not supported）—— '
        '必须彻底退出 App 后重新打开（LiveContainer 里从后台任务列表划掉再进），'
        '或直接重装/重导 IPA');
    if (!mounted) return;
    setState(() {
      _booting = false;
      _migrateNote = '本引擎不支持同进程重开：请彻底退出 App（后台任务列表划掉）后重新打开';
      _panelOpen = true;
    });
  }

  // ---- UI ----------------------------------------------------------------

  @override
  Widget build(BuildContext context) {
    final root = _root;
    final textureId = _engine.textureId;

    return Scaffold(
      backgroundColor: Colors.black,
      body: Stack(
        children: [
          Positioned.fill(child: _buildStage(textureId)),
          // exitgame 落定页：引擎主动终止后盖在最上层（此时 textureId 已 null，
          // 不加 engineTerminated 条件的话会先闪一下红色失败页再被盖住）。
          if (_engine.engineTerminated)
            Positioned.fill(child: _buildExitedPage()),
          if (!_booting && textureId == null && !_engine.isExiting)
            Positioned.fill(child: _buildFailurePage(root)),
          if (_booting) Positioned.fill(child: _buildBootingPage()),
          Positioned(top: 8, right: 8, child: _buildPanelEntry()),
          // 面板：宽度按屏幕自适应（手机上 420 太宽会把主页面文字挤住），
          // 并且用 SafeArea 避开底部手势条/刘海 —— 实测在手机横屏上面板底部按钮
          // （发送返回键 / 打开 trace）会被手势条遮住。
          if (_panelOpen)
            Positioned(
              top: 44,
              right: 8,
              bottom: 8,
              width: (MediaQuery.of(context).size.width - 24).clamp(260.0, 420.0),
              child: SafeArea(top: false, left: false, child: _buildPanel(root)),
            ),
        ],
      ),
    );
  }

  Widget _buildStage(int? textureId) {
    if (textureId == null) return const SizedBox.expand();
    return LayoutBuilder(
      builder: (context, constraints) {
        final size = Size(constraints.maxWidth, constraints.maxHeight);
        return Listener(
          behavior: HitTestBehavior.opaque,
          // 手势方案（手游化，对齐 Kirikiroid2）：
          //   单指轻点 = 左键（推进剧情）
          //   双指轻点 = 右键（KiriKiri 右键 = 系统菜单：存档/读档/设置）
          //   三指按住 = Ctrl 快进（全部松开即停）
          onPointerDown: (event) {
            // 触控板/鼠标的真右键：Flutter 用 buttons 位标记（不是多指），
            // 若不看它就会被当成左键 —— 这正是“右键没反应”的原因。
            // 0x02 = kSecondaryMouseButton（用数值以免引入额外 import）。
            final button = (event.buttons & 0x02) != 0 ? 1 : 0;
            _pointers[event.pointer] =
                _PointerTrack(event.localPosition, button);
            final count = _pointers.length;
            if (count == 1) {
              // 单指：不立即发左键 down，挂一个判定窗 —— 窗口内第二指落地就
              // 改判为双指手势（右键）。代价：单指点击延迟 ≤100ms（VN 可接受）。
              _pendingLeftDownTimer?.cancel();
              _pendingLeftDownTimer = Timer(_kTapDecideWindow, () {
                final track = _pointers[event.pointer];
                // 期间若已抬起/变双指，则不发 down（双指的右键在 up 时统一发）。
                if (track == null || track.downSent || _pointers.length != 1) {
                  return;
                }
                track.downSent = true;
                unawaited(_engine.pointerDown(track.pos, size,
                    button: track.button));
              });
            } else if (count == 2) {
              // 第二指落地 → 双指手势：掐掉尚在等待的左键 down。
              // 若指 1 的 down 已发出（落地间隔 > 判定窗），本次不再叠右键 ——
              // “慢两指”按单指点击算，防止既点又弹菜单。
              _pendingLeftDownTimer?.cancel();
              _twoFingerGesture =
                  !_pointers.values.any((track) => track.downSent);
            } else {
              // ≥3 指：三指手势（Ctrl 快进）。取消判定窗、不当作双指右键
              // （实测教训：三指抬起若补发右键，快进就永远只是“弹菜单”）。
              _pendingLeftDownTimer?.cancel();
              _twoFingerGesture = false;
              if (!_ctrlHeld) {
                _ctrlHeld = true;
                unawaited(_engine.sendCtrl(true));
              }
            }
          },
          onPointerMove: (event) {
            final track = _pointers[event.pointer];
            if (track != null) {
              track.pos = event.localPosition;
            }
            // 悬停（鼠标未按下、无 track）与已发 down 的指针照常转发；
            // 多指手势成员与判定窗内的 move 不转发（防把悬停/拖动喂给引擎）。
            if (track == null || track.downSent) {
              unawaited(_engine.pointerMove(event.localPosition, size));
            }
          },
          onPointerUp: (event) {
            final track = _pointers.remove(event.pointer);
            _pendingLeftDownTimer?.cancel();
            if (track != null && track.downSent) {
              // ★ 只有真发过 down 的指针才补 up（按钮用该指针按下时记下的值）。
              unawaited(_engine.pointerUp(event.localPosition, size,
                  button: track.button));
            } else if (track != null &&
                _pointers.isEmpty &&
                !_twoFingerGesture) {
              // 判定窗内就抬起的快速单指轻点：down 还没发出去，这里把
              // down+up 压缩成一次完整点击补发 —— 否则 <100ms 的快点击
              // 会被整个吞掉（事件入引擎队列处理，压缩发送仍是完整点击）。
              unawaited(_engine.pointerDown(track.pos, size,
                  button: track.button));
              unawaited(_engine.pointerUp(event.localPosition, size,
                  button: track.button));
            }
            if (_pointers.isEmpty) {
              // 三指：全部手都松开才松 Ctrl（原来写成 <3 就松，抬走一指就停快进）。
              if (_ctrlHeld) {
                _ctrlHeld = false;
                unawaited(_engine.sendCtrl(false));
              }
              // 双指轻点：等全部手抬起后再发右键（按下时没发任何键）。
              if (_twoFingerGesture) {
                _twoFingerGesture = false;
                unawaited(
                    _engine.sendRightClick(event.localPosition, size));
              }
            }
          },
          onPointerCancel: (event) {
            final track = _pointers.remove(event.pointer);
            _pendingLeftDownTimer?.cancel();
            // ★ 原来 cancel 不补 up → 引擎里左键永远处于按下态，
            //   之后所有点击都表现异常（审查 P2，实测可复现的隐患）。
            if (track != null && track.downSent) {
              unawaited(_engine.pointerUp(track.pos, size,
                  button: track.button));
            }
            if (_pointers.isEmpty) {
              if (_ctrlHeld) {
                _ctrlHeld = false;
                unawaited(_engine.sendCtrl(false));
              }
              _twoFingerGesture = false;
            }
          },
          child: FittedBox(
            fit: BoxFit.contain,
            child: SizedBox(
              // ★ 必须用**出帧尺寸**（frameWidth/Height），不能用输入空间尺寸：
              //   本作会在不同画面/画质间切换出帧尺寸（2096x1179 ⇄ 2048x1024），
              //   而输入空间启动时就锁死了。若用输入空间尺寸当显示框，2048x1024 的
              //   纹理会被拉进 2096x1179 的框里 → 宽高比不符 → “画面突然放大”。
              width: _engine.frameWidth.toDouble(),
              height: _engine.frameHeight.toDouble(),
              child: Texture(textureId: textureId),
            ),
          ),
        );
      },
    );
  }

  Widget _buildBootingPage() {
    return Container(
      color: Colors.black,
      alignment: Alignment.center,
      child: Column(
        mainAxisSize: MainAxisSize.min,
        children: [
          const CircularProgressIndicator(),
          const SizedBox(height: 16),
          Text(_bootNote, style: const TextStyle(color: Colors.white70)),
        ],
      ),
    );
  }

  /// 失败页：把「找过哪些路径、各处缺什么」原样列出来 —— 这是不连电脑也能自查的关键。
  Widget _buildFailurePage(GameRoot? root) {
    final searched = root?.searched ?? const <String>[];
    return Container(
      color: const Color(0xFF14060A),
      padding: const EdgeInsets.all(24),
      child: SingleChildScrollView(
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            const Text('游戏资源未就绪', style: TextStyle(color: Colors.redAccent, fontSize: 22)),
            const SizedBox(height: 8),
            Text('引擎状态：${_engine.status}', style: const TextStyle(color: Colors.white70)),
            Text('FFI 可用：${_engine.isFfiAvailable}'
                '${_engine.isFfiAvailable ? '' : '  (${_engine.ffiInitializationError})'}',
                style: const TextStyle(color: Colors.white70)),
            const SizedBox(height: 16),
            const Text('已搜索的位置：', style: TextStyle(color: Colors.white, fontWeight: FontWeight.bold)),
            for (final path in searched)
              Padding(
                padding: const EdgeInsets.only(top: 2),
                child: Text('· $path', style: const TextStyle(color: Colors.white54, fontSize: 12)),
              ),
            const SizedBox(height: 16),
            const Text('缺失详情：', style: TextStyle(color: Colors.white, fontWeight: FontWeight.bold)),
            for (final item in (root?.missing ?? const <String>[]))
              Padding(
                padding: const EdgeInsets.only(top: 2),
                child: Text('· $item', style: const TextStyle(color: Colors.orangeAccent, fontSize: 12)),
              ),
            const SizedBox(height: 16),
            const Text(
              '把资源放到 Documents/game/ 即可（8 个 .xp3 与 patch.tjs、xp3filter.tjs、plugin/ 同级）。\n'
              'Files App → 我的 iPhone → 本应用 → 直接拖入 game 文件夹。',
              style: TextStyle(color: Colors.white70, fontSize: 13),
            ),
            const SizedBox(height: 12),
            Row(
              children: [
                FilledButton(onPressed: _reload, child: const Text('重开说明（需重启 App）')),
                const SizedBox(width: 12),
                FilledButton(
                  onPressed: () => setState(() => _panelOpen = true),
                  child: const Text('查看日志'),
                ),
              ],
            ),
          ],
        ),
      ),
    );
  }

  /// exitgame 落定页：引擎已干净拆卸，进程还活着，等用户收尾。
  /// 保留日志尾部（用户要看「退出前引擎最后在干嘛」）+ 三个动作：
  /// 退出游戏 / 重启游戏 / 复制完整日志。
  Widget _buildExitedPage() {
    final logTail = DLog.tail(60).join('\n');
    return Container(
      color: const Color(0xFF0B0D14),
      padding: const EdgeInsets.all(20),
      child: SafeArea(
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            const Text('游戏已退出',
                style: TextStyle(color: Colors.white, fontSize: 22, fontWeight: FontWeight.bold)),
            const SizedBox(height: 6),
            Text('引擎已正常停止（${_engine.status}）。进程仍在，等待收尾动作：',
                style: const TextStyle(color: Colors.white70, fontSize: 13)),
            const SizedBox(height: 12),
            Expanded(
              child: Container(
                width: double.infinity,
                padding: const EdgeInsets.all(10),
                decoration: BoxDecoration(
                  color: Colors.black.withValues(alpha: 0.5),
                  borderRadius: BorderRadius.circular(6),
                  border: Border.all(color: Colors.white12),
                ),
                child: SingleChildScrollView(
                  child: SelectableText(
                    logTail.isEmpty ? '（无日志）' : logTail,
                    style: const TextStyle(
                        color: Colors.white54, fontSize: 10, fontFamily: 'Menlo'),
                  ),
                ),
              ),
            ),
            const SizedBox(height: 12),
            Row(
              children: [
                FilledButton.icon(
                  onPressed: _engine.exitNow,
                  icon: const Icon(Icons.power_settings_new, size: 18),
                  label: const Text('退出游戏'),
                ),
                const SizedBox(width: 12),
                FilledButton.tonalIcon(
                  onPressed: () => unawaited(_engine.restartApp()),
                  icon: const Icon(Icons.restart_alt, size: 18),
                  label: const Text('重启游戏'),
                ),
                const SizedBox(width: 12),
                OutlinedButton.icon(
                  onPressed: () async {
                    await Clipboard.setData(
                        ClipboardData(text: await DLog.readAll()));
                    if (!mounted) return;
                    ScaffoldMessenger.of(context).showSnackBar(
                      const SnackBar(content: Text('完整日志已复制')),
                    );
                  },
                  icon: const Icon(Icons.copy_all, size: 18),
                  label: const Text('复制日志'),
                ),
              ],
            ),
          ],
        ),
      ),
    );
  }

  Widget _buildPanelEntry() {
    return Material(
      color: Colors.white10,
      borderRadius: BorderRadius.circular(6),
      child: InkWell(
        onTap: () => setState(() => _panelOpen = !_panelOpen),
        child: const Padding(
          padding: EdgeInsets.symmetric(horizontal: 10, vertical: 6),
          child: Icon(Icons.tune, size: 18, color: Colors.white70),
        ),
      ),
    );
  }

  Widget _buildPanel(GameRoot? root) {
    final lines = DLog.tail(160);
    final root2 = root;
    final canMigrate = root2 != null && root2.path != null && GameMigrator.shouldOffer(root2, widget.documentsPath);
    return Material(
      color: Colors.black.withValues(alpha: 0.88),
      borderRadius: BorderRadius.circular(8),
      child: Padding(
        padding: const EdgeInsets.all(12),
        // 整个面板可滚动：按钮/日志再长也不会被屏幕边缘切掉。
        // （位置仍靠右，左侧的失败页 debug 信息不被挡住。）
        child: SingleChildScrollView(
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
            Row(
              children: [
                const Expanded(
                  child: Text('魔法使之夜 · 运行面板',
                      style: TextStyle(color: Colors.white, fontWeight: FontWeight.bold)),
                ),
                IconButton(
                  tooltip: '关闭',
                  onPressed: () => setState(() => _panelOpen = false),
                  icon: const Icon(Icons.close, size: 18, color: Colors.white54),
                ),
              ],
            ),
            _kv('状态', _engine.status),
            _kv('资源', root2?.describe() ?? '(未解析)'),
            _kv('帧通路', _engine.framePath.name),
            _kv('分辨率', '${_engine.surfaceWidth} x ${_engine.surfaceHeight}'),
            _kv('后端/渲染器', '${_engine.backend} / ${_engine.rendererInfo}'),
            _kv('日志级别', DLog.instance.minLevel.name),
            // 资源体检：一行看尽布局/大小写/可读性（详日志见 Documents 下的日志文件）
            _kv('资源体检', _resourceSelfCheck(root2?.path)),
            if (_migrateNote.isNotEmpty) ...[
              const SizedBox(height: 4),
              Text(_migrateNote, style: const TextStyle(color: Colors.lightGreenAccent, fontSize: 11)),
              if (_migrateProgress > 0 && _migrateProgress < 1)
                LinearProgressIndicator(value: _migrateProgress),
            ],
            const SizedBox(height: 8),
            Wrap(
              spacing: 8,
              runSpacing: 8,
              children: [
                FilledButton.tonal(onPressed: _reload, child: const Text('重开说明')),
                FilledButton.tonal(
                  onPressed: () async {
                    await Clipboard.setData(ClipboardData(text: await DLog.readAll()));
                    if (mounted) setState(() => _migrateNote = '完整日志已复制到剪贴板');
                  },
                  child: const Text('复制完整日志'),
                ),
                FilledButton.tonal(
                  onPressed: () => unawaited(_engine.pumpEngineLogs()),
                  child: const Text('刷新引擎日志'),
                ),
                FilledButton.tonal(
                  onPressed: () => unawaited(_engine.sendBack()),
                  child: const Text('发送返回键'),
                ),
                // [patch 0022] 画面填充：信箱（默认，留黑边）→ 铺满（等比放大裁
                // 顶部，保住贴底的文本框）→ 拉伸（诊断用不保比）。
                // 仅 IOSurface 零拷贝通路生效；CPU 回读路点了无变化。
                FilledButton.tonal(
                  onPressed: () async {
                    final next = (_fillMode + 1) % 3;
                    await _engine.setFillMode(next);
                    if (mounted) setState(() => _fillMode = next);
                  },
                  child: Text(const [
                    '填充：信箱',
                    '填充：铺满',
                    '填充：拉伸',
                  ][_fillMode]),
                ),
                FilledButton.tonal(
                  onPressed: () {
                    DLog.setMinLevel(
                      DLog.instance.minLevel == DLogLevel.trace ? DLogLevel.debug : DLogLevel.trace,
                    );
                    setState(() {});
                  },
                  child: Text(DLog.instance.minLevel == DLogLevel.trace ? '关闭 trace' : '打开 trace'),
                ),
                if (canMigrate)
                  FilledButton.tonal(onPressed: _migrate, child: const Text('迁移资源到 Documents')),
              ],
            ),
            const SizedBox(height: 8),
            const Text('日志尾部（完整内容见 Documents 下的日志文件）',
                style: TextStyle(color: Colors.white54, fontSize: 11)),
            const SizedBox(height: 4),
            // ★ 固定高度而不是 Expanded（实测教训）：面板外层套了 SafeArea 后，
            // Expanded 会被底部手势条的 padding 挤压，面板整体变矮、按钮被切。
            // 改成固定高度的日志框，再让**整个面板**可滚动，就不会再出现“被遮住”。
            SizedBox(
              height: 190,
              child: Container(
                width: double.infinity,
                padding: const EdgeInsets.all(6),
                decoration: BoxDecoration(
                  color: Colors.black45,
                  borderRadius: BorderRadius.circular(4),
                ),
                child: SingleChildScrollView(
                  reverse: true,
                  child: Text(
                    lines.join('\n'),
                    style: const TextStyle(color: Colors.white70, fontSize: 10, fontFamily: 'Menlo'),
                  ),
                ),
              ),
            ),
          ],
          ),
        ),
      ),
    );
  }

  // ───────────────────────────────────────────────────────────────────────────
  // 资源自检（一次把话说清楚）
  // 真机排查反复卡在“到底是布局错、大小写错、还是沙箱不让读”，于是把三者
  // 一次查清：目录里**实际存在**的文件名（看得出真实大小写）、每个预期文件
  // 是否存在、能否读取。结果同时写日志 + 显示在面板里。
  // 作者：Qoder（AI 协作）；变更：初版（应“一次性全上”的要求）。
  // ───────────────────────────────────────────────────────────────────────────
  static const List<String> _expectedArchives = [
    'data.xp3', 'bg.xp3', 'fg.xp3', 'bgm.xp3', 'rule.xp3', 'sound.xp3',
    'image.xp3', '启动游戏.xp3',
  ];
  static const List<String> _expectedLoose = ['patch.tjs', 'xp3filter.tjs'];

  String _resourceSelfCheck(String? rootPath) {
    if (rootPath == null || rootPath.isEmpty) return '未解析到资源目录';
    final dir = Directory(rootPath);
    if (!dir.existsSync()) return '资源目录不存在：$rootPath';

    final buf = StringBuffer();
    // 1) 目录里实际有什么（看真实大小写）
    try {
      final names = dir.listSync().map((e) => e.path.split('/').last).toList()..sort();
      buf.write('目录内容(${names.length})：${names.join(', ')}');
    } catch (e) {
      buf.write('列目录失败：$e');
    }
    // 2) 同级目录里实际有什么（引擎找 xp3 的地方）
    try {
      final parent = dir.parent;
      final xp3s = parent
          .listSync()
          .map((e) => e.path.split('/').last)
          .where((n) => n.toLowerCase().endsWith('.xp3'))
          .toList()
        ..sort();
      buf.write('；同级 xp3(${xp3s.length})：${xp3s.join(', ')}');
    } catch (e) {
      buf.write('；列同级失败：$e');
    }
    // 3) 逐个体检：存在 / 可读（用 RandomAccessFile 真实读 1 字节）
    final missing = <String>[];
    final unreadable = <String>[];
    for (final n in [..._expectedArchives]) {
      final f = File('${dir.parent.path}/$n');
      if (!f.existsSync()) {
        missing.add(n);
        continue;
      }
      try {
        final raf = f.openSync();
        raf.readSync(1);
        raf.closeSync();
      } catch (_) {
        unreadable.add(n);
      }
    }
    var looseMissing = <String>[];
    for (final n in _expectedLoose) {
      final f = File('$rootPath/$n');
      if (!f.existsSync()) {
        // 引擎只要求 xp3filter.tjs 落在工程目录，patch.tjs 常在归档里
        looseMissing.add(n);
        continue;
      }
      try {
        final raf = f.openSync();
        raf.readSync(1);
        raf.closeSync();
      } catch (_) {
        unreadable.add(n);
      }
    }
    buf.write('；缺失 xp3：${missing.isEmpty ? '无' : missing.join(',')}');
    buf.write('；不可读：${unreadable.isEmpty ? '无' : unreadable.join(',')}');
    if (looseMissing.isNotEmpty) buf.write('；工程目录缺：${looseMissing.join(',')}');
    return buf.toString();
  }

  Widget _kv(String key, String value) {
    return Padding(
      padding: const EdgeInsets.only(bottom: 2),
      child: Row(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          SizedBox(
            width: 78,
            child: Text(key, style: const TextStyle(color: Colors.white54, fontSize: 11)),
          ),
          Expanded(
            // maxLines + 省略号：实测「资源」那一行是完整沙箱路径，不限制行数时
            // 会把面板其它内容顶出去（手机上尤其明显）。完整路径仍在日志里，
            // 这里只做展示；长按可选可复制。
            child: SelectableText(
              value,
              maxLines: 4,
              style: const TextStyle(color: Colors.white, fontSize: 11),
            ),
          ),
        ],
      ),
    );
  }
}

/// 单个触点/指针的追踪状态（多指手势判定用）。
///
/// 为什么需要它：原实现只有「当前共享按钮 + 指针集合」，指 2 落地会覆盖
/// 指 1 的按钮位、cancel 不补 up（左键永远按下）、双指还会先发 1~2 次真左键 ——
/// 三者在真机上都复现过。现在每个指针带自己的按钮与 downSent 标记。
class _PointerTrack {
  _PointerTrack(this.pos, this.button);

  /// 最近一次已知位置（down 时位置；move 时更新）。
  Offset pos;

  /// 按下时刻解析出的按钮（mbLeft=0 / mbRight=1）。
  final int button;

  /// 左键 down 是否真的已经发给引擎（判定窗内还没发的不算）。
  bool downSent = false;
}
