import 'dart:io';

import 'game_root.dart';
import 'resource_provisioner.dart';

/// 一处资源位置的占用情况。
class ResourceUsage {
  const ResourceUsage({
    required this.label,
    required this.directory,
    required this.exists,
    required this.files,
    required this.bytes,
  });

  final String label;
  final Directory directory;

  /// 目录是否存在。不存在与"存在但为空"要分开：前者是正常情况
  /// （例如精简包本来就没有内置资源），后者可能是拷贝出了问题。
  final bool exists;

  final int files;
  final int bytes;

  bool get isEmpty => exists && files == 0;

  String get humanBytes => ProvisionProgress.humanBytes(bytes);

  @override
  String toString() => '$label: $files 个文件 / $humanBytes${exists ? '' : '（不存在）'}';
}

/// 两份资源树的逐文件比对结果。
///
/// 为什么用「逐文件比对」而不是抽查：这是用户切换到精简包之前唯一一次
/// 确认 Documents 里的副本真的完整的机会——一旦包内那份被覆盖安装替掉，
/// 再发现有文件缺失就只剩重装一条路了。比对只读文件元数据（不读内容），
/// 六千多个文件的耗时是可接受的。
class TreeDiff {
  const TreeDiff({
    required this.matchedFiles,
    required this.matchedBytes,
    required this.missingInTarget,
    required this.extraInTarget,
    required this.sizeMismatch,
  });

  /// 两边都有且大小一致的文件数。
  final int matchedFiles;

  /// 这些文件的总字节数。
  final int matchedBytes;

  /// 源有、目标没有（少拷了）。
  final List<String> missingInTarget;

  /// 目标有、源没有（多出来的，通常无害但值得知道）。
  final List<String> extraInTarget;

  /// 两边都有但大小不同（多半是拷贝中断产生的截断文件）。
  final List<String> sizeMismatch;

  bool get isComplete =>
      missingInTarget.isEmpty && extraInTarget.isEmpty && sizeMismatch.isEmpty;

  /// 问题总数。
  int get problemCount =>
      missingInTarget.length + extraInTarget.length + sizeMismatch.length;

  @override
  String toString() => isComplete
      ? '逐文件比对通过：$matchedFiles 个文件 / ${ProvisionProgress.humanBytes(matchedBytes)}'
      : '逐文件比对发现 $problemCount 处问题（缺 ${missingInTarget.length} / '
            '多 ${extraInTarget.length} / 大小不符 ${sizeMismatch.length}）';
}

/// 资源占用总览。
class GameInventory {
  const GameInventory({
    required this.bundled,
    required this.shared,
    required this.saveBytes,
  });

  /// App 包内置资源（覆盖安装后会消失的那一份）。
  final ResourceUsage bundled;

  /// Documents 里的资源（跨更新保留）。
  final ResourceUsage shared;

  /// 存档占用字节数（来自 WebView 的 localStorage 估算）；取不到时为 null。
  final int? saveBytes;

  /// 当前是否同时存在两份资源——也就是"多占了一份空间"。
  bool get isDuplicated => bundled.files > 0 && shared.files > 0;

  /// 去掉重复后预计能省下的空间（等于包内那一份的体积）。
  int get reclaimableBytes => isDuplicated ? bundled.bytes : 0;

  int get totalBytes => bundled.bytes + shared.bytes + (saveBytes ?? 0);
}

/// 测量一个目录的文件数与总字节数。目录不存在时返回 exists=false 而非抛异常。
Future<ResourceUsage> measureDirectory(String label, Directory directory) async {
  if (!await directory.exists()) {
    return ResourceUsage(
      label: label,
      directory: directory,
      exists: false,
      files: 0,
      bytes: 0,
    );
  }
  var files = 0;
  var bytes = 0;
  await for (final entity in directory.list(recursive: true, followLinks: false)) {
    if (entity is File) {
      files += 1;
      try {
        bytes += await entity.length();
      } on FileSystemException {
        // 单个文件 stat 失败不应让整个统计失败。
      }
    }
  }
  return ResourceUsage(
    label: label,
    directory: directory,
    exists: true,
    files: files,
    bytes: bytes,
  );
}

/// 逐文件比对两棵树（只比相对路径与文件大小）。
Future<TreeDiff> compareTrees(Directory source, Directory target) async {
  Future<Map<String, int>> index(Directory root) async {
    final result = <String, int>{};
    if (!await root.exists()) return result;
    final prefix = root.absolute.path;
    await for (final entity in root.list(recursive: true, followLinks: false)) {
      if (entity is! File) continue;
      final relative = entity.absolute.path.substring(prefix.length);
      try {
        result[relative] = await entity.length();
      } on FileSystemException {
        result[relative] = -1; // 读不到大小：标记为非正常，会被判为不符
      }
    }
    return result;
  }

  final sourceIndex = await index(source);
  final targetIndex = await index(target);

  var matchedFiles = 0;
  var matchedBytes = 0;
  final missing = <String>[];
  final mismatch = <String>[];

  for (final entry in sourceIndex.entries) {
    final targetSize = targetIndex[entry.key];
    if (targetSize == null) {
      missing.add(entry.key);
    } else if (targetSize != entry.value) {
      mismatch.add('${entry.key}（源 ${entry.value} / 目标 $targetSize 字节）');
    } else {
      matchedFiles += 1;
      matchedBytes += entry.value;
    }
  }
  final extra = targetIndex.keys.where((key) => !sourceIndex.containsKey(key)).toList()
    ..sort();

  return TreeDiff(
    matchedFiles: matchedFiles,
    matchedBytes: matchedBytes,
    missingInTarget: missing..sort(),
    extraInTarget: extra,
    sizeMismatch: mismatch..sort(),
  );
}

/// 收集当前设备上的资源占用情况。
///
/// [saveBytes] 由上层从 WebView 查询 localStorage 得到（Dart 侧无法直接读
/// WKWebView 的存储），取不到时传 null。
Future<GameInventory> collectInventory({int? saveBytes}) async {
  final sites = await gameRootSites();
  final bundled = await measureDirectory('App 包内置', sites.bundled);
  final shared = await measureDirectory('Documents', sites.shared);
  return GameInventory(bundled: bundled, shared: shared, saveBytes: saveBytes);
}
