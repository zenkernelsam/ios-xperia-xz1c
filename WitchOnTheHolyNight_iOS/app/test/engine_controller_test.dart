// WitchOnTheHolyNight iOS · 引擎控制器烟雾测试（用假引擎桥）
//
// 作者：Qoder（AI 协作），需求方：ciscohe
// 变更：初版 —— 把两段「唯一能在真机上验证、而现象又是静默的」逻辑变成断言：
//   1. **启动顺序**：create → setSurfaceSize → openGame → 等状态收敛 → 建渲染面；
//   2. **帧通路降级**：先试 IOSurface 零拷贝，失败要明确降级到 CPU 回读。
//
// 为什么值得这么测：这两段错了的表现是黑屏/画面不动/点了没反应 —— 在真机上
// 无法区分是「引擎没起来」「纹理没建」「坐标算错」还是「帧没上屏」。
// 有了假桥，每个分支都能给定输入、断言输出与调用序列。
//
// 运行：cd app && flutter test test/engine_controller_test.dart

import 'dart:typed_data';
import 'dart:ui' as ui;

import 'package:flutter_engine_bridge/flutter_engine_bridge.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:witchontheholynight/debug_log.dart';
import 'package:witchontheholynight/engine_bridge_like.dart';
import 'package:witchontheholynight/engine_controller.dart';
import 'package:witchontheholynight/game_root.dart';
import 'dart:io';

/// 可编程的假引擎桥：把「引擎会怎么答」变成测试输入。
class FakeEngineBridge implements EngineBridgeLike {
  FakeEngineBridge({
    this.ffiAvailable = true,
    this.iosurfaceAttachResult = 0,
    this.iosurfaceCreateReturnsNull = false,
    this.iosurfaceCreateMissingFields = false,
    this.iosurfaceAttachThrows = false,
    this.startupState = kEngineStartupStateSucceeded,
    this.runningPolls = 0,
    this.frameRendered = true,
    this.rgbaFrame,
    this.frameDesc,
    this.memoryStats,
    this.tickThrowsRemaining = 0,
  });

  // --- 可编程行为 ---
  bool ffiAvailable;
  int iosurfaceAttachResult;
  bool iosurfaceCreateReturnsNull;

  /// 模拟「返回的 map 字段不全」（引擎/插件版本不匹配时的真实形态）
  bool iosurfaceCreateMissingFields;

  /// 模拟 attach 抛异常（而不是返回错误码）
  bool iosurfaceAttachThrows;

  int startupState;
  int runningPolls; // 前 N 次轮询先返回 running，用来测「等待收敛」
  bool frameRendered;
  Uint8List? rgbaFrame;
  EngineFrameInfo? frameDesc;
  EngineMemoryStatsData? memoryStats;

  /// 前 N 次 engineTick 抛异常（用于验证「瞬时异常不会让画面永久静止」）
  int tickThrowsRemaining;

  // --- 调用记录 ---
  final List<String> calls = <String>[];
  final List<EngineInputEventData> inputs = <EngineInputEventData>[];
  int tickCalls = 0;
  int updateTextureCalls = 0;
  int notifyCalls = 0;
  int disposeTextureCalls = 0;
  String? openedPath;

  @override
  bool get isFfiAvailable => ffiAvailable;

  @override
  String get ffiInitializationError => ffiAvailable ? '' : '假实现：库未加载';

  @override
  Future<int> engineRuntimeApiVersion() async => 0x01000000;

  @override
  Future<String> getBackendDescription() async => 'FakeMetal';

  @override
  String engineGetRendererInfo() => 'FakeGLES';

  @override
  bool engineForceExit(int code) => true; // 真实实现 _exit 不返回；测试假装已退出

  @override
  Future<bool> relaunchApp() async => false; // 测试环境无宿主可拉起

  @override
  Future<int> engineCreate({String? writablePath, String? cachePath}) async {
    calls.add('create:w=$writablePath:c=$cachePath');
    return 0;
  }

  @override
  Future<int> engineDestroy() async {
    calls.add('destroy');
    return 0;
  }

  @override
  Future<int> engineOpenGameAsync(String gameRootPath, {String? startupScript}) async {
    openedPath = gameRootPath;
    calls.add('open:$gameRootPath');
    return 0;
  }

  @override
  Future<int?> engineGetStartupState() async {
    if (runningPolls > 0) {
      runningPolls--;
      return kEngineStartupStateRunning;
    }
    return startupState;
  }

  @override
  Future<String> engineDrainStartupLogs() async => '引擎日志片段';

  @override
  Future<int> engineSetSurfaceSize({required int width, required int height}) async {
    calls.add('surface:$width x $height');
    return 0;
  }

  @override
  Future<int> engineTick({int deltaMs = 16}) async {
    if (tickThrowsRemaining > 0) {
      tickThrowsRemaining--;
      throw StateError('假实现：模拟瞬时 tick 异常');
    }
    tickCalls++;
    return 0;
  }

  @override
  Future<int> enginePause() async => 0;

  @override
  Future<int> engineResume() async => 0;

  @override
  Future<int> engineSetOption({required String key, required String value}) async => 0;

  @override
  Future<int> engineSendInput(EngineInputEventData event) async {
    inputs.add(event);
    return 0;
  }

  @override
  Future<bool> engineGetFrameRenderedFlag() async => frameRendered;

  int fillMode = 0;

  @override
  Future<int> engineSetFillMode(int mode) async {
    fillMode = mode;
    return 0;
  }

  @override
  Future<int?> engineGetFillMode() async => fillMode;

  @override
  Future<EngineFrameInfo?> engineGetFrameDesc() async => frameDesc;

  @override
  Future<Uint8List?> engineReadFrameRgba() async => rgbaFrame;

  @override
  Future<EngineMemoryStatsData?> engineGetMemoryStats() async => memoryStats;

  @override
  String engineGetLastError() => '假错误信息';

  @override
  Future<int?> createTexture({required int width, required int height}) async {
    calls.add('cpuTexture:$width x $height');
    return 101;
  }

  @override
  Future<bool> updateTextureRgba({
    required int textureId,
    required Uint8List rgba,
    required int width,
    required int height,
    required int rowBytes,
  }) async {
    updateTextureCalls++;
    return true;
  }

  @override
  Future<void> disposeTexture({required int textureId}) async {
    disposeTextureCalls++;
  }

  @override
  Future<Map<String, dynamic>?> createIOSurfaceTexture({
    required int width,
    required int height,
  }) async {
    calls.add('iosurfaceTexture:$width x $height');
    if (iosurfaceCreateReturnsNull) return null;
    if (iosurfaceCreateMissingFields) {
      // 只有 textureId、没有 ioSurfaceID
      return <String, dynamic>{'textureId': 303, 'width': width, 'height': height};
    }
    return <String, dynamic>{'textureId': 202, 'ioSurfaceID': 777, 'width': width, 'height': height};
  }

  @override
  Future<int> engineSetRenderTargetIOSurface({
    required int iosurfaceId,
    required int width,
    required int height,
  }) async {
    calls.add('attachIOSurface:$iosurfaceId');
    if (iosurfaceAttachThrows) {
      throw StateError('假实现：attach 抛异常');
    }
    return iosurfaceAttachResult;
  }

  @override
  Future<void> notifyFrameAvailable({required int textureId}) async {
    notifyCalls++;
  }

  @override
  Future<void> disposeIOSurfaceTexture({required int textureId}) async {
    disposeTextureCalls++;
  }
}

GameRoot _rootAt(String path) => GameRoot(
      path: path,
      kind: GameRootKind.documents,
      searched: <String>[path],
      missing: const <String>[],
      archiveBytes: 1024,
    );

void main() {
  late Directory sandbox;

  setUp(() async {
    sandbox = Directory.systemTemp.createTempSync('won_engine_test_');
    await DLog.init(directory: sandbox.path, minLevel: DLogLevel.debug);
  });

  tearDown(() {
    if (sandbox.existsSync()) sandbox.deleteSync(recursive: true);
  });

  Future<EngineController> startWith(
    FakeEngineBridge fake, {
    int fps = 60,
    ui.Size viewSize = const ui.Size(1920, 1080),
  }) async {
    final controller = EngineController(bridge: fake);
    await controller.start(
      root: _rootAt('${sandbox.path}/game'),
      documentsPath: sandbox.path,
      cachePath: sandbox.path,
      viewSize: viewSize,
      fps: fps,
    );
    return controller;
  }

  group('启动顺序', () {
    test('FFI 不可用时立刻停下，且不调用引擎（避免对着空指针瞎调）', () async {
      final fake = FakeEngineBridge(ffiAvailable: false);
      final controller = await startWith(fake);

      expect(controller.startupSucceeded, isFalse);
      expect(controller.framePath, FramePath.unavailable);
      expect(controller.status, contains('不可用'));
      expect(fake.calls.where((c) => c.startsWith('create')), isEmpty);
      expect(fake.openedPath, isNull);
      controller.dispose();
    });

    test('正常路径：按顺序 create → surface → open，并用传入的资源目录', () async {
      final fake = FakeEngineBridge();
      final controller = await startWith(fake);

      expect(controller.startupSucceeded, isTrue);
      expect(fake.openedPath, '${sandbox.path}/game');
      final order = fake.calls.where((c) => c != 'destroy').toList();
      expect(order.first.startsWith('create'), isTrue);
      expect(order[1].startsWith('surface:1920 x 1080'), isTrue);
      expect(order[2].startsWith('open:'), isTrue);
      controller.dispose();
    });

    test('启动状态先 running 后 succeeded：会等待收敛而不是当失败', () async {
      final fake = FakeEngineBridge(runningPolls: 1);
      final controller = await startWith(fake);
      expect(controller.startupSucceeded, isTrue);
      controller.dispose();
    });

    test('启动失败：不建渲染面，且状态明确', () async {
      final fake = FakeEngineBridge(startupState: kEngineStartupStateFailed);
      final controller = await startWith(fake);

      expect(controller.startupSucceeded, isFalse);
      expect(controller.framePath, FramePath.unavailable);
      expect(fake.calls.where((c) => c.startsWith('iosurfaceTexture')), isEmpty);
      expect(fake.calls.where((c) => c.startsWith('cpuTexture')), isEmpty);
      controller.dispose();
    });
  });

  group('帧通路选择与降级', () {
    test('IOSurface 可用时走零拷贝，并在有帧时通知上屏', () async {
      final fake = FakeEngineBridge(frameRendered: true);
      final controller = await startWith(fake);

      expect(controller.framePath, FramePath.iosurface);
      expect(controller.textureId, 202);

      await Future<void>.delayed(const Duration(milliseconds: 90));
      expect(fake.tickCalls, greaterThan(0), reason: 'tick 循环应当跑起来');
      expect(fake.notifyCalls, greaterThan(0), reason: '有新帧时应通知 Flutter 上屏');
      controller.dispose();
    });

    test('IOSurface 挂载失败（例如 iOS 上仅 macOS 支持）→ 明确降级到 CPU 回读', () async {
      // engine_set_render_target_iosurface 在 iOS 上返回 NOT_SUPPORTED(-3)
      final fake = FakeEngineBridge(iosurfaceAttachResult: -3);
      final controller = await startWith(fake);

      expect(controller.framePath, FramePath.cpuReadback);
      expect(controller.textureId, 101);
      expect(fake.calls.where((c) => c.startsWith('attachIOSurface')), isNotEmpty);
      expect(fake.disposeTextureCalls, greaterThan(0), reason: '降级时应释放 IOSurface 纹理');
      controller.dispose();
    });

    test('createIOSurfaceTexture 返回 null 也能降级（不抛异常）', () async {
      final fake = FakeEngineBridge(iosurfaceCreateReturnsNull: true);
      final controller = await startWith(fake);
      expect(controller.framePath, FramePath.cpuReadback);
      controller.dispose();
    });

    // 下面两条针对代码审查发现的**真实纹理泄漏**：这两条路径创建的纹理从不被
    // _textureId 引用，stop() 也扫不到 → 每次 start 泄漏一个平台纹理。
    test('IOSurface 返回字段不全时也会回收纹理（不泄漏）', () async {
      final fake = FakeEngineBridge(iosurfaceCreateMissingFields: true);
      final controller = await startWith(fake);

      expect(controller.framePath, FramePath.cpuReadback);
      expect(
        fake.disposeTextureCalls,
        greaterThan(0),
        reason: '字段不全分支必须回收已经创建成功的那张纹理',
      );
      controller.dispose();
    });

    test('attach 抛异常时也会回收纹理并降级（不把异常泄到上层）', () async {
      final fake = FakeEngineBridge(iosurfaceAttachThrows: true);
      final controller = await startWith(fake);

      expect(controller.framePath, FramePath.cpuReadback);
      expect(fake.disposeTextureCalls, greaterThan(0));
      controller.dispose();
    });

    test('CPU 回读：帧数据足够长时逐帧上传纹理', () async {
      final fake = FakeEngineBridge(iosurfaceAttachResult: -3)
        ..rgbaFrame = Uint8List(1920 * 1080 * 4)
        ..frameDesc = const EngineFrameInfo(
          width: 1920,
          height: 1080,
          strideBytes: 1920 * 4,
          pixelFormat: kEnginePixelFormatRgba8888,
          frameSerial: 1,
        );
      final controller = await startWith(fake);

      await Future<void>.delayed(const Duration(milliseconds: 90));
      expect(fake.updateTextureCalls, greaterThan(0), reason: '应有帧被上传');
      controller.dispose();
    });

    test('CPU 回读：帧数据长度不足时不上传（过渡态不能当坏帧处理）', () async {
      final fake = FakeEngineBridge(iosurfaceAttachResult: -3)
        ..rgbaFrame = Uint8List(64); // 明显不足
      final controller = await startWith(fake);

      await Future<void>.delayed(const Duration(milliseconds: 90));
      expect(fake.tickCalls, greaterThan(0));
      expect(fake.updateTextureCalls, 0);
      controller.dispose();
    });

    test('引擎上报的帧尺寸与请求不同时，以引擎为准（否则坐标会偏）', () async {
      final fake = FakeEngineBridge(iosurfaceAttachResult: -3)
        ..rgbaFrame = Uint8List(1280 * 720 * 4)
        ..frameDesc = const EngineFrameInfo(
          width: 1280,
          height: 720,
          strideBytes: 1280 * 4,
          pixelFormat: kEnginePixelFormatRgba8888,
          frameSerial: 2,
        );
      final controller = await startWith(fake);

      // 注：尺寸改动加了「稳定性判定」——新尺寸需连续出现 8 帧才采纳，
      // 因为真机日志实测引擎会在两种尺寸间逐帧振荡（采纳会导致坐标基准翻转、
      // 点击落到隔壁按钮）。所以这里必须等够帧数，不能只看一两帧。
      await Future<void>.delayed(const Duration(milliseconds: 400));
      expect(controller.surfaceWidth, 1280);
      expect(controller.surfaceHeight, 720);
      controller.dispose();
    });
  });

  group('输入转发', () {
    test('点击事件被送出，且坐标已换算到引擎坐标系', () async {
      final fake = FakeEngineBridge();
      final controller = await startWith(fake); // 画面 1920x1080

      // 控件比画面更方 → 左右留黑边；中心点应映射到画面中心
      await controller.pointerDown(
        const ui.Offset(600, 400),
        const ui.Size(1200, 800),
      );

      expect(fake.inputs, hasLength(1));
      final event = fake.inputs.first;
      expect(event.type, kEngineInputEventPointerDown);
      expect(event.x, closeTo(960, 0.001));
      expect(event.y, closeTo(540, 0.001));
      controller.dispose();
    });

    test('返回键走 Back 事件（呼出引擎菜单）', () async {
      final fake = FakeEngineBridge();
      final controller = await startWith(fake);
      await controller.sendBack();
      expect(fake.inputs.single.type, kEngineInputEventBack);
      controller.dispose();
    });
  });

  // 这两条是「没有截图时，靠日志判断画面是否真的跑起来了」的地基。
  // 验收要看中文出字（必须靠像素），但「有没有帧」是能自动断言的。
  group('画面存活性（日志证据）', () {
    Future<EngineController> startWithTimeout(
      FakeEngineBridge fake,
      Duration timeout,
    ) async {
      final controller = EngineController(
        bridge: fake,
        frameWatchdogTimeout: timeout,
      );
      await controller.start(
        root: _rootAt('${sandbox.path}/game'),
        documentsPath: sandbox.path,
        cachePath: sandbox.path,
        viewSize: const ui.Size(1920, 1080),
      );
      return controller;
    }

    test('首帧只报一次，并带上方式/通路/分辨率', () async {
      final fake = FakeEngineBridge(iosurfaceAttachResult: -3)
        ..rgbaFrame = Uint8List(1920 * 1080 * 4)
        ..frameDesc = const EngineFrameInfo(
          width: 1920,
          height: 1080,
          strideBytes: 1920 * 4,
          pixelFormat: kEnginePixelFormatRgba8888,
          frameSerial: 7,
        );
      final controller = await startWithTimeout(
        fake,
        const Duration(milliseconds: 400),
      );

      await Future<void>.delayed(const Duration(milliseconds: 120));
      final firstFrames = DLog.tail(400)
          .where((line) => line.contains('【首帧】'))
          .toList();
      expect(firstFrames, hasLength(1), reason: '首帧只应记一条，否则日志会被刷屏');
      expect(firstFrames.single, contains('方式=updateTextureRgba'));
      expect(firstFrames.single, contains('通路=cpuReadback'));
      expect(firstFrames.single, contains('1920x1080'));
      controller.dispose();
    });

    test('启动成功但一直没有帧 → 看门狗报错（把黑屏与正常区分开）', () async {
      // IOSurface 通路且引擎从不报新帧 —— 正是「引擎起来了但画面是黑的」那种情形
      final fake = FakeEngineBridge(frameRendered: false);
      final controller = await startWithTimeout(
        fake,
        const Duration(milliseconds: 60),
      );

      await Future<void>.delayed(const Duration(milliseconds: 220));
      expect(
        DLog.tail(400).any((line) => line.contains('没有新帧')),
        isTrue,
        reason: '没有任何帧时必须报出来，否则无法区分黑屏与正常',
      );
      controller.dispose();
    });

    test('有帧时看门狗不会误报', () async {
      final fake = FakeEngineBridge(frameRendered: true);
      final controller = await startWithTimeout(
        fake,
        const Duration(milliseconds: 60),
      );

      await Future<void>.delayed(const Duration(milliseconds: 220));
      expect(
        DLog.tail(400).any((line) => line.contains('没有新帧')),
        isFalse,
      );
      expect(fake.notifyCalls, greaterThan(0));
      controller.dispose();
    });

    test('引擎报不可信的出帧尺寸（<320x240）时跳过该帧且不污染基准', () async {
      // 实测：引擎过渡态会短暂报 24x24，若照单全收，尺寸会反复横跳
      final fake = FakeEngineBridge(iosurfaceAttachResult: -3)
        ..rgbaFrame = Uint8List(1920 * 1080 * 4)
        ..frameDesc = const EngineFrameInfo(
          width: 24,
          height: 24,
          strideBytes: 24 * 4,
          pixelFormat: kEnginePixelFormatRgba8888,
          frameSerial: 3,
        );
      final controller = await startWithTimeout(
        fake,
        const Duration(milliseconds: 400),
      );

      await Future<void>.delayed(const Duration(milliseconds: 150));
      // 基准应当仍是请求的 1920x1080（输入坐标换算靠它）
      expect(controller.surfaceWidth, 1920);
      expect(controller.surfaceHeight, 1080);
      expect(
        DLog.tail(400).any((line) => line.contains('出帧尺寸不可信')),
        isTrue,
        reason: '跳过要有痕迹，否则排查时看不出“为什么这帧没上屏”',
      );
      controller.dispose();
    });

    test('tick 瞬时异常会继续重试，画面不会永久静止', () async {
      // 长跑数小时里瞬时异常很常见；以前一旦抛异常就 cancel 定时器 → 画面永久静止
      final fake = FakeEngineBridge(tickThrowsRemaining: 3);
      final controller = await startWithTimeout(
        fake,
        const Duration(milliseconds: 400),
      );

      await Future<void>.delayed(const Duration(milliseconds: 250));
      expect(fake.tickCalls, greaterThan(0), reason: '异常过后应当继续 tick');
      expect(
        DLog.tail(400).any((line) => line.contains('继续重试')),
        isTrue,
        reason: '重试过程要在日志里留下痕迹',
      );
      controller.dispose();
    });
  });
}
