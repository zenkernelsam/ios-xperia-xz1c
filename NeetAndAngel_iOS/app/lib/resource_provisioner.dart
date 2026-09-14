import 'dart:io';

/// 资源迁移进度快照（不可变，可直接丢给 setState）。
class ProvisionProgress {
  const ProvisionProgress({
    required this.copiedFiles,
    required this.totalFiles,
    required this.copiedBytes,
    required this.totalBytes,
  });

  final int copiedFiles;
  final int totalFiles;
  final int copiedBytes;
  final int totalBytes;

  /// 0.0 ~ 1.0。总字节为 0（空目录）时退化为按文件数估算。
  double get fraction {
    if (totalBytes > 0) return (copiedBytes / totalBytes).clamp(0.0, 1.0);
    if (totalFiles > 0) return (copiedFiles / totalFiles).clamp(0.0, 1.0);
    return 1;
  }

  static String humanBytes(int bytes) {
    const units = <String>['B', 'KiB', 'MiB', 'GiB'];
    var value = bytes.toDouble();
    var index = 0;
    while (value >= 1024 && index < units.length - 1) {
      value /= 1024;
      index += 1;
    }
    return '${value.toStringAsFixed(index == 0 ? 0 : 1)} ${units[index]}';
  }
}

class ProvisionResult {
  const ProvisionResult({
    required this.files,
    required this.bytes,
    required this.target,
    this.skipped = false,
  });

  final int files;
  final int bytes;
  final Directory target;

  /// 目标已就绪、无需迁移而直接返回时为 true。
  final bool skipped;
}

/// 把「随包内置」的游戏资源复制到 App 的 Documents 目录。
///
/// 为什么需要它
/// ------------
/// 内置路线（交接文档 §7.3 方案 A）免手工拷贝，但资源位于 **App 包内**；
/// 而覆盖安装会整体替换 App 包，包内的 `game/` 随之消失。于是
/// 「先装全资源包、以后用小体积包更新」这个看似合理的流程，会在第一次
/// 更新后彻底找不到资源——因为真正能跨更新保留的只有两处：
///   · App 的 Documents 目录；
///   · 数据容器里的 localStorage（存档）。
///
/// 本类负责做那一次性的搬迁，使上述流程成立。
///
/// 两个关键设计
/// ------------
/// 1. **原子落位**：先复制到暂存目录，全部成功后再整体 `rename` 成目标目录。
///    这样目标目录要么不存在、要么完整，绝不会出现「拷了一半的 game/」。
///    半成品比没有更糟：入口与锚点文件可能都在，游戏能启动然后在剧情中途崩，
///    报错点离真正原因很远。
/// 2. **断点续跑**：6.9GB 的拷贝在手机上要几分钟，中途切后台或被系统回收
///    都很正常。暂存目录里已存在且大小一致的文件直接跳过，避免每次从头再来。
class ResourceProvisioner {
  ResourceProvisioner({required this.source, required this.target});

  /// 源：App 包内的 `game/`。
  final Directory source;

  /// 目标：`Documents/game`。
  final Directory target;

  static const String stagingName = '.game-ios-provisioning';

  /// 与 `game_root.dart` 的锚点保持一致：只认这三个「必须有」的文件，
  /// 避免把空目录或半个拷贝当成可用资源。
  static const List<String> anchors = <String>[
    'index.html',
    'data/system/Config.tjs',
    'data/scenario/first.ks',
  ];

  Directory get staging => Directory('${target.parent.path}/$stagingName');

  static Future<bool> looksReady(Directory directory) async {
    if (!await directory.exists()) return false;
    for (final anchor in anchors) {
      if (!await File('${directory.path}/$anchor').exists()) return false;
    }
    return true;
  }

  /// 是否需要迁移：源可用、且目标尚未就绪。
  Future<bool> get needed async =>
      await looksReady(source) && !await looksReady(target);

  /// 统计要复制的文件数与总字节（用于展示进度与预估规模）。
  Future<({int files, int bytes})> plan() async {
    var files = 0;
    var bytes = 0;
    await for (final entity in source.list(recursive: true, followLinks: false)) {
      if (entity is File) {
        files += 1;
        bytes += await entity.length();
      }
    }
    return (files: files, bytes: bytes);
  }

  /// 清掉暂存目录（放弃迁移、或源已变化想从头来时调用）。
  Future<void> cleanStaging() async {
    final directory = staging;
    if (await directory.exists()) {
      await directory.delete(recursive: true);
    }
  }

  /// 执行迁移。返回 null 表示被取消（此时暂存目录**保留**，便于续跑）。
  ///
  /// [force] 为 false（默认）时，若目标已就绪则**直接返回且不碰目标**。
  /// 把这个保护放在 API 内部而不是交给调用方判断：目标目录里可能已经是
  /// 玩家在用的资源（甚至手工拷进去的东西），一次误调用就把它清掉了。
  Future<ProvisionResult?> run({
    void Function(ProvisionProgress progress)? onProgress,
    bool Function()? shouldCancel,
    bool force = false,
  }) async {
    if (!force && await looksReady(target)) {
      return ProvisionResult(files: 0, bytes: 0, target: target, skipped: true);
    }

    final total = await plan();
    // 注意：不在这里清暂存目录——那会让续跑失效。
    await staging.create(recursive: true);

    final sourceRoot = source.absolute.path;
    var files = 0;
    var bytes = 0;

    await for (final entity in source.list(recursive: true, followLinks: false)) {
      if (shouldCancel?.call() ?? false) {
        // 保留暂存目录以便续跑；用户真要放弃可以点「重置」。
        return null;
      }
      if (entity is! File) continue;

      final relative = entity.absolute.path.substring(sourceRoot.length);
      final destination = File('${staging.path}$relative');
      final size = await entity.length();

      // 续跑：暂存里已有同尺寸文件则跳过。
      if (await destination.exists() && await destination.length() == size) {
        files += 1;
        bytes += size;
      } else {
        await destination.parent.create(recursive: true);
        await entity.copy(destination.path);
        files += 1;
        bytes += size;
      }

      // 进度回调有节奏地触发即可：九千多个文件逐个 setState 反而拖慢迁移。
      if (files % 32 == 0 || files == total.files) {
        onProgress?.call(
          ProvisionProgress(
            copiedFiles: files,
            totalFiles: total.files,
            copiedBytes: bytes,
            totalBytes: total.bytes,
          ),
        );
      }
    }

    // 原子落位：先清掉可能残留的目标，再整体重命名。
    if (await target.exists()) {
      await target.delete(recursive: true);
    }
    await staging.rename(target.path);
    return ProvisionResult(files: files, bytes: bytes, target: target);
  }
}
