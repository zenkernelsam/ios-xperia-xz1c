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
    this.startupState = kEngineStartupStateSucceeded,
    this.runningPolls = 0,
    this.frameRendered = true,
    this.rgbaFrame,
    this.frameDesc,
    this.memoryStats,
  });

  // --- 可编程行为 ---
  bool ffiAvailable;
  int iosurfaceAttachResult;
  bool iosurfaceCreateReturnsNull;
  int startupState;
  int runningPolls; // 前 N 次轮询先返回 running，用来测「等待收敛」
  bool frameRendered;
  Uint8List? rgbaFrame;
  EngineFrameInfo? frameDesc;
  EngineMemoryStatsData? memoryStats;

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
    return <String, dynamic>{'textureId': 202, 'ioSurfaceID': 777, 'width': width, 'height': height};
  }

  @override
  Future<int> engineSetRenderTargetIOSurface({
    required int iosurfaceId,
    required int width,
    required int height,
  }) async {
    calls.add('attachIOSurface:$iosurfaceId');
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

      await Future<void>.delayed(const Duration(milliseconds: 90));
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
}
