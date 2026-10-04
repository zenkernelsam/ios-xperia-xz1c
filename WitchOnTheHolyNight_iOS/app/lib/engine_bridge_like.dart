// WitchOnTheHolyNight iOS · 引擎桥的窄接口（为可测性而生）
//
// 作者：Qoder（AI 协作），需求方：ciscohe
// 变更：初版 —— 把 EngineController 对插件的依赖从「具体类」收窄成「接口」。
//
// 为什么不直接用插件的 `FlutterEngineBridge`
// ----------------------------------------
// 引擎控制器里最容易出错、也最难在真机上归因的两段逻辑是：
//   1. **启动顺序**：create → setSurfaceSize → openGame → 等启动状态收敛 → 建渲染面；
//   2. **帧通路降级**：先试 IOSurface 零拷贝，失败要明确降级到 CPU 回读。
// 这两段以前只能靠「上真机看现象」验证，而现象全是静默的（黑屏/不动）。
//
// 但 `FlutterEngineBridge` 是个具体类（内部直接持有 FFI 与 MethodChannel），
// 没法在单测里替换 —— 于是把「我们实际用到的那部分能力」抽成这个接口，
// 生产代码走 `PluginEngineBridgeAdapter`，测试走一个可编程的假实现。
//
// 注意：接口**只声明我们用到的成员**，不追求覆盖插件全部 API —— 接口越窄，
// 假实现越好写、越不容易随插件升级而失配。

import 'dart:typed_data';

import 'package:flutter_engine_bridge/flutter_engine_bridge.dart';

abstract class EngineBridgeLike {
  bool get isFfiAvailable;
  String get ffiInitializationError;

  Future<int> engineRuntimeApiVersion();
  Future<String> getBackendDescription();
  String engineGetRendererInfo();

  Future<int> engineCreate({String? writablePath, String? cachePath});
  Future<int> engineDestroy();

  /// [0026] _exit 内核级退出：跳过静态析构，永不返回。
  /// 返回 false = FFI 不可用，调用方应退回 dart:io exit。
  bool engineForceExit(int code);
  Future<int> engineOpenGameAsync(String gameRootPath, {String? startupScript});

  Future<int?> engineGetStartupState();
  Future<String> engineDrainStartupLogs();

  Future<int> engineSetSurfaceSize({required int width, required int height});
  Future<int> engineTick({int deltaMs});
  Future<int> enginePause();
  Future<int> engineResume();
  Future<int> engineSetOption({required String key, required String value});
  Future<int> engineSendInput(EngineInputEventData event);

  Future<bool> engineGetFrameRenderedFlag();
  Future<int> engineSetFillMode(int mode);
  Future<int?> engineGetFillMode();
  Future<EngineFrameInfo?> engineGetFrameDesc();
  Future<Uint8List?> engineReadFrameRgba();
  Future<EngineMemoryStatsData?> engineGetMemoryStats();
  String engineGetLastError();

  Future<int?> createTexture({required int width, required int height});
  Future<bool> updateTextureRgba({
    required int textureId,
    required Uint8List rgba,
    required int width,
    required int height,
    required int rowBytes,
  });
  Future<void> disposeTexture({required int textureId});

  Future<Map<String, dynamic>?> createIOSurfaceTexture({
    required int width,
    required int height,
  });
  Future<int> engineSetRenderTargetIOSurface({
    required int iosurfaceId,
    required int width,
    required int height,
  });
  Future<void> notifyFrameAvailable({required int textureId});
  Future<void> disposeIOSurfaceTexture({required int textureId});

  /// 请求宿主拉起一个新的本 app 实例（iOS 走 LiveContainer URL scheme；
  /// macOS 用不到——Dart 侧直接 `open -n`）。返回 false = 不支持/失败。
  Future<bool> relaunchApp();
}

/// 生产实现：把每个调用原样转发给插件。
///
/// 刻意写成「纯转发」而不是继承：插件是外部依赖，继承会把它的全部成员
/// （包括我们不关心、随时可能变的那些）一起绑进来。
class PluginEngineBridgeAdapter implements EngineBridgeLike {
  PluginEngineBridgeAdapter([FlutterEngineBridge? bridge])
      : _bridge = bridge ?? FlutterEngineBridge();

  final FlutterEngineBridge _bridge;

  @override
  bool get isFfiAvailable => _bridge.isFfiAvailable;

  @override
  String get ffiInitializationError => _bridge.ffiInitializationError;

  @override
  Future<int> engineRuntimeApiVersion() => _bridge.engineRuntimeApiVersion();

  @override
  Future<String> getBackendDescription() => _bridge.getBackendDescription();

  @override
  String engineGetRendererInfo() => _bridge.engineGetRendererInfo();

  @override
  Future<int> engineCreate({String? writablePath, String? cachePath}) =>
      _bridge.engineCreate(writablePath: writablePath, cachePath: cachePath);

  @override
  Future<int> engineDestroy() => _bridge.engineDestroy();

  @override
  bool engineForceExit(int code) => _bridge.engineForceExit(code);

  @override
  Future<int> engineOpenGameAsync(String gameRootPath, {String? startupScript}) =>
      _bridge.engineOpenGameAsync(gameRootPath, startupScript: startupScript);

  @override
  Future<int?> engineGetStartupState() => _bridge.engineGetStartupState();

  @override
  Future<String> engineDrainStartupLogs() => _bridge.engineDrainStartupLogs();

  @override
  Future<int> engineSetSurfaceSize({required int width, required int height}) =>
      _bridge.engineSetSurfaceSize(width: width, height: height);

  @override
  Future<int> engineTick({int deltaMs = 16}) => _bridge.engineTick(deltaMs: deltaMs);

  @override
  Future<int> enginePause() => _bridge.enginePause();

  @override
  Future<int> engineResume() => _bridge.engineResume();

  @override
  Future<int> engineSetOption({required String key, required String value}) =>
      _bridge.engineSetOption(key: key, value: value);

  @override
  Future<int> engineSendInput(EngineInputEventData event) =>
      _bridge.engineSendInput(event);

  @override
  Future<bool> engineGetFrameRenderedFlag() => _bridge.engineGetFrameRenderedFlag();

  @override
  Future<int> engineSetFillMode(int mode) => _bridge.engineSetFillMode(mode);

  @override
  Future<int?> engineGetFillMode() => _bridge.engineGetFillMode();

  @override
  Future<EngineFrameInfo?> engineGetFrameDesc() => _bridge.engineGetFrameDesc();

  @override
  Future<Uint8List?> engineReadFrameRgba() => _bridge.engineReadFrameRgba();

  @override
  Future<EngineMemoryStatsData?> engineGetMemoryStats() => _bridge.engineGetMemoryStats();

  @override
  String engineGetLastError() => _bridge.engineGetLastError();

  @override
  Future<int?> createTexture({required int width, required int height}) =>
      _bridge.createTexture(width: width, height: height);

  @override
  Future<bool> updateTextureRgba({
    required int textureId,
    required Uint8List rgba,
    required int width,
    required int height,
    required int rowBytes,
  }) =>
      _bridge.updateTextureRgba(
        textureId: textureId,
        rgba: rgba,
        width: width,
        height: height,
        rowBytes: rowBytes,
      );

  @override
  Future<void> disposeTexture({required int textureId}) =>
      _bridge.disposeTexture(textureId: textureId);

  @override
  Future<Map<String, dynamic>?> createIOSurfaceTexture({
    required int width,
    required int height,
  }) =>
      _bridge.createIOSurfaceTexture(width: width, height: height);

  @override
  Future<int> engineSetRenderTargetIOSurface({
    required int iosurfaceId,
    required int width,
    required int height,
  }) =>
      _bridge.engineSetRenderTargetIOSurface(
        iosurfaceId: iosurfaceId,
        width: width,
        height: height,
      );

  @override
  Future<void> notifyFrameAvailable({required int textureId}) =>
      _bridge.notifyFrameAvailable(textureId: textureId);

  @override
  Future<void> disposeIOSurfaceTexture({required int textureId}) =>
      _bridge.disposeIOSurfaceTexture(textureId: textureId);

  @override
  Future<bool> relaunchApp() => _bridge.relaunchApp();
}
