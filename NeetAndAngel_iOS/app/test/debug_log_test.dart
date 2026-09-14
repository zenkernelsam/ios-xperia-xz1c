import 'dart:io';

import 'package:flutter_test/flutter_test.dart';
import 'package:neet_and_angel/debug_log.dart';

/// `DebugLog` 的测试。
///
/// 这一组是补写的——第一版这个文件**没有测试**，于是漏掉了一个致命 bug：
/// `_flush()` 里先做 `await file.length()` 判断大小上限，而 Dart 的
/// `File.length()` 在**文件不存在时会抛异常**，异常被吞掉后直接 return，
/// 结果「第一批日志就被丢弃、文件永远建不出来」。
/// 在真机上的表现就是：功能都正常，但 Documents 里根本没有日志文件。
void main() {
  late Directory sandbox;

  setUp(() {
    sandbox = Directory.systemTemp.createTempSync('debug_log_test');
  });

  tearDown(() {
    if (sandbox.existsSync()) sandbox.deleteSync(recursive: true);
  });

  File logFile() => File('${sandbox.path}/${DebugLog.fileName}');

  test('首次写入就会真正建出文件（回归：length() 在文件不存在时会抛异常）', () async {
    expect(logFile().existsSync(), isFalse);

    await DebugLog.init(overrideDirectory: sandbox);
    DebugLog.append('第一条');
    // 落盘是异步的，等一小会儿让它完成。
    await Future<void>.delayed(const Duration(milliseconds: 300));

    expect(DebugLog.isReady, isTrue);
    expect(logFile().existsSync(), isTrue,
        reason: '首条日志就应该把文件建出来；若为 false，说明第一批日志被丢弃了');
    expect(logFile().readAsStringSync(), contains('第一条'));
  });

  test('多条日志都会落盘，且带时间戳前缀', () async {
    await DebugLog.init(overrideDirectory: sandbox);
    for (var index = 0; index < 20; index++) {
      DebugLog.append('第 $index 条');
    }
    await Future<void>.delayed(const Duration(milliseconds: 400));

    final text = logFile().readAsStringSync();
    for (var index = 0; index < 20; index++) {
      expect(text, contains('第 $index 条'));
    }
    // 时间戳形如 12:34:56.789，用正则粗校一下格式。
    expect(RegExp(r'\d{2}:\d{2}:\d{2}\.\d{3}').hasMatch(text), isTrue);
  });

  test('init 会写入启动环境信息', () async {
    await DebugLog.init(overrideDirectory: sandbox);
    await Future<void>.delayed(const Duration(milliseconds: 300));

    final text = logFile().readAsStringSync();
    expect(text, contains('NeetAndAngel 调试日志'));
    expect(text, contains('日志路径'));
    expect(text, contains('可执行文件'));
  });

  test('read() 只返回末尾部分，并给出截断提示', () async {
    await DebugLog.init(overrideDirectory: sandbox);
    DebugLog.append('A' * 500);
    DebugLog.append('结尾标记');
    await Future<void>.delayed(const Duration(milliseconds: 300));

    final tail = await DebugLog.read(maxCharacters: 100);
    expect(tail, contains('仅显示末尾'));
    expect(tail, contains('结尾标记'));
  });

  test('clear() 删掉文件后，还能重新写出来（不因文件消失而卡死）', () async {
    await DebugLog.init(overrideDirectory: sandbox);
    DebugLog.append('清理前');
    await Future<void>.delayed(const Duration(milliseconds: 300));
    expect(logFile().existsSync(), isTrue);

    await DebugLog.clear();
    expect(logFile().existsSync(), isFalse);

    // 关键：清空后必须还能继续写，而不是卡在“文件不存在”上。
    DebugLog.append('清理后');
    await Future<void>.delayed(const Duration(milliseconds: 300));
    expect(logFile().existsSync(), isTrue);
    expect(logFile().readAsStringSync(), contains('清理后'));
  });

  test('目录不可写时不抛异常，只是没有文件日志', () async {
    final missing = Directory('${sandbox.path}/nope/deeper');
    await DebugLog.init(overrideDirectory: missing);
    // 直接 append 也不应抛：日志绝不能成为故障源。
    expect(() => DebugLog.append('写不进去也不能炸'), returnsNormally);
    await Future<void>.delayed(const Duration(milliseconds: 200));
  });
}
