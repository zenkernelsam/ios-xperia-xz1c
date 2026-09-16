// WitchOnTheHolyNight iOS · 核心逻辑单测
//
// 作者：Qoder（AI 协作），需求方：ciscohe
// 变更：初版 —— 替换 Flutter 模板生成的 counter 测试。
//
// 为什么测这两块（而不是做 widget 测试）：
//   真机上最难排查的恰恰是这两件事 —— **资源找错地方** 与 **日志没落盘**。
//   它们都不依赖平台通道，可以在这里穷举边界；而 widget 测试要起引擎桥，
//   在没有引擎产物时会直接失败，反而变成噪音。
//
// 运行：cd app && flutter test

import 'dart:io';

import 'package:flutter_test/flutter_test.dart';
import 'package:witchontheholynight/debug_log.dart';
import 'package:witchontheholynight/game_root.dart';

void main() {
  group('GameRootResolver 资源定位', () {
    late Directory sandbox;

    setUp(() {
      sandbox = Directory.systemTemp.createTempSync('won_root_test_');
    });

    tearDown(() {
      if (sandbox.existsSync()) sandbox.deleteSync(recursive: true);
    });

    void writeFile(String path, [int bytes = 16]) {
      final file = File(path);
      file.parent.createSync(recursive: true);
      file.writeAsBytesSync(List<int>.filled(bytes, 0x41));
    }

    test('包内 game/ 齐备时命中内置资源，并统计 xp3 体积', () async {
      final bundle = '${sandbox.path}/bundle';
      final documents = '${sandbox.path}/docs';
      for (final name in GameRootResolver.requiredFiles) {
        writeFile('$bundle/game/$name');
      }
      writeFile('$bundle/game/data.xp3', 2048);
      writeFile('$bundle/game/image.xp3', 1024);

      final root = await GameRootResolver.resolve(
        bundlePath: bundle,
        documentsPath: documents,
      );

      expect(root.found, isTrue);
      expect(root.kind, GameRootKind.bundled);
      expect(root.archiveBytes, 3072);
      // 缺的归档只告警，不影响命中
      expect(root.missing, contains('fg.xp3'));
    });

    test('包内不完整时继续找 Documents（lite 包场景）', () async {
      final bundle = '${sandbox.path}/bundle';
      final documents = '${sandbox.path}/docs';
      // 包内只有一半：必须被判定为「不完整」而不是直接用
      writeFile('$bundle/game/data.xp3');
      // Documents 里是完整的一份
      for (final name in GameRootResolver.requiredFiles) {
        writeFile('$documents/game/$name');
      }

      final root = await GameRootResolver.resolve(
        bundlePath: bundle,
        documentsPath: documents,
      );

      expect(root.found, isTrue);
      expect(root.kind, GameRootKind.documents);
      expect(root.path, '$documents/game');
    });

    test('允许直接用游戏原名文件夹（临时测试场景）', () async {
      final bundle = '${sandbox.path}/bundle';
      final documents = '${sandbox.path}/docs';
      const original = '【KRKR】【汉化高压】魔法使之夜';
      for (final name in GameRootResolver.requiredFiles) {
        writeFile('$documents/$original/$name');
      }

      final root = await GameRootResolver.resolve(
        bundlePath: bundle,
        documentsPath: documents,
      );

      expect(root.found, isTrue);
      expect(root.path, '$documents/$original');
    });

    test('全都没有时返回未找到，并给出「找过哪些路径 + 各自缺什么」', () async {
      final bundle = '${sandbox.path}/bundle';
      final documents = '${sandbox.path}/docs';

      final root = await GameRootResolver.resolve(
        bundlePath: bundle,
        documentsPath: documents,
      );

      expect(root.found, isFalse);
      expect(root.kind, GameRootKind.none);
      // 失败页要靠这两份清单自查，不能是空的
      expect(root.searched.length, 6);
      expect(root.missing.length, 6);
      expect(root.describe(), contains('未找到'));
    });

    test('macOS 包内布局（Contents/Resources/game）同样能命中', () async {
      final bundle = '${sandbox.path}/X.app';
      final documents = '${sandbox.path}/docs';
      for (final name in GameRootResolver.requiredFiles) {
        writeFile('$bundle/Contents/Resources/game/$name');
      }

      final root = await GameRootResolver.resolve(
        bundlePath: bundle,
        documentsPath: documents,
      );

      expect(root.found, isTrue);
      expect(root.kind, GameRootKind.bundled);
    });

    test('必需文件存在但为空（0 字节）时视为缺失', () async {
      final bundle = '${sandbox.path}/bundle';
      final documents = '${sandbox.path}/docs';
      for (final name in GameRootResolver.requiredFiles) {
        writeFile('$bundle/game/$name');
      }
      // data.xp3 清空：截断的下载/拷贝必须被发现
      File('$bundle/game/data.xp3').writeAsBytesSync(<int>[]);

      final root = await GameRootResolver.resolve(
        bundlePath: bundle,
        documentsPath: documents,
      );

      expect(root.found, isFalse);
      expect(root.missing.first, contains('data.xp3'));
    });
  });

  group('DLog 分级日志', () {
    late Directory sandbox;

    setUp(() {
      sandbox = Directory.systemTemp.createTempSync('won_log_test_');
    });

    tearDown(() {
      if (sandbox.existsSync()) sandbox.deleteSync(recursive: true);
    });

    test('写入后能在内存尾部与文件里同时看到', () async {
      await DLog.init(directory: sandbox.path, minLevel: DLogLevel.debug);
      DLog.i('unit', '一段中文日志 with english mixed');

      final tail = DLog.tail(10);
      expect(tail.any((line) => line.contains('一段中文日志')), isTrue);

      final onDisk = await File(DLog.instance.filePath).readAsString();
      expect(onDisk, contains('一段中文日志'));
      expect(onDisk, contains('[unit]'));
    });

    test('低于当前级别的日志被丢弃', () async {
      await DLog.init(directory: sandbox.path, minLevel: DLogLevel.warn);
      DLog.i('unit', '这条 info 不应出现');
      DLog.e('unit', '这条 error 应当出现');

      final tail = DLog.tail(50);
      expect(tail.any((line) => line.contains('不应出现')), isFalse);
      expect(tail.any((line) => line.contains('应当出现')), isTrue);
    });

    test('日志文件被外部删掉后仍能自愈（LiveContainer 重签名场景）', () async {
      await DLog.init(directory: sandbox.path, minLevel: DLogLevel.debug);
      final file = File(DLog.instance.filePath);
      file.deleteSync();
      expect(file.existsSync(), isFalse);

      DLog.i('unit', '删掉之后继续写');

      expect(file.existsSync(), isTrue);
      expect(await file.readAsString(), contains('删掉之后继续写'));
    });

    test('多行内容用续行标记，不会污染下一条记录的解析', () async {
      await DLog.init(directory: sandbox.path, minLevel: DLogLevel.debug);
      DLog.e('unit', '第一行\n第二行');

      final lines = (await File(DLog.instance.filePath).readAsString()).split('\n');
      final head = lines.firstWhere((line) => line.contains('第一行'));
      // 头行必须是「时间 级别 [tag] 内容」的标准形状
      expect(head, matches(RegExp(r'^\d{2}:\d{2}:\d{2}\.\d{3} ERROR \[unit\] ')));
      // 续行以竖线开头，因此能区分「新记录」与「上一条的后续」
      final tailIndex = lines.indexWhere((line) => line.contains('第二行'));
      expect(tailIndex, greaterThan(0));
      expect(lines[tailIndex].trimLeft().startsWith('| '), isTrue);
    });
  });
}
