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
import 'dart:typed_data';

import 'package:flutter_test/flutter_test.dart';
import 'package:witchontheholynight/debug_log.dart';
import 'package:witchontheholynight/frame_dump.dart';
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
      // Documents 里是完整的一份（[0024] 起候选目录必须至少有一个 xp3，
      // 否则引擎挂载零归档必然起不来——残缺目录不能算命中）
      for (final name in GameRootResolver.requiredFiles) {
        writeFile('$documents/game/$name');
      }
      writeFile('$documents/data.xp3', 128);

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
      writeFile('$documents/$original/data.xp3', 128); // [0024] 零归档不算命中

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
      writeFile('$bundle/Contents/Resources/data.xp3', 128); // [0024] 零归档不算命中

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
      // 把必需文件清空：截断的下载/拷贝必须被发现（0 字节 = 缺失）
      File('$bundle/game/${GameRootResolver.requiredFiles.first}')
          .writeAsBytesSync(<int>[]);

      final root = await GameRootResolver.resolve(
        bundlePath: bundle,
        documentsPath: documents,
      );

      expect(root.found, isFalse);
      // 缺失原因要出现在日志里（失败页与真机排查都靠它）——
      // 勿再断言 data.xp3：归档现在归 AutoMountXP3 管，不在必需松散文件里。
      expect(
        DLog.tail(200).any((line) => line.contains('xp3filter.tjs')),
        isTrue,
      );
    });
  });

  // ---- 引擎布局垫片（实测血泪：引擎只挂载工程目录**父目录**里的 xp3）----
  group('引擎布局垫片 prepareEngineRoot', () {
    late Directory sandbox;

    setUp(() {
      sandbox = Directory.systemTemp.createTempSync('won_layout_test_');
    });

    tearDown(() {
      if (sandbox.existsSync()) sandbox.deleteSync(recursive: true);
    });

    void writeFile(String path, [int bytes = 16]) {
      final file = File(path);
      file.parent.createSync(recursive: true);
      file.writeAsBytesSync(List<int>.filled(bytes, 0x41));
    }

    test('xp3 已在工程目录同级 → 原样返回（零开销，随包 full 情形）', () async {
      final bundle = '${sandbox.path}/bundle';
      Directory('$bundle/game').createSync(recursive: true);
      writeFile('$bundle/game/xp3filter.tjs');
      writeFile('$bundle/data.xp3', 4096);

      final enginePath = await GameRootResolver.prepareEngineRoot(
        rootPath: '$bundle/game',
        stagingParent: sandbox.path,
      );

      expect(enginePath, '$bundle/game');
    });

    test('xp3 在工程目录内 → 建符号链接垫片（不搬 1 GiB 文件）', () async {
      final bundle = '${sandbox.path}/bundle';
      Directory('$bundle/game').createSync(recursive: true);
      writeFile('$bundle/game/xp3filter.tjs');
      writeFile('$bundle/game/data.xp3', 4096);
      writeFile('$bundle/game/bg.xp3', 4096);

      final enginePath = await GameRootResolver.prepareEngineRoot(
        rootPath: '$bundle/game',
        stagingParent: sandbox.path,
      );

      // 返回的是垫片里的 project 链接；它的**同级**应当能看到 xp3 ——
      // 那正是引擎 AutoMountXP3 扫描的位置。
      expect(enginePath, endsWith('engine_layout/project'));
      final parent = File(enginePath).parent.path;
      final siblings = Directory(parent)
          .listSync()
          .map((e) => e.path.split(Platform.pathSeparator).last)
          .toList();
      expect(siblings, contains('data.xp3'));
      expect(siblings, contains('bg.xp3'));
      // 垫片里指向的工程目录必须真的能读到松散文件
      expect(File('$enginePath/xp3filter.tjs').existsSync(), isTrue);
    });
  });

  // ---- 帧导出（无截图权限时看画面的唯一途径）----
  group('帧导出 dumpFrameBmp', () {
    late Directory sandbox;

    setUp(() {
      sandbox = Directory.systemTemp.createTempSync('won_dump_test_');
    });

    tearDown(() {
      if (sandbox.existsSync()) sandbox.deleteSync(recursive: true);
    });

    test('写出合法 BMP 头，且像素是 BGR + 行倒序', () {
      // 2x2：只有左上角像素是不透明红（RGBA）
      final rgba = Uint8List(4 * 2 * 2);
      rgba[0] = 255;
      rgba[1] = 0;
      rgba[2] = 0;
      rgba[3] = 255;

      final path = dumpFrameBmp(
        rgba: rgba,
        width: 2,
        height: 2,
        directory: sandbox.path,
        index: 7,
      );

      expect(path, isNotNull);
      expect(path, endsWith('frame_0007.bmp'));
      final bytes = File(path!).readAsBytesSync();
      int u16(int o) => bytes[o] | (bytes[o + 1] << 8);
      int u32(int o) =>
          bytes[o] | (bytes[o + 1] << 8) | (bytes[o + 2] << 16) | (bytes[o + 3] << 24);

      // BMP 每行 4 字节对齐：2 像素 x 3 字节 = 6 → 补齐到 8
      expect(bytes.length, 54 + 8 * 2);
      expect(u32(2), bytes.length); // 文件大小
      expect(u32(10), 54); // 像素数据偏移
      expect(u32(14), 40); // 信息头大小
      expect(u32(18), 2); // 宽
      expect(u32(22), 2); // 高（正数=自下而上）
      expect(u16(28), 24); // 位深
      // 第一行是图像的“最后一行”（全零），第二行才是左上角那个红点：BGR=00 00 FF
      expect(bytes[54], 0x00);
      expect(bytes[54 + 8], 0x00);
      expect(bytes[54 + 8 + 1], 0x00);
      expect(bytes[54 + 8 + 2], 0xFF);
    });

    test('数据长度不足时拒绝导出（不写坏文件、不抛异常）', () {
      final path = dumpFrameBmp(
        rgba: Uint8List(8),
        width: 4,
        height: 4,
        directory: sandbox.path,
        index: 1,
      );
      expect(path, isNull);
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

  group('DLog 轮转（单文件上限）', () {
    late Directory sandbox;

    setUp(() {
      sandbox = Directory.systemTemp.createTempSync('won_rotate_test_');
    });

    tearDown(() {
      if (sandbox.existsSync()) sandbox.deleteSync(recursive: true);
    });

    test('超过上限时滚成 .1，当前文件保持有界，最新日志不丢', () async {
      // maxBytes 可注入正是为了这里：真默认值 1 MiB 写满太慢
      await DLog.init(
        directory: sandbox.path,
        minLevel: DLogLevel.debug,
        maxBytes: 400,
      );
      for (var i = 0; i < 20; i++) {
        DLog.i('rot', '第 $i 条 ${'x' * 40}');
      }

      final backup = File('${DLog.instance.filePath}.1');
      expect(backup.existsSync(), isTrue, reason: '超过上限后应滚出 .1');
      expect(await backup.length(), greaterThan(0));

      final current = File(DLog.instance.filePath);
      final currentText = await current.readAsString();
      // 最新一条必须在当前文件里
      expect(currentText, contains('第 19 条'));
      // 轮转是有界的：当前文件不应无限变大
      expect(await current.length(), lessThan(400 + 200));
      // 轮转会留下痕迹（真机上看到它就知道日志被切过）
      expect(currentText, contains('已轮转'));
    });

    test('一次写入就把日志推过上限时也能正常轮转', () async {
      await DLog.init(
        directory: sandbox.path,
        minLevel: DLogLevel.debug,
        maxBytes: 120,
      );
      DLog.i('rot', 'A' * 80);
      DLog.i('rot', 'B' * 200); // 这一条写前会看到长度已超限
      final backup = File('${DLog.instance.filePath}.1');
      expect(backup.existsSync(), isTrue);
    });
  });

  group('GameMigrator 资源迁移', () {
    late Directory sandbox;
    late String source;
    late String documents;

    setUp(() async {
      sandbox = Directory.systemTemp.createTempSync('won_migrate_test_');
      source = '${sandbox.path}/bundle/game';
      documents = '${sandbox.path}/docs';
      Directory(documents).createSync(recursive: true);
      // 把日志也指到本组的沙箱：否则 GameMigrator 打的日志会落到上一组（日志轮转）
      // 已经被删除的沙箱路径上 —— DLog 的自愈逻辑会把那个目录**重新建出来**，
      // 结果在 /tmp 里留下一堆空目录。
      await DLog.init(directory: sandbox.path, minLevel: DLogLevel.info);
    });

    tearDown(() {
      if (sandbox.existsSync()) sandbox.deleteSync(recursive: true);
    });

    void write(String relative, int bytes) {
      final file = File('$source/$relative');
      file.parent.createSync(recursive: true);
      file.writeAsBytesSync(List<int>.filled(bytes, 0x42));
    }

    test('拷贝全部文件（含嵌套）并回报递增到 100%', () async {
      write('data.xp3', 1024);
      write('xp3filter.tjs', 16);
      write('plugin/windowex.dll.sig', 8);
      write('font/DroidSansFallback.ttf', 64);

      final progress = <double>[];
      final ok = await GameMigrator.migrate(
        from: source,
        documentsPath: documents,
        onProgress: (_, value) => progress.add(value),
      );

      expect(ok, isTrue);
      expect(File('$documents/game/data.xp3').existsSync(), isTrue);
      expect(File('$documents/game/plugin/windowex.dll.sig').existsSync(), isTrue);
      expect(File('$documents/game/font/DroidSansFallback.ttf').existsSync(), isTrue);
      expect(progress, isNotEmpty);
      expect(progress.last, closeTo(1, 0.0001));
      // 单调递增（进度条不会来回跳）
      for (var i = 1; i < progress.length; i++) {
        expect(progress[i], greaterThanOrEqualTo(progress[i - 1]));
      }
    });

    test('重复执行会跳过已一致文件（可续跑，不白干）', () async {
      write('data.xp3', 2048);
      write('image.xp3', 512);
      expect(await GameMigrator.migrate(from: source, documentsPath: documents), isTrue);

      final target = File('$documents/game/data.xp3');
      final before = target.lastModifiedSync();
      await Future<void>.delayed(const Duration(milliseconds: 1100));

      expect(await GameMigrator.migrate(from: source, documentsPath: documents), isTrue);
      // 跳过意味着没被重写：修改时间不变
      expect(target.lastModifiedSync(), before);
    });

    test('只增不删：目标目录里已有的无关文件保持原样', () async {
      write('data.xp3', 256);
      final keep = File('$documents/game/keep-me.txt')
        ..parent.createSync(recursive: true)
        ..writeAsStringSync('user data');

      expect(await GameMigrator.migrate(from: source, documentsPath: documents), isTrue);
      expect(keep.existsSync(), isTrue);
      expect(await keep.readAsString(), 'user data');
    });

    test('目标文件被截断时会重新拷贝（先落位后校验的意义）', () async {
      write('data.xp3', 4096);
      expect(await GameMigrator.migrate(from: source, documentsPath: documents), isTrue);

      final target = File('$documents/game/data.xp3');
      target.writeAsBytesSync(List<int>.filled(100, 0)); // 模拟拷到一半被中断
      expect(target.lengthSync(), 100);

      expect(await GameMigrator.migrate(from: source, documentsPath: documents), isTrue);
      expect(target.lengthSync(), 4096);
    });

    // [0024] 真机事故回归：包内布局是 game/ + 同级散放 xp3；旧版只拷 game/
    // 内的 49 个小文件，漏掉全部同级归档 → 迁移后启动必报 startup.tjs 缺失。
    test('同级 xp3 迁到 Documents 根 + 垃圾文件不跟过去', () async {
      write('xp3filter.tjs', 16);
      write('patch.tjs', 32);
      write('模拟器/Kirikiroid2_1.3.9.apk', 100); // 垃圾：不该被迁走
      // 归档在包内是 game/ 的**同级**（Runner.app 根）
      File('${sandbox.path}/bundle/bg.xp3')
          .writeAsBytesSync(List<int>.filled(4096, 0x43));
      File('${sandbox.path}/bundle/启动游戏.xp3')
          .writeAsBytesSync(List<int>.filled(512, 0x44));

      expect(await GameMigrator.migrate(from: source, documentsPath: documents), isTrue);

      // xp3 落在 documentsPath 根（= 目标 game/ 的同级），跟引擎挂载布局一致
      expect(File('$documents/bg.xp3').lengthSync(), 4096);
      expect(File('$documents/启动游戏.xp3').lengthSync(), 512);
      // 松散文件在 game/ 里
      expect(File('$documents/game/xp3filter.tjs').existsSync(), isTrue);
      // 垃圾没跟过去
      expect(File('$documents/game/模拟器/Kirikiroid2_1.3.9.apk').existsSync(),
          isFalse);
    });
  });
}
