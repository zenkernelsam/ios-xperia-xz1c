// WitchOnTheHolyNight iOS · 引擎控制器
//
// 作者：Qoder（AI 协作），需求方：ciscohe
// 变更：初版 —— 把 KrKr2 引擎的 C API 包成「一个游戏、一条生命周期」。
//
// 这一层存在的意义：**把不可见的失败变成可读的日志**。
// 本作在 iOS 上的失败模式几乎全是静默的（黑屏 / 白屏 / 方框字 / 画面不动），
// 所以这里每个阶段都成对记录「即将做什么 → 结果如何 → 失败时引擎自述的原因」，
// 并且把引擎自己的启动日志（`engineDrainStartupLogs`）逐行并进同一份日志文件。
//
// 关于帧呈现的两条通路（这是 iOS 侧最关键的工程分歧）
// ------------------------------------------------
//   A. **IOSurface 零拷贝**：插件创建 IOSurface，引擎直接渲染进去，Flutter 侧
//      用 `notifyFrameAvailable` 触发上屏。开销最低。
//   B. **CPU 回读**：`engineReadFrameRgba()` 把整帧读到 Dart，再
//      `updateTextureRgba()` 交给 Flutter。1080p RGBA 每帧约 8 MB，
//      60fps 就是 ~480 MB/s 的内存搬运，能跑但很重。
//
// 实测依据（决定了默认顺序）：引擎 C API 的注释写着
//   `engine_set_render_target_iosurface` —— "Platform: macOS only"，
// 且 `engine_api.cpp:1906` 会回 "IOSurface render target is only supported on macOS"。
// 所以 iOS 上 A 通路**当前未实现**：这里会先试 A，**失败就明确记一条日志并
// 自动降级到 B**，并且在二者切换时打印原因 —— 这条日志就是后续决定
// 「要不要给 iOS 补 IOSurface 通路」的依据。

import 'dart:async';
import 'dart:ffi';
import 'dart:io';
import 'dart:ui' as ui;

import 'package:ffi/ffi.dart';

import 'package:flutter/foundation.dart';
import 'package:flutter/services.dart';
import 'package:flutter_engine_bridge/flutter_engine_bridge.dart';

import 'debug_log.dart';
import 'engine_bridge_like.dart';
import 'frame_dump.dart';
import 'game_root.dart';

enum FramePath {
  /// 尚未确定
  unknown,

  /// IOSurface 零拷贝
  iosurface,

  /// CPU 回读
  cpuReadback,

  /// 两条都不通（引擎没起来或插件不可用）
  unavailable,
}

class EngineController extends ChangeNotifier {
  /// [bridge] 可注入：生产默认直接用插件；单测传一个假实现，
  /// 从而能验证「启动顺序」与「帧通路降级」这两段原本只能上真机才知道的逻辑。
  /// [frameWatchdogTimeout] 同样可注入：真实默认 60 秒，测里改成几十毫秒。
  /// 为什么是 60 秒而不是更短：本作资源 1.04 GiB，启动成功后第一次真正绘制
  /// 可能还要几十秒，过短的阈值会在「一切正常」时打出一条像黑屏的 ERROR。
  EngineController({
    EngineBridgeLike? bridge,
    this.frameWatchdogTimeout = const Duration(seconds: 60),
    this.frameDumpDir,
    this.frameDumpLimit = 8,
  }) : _bridge = bridge ?? PluginEngineBridgeAdapter() {
    // [0026] macOS 关窗→NSApplication terminate 直接 exit()，
    // 静态析构碾过存活引擎线程 → abort 循环关不掉。
    // AppDelegate 先拦下 terminate（terminateLater），经 channel 请求
    // 这里跑完 stop() 再 engineForceExit → _exit 内核退出。
    try {
      const MethodChannel('flutter_engine_bridge').setMethodCallHandler(
        (call) async {
          if (call.method == 'requestShutdown') {
            DLog.i('engine', '收到宿主退出请求——停引擎后 _exit');
            await _shutdownThenForceExit();
          }
          return null;
        },
      );
    } on Object {
      // 单测环境没有 WidgetsFlutterBinding：channel 注册不了就跳过，
      // 宿主关闭路径本来也只存在于真机 App。
    }
  }

  final EngineBridgeLike _bridge;

  /// 启动成功后在多长时间内没看到新帧就报错（见 _startFrameWatchdog）。
  final Duration frameWatchdogTimeout;

  /// 把前几帧导出成图片的目录（null = 不导出）。
  ///
  /// 为什么要导出：**「画面到底画出了什么」是真机上最难拿到的东西** ——
  /// 没有屏幕录制权限、没可见窗口（iOS/LiveContainer）时就彻底瞎了。
  /// 帧数据本来就经过我们手里（CPU 回读），写成文件只多几十行、零依赖。
  final String? frameDumpDir;

  /// 最多导出几帧（避免把 Documents 写爆）。默认 8：首帧 2 张 + 之后每 5 秒 1 张。
  final int frameDumpLimit;
  int _frameDumpCount = 0;

  int? _textureId;
  int _surfaceWidth = 1280;
  int _surfaceHeight = 720;
  /// 本会话的 Documents 目录（start 时记录）：stop() 里镜像引擎日志用。
  String? _documentsPath;
  // 尺寸稳定性判定：新尺寸需连续出现若干帧才采纳，避免「逐帧振荡」导致
  // 纹理反复重建 + 坐标基准翻转（真机日志实测：2096x1179 ⇄ 2048x1024 来回跳）。
  int _pendingWidth = 0;
  int _pendingHeight = 0;
  int _pendingSizeFrames = 0;
  /// 连续「出帧尺寸 ≠ 已采纳尺寸」的 tick 数：超过 _unstableAdoptTicks 仍不
  /// 稳定就强制采纳当前尺寸，防止引擎病态交替出尺寸时画面永久冻结。
  int _unstableSizeTicks = 0;
  /// 上一次**真正上屏**的帧序号：用于跳过“引擎没出新帧”的空转（省下 8MB/帧）。
  int _lastRenderedSerial = -1;
  // [0023] fire-and-forget 上屏：已发出未回执的 textureFrameAvailable 数。
  // 若平台线程被合成器/GPU 拖死，这里会持续上涨并在日志里留痕。
  int _pendingNotifies = 0;
  /// 是否已经把“输入坐标空间”同步给引擎。
  ///
  /// ★ 只能做一次（真机实测教训）：游戏自己会改分辨率，若每帧都“跟随出帧尺寸
  ///   回设 engine_set_surface_size”，就会形成正反馈——回设→引擎重画→出帧再变
  ///   （差 1 像素）→又回设……尺寸持续漂移（日志：1820→1818→1816→…每 130ms 一次），
  ///   表现就是花屏 + 卡死。所以只对齐一次，之后只跟随出帧更新纹理。
  bool _inputSpaceSynced = false;
  /// 出帧/纹理尺寸（只影响显示），与“输入空间”分离（见 _tick 内注释）。
  int _frameWidth = 0;
  int _frameHeight = 0;
  /// 已采纳的出帧尺寸（“当前正常档”）：新尺寸需连续 8 帧才换档。
  /// 与 _frameWidth（= 最近实际上屏帧的几何，过渡帧可能还未稳定）不同 ——
  /// 显示框跟随实际上屏内容，而采纳判定用这个**粘滞值**，防止逐帧振荡反复采纳。
  /// 1.0.50 修正前这里错用了 _surfaceWidth（锁定的输入空间）做基准，导致
  /// “出帧 ≠ 输入空间”的场景每 8 帧误判换档、无限重建纹理（真机日志实证）。
  int _adoptedFrameWidth = 0;
  int _adoptedFrameHeight = 0;
  FramePath _framePath = FramePath.unknown;
  Timer? _tickTimer;
  bool _tickInFlight = false;
  int _tickCount = 0;
  int? _lastFrameSerial;
  bool _started = false;
  bool _startupSucceeded = false;
  String _status = '未启动';
  String _rendererInfo = '';
  String _backend = '';

  /// 「画面是不是活的」相关状态。
  ///
  /// 为什么需要（无人值守场景的关键）：审查验收要看“中文出字”，而那一项必须靠像素
  /// （截图）。在没有截图的场合下，日志里能拿到的最强信号就是「第一帧何时出现」
  /// 与「长时间没帧」——前者证明渲染真的跑起来了，后者把「引擎起来了但黑屏」与
  /// 「一切正常」区分开。
  bool _firstFrameLogged = false;
  Timer? _frameWatchdog;
  DateTime? _startedAt;

  /// 会话代际号。
  ///
  /// stop()/start() 只能取消「还没触发」的定时器，**取消不了已经在途的 _tick()**；
  /// 它在 await 之后会继续跑，可能：把新会话的 tick 计数加错、把旧引擎的帧记成
  /// 新会话的首帧（而首帧日志正是验收物证）。所以每个 await 之后都比一次代际号。
  int _session = 0;

  /// tick 连续异常次数：瞬时异常（纹理上传偶发失败等）不该让画面永久静止。
  int _consecutiveTickFailures = 0;

  /// 不可信的出帧尺寸次数（<320x240 的过渡态）——只前几次告警，避免刷屏。
  int _implausibleFrames = 0;

  int? get textureId => _textureId;
  FramePath get framePath => _framePath;
  String get status => _status;
  String get rendererInfo => _rendererInfo;
  String get backend => _backend;
  bool get startupSucceeded => _startupSucceeded;
  int get surfaceWidth => _surfaceWidth;
  int get surfaceHeight => _surfaceHeight;
  /// 出帧/纹理尺寸（显示用）。与 [surfaceWidth]/[surfaceHeight]（引擎输入空间）
  /// 是**两回事**：游戏会在不同画面/画质之间切换出帧尺寸（真机日志：
  /// 2096x1179 ⇄ 2048x1024），而输入空间是启动时锁定的一次性值。
  /// 显示框必须用这里的尺寸，否则宽高比不匹配会被拉伸（实测表现为“画面突然放大”）。
  int get frameWidth => _frameWidth > 0 ? _frameWidth : _surfaceWidth;
  int get frameHeight => _frameHeight > 0 ? _frameHeight : _surfaceHeight;
  bool get isFfiAvailable => _bridge.isFfiAvailable;
  String get ffiInitializationError => _bridge.ffiInitializationError;

  void _setStatus(String value) {
    _status = value;
    notifyListeners();
  }

  // ---- 生命周期 ----------------------------------------------------------

  /// 启动引擎并打开游戏。任何一步失败都留下可读日志，不会静默。
  ///
  /// [engineRootPath] 可选：**实际交给引擎**的目录。它可能与 [root] 的路径不同 ——
  /// 引擎只挂载「工程目录的父目录」里的 xp3（见 game_root.dart 的
  /// prepareEngineRoot），所以那里可能返回一个符号链接垫片路径。
  Future<bool> start({
    required GameRoot root,
    required String documentsPath,
    required String cachePath,
    required ui.Size viewSize,
    String? engineRootPath,
    int fps = 60,
  }) async {
    if (_started) {
      DLog.w('engine', '已经在运行，忽略重复的 start()');
      return _startupSucceeded;
    }
    _started = true;
    _startedAt = DateTime.now();
    _session++;
    // 重置会话级状态：否则重载后第二次不会再报「首帧」（而重载后首帧没出现恰恰最需要
    // 看到）；_tickInFlight 不复位则新会话头几次回调会被直接 return 掉；
    // _lastFrameSerial 不复位会把上一会话的帧号打到新会话的首帧日志里。
    _firstFrameLogged = false;
    _tickCount = 0;
    _tickInFlight = false;
    _lastFrameSerial = null;
    _consecutiveTickFailures = 0;
    _implausibleFrames = 0;

    // 0) FFI 是否可用：不可用时几乎都是构建期没把引擎静态库链进 App
    DLog.i('engine', 'FFI 可用=${_bridge.isFfiAvailable} '
        '初始化错误="${_bridge.ffiInitializationError}"');
    if (!_bridge.isFfiAvailable) {
      _framePath = FramePath.unavailable;
      _setStatus('引擎不可用（FFI 未初始化）');
      DLog.e('engine', '引擎 FFI 不可用，后续步骤无法继续。'
          '常见原因：引擎静态库未链接进 App（见 tools/build_engine.sh）');
      return false;
    }

    try {
      // ★ 引擎运行期日志（$HOME/Documents/engine-runtime.log）写在
      //   LiveContainer 根 Documents，不在这个嵌套 Documents 里，用户找不到；
      //   且文件 sink 每次启动 truncate —— 上一会话（= 上次卡死/闪退现场）的
      //   内容会在本次启动被清掉。所以在 engine_create **之前**把它镜像到
      //   本目录，随 debug 日志一起被取回。
      _documentsPath = documentsPath;
      _mirrorEngineRuntimeLog(documentsPath);

      final apiVersion = await _bridge.engineRuntimeApiVersion();
      _backend = await _bridge.getBackendDescription();
      _rendererInfo = _bridge.engineGetRendererInfo();
      DLog.i('engine', 'API 版本=0x${apiVersion.toRadixString(16)} '
          '后端="$_backend" 渲染器="$_rendererInfo"');

      // 1) 创建引擎。可写目录必须是 Documents —— 包内是只读的，
      //    存档/临时展开都会写在这里。
      final createResult = await _bridge.engineCreate(
        writablePath: documentsPath,
        cachePath: cachePath,
      );
      DLog.i('engine', 'engine_create 返回=$createResult '
          '${createResult == 0 ? "OK" : _lastErrorSuffix()}');

      // 2) 设定逻辑分辨率（引擎按这个尺寸合成画面；输入坐标也用它换算）
      _surfaceWidth = viewSize.width.round().clamp(1, 8192);
      _surfaceHeight = viewSize.height.round().clamp(1, 8192);
      // 采纳基准同步初始化：这样“首次稳定 ≠ 初始请求尺寸”才会触发
      // 一次性输入空间同步（沿用既有语义），而启动期的同尺寸帧不会误采纳。
      _adoptedFrameWidth = _surfaceWidth;
      _adoptedFrameHeight = _surfaceHeight;
      _pendingWidth = 0;
      _pendingHeight = 0;
      _pendingSizeFrames = 0;
      _frameWidth = 0;
      _frameHeight = 0;
      final sizeResult = await _bridge.engineSetSurfaceSize(
        width: _surfaceWidth,
        height: _surfaceHeight,
      );
      DLog.i('engine', 'engine_set_surface_size($_surfaceWidth, $_surfaceHeight) '
          '返回=$sizeResult');

      // 3) 打开游戏目录：KiriKiri 会自动读取同级的 data.xp3 与包外
      //    patch.tjs / xp3filter.tjs，所以这里传**目录**而不是某个 xp3。
      //    注意：这里用 engineRootPath（如果有）—— 它可能是符号链接垫片，
      //    因为引擎只扫工程目录的**父目录**里的 xp3。
      final enginePath = engineRootPath ?? root.path!;
      if (enginePath != root.path) {
        DLog.i('engine', '交给引擎的目录与资源目录不同（符号链接垫片）：$enginePath');
      }
      final openResult = await _bridge.engineOpenGameAsync(enginePath);
      DLog.i('engine', 'engine_open_game_async("$enginePath") 返回=$openResult '
          '${openResult == 0 ? "OK" : _lastErrorSuffix()}');
      await _drainEngineLogs('open');

      // 4) 等启动状态收敛，并持续把引擎日志搬进来
      _startupSucceeded = await _awaitStartup();
      if (!_startupSucceeded) {
        _framePath = FramePath.unavailable;
        _setStatus('引擎启动失败');
        DLog.e('engine', '启动未成功，已放弃创建渲染面。'
            '请对照上面的引擎日志定位（脚本报错 / 资源缺失 / 滤镜异常）');
        return false;
      }

      // 5) 建立渲染面 + 起 tick 循环
      await _setupPresentation();
      _startTickLoop(fps);
      _setStatus('运行中（${_framePath.name}）');
      DLog.i('engine', '启动完成：帧通路=${_framePath.name} '
          '纹理=${_textureId ?? "(无)"} 分辨率=${_surfaceWidth}x$_surfaceHeight');
      return true;
    } catch (err, stack) {
      _framePath = FramePath.unavailable;
      _setStatus('启动异常');
      DLog.e('engine', '启动过程抛出异常', err, stack);
      return false;
    }
  }

  /// 轮询启动状态直到 succeeded / failed / 超时。
  Future<bool> _awaitStartup({Duration timeout = const Duration(seconds: 30)}) async {
    final deadline = DateTime.now().add(timeout);
    while (DateTime.now().isBefore(deadline)) {
      final state = await _bridge.engineGetStartupState();
      await _drainEngineLogs('startup');
      switch (state) {
        case kEngineStartupStateSucceeded:
          DLog.i('engine', '启动状态=成功');
          return true;
        case kEngineStartupStateFailed:
          DLog.e('engine', '启动状态=失败${_lastErrorSuffix()}');
          return false;
        case kEngineStartupStateRunning:
        case kEngineStartupStateIdle:
        default:
          await Future<void>.delayed(const Duration(milliseconds: 200));
      }
    }
    DLog.e('engine', '等待启动状态超时（${timeout.inSeconds}s）'
        '—— 引擎可能卡在资源加载，见上面的引擎日志');
    return false;
  }

  /// 建立渲染面：先试 IOSurface（零拷贝），失败则明确降级到 CPU 回读。
  Future<void> _setupPresentation() async {
    // 通路 A：IOSurface
    //
    // orphanTextureId：用于「已经创建成功、但后续没走通」的纹理。
    // 审查发现的真缺陷：字段不全分支与 attach 抛异常分支都没回收，而它们创建的纹理
    // 从不被 _textureId 引用，stop() 也不会扫到 → 每次 start 泄漏一个平台纹理。
    int? orphanTextureId;
    try {
      final surface = await _bridge.createIOSurfaceTexture(
        width: _surfaceWidth,
        height: _surfaceHeight,
      );
      if (surface != null) {
        final textureId = surface['textureId'] as int?;
        final iosurfaceId = surface['ioSurfaceID'] as int?;
        orphanTextureId = textureId;
        if (textureId != null && iosurfaceId != null) {
          final attach = await _bridge.engineSetRenderTargetIOSurface(
            iosurfaceId: iosurfaceId,
            width: _surfaceWidth,
            height: _surfaceHeight,
          );
          if (attach == 0) {
            _textureId = textureId;
            orphanTextureId = null;   // 归入正式引用，不再算孤儿
            _framePath = FramePath.iosurface;
            DLog.i('engine', '帧通路=I OSURFACE 零拷贝 纹理=$textureId '
                'IOSurfaceID=$iosurfaceId');
            notifyListeners();
            return;
          }
          DLog.w('engine', 'engine_set_render_target_iosurface 返回=$attach'
              '${_lastErrorSuffix()} —— 降级到 CPU 回读');
        } else {
          DLog.w('engine', 'createIOSurfaceTexture 返回字段不全：$surface');
        }
      } else {
        DLog.w('engine', 'createIOSurfaceTexture 返回 null —— 降级到 CPU 回读');
      }
    } catch (err) {
      DLog.w('engine', 'IOSurface 通路不可用（$err）—— 降级到 CPU 回读');
    }

    // 降级前先把孤儿纹理还回去（包括字段不全与抛异常两种路径）
    if (orphanTextureId != null) {
      try {
        await _bridge.disposeIOSurfaceTexture(textureId: orphanTextureId);
        DLog.i('engine', '已回收降级时遗留的 IOSurface 纹理=$orphanTextureId');
      } catch (err) {
        DLog.w('engine', '回收遗留 IOSurface 纹理失败（$err）—— 仅影响内存占用');
      }
      orphanTextureId = null;
    }

    // 通路 B：CPU 回读
    final textureId = await _bridge.createTexture(
      width: _surfaceWidth,
      height: _surfaceHeight,
    );
    if (textureId == null) {
      _framePath = FramePath.unavailable;
      DLog.e('engine', 'createTexture 也失败，画面无处可放：'
          '${_bridge.ffiInitializationError}');
      return;
    }
    _textureId = textureId;
    _framePath = FramePath.cpuReadback;
    DLog.i('engine', '帧通路=CPU 回读 纹理=$textureId '
        '（提醒：iOS 上零拷贝通路当前未实现，见 engine_api.cpp "macOS only"）');
    notifyListeners();
  }

  void _startTickLoop(int fps) {
    final interval = Duration(microseconds: (1000000 / fps).round());
    DLog.i('engine', '启动 tick 循环：${fps}fps 间隔=${interval.inMicroseconds}us');
    _tickTimer?.cancel();
    _tickTimer = Timer.periodic(interval, (_) => unawaited(_tick()));
    _startFrameWatchdog();
  }

  /// 首帧看门狗：启动成功后一段时间内没帧，就明确报出来。
  ///
  /// 实测含义：在真机上，「引擎启动成功」与「画面真的出来了」是两件事 ——
  /// 脚本报错、纹理没建、渲染面尺寸不对都会导致前者成立、后者不成立，
  /// 而表现都是静态的黑屏。这条日志把它变成可判断的。
  ///
  /// [forceReport] 为 true 时即使已经出现过首帧也照报 —— 用于 tick 停摆后追踪
  /// 「画面不再更新」（此时首帧早就出现过，普通判据会直接 return）。
  void _startFrameWatchdog({bool forceReport = false}) {
    _frameWatchdog?.cancel();
    _frameWatchdog = Timer(frameWatchdogTimeout, () {
      // [patch 0023] 首帧之后 watchdog 也要报：运行中「帧停摆」就是冻结判据。
      // 区分法：本日志若持续静默 + runtime 日志 [won-hb] 的 tick 还在涨
      // ⇒ Dart isolate 死了（平台线程 MethodChannel 卡死所致）；
      // tick 也停 ⇒ 引擎侧停 → 再看 [won-hang]。
      if (_firstFrameLogged && !forceReport) {
        DLog.e('engine', '运行中 ${frameWatchdogTimeout.inSeconds}s 无新帧上屏 '
            '（tick=$_tickCount 通路=${_framePath.name}）—— 画面冻结判据触发');
        return;
      }
      DLog.e('engine', '自看门狗武装起 ${frameWatchdogTimeout.inSeconds} 秒内没有新帧 '
          '（tick=$_tickCount 通路=${_framePath.name}）—— '
          '若是刚启动/正在加载资源，这属于正常；若长时间如此则是黑屏/没在渲染，'
          '请对照上面的引擎日志与 [won-font] 字体日志');
    });
  }

  /// 第一次成功把帧交出去时记一条 —— 这是「渲染真的跑起来了」的里程碑。
  void _noteFirstFrame(String how) {
    if (_firstFrameLogged) return;
    _firstFrameLogged = true;
    _frameWatchdog?.cancel();
    final elapsed = _startedAt == null
        ? 0
        : DateTime.now().difference(_startedAt!).inMilliseconds;
    DLog.i('engine', '【首帧】第 $_tickCount 次 tick / 启动后 ${elapsed}ms 首次上屏 '
        '（方式=$how 通路=${_framePath.name} '
        '分辨率=${_surfaceWidth}x$_surfaceHeight 帧号=$_lastFrameSerial）');
  }

  Future<void> _tick() async {
    // 引擎调用是异步的：上一帧还没回来就跳过，避免积压把内存打爆
    if (_tickInFlight) return;
    _tickInFlight = true;
    final session = _session;   // 捕获本次会话：stop()/start() 之后在途的 tick 不再影响新会话
    try {
      final deltaMs = (1000 / 60).round();
      final tickResult = await _bridge.engineTick(deltaMs: deltaMs);
      if (session != _session) return;
      _tickCount++;
      _consecutiveTickFailures = 0;
      if (tickResult != 0) {
        final lastErr = _bridge.engineGetLastError();
        // [patch 0022] 游戏内点 exitgame → TVPTerminated → tick 恒返 -2。
        // 原实现只会继续空转 + 每 120 tick 刷一条 warn，游戏死在
        // 「画面冻住、BGM 还在响」的状态直到用户强杀。识别到终止就
        // 干净收尾并退出进程（LiveContainer 里即回到启动器）。
        if (lastErr.contains('terminated')) {
          unawaited(_terminateAndExit());
          return;
        }
        if (_tickCount % 120 == 0) {
          DLog.w('engine', 'engine_tick 返回=$tickResult（引擎自述：$lastErr）');
        }
      }
      await _presentFrame(session);
      if (session != _session) return;
      if (_tickCount % 600 == 0) await _logPeriodicStats();
      // 每 ~2s 把引擎侧运行日志（环形队列里攒的 [won-trace]/[won-modal] 等）
      // 搬进本日志 —— 卡死时主线程跑不到这，但它保住非卡死期的引擎侧证据，
      // 不再让「运行期引擎日志」只在内存里蒸发。
      if (_tickCount % 120 == 0) await _drainEngineLogs('runtime');
    } catch (err, stack) {
      if (session != _session) return;
      _consecutiveTickFailures++;
      if (_consecutiveTickFailures <= 5) {
        // 瞬时异常不该让画面永久静止：先重试（长跑数小时很常见）
        DLog.w('engine', 'tick 第 $_consecutiveTickFailures 次异常，继续重试', err, stack);
      } else {
        DLog.e('engine', 'tick 连续 $_consecutiveTickFailures 次异常，已停止循环 —— '
            '画面将不再更新，请据此判断是否需要重启 App', err, stack);
        _tickTimer?.cancel();
        // 再武装一次看门狗并强制上报：让「停摆」这件事在后续日志里继续可见
        _startFrameWatchdog(forceReport: true);
      }
    } finally {
      _tickInFlight = false;
    }
  }

  Future<void> _presentFrame(int session) async {
    switch (_framePath) {
      case FramePath.iosurface:
        // [patch 0023] 上屏链两个 await 都计时：notifyFrameAvailable 走
        // MethodChannel → 平台线程 → textureFrameAvailable；平台线程若被
        // 合成器拖死，这里会永远不返回 → _tickInFlight 卡死 = 真机实证过的
        // 「画面冻结+BGM还在响」模式。>300ms 即留痕。
        var t0 = DateTime.now();
        final hasNewFrame = await _bridge.engineGetFrameRenderedFlag();
        if (session != _session) return;
        if (hasNewFrame && _textureId != null) {
          // [0023] fire-and-forget：textureFrameAvailable 语义上只是
          // 「给纹理打了个脏标记」，回执只是送达确认。旧代码每帧 await 它，
          // 平台线程一旦被合成器/GPU 拖死，_tickInFlight 永久为真 → 整个
          // tick 循环假死（真机实证的「画面冻结+BGM还在响」）。改为发出即走，
          // 回执只用于测耗时/积压告警；积压 >60 说明送达链已堵。
          t0 = DateTime.now();
          _pendingNotifies++;
          if (_pendingNotifies == 60 || _pendingNotifies % 300 == 0) {
            DLog.w('engine', 'notifyFrameAvailable 积压=$_pendingNotifies '
                '（tick=$_tickCount）—— 平台线程不回执，上屏链已堵');
          }
          unawaited(_bridge
              .notifyFrameAvailable(textureId: _textureId!)
              .then((_) {
            _pendingNotifies--;
            final ms = DateTime.now().difference(t0).inMilliseconds;
            if (ms > 300) {
              DLog.w('engine', 'notifyFrameAvailable 耗时 ${ms}ms '
                  '（tick=$_tickCount）—— 平台线程被拖住');
            }
            // 回执到达才算这一帧真的交出去了：在这里重武装看门狗，
            // 连回执都不来时 5s 内 debug 日志会留下「无新帧」。
            _noteFirstFrame('notifyFrameAvailable');
            _startFrameWatchdog();
          }).catchError((Object e) {
            _pendingNotifies--;
            DLog.w('engine', 'notifyFrameAvailable 回执异常: $e');
          }));
        }
      case FramePath.cpuReadback:
        final desc = await _bridge.engineGetFrameDesc();
        if (desc != null) {
          _lastFrameSerial = desc.frameSerial;
          // 只采纳「可信」的尺寸变化。
          // 实测（关机后自动恢复那次）：引擎短暂报过 24x24，而我们把 24x24 当真了，
          // 于是尺寸在 24x24 与 1600x900 之间反复横跳，还会把垃圾帧传上去。
          // 游戏正常分辨率不可能小于 320x240，所以小于它就当作过渡态：本帧直接跳过。
          final plausible = desc.width >= 320 && desc.height >= 240;
          if (!plausible) {
            if (_implausibleFrames < 3) {
              _implausibleFrames++;
              DLog.w('engine', '引擎出帧尺寸不可信（${desc.width}x${desc.height}，'
                  '小于 320x240）—— 本帧跳过（本会话第 $_implausibleFrames 次）');
            }
            return;
          }
          // 引擎可能按自己的逻辑分辨率出帧，这里以它为准修正坐标换算基准。
          //
          // ★ 关键（真机日志实测）：引擎会在两种尺寸间**逐帧振荡**
          //   （2096x1179 ⇄ 2048x1024，见日志“已采纳并重建纹理”刷屏），
          //   若每帧都采纳，坐标基准就会每帧翻转 → 点击落到隔壁按钮。
          //   所以要求新尺寸**连续出现 _sizeStableNeeded 帧**才采纳。
          //
          // ★★ 1.0.50 修正（真机日志实证）：稳定判定的基准必须是**已采纳的
          //   出帧尺寸**（_adoptedFrameWidth/Height），绝不是 _surfaceWidth/
          //   _surfaceHeight（锁定的输入空间）。旧写法拿输入空间当基准：锁定后
          //   （2096x1179）凡是出帧 ≠ 输入空间的场景（本作常态 1024x576、
          //   2048x1024…）会每 8 帧误判“尺寸变了”→ 重建纹理 + 丢一帧，
          //   ~128ms 一次无限循环 —— 真机日志同一尺寸“采纳并重建纹理”17 连击 /
          //   10 连击，是周期卡帧 + 花屏窗口 + CVPixelBuffer 内存颠簸的直接来源。
          const sizeStableNeeded = 8;
          // 病态兜底：引擎若长期在不同尺寸间交替（各自都凑不满 8 连帧），
          // 不上屏会让画面永久冻结；超时就强制采纳当前尺寸。
          const unstableAdoptTicks = 90;
          if (desc.width != _adoptedFrameWidth ||
              desc.height != _adoptedFrameHeight) {
            _unstableSizeTicks++;
            if (_pendingWidth == desc.width && _pendingHeight == desc.height) {
              _pendingSizeFrames++;
            } else {
              _pendingWidth = desc.width;
              _pendingHeight = desc.height;
              _pendingSizeFrames = 1;
            }
            // ★ 1.0.52 修正（真机日志实证）：过渡期 pending 帧绝不上屏。
            //   旧写法在攒满 8 帧之前会照常把过渡尺寸帧传上去并把 _frameWidth
            //   同步过去——单指点对话时引擎短暂出 1120x672 又弹回 2096x1179
            //   （日志 20:53:31 实测 ~265ms），显示框跟着变 → 用户看到的就是
            //   「画面突然放大变形一下再弹回」。改为：pending 期间保持上一帧
            //   显示（短暂定格 ~130ms），尺寸凑满 8 帧才一次切换到位。
            if (_pendingSizeFrames < sizeStableNeeded &&
                _unstableSizeTicks < unstableAdoptTicks) {
              return;
            }
            if (_unstableSizeTicks >= unstableAdoptTicks &&
                _pendingSizeFrames < sizeStableNeeded) {
              DLog.w('engine', '出帧尺寸长期不稳定（$_unstableSizeTicks tick），'
                  '强制采纳 ${desc.width}x${desc.height} 以避免画面冻结');
            }
            {
              DLog.i('engine', '引擎出帧尺寸稳定为 ${desc.width}x${desc.height} '
                  '（连续 $_pendingSizeFrames 帧）—— 采纳新出帧尺寸');
              _pendingSizeFrames = 0;
              _unstableSizeTicks = 0;
              final int frameW = desc.width;
              final int frameH = desc.height;
              // ★ 关键分离（审查 H1 + 真机日志实证）：
              //   · **输入空间**（engine_set_surface_size）只对齐一次，永不跟随出帧；
              //   · **映射基准**（_surfaceWidth/Height）跟随输入空间，不跟随出帧；
              //   · **显示框尺寸**（_frameWidth/Height）跟随出帧（只影响显示）。
              //   不再回设引擎尺寸 —— 本作会在多个尺寸档之间切换
              //   （2096x1179 ⇄ 1024x576 ⇄ 1120x672 ⇄ 1024x1024），回设会形成
              //   正反馈（回设→引擎重画→出帧再变→又回设 → 尺寸漂移 + 卡死）。
              if (!_inputSpaceSynced) {
                // ★ 只在这里写 _surfaceWidth/Height（输入空间基准）。
                //   审查指出：把它写成“输入空间锁定”后，下面若是又用 desc 覆盖它，
                //   两段换算的比例恒为 1（退化成一段）、点击会随出帧尺寸漂移。
                _surfaceWidth = frameW;
                _surfaceHeight = frameH;
                try {
                  final r = await _bridge.engineSetSurfaceSize(
                    width: _surfaceWidth,
                    height: _surfaceHeight,
                  );
                  _inputSpaceSynced = true;
                  DLog.i('engine', '已同步输入坐标空间（一次性，此后不再改）：'
                      'engine_set_surface_size($_surfaceWidth, $_surfaceHeight) → $r');
                } catch (err) {
                  DLog.w('engine', '同步输入坐标空间失败（$err）—— 点击可能偏移');
                }
              } else {
                DLog.i('engine', '出帧尺寸 ${frameW}x$frameH（仅更新显示框，'
                    '输入空间保持 ${_surfaceWidth}x$_surfaceHeight 不变）');
              }
              _adoptedFrameWidth = frameW;
              _adoptedFrameHeight = frameH;
              _frameWidth = frameW;
              _frameHeight = frameH;
              // ★ 纹理**不再重建**（P1-3）：原生 EngineHostTexture.updateFrame
              //   在 width/height 变化时会自己重建 CVPixelBuffer（iOS 侧已核实），
              //   Dart 侧 createTexture/disposeTexture 轮换纯属多余 —— 反而制造
              //   “旧纹理 id 仍被光栅线程引用就被 dispose”的花屏窗口与内存颠簸。
              notifyListeners();
              // ★ 采纳新尺寸后**跳过当帧**：切场景/改分辨率时，引擎刚换过表面，
              //   这一帧往往是“旧内容 + 新几何”或被清空过的缓冲，上屏就会一闪
              //   而过的花屏。丢一帧肉眼无感，但能消掉那次闪现。
              DLog.i('engine', '跳过尺寸切换当帧（避免花屏闪过）');
              return;
            }
          } else {
            // 回到已采纳尺寸：清掉 pending，免得“B 出现几帧→回 A→B 再来”
            // 这种交替把同一过渡尺寸分批凑满 8 帧造成误采纳。
            _pendingSizeFrames = 0;
            _unstableSizeTicks = 0;
          }
        }
        // 引擎没有出新帧时，不要做 8MB 的读回 + 上传。
        // 为什么关键：CPU 回读通路下每帧要搬 ~8MB，60fps 就是 ~480MB/s；
        // 在虚拟机里跑会直接把 I/O 与内存带宽吃满，表现为“多点几下就卡死”。
        // 而 VN 画面绝大多数时间是**静止**的（只在推进/菜单时才变），
        // 用引擎自己给的 frameSerial 判断即可，几乎零成本。
        if (desc != null && desc.frameSerial == _lastRenderedSerial) {
          return;
        }
        final rgba = await _bridge.engineReadFrameRgba();
        if (session != _session) return;
        if (rgba == null || rgba.isEmpty || _textureId == null) return;
        // ★ 上传几何必须来自**本帧自己的 desc**（审查指出）：
        //   之前用 _frameWidth/Height（= 上次采纳值），而尺寸要连续 8 帧才采纳，
        //   于是过渡期（最多 ~130ms）里二者不一致；再叠加 “>=” 这个宽松校验，
        //   就以错步长读取 → 斜切/彩条 = 你看到的“新对话花屏一闪”。
        if (desc == null || desc.width <= 0 || desc.height <= 0) return;
        final int upW = desc.width;
        final int upH = desc.height;
        final int rowBytes = desc.strideBytes > 0 ? desc.strideBytes : upW * 4;
        if (rgba.length < rowBytes * upH) {
          // 长度不够说明引擎还没真正出帧，属于正常过渡态
          return;
        }
        await _bridge.updateTextureRgba(
          textureId: _textureId!,
          rgba: rgba,
          width: upW,
          height: upH,
          rowBytes: rowBytes,
        );
        // 显示尺寸与上传同源：用刚上传的那份几何，保证框与纹理永远一致
        if (upW != _frameWidth || upH != _frameHeight) {
          _frameWidth = upW;
          _frameHeight = upH;
          notifyListeners();
        }
        _noteFirstFrame('updateTextureRgba');
        _startFrameWatchdog();   // [0023] 同 iosurface 路：上屏即重武装
        _lastRenderedSerial = desc.frameSerial;
        // 导出帧：首帧 + 之后每隔 ~5 秒各一张。
        // 为什么要间隔：实测只导前 3 帧会得到 3 张**全白** —— 启动后 2 秒内
        // 游戏还在白屏初始化，看不出任何东西。用 tick 号命名，便于对照时间线。
        final dumpDir = frameDumpDir;
        final shouldDump =
            _tickCount <= 2 || (_tickCount % 300 == 0);
        if (dumpDir != null && _frameDumpCount < frameDumpLimit && shouldDump) {
          _frameDumpCount++;
          final saved = dumpFrameBmp(
            rgba: rgba,
            // ★ 导出几何必须与上传同源（desc），否则会 RangeError（审查已复算：
            //   索引 9884738 与 2556x1179 + stride 8384 + 2096x1179 缓冲完全吻合）。
            width: upW,
            height: upH,
            rowBytes: rowBytes,
            directory: dumpDir,
            index: _tickCount,
          );
          if (saved != null) {
            DLog.i('engine', '已导出帧（tick=$_tickCount）→ $saved '
                '（${_surfaceWidth}x$_surfaceHeight；看中文是否出字就靠它）');
          }
        }
      case FramePath.unavailable:
      case FramePath.unknown:
        return;
    }
  }

  Future<void> _logPeriodicStats() async {
    final stats = await _bridge.engineGetMemoryStats();
    DLog.d('engine', 'tick=$_tickCount 帧号=$_lastFrameSerial '
        '通路=${_framePath.name} 内存=${stats?.selfUsedMb ?? "?"}MB '
        '图形缓存=${stats?.graphicCacheBytes ?? 0}B '
        'XP3段缓存=${stats?.xp3SegmentCacheBytes ?? 0}B');
  }

  /// 引擎侧运行期日志（spdlog 文件 sink，flush_on=trace）写在
  /// `$HOME/Documents/engine-runtime.log` —— 那是 LiveContainer 的**根**
  /// Documents，不在本 App 的嵌套 Documents 里，用户直接去 Files 里看不到。
  /// 且文件 sink 每次启动 truncate：上一会话（上次卡死/闪退现场）的内容会在
  /// 本次 engine_create 时被清掉。所以 start() 里先把它镜像到本目录
  /// （engine-runtime.prev.log），stop() 再镜像一次拿本会话全量。
  /// 日志行里会打印实时原件路径，用户也能直接去 LiveContainer 根 Documents 拿。
  void _mirrorEngineRuntimeLog(String documentsPath) {
    try {
      final home = Platform.environment['HOME'];
      if (home == null || home.isEmpty) {
        return; // 拿不到 HOME 就跳过 —— 引擎侧同样会因为没 HOME 而没写文件
      }
      final src = File('$home${Platform.pathSeparator}Documents'
          '${Platform.pathSeparator}engine-runtime.log');
      if (!src.existsSync()) return;
      final dst =
          '$documentsPath${Platform.pathSeparator}engine-runtime.prev.log';
      src.copySync(dst);
      DLog.i('engine', '已镜像引擎运行日志 → engine-runtime.prev.log '
          '（实时原件在 ${src.path}，卡死取证看这个）');
    } catch (err) {
      // 只是取证通道 —— 失败绝不能影响启动
      DLog.w('engine', '镜像 engine-runtime.log 失败：$err');
    }
  }

  /// 把引擎自己的启动日志逐行并进我们的日志（这是排查最有力的一手材料）。
  Future<void> _drainEngineLogs(String phase) async {
    try {
      final text = await _bridge.engineDrainStartupLogs();
      if (text.trim().isEmpty) return;
      DLog.block('engine:$phase', text);
    } catch (err) {
      DLog.w('engine', '读取引擎日志失败：$err');
    }
  }

  /// 主动拉一次引擎日志（面板里「刷新引擎日志」用）。
  Future<void> pumpEngineLogs() => _drainEngineLogs('manual');

  // ---- 输入 --------------------------------------------------------------

  /// 把控件内的坐标换算成引擎逻辑坐标（保持宽高比，居中留边）。
  ui.Offset _toEngineSpace(ui.Offset local, ui.Size widgetSize) {
    // 两段换算（审查导致的结构修正）：
    //   ① 屏幕坐标 →（扣除 letterbox）→ **出帧像素坐标**（画面上实际看到的像素）；
    //   ② 出帧像素 →（按比例）→ **引擎输入空间**（= 我们一次性同步的那个尺寸）。
    // 为什么必须两段：引擎的输入坐标系是我们请求的尺寸，而**画面/纹理**尺寸是引擎
    // 实际出帧的尺寸，两者会被游戏在不同场景弄成不同值（2096x1179 vs 1024x576 等）。
    final inFrame = mapToEngineSpace(
      local: local,
      widgetSize: widgetSize,
      surfaceWidth: _frameWidth > 0 ? _frameWidth : _surfaceWidth,
      surfaceHeight: _frameHeight > 0 ? _frameHeight : _surfaceHeight,
    );
    if (_frameWidth <= 0 || _frameHeight <= 0) return inFrame;
    final scaleX = _surfaceWidth / _frameWidth;
    final scaleY = _surfaceHeight / _frameHeight;
    return ui.Offset(inFrame.dx * scaleX, inFrame.dy * scaleY);
  }

  Future<void> pointerDown(ui.Offset local, ui.Size widgetSize,
      {int button = 0}) async {
    final point = _toEngineSpace(local, widgetSize);
    DLog.t('input', 'pointerDown 控件=$local → 引擎=(${point.dx.toStringAsFixed(1)},'
        '${point.dy.toStringAsFixed(1)}) button=$button');
    // 按钮值用引擎的 tTVPMouseButton：mbLeft=0 / mbRight=1 / mbMiddle=2。
    // 原来固定传 1（= 右键）→ 点击屏幕等于右键，KiriKiri 右键是系统菜单；
    // 现在默认 0（左键），触控板/鼠标的真右键由调用方传 1。
    await _bridge.engineSendInput(EngineInputEventData(
      type: kEngineInputEventPointerDown,
      x: point.dx,
      y: point.dy,
      button: button,
    ));
  }

  Future<void> pointerMove(ui.Offset local, ui.Size widgetSize) async {
    final point = _toEngineSpace(local, widgetSize);
    DLog.t('input', 'pointerMove → (${point.dx.toStringAsFixed(1)},'
        '${point.dy.toStringAsFixed(1)})');
    await _bridge.engineSendInput(EngineInputEventData(
      type: kEngineInputEventPointerMove,
      x: point.dx,
      y: point.dy,
    ));
  }

  Future<void> pointerUp(ui.Offset local, ui.Size widgetSize,
      {int button = 0}) async {
    final point = _toEngineSpace(local, widgetSize);
    DLog.t('input', 'pointerUp → (${point.dx.toStringAsFixed(1)},'
        '${point.dy.toStringAsFixed(1)}) button=$button');
    await _bridge.engineSendInput(EngineInputEventData(
      type: kEngineInputEventPointerUp,
      x: point.dx,
      y: point.dy,
      button: button,
    ));
  }

  /// 按住/松开 Ctrl —— VN 里“按住 Ctrl = 快进”（键码 VK_CONTROL=0x11）。
  /// 手机端由“三指按住”触发；控住时快进，松下即停，比开关式更不容易忘了关。
  Future<void> sendCtrl(bool down) async {
    DLog.i('input', '${down ? "按下" : "松开"} Ctrl（快进）');
    await _bridge.engineSendInput(EngineInputEventData(
      type: down ? kEngineInputEventKeyDown : kEngineInputEventKeyUp,
      keyCode: 0x11,
      modifiers: down ? 0x02 : 0,
    ));
  }

  /// 双指轻点 → 右键（mbRight=1）。KiriKiri 里右键 = 呼出系统菜单（存档/读档/设置）。
  /// 手游化方案（对齐 Kirikiroid2）：单指轻点=左键推进，双指轻点=右键菜单。
  Future<void> sendRightClick(ui.Offset local, ui.Size widgetSize) async {
    final point = _toEngineSpace(local, widgetSize);
    DLog.i('input', '双指轻点 → 右键 (${point.dx.toStringAsFixed(1)},'
        '${point.dy.toStringAsFixed(1)})');
    await _bridge.engineSendInput(EngineInputEventData(
      type: kEngineInputEventPointerDown,
      x: point.dx,
      y: point.dy,
      button: 1,
    ));
    await _bridge.engineSendInput(EngineInputEventData(
      type: kEngineInputEventPointerUp,
      x: point.dx,
      y: point.dy,
      button: 1,
    ));
  }

  /// 引擎理解的「返回」（相当于键盘 Esc / 右键菜单），VN 里用于呼出系统菜单。
  Future<void> sendBack() async {
    DLog.i('input', '发送 Back 事件（呼出引擎菜单/取消）');
    await _bridge.engineSendInput(
      const EngineInputEventData(type: kEngineInputEventBack),
    );
  }

  Future<void> pause() async {
    DLog.i('engine', 'pause');
    // 挂起期间不该有画面判据：iOS 挂起时回调不会跑，恢复瞬间可能先补发一条
    // 「没有新帧」的假警报，而它恰好污染我们唯一的判据。
    _frameWatchdog?.cancel();
    _frameWatchdog = null;
    await _bridge.enginePause();
    _tickTimer?.cancel();
  }

  Future<void> resume() async {
    DLog.i('engine', 'resume');
    // ★ 恢复时先清 tick 门闩：挂起/恢复边界若在途 tick 被打断，
    //   _tickInFlight 可能残留为真 → 之后每个 tick 都直接 return，
    //   画面永久定格且**没有任何日志**（真机复现过，极难归因）。
    _tickInFlight = false;
    await _bridge.engineResume();
    _startTickLoop(60);
  }

  /// 画面填充模式（patch 0022）：0=contain / 1=cover 铺满 / 2=stretch。
  /// 仅 IOSurface 零拷贝通路生效；CPU 回读路引擎侧安全忽略。
  Future<int> setFillMode(int mode) async {
    final result = await _bridge.engineSetFillMode(mode);
    DLog.i('engine', '画面填充模式=$mode result=$result');
    return result;
  }

  Future<int?> getFillMode() => _bridge.engineGetFillMode();

  // ---- 收尾 --------------------------------------------------------------

  bool _terminating = false;
  bool _engineTerminated = false;

  /// 引擎已请求终止并完成拆卸（exitgame → TVPTerminated → stop() 走完）。
  /// UI 据此切到「游戏已退出」页——不再一闪而过直接 _exit。
  bool get engineTerminated => _engineTerminated;

  /// 终止流程已经开始（stop 进行中或已完成）。UI 用它提前压住失败页：
  /// stop() 里 textureId 先 null、engineTerminated 还没置位，中间几百毫秒
  /// 若没这个门闩就会闪一下红色的「资源未就绪」页。
  bool get isExiting => _terminating;

  /// 引擎主动终止（游戏内 exitgame → TVPTerminated）：干净 stop 后
  /// **停留在退出页**，由用户按「退出游戏 / 重启游戏」收尾。
  /// 直接 _exit 会闪一下再消失（实测观感像闪退），改成有收有据的落页。
  Future<void> _terminateAndExit() async {
    if (_terminating) return;
    _terminating = true;
    DLog.i('engine', '引擎请求终止（exitgame）—— 停止引擎，落退出页');
    _setStatus('正在停止引擎…');
    try {
      await stop().timeout(const Duration(seconds: 5), onTimeout: () {
        DLog.w('engine', '停止引擎超时 5s——仍落退出页（退出按钮走 _exit 保底）');
      });
    } catch (err) {
      DLog.w('engine', '终止收尾异常（仍落退出页）', err);
    }
    // 给日志 flush 一点时间（DLog 文件写入是异步的），再亮退出页
    await Future<void>.delayed(const Duration(milliseconds: 300));
    _engineTerminated = true;
    _setStatus('游戏已退出');
  }

  /// 退出页「退出游戏」按钮：内核级退出当前进程。
  /// LiveContainer 下进程消失即回到启动器；macOS 下窗口随之关闭。
  void exitNow() {
    DLog.i('engine', '退出页：用户选择退出游戏 → _exit(0)');
    _forceExit(0);
  }

  /// 退出页「重启游戏」按钮：先让新实例起来，再让当前进程消失。
  ///   · macOS：`execv` 原地换进程映像——重生实例与「直接 exec」完全同构。
  ///     实测 `open -n`（LaunchServices/launchd 上下文）必现 shader 编译
  ///     失败（ANGLE/Metal 编译器服务在 launchd 上下文拿不到），execv
  ///     继承当前 environ/父进程关系，无此问题；且映像替换是原子的，
  ///     不存在双实例并存的竞态窗口。
  ///   · iOS/LiveContainer：插件开 livecontainer:// URL，LC 起新实例；
  ///     不在 LC 下（直装）scheme 未注册 → 返回 false → 仍 _exit，
  ///     用户手动重开。
  Future<void> restartApp() async {
    DLog.i('engine', '退出页：用户选择重启游戏 → relaunch + _exit');
    try {
      if (Platform.isMacOS) {
        final exe = Platform.resolvedExecutable;
        DLog.i('engine', 'macOS 重启走 execv：$exe');
        // 给日志 flush 留一点窗口再换映像（execv 成功不返回）。
        await Future<void>.delayed(const Duration(milliseconds: 200));
        final execv = DynamicLibrary.process().lookupFunction<
            Int32 Function(Pointer<Utf8>, Pointer<Pointer<Utf8>>),
            int Function(Pointer<Utf8>, Pointer<Pointer<Utf8>>)>('execv');
        final pathP = exe.toNativeUtf8();
        final argv = calloc<Pointer<Utf8>>(2)
          ..[0] = pathP
          ..[1] = nullptr;
        execv(pathP, argv);
        // 能走到这里说明 execv 失败（成功即换映像不返回）——退回 _exit。
        DLog.w('engine', 'execv 返回了（errno 见系统日志）——退回 _exit');
      } else {
        final launched = await _bridge.relaunchApp();
        DLog.i('engine', 'relaunch 结果=$launched——当前进程即将退出');
        // 给 LC 收 URL→起新进程留一点窗口，再退出自己。
        await Future<void>.delayed(
            Duration(milliseconds: launched ? 900 : 300));
      }
    } catch (err) {
      DLog.w('engine', '重启拉起异常（仍将退出进程）', err);
    }
    _forceExit(0);
  }

  /// [0026] 统一退出点：优先 _exit 内核级退出（跳过静态析构——存活
  /// 引擎线程在 exit() 的析构阶段会撞死 mutex → abort 循环关不掉；
  /// _exit 线程随进程直接消失）。FFI 不可用时退回 dart:io exit。
  void _forceExit(int code) {
    if (!_bridge.engineForceExit(code)) {
      exit(code);
    }
  }

  /// 宿主（macOS AppDelegate terminateLater）请求的关闭路径：
  /// 与 exitgame 相同——停引擎 → _exit。
  Future<void> _shutdownThenForceExit() async {
    try {
      await stop().timeout(const Duration(seconds: 5), onTimeout: () {
        DLog.w('engine', '宿主请求退出：停止超时 5s——直接 _exit');
      });
    } catch (err) {
      DLog.w('engine', '宿主请求退出收尾异常（仍 _exit）', err);
    }
    _forceExit(0);
  }

  Future<void> stop() async {
    DLog.i('engine', '停止引擎');
    _session++;   // 作废在途的 tick（它只能被取消“还没触发”的）
    _tickTimer?.cancel();
    _tickTimer = null;
    _frameWatchdog?.cancel();
    _frameWatchdog = null;
    if (_startedAt != null) {
      final seconds = DateTime.now().difference(_startedAt!).inSeconds;
      DLog.i('engine', '本次运行小结：时长 ${seconds}s tick=$_tickCount '
          '通路=${_framePath.name} 首帧=${_firstFrameLogged ? "已出现" : "未出现"}');
    }
    // 收尾镜像本会话的引擎运行日志（正常退出时 prev.log = 本会话全量；
    // 卡死/闪退时这里跑不到，下次启动的镜像会保留卡死会话的尾巴）。
    final docsDir = _documentsPath;
    if (docsDir != null) _mirrorEngineRuntimeLog(docsDir);
    if (_textureId != null) {
      // [0026] 关闭卡死定位：disposeTexture / engineDestroy 是 FFI/MethodChannel
      // 同步阻塞点——某一步不回来就把 UI isolate 拖死（load 圈画面冻结）。
      DLog.i('engine', '停止阶段: disposeTexture 前');
      if (_framePath == FramePath.iosurface) {
        await _bridge.disposeIOSurfaceTexture(textureId: _textureId!);
      } else {
        await _bridge.disposeTexture(textureId: _textureId!);
      }
      _textureId = null;
      DLog.i('engine', '停止阶段: disposeTexture 后');
    }
    DLog.i('engine', '停止阶段: engineDestroy 前');
    await _bridge.engineDestroy();
    DLog.i('engine', '停止阶段: engineDestroy 后');
    _started = false;
    _startupSucceeded = false;
    _framePath = FramePath.unknown;
    _setStatus('已停止');
  }

  String _lastErrorSuffix() {
    final message = _bridge.engineGetLastError();
    return message.isEmpty ? '' : '（引擎自述：$message）';
  }

  @override
  void dispose() {
    _tickTimer?.cancel();
    _frameWatchdog?.cancel();
    super.dispose();
  }
}

/// 控件坐标 → 引擎逻辑坐标的换算（**纯函数，被单测覆盖**）。
///
/// 为什么要单独拿出来：这里错了的表现是「点得到但位置偏」或「边缘点不到」——
/// 在真机上极难判断是引擎没响应、还是坐标算错。抽成纯函数后可以穷举边界。
///
/// 规则与画面的呈现方式一致（`FittedBox(fit: BoxFit.contain)`）：
/// 等比缩放、居中、两侧/上下留黑边；点落在黑边上时会被 clamp 到画面边缘。
ui.Offset mapToEngineSpace({
  required ui.Offset local,
  required ui.Size widgetSize,
  required int surfaceWidth,
  required int surfaceHeight,
}) {
  if (widgetSize.width <= 0 || widgetSize.height <= 0) return local;
  final scaleX = widgetSize.width / surfaceWidth;
  final scaleY = widgetSize.height / surfaceHeight;
  final uniform = scaleX < scaleY ? scaleX : scaleY;
  final drawnWidth = surfaceWidth * uniform;
  final drawnHeight = surfaceHeight * uniform;
  final offsetX = (widgetSize.width - drawnWidth) / 2;
  final offsetY = (widgetSize.height - drawnHeight) / 2;
  return ui.Offset(
    ((local.dx - offsetX) / uniform).clamp(0, surfaceWidth.toDouble()),
    ((local.dy - offsetY) / uniform).clamp(0, surfaceHeight.toDouble()),
  );
}

/// 便于在不引入 `dart:async` 的地方调用。
void unawaited(Future<void> future) {
  future.catchError((Object err) => DLog.e('async', '未捕获的异步错误', err));
}

/// 由 Uint8List → ui.Image 的备用通路（当前未启用，保留给未来的截图功能）。
Future<ui.Image> decodeRgbaToImage(
  Uint8List rgba,
  int width,
  int height,
) async {
  final completer = Completer<ui.Image>();
  ui.decodeImageFromPixels(
    rgba,
    width,
    height,
    ui.PixelFormat.rgba8888,
    completer.complete,
  );
  return completer.future;
}
