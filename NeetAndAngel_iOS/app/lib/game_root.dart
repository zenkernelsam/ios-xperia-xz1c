import 'dart:io';

import 'package:flutter/services.dart';
import 'package:path_provider/path_provider.dart';

/// 游戏资源根目录，附带「从哪里找到的」这一诊断信息。
///
/// 之所以要带上来源说明：真机上资源找不到时用户只能看到一个白屏，
/// 把实际搜索过的位置回显出来才能一眼定位是打包漏了还是文件没拷进去。
class GameRoot {
  const GameRoot({
    required this.directory,
    required this.source,
    required this.isBundled,
  });

  final Directory directory;

  /// 人类可读的来源描述，用于日志与错误页。
  final String source;

  /// 资源是否来自 App 包内。
  ///
  /// 这个信息很关键：包内资源会在**下一次覆盖安装时随旧包一起消失**，
  /// 所以想把「先装全量包、以后用小体积包更新」跑通，就必须先把资源
  /// 搬到 Documents（见 resource_provisioner.dart）。
  final bool isBundled;

  @override
  String toString() => '${directory.path}  [来源: $source]';
}

/// 资源缺失异常：直接给出「查过哪些路径、每个路径缺什么」，
/// 避免只抛一句 `game resources not found` 让人无从下手。
class GameRootNotFoundException implements Exception {
  GameRootNotFoundException(this.attempts);

  /// 每项为 (尝试的目录, 来源说明, 判定失败的原因)。
  final List<({String path, String source, String reason})> attempts;

  @override
  String toString() {
    final buffer = StringBuffer('未找到游戏资源目录。已尝试：');
    for (final attempt in attempts) {
      buffer.write('\n  · ${attempt.source}\n      ${attempt.path}\n      原因：${attempt.reason}');
    }
    return buffer.toString();
  }
}

const MethodChannel _bundleChannel = MethodChannel('neetandangel/bundle');

/// 两个「可迁移」的资源位置：App 包内与 Documents。
///
/// 与 [resolveGameRoot] 共用同一套路径推算逻辑（都基于原生上报的 bundle 路径），
/// 避免迁移功能把资源写到解析器读不到的地方。
Future<({Directory bundled, Directory shared})> gameRootSites() async {
  final bundlePath =
      await _nativeBundlePath() ?? File(Platform.resolvedExecutable).parent.path;
  final documents = await getApplicationDocumentsDirectory();
  return (
    bundled: Directory('$bundlePath/game'),
    shared: Directory('${documents.path}/game'),
  );
}

/// 解析游戏资源根目录，支持两种部署方式（对应交接文档 §7.3）。
///
/// 方案 A —— 随 App 打包：
///   `game/` 以「文件夹引用」(folder reference) 加入 Xcode 工程，
///   构建后位于 `Runner.app/game/`。好处是资源跟着 IPA 走、用户零操作；
///   代价是 IPA 约 7GB，导入 SideStore/LiveContainer 很慢。
///
/// 方案 B —— 放 App 的 Documents：
///   IPA 只有几十 MB，导入飞快；代价是需要用户通过 Files App 或
///   iTunes 文件共享把约 6.9GB 的 `game/` 拷进 App 的 Documents 目录。
///   Info.plist 里已打开 UIFileSharingEnabled / LSSupportsOpeningDocumentsInPlace
///   让这个目录可见。
///
/// 两者同时支持，实现与部署方式解耦：同一份 IPA 既能跑内置资源，
/// 也能跑文件共享进来的资源（内置优先）。
Future<GameRoot> resolveGameRoot() async {
  final attempts = <({String path, String source, String reason})>[];
  final visited = <String>{};

  Future<GameRoot?> tryCandidate(
    String path,
    String source, {
    required bool bundled,
  }) async {
    // 多个候选可能指向同一目录（例如原生 bundle 与 resolvedExecutable
    // 在普通安装下完全一致），去重以免错误页里出现重复条目。
    if (!visited.add(path)) return null;
    final probe = await _probe(Directory(path), source);
    attempts.add(probe);
    if (probe.reason.isNotEmpty) return null;
    return GameRoot(
      directory: Directory(path),
      source: source,
      isBundled: bundled,
    );
  }

  final sites = await gameRootSites();

  // 候选 1：原生上报的 bundle 路径（LiveContainer 下唯一可靠的那个）。
  final bundled = await tryCandidate(
    sites.bundled.path,
    '随包内置 (Bundle.main/game)',
    bundled: true,
  );
  if (bundled != null) return bundled;

  // 候选 2：Dart 侧推算的 bundle 路径，作为原生通道不可用时的回退。
  final executableGame =
      '${File(Platform.resolvedExecutable).parent.path}/game';
  final fallback = await tryCandidate(
    executableGame,
    '随包内置 (resolvedExecutable 回退)',
    bundled: true,
  );
  if (fallback != null) return fallback;

  // 候选 3：Documents/game。可能来自文件共享手工拷入，
  // 也可能来自「内置资源迁移」功能；两者都会跨更新保留。
  final shared = await tryCandidate(
    sites.shared.path,
    '文件共享 / 已迁移 (Documents/game)',
    bundled: false,
  );
  if (shared != null) return shared;

  throw GameRootNotFoundException(attempts);
}

/// 读取原生上报的 bundle 路径；平台通道不可用时返回 null。
Future<String?> _nativeBundlePath() async {
  try {
    return await _bundleChannel.invokeMethod<String>('bundlePath');
  } catch (_) {
    // 单元测试环境、或原生侧未注册该通道时走到这里：
    // 静默回退到后续候选，不因为一个可选的诊断通道而让整个启动失败。
    return null;
  }
}

/// 查询 App 的版本号与构建号，用于让调试日志自报「这是哪一次构建」。
///
/// 为什么必须有：日志是跨启动累积的，没有构建标识就无法判断一份日志
/// 来自修复前还是修复后——现场已经因此白跑过一轮（拿到日志却无法定性）。
Future<String?> appVersionLabel() async {
  try {
    return await _bundleChannel.invokeMethod<String>('appVersion');
  } catch (_) {
    return null;
  }
}

/// 查询本进程的内存占用（形如 “412 MB”）。
///
/// 为什么需要：JS 侧拿不到任何内存数字，而“整块 WebView 变黑、但音频与
/// JS 照常”很像合成图面被内存压力回收。把这个数字写进日志才能验证它。
Future<String?> memoryLabel() async {
  try {
    return await _bundleChannel.invokeMethod<String>('memory');
  } catch (_) {
    return null;
  }
}

/// 探测目录是否是一个可用的 TyranoScript 工程根。
///
/// 只认三个「必须有」的锚点文件，避免误把空目录或半个拷贝当成可用资源——
/// 半个拷贝比找不到更糟：游戏会启动后再崩，报错点离真正原因很远。
Future<({String path, String source, String reason})> _probe(
  Directory directory,
  String source,
) async {
  if (!await directory.exists()) {
    return (path: directory.path, source: source, reason: '目录不存在');
  }
  // index.html 是入口；Config.tjs 决定存档方式（必须已被改成 webstorage）；
  // first.ks 是第一个剧本，用来确认 data/ 真的拷全了。
  const anchors = <String, String>{
    'index.html': '入口 HTML',
    'data/system/Config.tjs': '引擎配置',
    'data/scenario/first.ks': '首个剧本',
  };
  final missing = <String>[];
  for (final entry in anchors.entries) {
    if (!await File('${directory.path}/${entry.key}').exists()) {
      missing.add('${entry.key}（${entry.value}）');
    }
  }
  return (
    path: directory.path,
    source: source,
    reason: missing.isEmpty ? '' : '缺少 ${missing.join('、')}',
  );
}
