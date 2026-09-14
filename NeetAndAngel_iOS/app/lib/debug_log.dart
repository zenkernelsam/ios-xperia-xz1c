import 'dart:async';
import 'dart:io';

import 'package:flutter/foundation.dart';
import 'package:path_provider/path_provider.dart';

/// 把运行期日志写到 App 的 Documents 目录。
///
/// 为什么不用 debugPrint 就够了
/// ---------------------------
/// 「白屏 / 起不来」这类问题的全部线索都在启动那几秒里，而真机上不方便
/// 连电脑看控制台。写进 Documents 之后，用户可以用「文件」App 直接把日志
/// 拷出来发给开发者（本 App 已开 UIFileSharingEnabled，该目录可见），
/// 不必依赖 Xcode 或 Safari 远程调试。
///
/// 三条纪律
/// --------
/// 1. **日志不能成为故障源**：任何写失败都吞掉，绝不影响 App 运行；
/// 2. **同步入队、异步落盘**：高频日志（每一次 HTTP 请求）不能卡住主线程；
/// 3. **单文件有上限**：超过就重建，避免长期运行把存储写满。
class DebugLog {
  DebugLog._();

  static const String fileName = 'NeetAndAngel-debug.log';

  /// 单文件上限。超过就删掉重来——日志的价值在"最近发生了什么"，
  /// 而不是历史全量，被写满存储反而会变成新的故障源。
  static const int maxBytes = 1024 * 1024;

  static File? _file;
  static final List<String> _pending = <String>[];
  static bool _flushing = false;

  /// 日志文件的绝对路径；未初始化时返回提示串（可直接显示给用户）。
  static String get path => _file?.path ?? '(日志未初始化)';

  static bool get isReady => _file != null;

  /// 初始化。必须在写入任何日志之前调用。
  ///
  /// [overrideDirectory] 只为测试注入——真机上走 path_provider 的 Documents。
  static Future<void> init({Directory? overrideDirectory}) async {
    try {
      final directory = overrideDirectory ?? await getApplicationDocumentsDirectory();
      final file = File('${directory.path}${Platform.pathSeparator}$fileName');
      if (await file.exists() && await file.length() > maxBytes) {
        await file.delete();
      }
      _file = file;
      append('======== NeetAndAngel 调试日志 ========');
      append('启动时间   : ${DateTime.now().toIso8601String()}');
      append('日志路径   : ${file.path}');
      append('Documents  : ${directory.path}');
      append('可执行文件 : ${Platform.resolvedExecutable}');
      append('系统       : ${Platform.operatingSystem} ${Platform.operatingSystemVersion}');
    } catch (_) {
      // 拿不到目录（极端情况）也不应阻断启动，只是没有文件日志而已。
      _file = null;
    }
  }

  /// 追加一行。同时打到控制台，方便连着电脑时两边看。
  static void append(String message) {
    debugPrint('[NeetAndAngel] $message');
    if (_file == null) return;
    _pending.add('${_stamp()}  $message');
    unawaited(_flush());
  }

  /// 把整个日志读回来（“复制日志”按钮用）。
  ///
  /// 与 [read] 的区别：这个不截断。文件本身有 1 MiB 上限，
  /// 所以一次全读回内存是安全的。
  static Future<String> readAll() async {
    final file = _file;
    if (file == null) return '(日志未初始化)';
    try {
      if (!await file.exists()) return '(日志文件不存在)';
      return await file.readAsString();
    } catch (error) {
      return '(读取日志失败: $error)';
    }
  }

  /// 把当前日志读回来（给面板展示用，只取末尾部分）。
  static Future<String> read({int maxCharacters = 4000}) async {
    final file = _file;
    if (file == null) return '(日志未初始化)';
    try {
      if (!await file.exists()) return '(日志文件不存在)';
      final text = await file.readAsString();
      if (text.length <= maxCharacters) return text;
      // 只给末尾：故障线索通常在最后发生的那几行。
      return '…（仅显示末尾 $maxCharacters 字符）\n'
          '${text.substring(text.length - maxCharacters)}';
    } catch (error) {
      return '(读取日志失败: $error)';
    }
  }

  static Future<void> clear() async {
    _pending.clear();
    try {
      final file = _file;
      if (file != null && await file.exists()) await file.delete();
    } catch (_) {
      // 忽略
    }
  }

  static String _stamp() {
    final now = DateTime.now();
    String two(int value) => value.toString().padLeft(2, '0');
    return '${two(now.hour)}:${two(now.minute)}:${two(now.second)}.'
        '${now.millisecond.toString().padLeft(3, '0')}';
  }

  /// 串行落盘：用一个"是否正在写"的标记保证同一时刻只有一条写链，
  /// 避免并发 append 交错写坏文件。
  static Future<void> _flush() async {
    if (_flushing) return;
    _flushing = true;
    try {
      while (_pending.isNotEmpty) {
        final file = _file;
        if (file == null) return;
        final batch = _pending.join('\n');
        _pending.clear();
        try {
          // 注意：`File.length()` 在**文件不存在时会抛异常**，必须先 exists()。
          // 第一版漏了这一步，异常被下面的 catch 吞掉后直接 return，
          // 结果是「首批日志被丢弃、文件永远建不出来」——真机上的表现就是
          // 功能都正常、但 Documents 里根本没有日志文件。
          final existing = await file.exists() ? await file.length() : 0;
          var prefix = '';
          if (existing > maxBytes) {
            await file.delete();
            prefix = '${_stamp()}  日志超过 ${maxBytes ~/ 1024} KiB，已重建\n';
          }
          await file.writeAsString(
            '$prefix$batch\n',
            mode: FileMode.append,
            flush: true,
          );
        } catch (_) {
          // 单次写失败就放弃这一批，不重试、不上抛。
          return;
        }
      }
    } finally {
      _flushing = false;
    }
  }
}
