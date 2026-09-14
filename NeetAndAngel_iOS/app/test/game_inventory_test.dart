import 'dart:io';

import 'package:flutter_test/flutter_test.dart';
import 'package:neet_and_angel/game_inventory.dart';

// 测试夹具的尺寸用常量并在断言时运行时计算，不写死魔法数字——
// 第一版把 '<html>ok</html>' 写成了 16 字节（实际 15），两个用例因此失败。
const String kIndexHtml = '<html>ok</html>';
const String kConfigTjs = ';configSave = webstorage';
const int kBgmBytes = 2048;
const int kVideoBytes = 1024;
const String kBgmName = '曲 名.m4a';

/// 一棵夹具树应有的总字节数与文件数。
int expectedBytes() =>
    kIndexHtml.length + kConfigTjs.length + kBgmBytes + kVideoBytes;

const int kExpectedFiles = 4;

/// 造一棵小资源树：嵌套目录 + 不同大小 + 含非 ASCII 与空格的文件名。
Directory buildTree(Directory parent, {String name = 'game'}) {
  final root = Directory('${parent.path}/$name')..createSync(recursive: true);
  File('${root.path}/index.html').writeAsStringSync(kIndexHtml);
  Directory('${root.path}/data/system').createSync(recursive: true);
  File('${root.path}/data/system/Config.tjs').writeAsStringSync(kConfigTjs);
  Directory('${root.path}/data/bgm').createSync(recursive: true);
  File('${root.path}/data/bgm/$kBgmName')
      .writeAsBytesSync(List<int>.filled(kBgmBytes, 7));
  Directory('${root.path}/data/video').createSync(recursive: true);
  File('${root.path}/data/video/mov_01.mp4')
      .writeAsBytesSync(List<int>.filled(kVideoBytes, 3));
  return root;
}

void main() {
  late Directory sandbox;

  setUp(() {
    sandbox = Directory.systemTemp.createTempSync('inventory_test');
  });

  tearDown(() {
    if (sandbox.existsSync()) sandbox.deleteSync(recursive: true);
  });

  group('measureDirectory', () {
    test('统计文件数与总字节数（递归、含非 ASCII 名）', () async {
      final tree = buildTree(sandbox);
      final usage = await measureDirectory('测试', tree);

      expect(usage.exists, isTrue);
      expect(usage.files, kExpectedFiles);
      expect(usage.bytes, expectedBytes());
      expect(usage.isEmpty, isFalse);
      expect(usage.humanBytes, isNotEmpty);
    });

    test('目录不存在时返回 exists=false 而不是抛异常', () async {
      final usage = await measureDirectory('不存在', Directory('${sandbox.path}/nope'));
      expect(usage.exists, isFalse);
      expect(usage.files, 0);
      expect(usage.bytes, 0);
      // 不存在 ≠ 空目录，isEmpty 只在"存在且为空"时为真。
      expect(usage.isEmpty, isFalse);
    });

    test('空目录：exists=true 且 isEmpty=true', () async {
      final empty = Directory('${sandbox.path}/empty')..createSync(recursive: true);
      final usage = await measureDirectory('空', empty);
      expect(usage.exists, isTrue);
      expect(usage.isEmpty, isTrue);
    });
  });

  group('compareTrees（切换精简包前的完整性校验）', () {
    test('完全一致 → isComplete，文件数与字节数正确', () async {
      final source = buildTree(sandbox, name: 'bundle');
      final target = buildTree(sandbox, name: 'documents');

      final diff = await compareTrees(source, target);

      expect(diff.isComplete, isTrue);
      expect(diff.problemCount, 0);
      expect(diff.matchedFiles, kExpectedFiles);
      expect(diff.matchedBytes, expectedBytes());
      expect(diff.missingInTarget, isEmpty);
      expect(diff.extraInTarget, isEmpty);
      expect(diff.sizeMismatch, isEmpty);
    });

    test('目标少文件 → 记入 missingInTarget', () async {
      final source = buildTree(sandbox, name: 'bundle');
      final target = buildTree(sandbox, name: 'documents');
      File('${target.path}/data/video/mov_01.mp4').deleteSync();

      final diff = await compareTrees(source, target);

      expect(diff.isComplete, isFalse);
      expect(diff.missingInTarget, hasLength(1));
      expect(diff.missingInTarget.single, contains('mov_01.mp4'));
      expect(diff.matchedFiles, 3);
    });

    test('目标文件被截断 → 记入 sizeMismatch（这是拷贝中断的典型形态）', () async {
      final source = buildTree(sandbox, name: 'bundle');
      final target = buildTree(sandbox, name: 'documents');
      File('${target.path}/data/bgm/$kBgmName')
          .writeAsBytesSync(List<int>.filled(100, 7));

      final diff = await compareTrees(source, target);

      expect(diff.isComplete, isFalse);
      expect(diff.sizeMismatch, hasLength(1));
      expect(diff.sizeMismatch.single, contains('$kBgmBytes'));
      expect(diff.sizeMismatch.single, contains('100'));
    });

    test('目标多出文件 → 记入 extraInTarget（不致命但要看得见）', () async {
      final source = buildTree(sandbox, name: 'bundle');
      final target = buildTree(sandbox, name: 'documents');
      File('${target.path}/data/stray.txt').writeAsStringSync('x');

      final diff = await compareTrees(source, target);

      expect(diff.isComplete, isFalse);
      expect(diff.extraInTarget, hasLength(1));
      expect(diff.extraInTarget.single, contains('stray.txt'));
      // 多出来的文件不影响已匹配部分。
      expect(diff.matchedFiles, kExpectedFiles);
    });

    test('目标目录根本不存在 → 源文件全部记为缺失', () async {
      final source = buildTree(sandbox, name: 'bundle');

      final diff = await compareTrees(source, Directory('${sandbox.path}/nope'));

      expect(diff.isComplete, isFalse);
      expect(diff.missingInTarget, hasLength(kExpectedFiles));
      expect(diff.matchedFiles, 0);
    });
  });

  group('GameInventory 的派生量', () {
    ResourceUsage usage(String label, {required int files, required int bytes, bool exists = true}) =>
        ResourceUsage(
          label: label,
          directory: Directory('/x'),
          exists: exists,
          files: files,
          bytes: bytes,
        );

    test('两份都存在 → 判为重复，可释放量等于包内那份', () {
      final inventory = GameInventory(
        bundled: usage('包内', files: 6084, bytes: 3650000000),
        shared: usage('Documents', files: 6084, bytes: 3650000000),
        saveBytes: 1000,
      );

      expect(inventory.isDuplicated, isTrue);
      expect(inventory.reclaimableBytes, 3650000000);
      expect(inventory.totalBytes, 3650000000 * 2 + 1000);
    });

    test('只有 Documents（精简包场景）→ 不算重复，无可释放量', () {
      final inventory = GameInventory(
        bundled: usage('包内', files: 0, bytes: 0, exists: false),
        shared: usage('Documents', files: 6084, bytes: 3650000000),
        saveBytes: null,
      );

      expect(inventory.isDuplicated, isFalse);
      expect(inventory.reclaimableBytes, 0);
      expect(inventory.totalBytes, 3650000000);
    });
  });
}
