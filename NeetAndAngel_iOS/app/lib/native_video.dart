import 'dart:io';

import 'package:flutter/services.dart';

/// 用 iOS 原生播放器（AVPlayer）播放游戏的过场视频。
///
/// 为什么需要它（不是猜测，有硬证据）
/// ----------------------------------
/// WKWebView 的 `<video>` 在这个环境里会把视频渲染成**一块恒定黑框**：
/// 同等条件下，页面里存在 `<video>` 元素时 `takeSnapshot` 抓到的永远是同一张
/// 218 KB 全黑图，而不存在时是 4.5~5.2 MB 的真实画面；同时音频照常播放
/// （音频走独立通路）。`translateZ(0)`、`will-change`、自愈重建媒体管线
/// 均已实测无效，所以换掉整条播放链路。
///
/// 职责边界
/// --------
/// 这里**只负责让原生播放器把文件放出来**，不替引擎推进剧情：播放结束后
/// 由调用方回到页面里触发引擎自己的 `nextOrder()`——原生侧插手会把引擎
/// 状态搞乱。
class NativeVideo {
  NativeVideo._();

  static const MethodChannel _channel = MethodChannel('neetandangel/video');

  /// 原生侧事件。`reason` 为 `"ended"`（播完）或 `"error"`（播不了）。
  static void Function(String reason, Map<Object?, Object?> payload)? onEvent;

  /// 挂上原生事件监听。App 启动时调一次。
  static Future<void> install() async {
    _channel.setMethodCallHandler((call) async {
      if (call.method == 'onEvent') {
        final arguments =
            (call.arguments as Map?)?.cast<Object?, Object?>() ?? <Object?, Object?>{};
        final reason = '${arguments['reason']}';
        final payload =
            (arguments['payload'] as Map?)?.cast<Object?, Object?>() ?? <Object?, Object?>{};
        onEvent?.call(reason, payload);
      }
      return null;
    });
  }

  /// 开始播放。返回原生侧的 `{ok: bool, error?: String}`。
  static Future<Map<Object?, Object?>> play({
    required String path,
    double? volume,
    bool muted = false,
    bool loop = false,
  }) async {
    final arguments = <String, Object?>{
      'path': path,
      'muted': muted,
      'loop': loop,
    };
    // 只在调用方明确给了音量时才传：0 是合法音量，不能用“非零才算有效”
    // 那种写法把它误当成“没给”。
    if (volume != null) arguments['volume'] = volume;
    final result = await _channel.invokeMethod<Map<Object?, Object?>>('play', arguments);
    return result ?? <Object?, Object?>{'ok': false, 'error': '原生侧无返回'};
  }

  /// 停止并清理（幂等）。
  static Future<void> stop() async {
    try {
      await _channel.invokeMethod<void>('stop');
    } catch (_) {
      // 通道不可用（单元测试环境、或原生侧未注册）时静默——停止失败
      // 不该影响剧情推进，那是更严重的后果。
    }
  }

  /// 把引擎传来的 storage 名解析成磁盘上的真实文件。
  ///
  /// 引擎传的是原始名（如 `mov_58_10.webm`），而磁盘上现在**统一是 `.mp4`**，
  /// 所以要做与本地服务同一套「同基名换扩展名」的解析。解析不出来就返回
  /// null，由调用方回退到引擎原来的路径。
  static File? resolveMediaFile(Directory root, String storage) {
    final relative = storage.startsWith('data/') ? storage : 'data/video/$storage';
    final direct = File('${root.path}/$relative');
    if (direct.existsSync()) return direct;

    final dot = relative.lastIndexOf('.');
    if (dot <= 0) return null;
    final extension = relative.substring(dot).toLowerCase();
    final alternatives = extension == '.webm'
        ? const <String>['.mp4']
        : extension == '.mp4'
            ? const <String>['.webm']
            : const <String>[];
    for (final alternative in alternatives) {
      final candidate = File('${root.path}/${relative.substring(0, dot)}$alternative');
      if (candidate.existsSync()) return candidate;
    }
    return null;
  }
}
