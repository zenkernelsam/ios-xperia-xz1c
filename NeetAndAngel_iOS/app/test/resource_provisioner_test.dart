import 'dart:io';

import 'package:flutter_test/flutter_test.dart';
import 'package:neet_and_angel/resource_provisioner.dart';

/// 建一个「像游戏根」的目录：三个锚点 + 若干资源，含非 ASCII 文件名与空格
/// （真机上的资源就是这种名字，必须一并能拷过去）。
Directory buildFakeGame(Directory parent, {int extraFiles = 8}) {
  final root = Directory('${parent.path}/game')..createSync(recursive: true);
  File('${root.path}/index.html').writeAsStringSync('<html>ok</html>');
  Directory('${root.path}/data/system').createSync(recursive: true);
  File('${root.path}/data/system/Config.tjs')
      .writeAsStringSync(';configSave     = webstorage');
  Directory('${root.path}/data/scenario').createSync(recursive: true);
  File('${root.path}/data/scenario/first.ks').writeAsStringSync('*start');
  Directory('${root.path}/data/bgm').createSync(recursive: true);
  File('${root.path}/data/bgm/曲 名.m4a')
      .writeAsBytesSync(List<int>.generate(2048, (i) => i % 256));
  final riko = Directory('${root.path}/data/sound/riko')..createSync(recursive: true);
  for (var i = 0; i < extraFiles; i += 1) {
    File('${riko.path}/se_$i.m4a')
        .writeAsBytesSync(List<int>.generate(512, (j) => (i + j) % 256));
  }
  return root;
}

/// 递归收集目录下所有文件的 (相对路径, 字节内容)，用于逐字节比对。
Map<String, List<int>> snapshot(Directory root) {
  final result = <String, List<int>>{};
  for (final entity in root.listSync(recursive: true)) {
    if (entity is File) {
      result[entity.path.substring(root.path.length)] = entity.readAsBytesSync();
    }
  }
  return result;
}

void main() {
  late Directory sandbox;
  late Directory source;
  late Directory target;

  setUp(() {
    sandbox = Directory.systemTemp.createTempSync('provisioner_test');
    source = buildFakeGame(Directory('${sandbox.path}/bundle'));
    target = Directory('${sandbox.path}/documents/game');
    Directory(target.parent.path).createSync(recursive: true);
  });

  tearDown(() {
    if (sandbox.existsSync()) sandbox.deleteSync(recursive: true);
  });

  test('锚点判定：齐全才算就绪', () async {
    expect(await ResourceProvisioner.looksReady(source), isTrue);

    final incomplete = Directory('${sandbox.path}/half/game')..createSync(recursive: true);
    File('${incomplete.path}/index.html').writeAsStringSync('<html></html>');
    // 只有 index.html，缺另外两个锚点 —— 半个拷贝必须判为未就绪。
    expect(await ResourceProvisioner.looksReady(incomplete), isFalse);

    expect(await ResourceProvisioner.looksReady(Directory('${sandbox.path}/nope')), isFalse);
  });

  test('完整迁移：文件数、相对路径与内容逐字节一致（含非 ASCII 名）', () async {
    final provisioner = ResourceProvisioner(source: source, target: target);
    expect(await provisioner.needed, isTrue);

    final expected = snapshot(source);
    final result = await provisioner.run();

    expect(result, isNotNull);
    expect(result!.files, expected.length);
    expect(await ResourceProvisioner.looksReady(target), isTrue);

    final actual = snapshot(target);
    expect(actual.keys.toSet(), expected.keys.toSet());
    for (final entry in expected.entries) {
      expect(actual[entry.key], entry.value, reason: '内容不一致: ${entry.key}');
    }
  });

  test('落位是原子的：成功前不存在目标目录，成功后才出现', () async {
    final provisioner = ResourceProvisioner(source: source, target: target);
    expect(target.existsSync(), isFalse);
    await provisioner.run();
    expect(target.existsSync(), isTrue);
    // 暂存目录必须已被 rename 掉，不能残留。
    expect(provisioner.staging.existsSync(), isFalse);
  });

  test('目标已就绪时不重复迁移，也不会覆盖已有数据', () async {
    final provisioner = ResourceProvisioner(source: source, target: target);
    await provisioner.run();

    // 往目标里塞一个哨兵文件。若这里被判为「需要迁移」并重新拷贝，
    // 哨兵会被 target.delete(recursive:true) 清掉 —— 那正是要避免的「误覆盖」。
    final sentinel = File('${target.path}/.sentinel')..writeAsStringSync('keep');
    expect(await provisioner.needed, isFalse);

    final again = await provisioner.run();
    expect(again, isNotNull);
    expect(again!.skipped, isTrue, reason: '已就绪时 run() 应当直接返回而不动目标');
    expect(again.files, 0);
    expect(sentinel.existsSync(), isTrue, reason: '已就绪时绝不能覆盖目标目录');
  });

  test('取消：目标不出现，暂存目录保留以便续跑', () async {
    final provisioner = ResourceProvisioner(source: source, target: target);
    var seen = 0;
    final result = await provisioner.run(
      onProgress: (_) => seen += 1,
      shouldCancel: () => true, // 第一个文件之前就取消
    );

    expect(result, isNull);
    expect(target.existsSync(), isFalse, reason: '取消后绝不能留下可被当成游戏根的目标目录');
    expect(seen, 0);
  });

  test('续跑：取消后再跑一次能成功，且内容完整', () async {
    final provisioner = ResourceProvisioner(source: source, target: target);

    // shouldCancel 每个条目调用一次：前 4 次放行，之后取消。
    // （不能用「文件数达到某个值」触发取消：本测试的样本量小于进度回调的
    //   32 文件节流阈值，回调根本不会触发。）
    var calls = 0;
    final first = await provisioner.run(shouldCancel: () => ++calls > 4);
    expect(first, isNull, reason: '应被取消');
    expect(target.existsSync(), isFalse);

    // 第一次被取消后，暂存目录应保留部分成果（这正是续跑的依据）。
    final total = await provisioner.plan();
    final stagedAfterCancel = snapshot(provisioner.staging);
    expect(stagedAfterCancel, isNotEmpty);
    expect(stagedAfterCancel.length, lessThan(total.files));

    final result = await provisioner.run();

    expect(result, isNotNull);
    final expected = snapshot(source);
    final actual = snapshot(target);
    expect(actual.keys.toSet(), expected.keys.toSet(), reason: '续跑必须补齐所有文件');
    for (final entry in expected.entries) {
      expect(actual[entry.key], entry.value);
    }
    expect(result!.files, expected.length);
  });

  test('进度：单调不减，最终等于 plan 的总量', () async {
    final provisioner = ResourceProvisioner(source: source, target: target);
    final total = await provisioner.plan();

    final samples = <ProvisionProgress>[];
    final result = await provisioner.run(onProgress: samples.add);

    expect(result, isNotNull);
    expect(samples, isNotEmpty);
    for (var i = 1; i < samples.length; i += 1) {
      expect(samples[i].copiedFiles, greaterThanOrEqualTo(samples[i - 1].copiedFiles));
      expect(samples[i].copiedBytes, greaterThanOrEqualTo(samples[i - 1].copiedBytes));
    }
    expect(samples.last.copiedFiles, total.files);
    expect(samples.last.copiedBytes, total.bytes);
    expect(samples.last.fraction, 1.0);
    expect(samples.last.totalFiles, total.files);
  });

  test('humanBytes 输出可读单位', () {
    expect(ProvisionProgress.humanBytes(0), '0 B');
    expect(ProvisionProgress.humanBytes(512), '512 B');
    expect(ProvisionProgress.humanBytes(2048), '2.0 KiB');
    expect(ProvisionProgress.humanBytes(7 * 1024 * 1024 * 1024), '7.0 GiB');
  });
}
