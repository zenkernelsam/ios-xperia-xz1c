// WitchOnTheHolyNight iOS · 分级 Debug 日志
//
// 作者：Qoder（AI 协作），需求方：ciscohe
// 变更：初版 —— 为了让「真机上出问题时不必连电脑」成为可能。
//
// 为什么不是一个 print 包装
// ------------------------
// 这个工程要排查的问题全部发生在**真机 + LiveContainer**里，而且绝大多数是
// 「静默失败」：引擎没起来、脚本 404、字体解析不出来、纹理拿不到帧……
// 它们不会让进程崩溃，只会让画面不动或一片方框。所以日志必须满足四条：
//
//   1. **分级**：`trace` 级专门给「每帧/每次输入」这种高频噪声，
//      `info` 级给生命周期，`error` 级给必须一眼看到的东西。
//      默认打开到 debug，面板里可以临时提到 trace 复现细节。
//   2. **只追加、超限自动轮转**：单文件上限 1 MiB，超了滚成 `.1`。
//      真机上一次排查可能连续跑很久，不能让它把磁盘写满，
//      也不能因为一次回溯而丢掉最关键的**开头**（启动期日志在 `.1` 里）。
//   3. **写盘前先确认文件还在**：iOS/LiveContainer 的容器路径会因重签名、
//      迁容器而变化，文件可能被系统回收。实测教训是「父目录还在、文件没了」
//      会让 append 静默失败 —— 所以每次写之前都检查存在性并按需重建。
//   4. **永不抛异常**：日志本身绝不能成为新的故障源（比如磁盘满、
//      目录只读）。任何写盘失败都降级为内存记录 + 一条一次性提示。
//
// 输出同时走 `debugPrint`，所以 `flutter logs` 里能看到一模一样的内容。

import 'dart:async';
import 'dart:convert';
import 'dart:io';

import 'package:flutter/foundation.dart';

/// 日志级别。数值越大越重要；`_minLevel` 以下直接丢弃。
enum DLogLevel { trace, debug, info, warn, error }

extension DLogLevelName on DLogLevel {
  /// 固定宽度，便于人眼在面板里对齐。
  String get tag => switch (this) {
    DLogLevel.trace => 'TRACE',
    DLogLevel.debug => 'DEBUG',
    DLogLevel.info => 'INFO ',
    DLogLevel.warn => 'WARN ',
    DLogLevel.error => 'ERROR',
  };
}

class DLog {
  DLog._();

  static final DLog instance = DLog._();

  /// 单文件上限：1 MiB。超过就滚成 `.1`（旧日志保留一轮，够回溯到启动期）。
  static const int defaultMaxBytes = 1 << 20;

  /// 面板里显示的行数上限。
  static const int _memoryLines = 800;

  String _filePath = '';
  bool _ready = false;
  int _maxBytes = defaultMaxBytes;

  /// 写盘失败只提示一次，避免刷屏把真正的问题淹掉。
  bool _reportedWriteFailure = false;

  final List<String> _lines = <String>[];

  DLogLevel _minLevel = kDebugMode ? DLogLevel.debug : DLogLevel.info;

  String get filePath => _filePath;
  DLogLevel get minLevel => _minLevel;
  bool get isReady => _ready;

  /// 初始化：确定日志文件路径并给出可读的启动横幅。
  ///
  /// [directory] 应为 App 的 Documents 目录（LiveContainer 下同样适用）。
  static Future<void> init({
    required String directory,
    String fileName = 'WitchOnTheHolyNight-debug.log',
    DLogLevel minLevel = DLogLevel.debug,
    int maxBytes = defaultMaxBytes,
  }) async {
    final self = instance;
    self._minLevel = minLevel;
    // init 代表「新会话」：清空内存缓冲。
    // 不清会有一个真实际后果：测试里每轮 init 都换沙箱目录，但 tail() 返回的
    // 却是历次运行的混合 —— 实测就因此让「首帧只应记一条」与「看门狗不应误报」
    // 两个断言假失败。生产里 init 只调一次，行为不变。
    self._lines.clear();
    self._reportedWriteFailure = false;
    // maxBytes 可注入：轮转逻辑必须可测（真实默认值 1 MiB，写满它太慢）
    self._maxBytes = maxBytes;
    self._filePath = '$directory${Platform.pathSeparator}$fileName';
    self._ensureFile();
    self._ready = true;
    self._write(
      DLogLevel.info,
      'log',
      '日志已就绪 level=${minLevel.name} file=${self._filePath} '
          'debug=$kDebugMode profile=$kProfileMode release=$kReleaseMode',
    );
  }

  /// 面板里切换详细程度（排查时提到 trace）。
  static void setMinLevel(DLogLevel level) {
    instance._minLevel = level;
    instance._write(DLogLevel.info, 'log', '日志级别已切换为 ${level.name}');
  }

  // ---- 各级别入口（tag 用 `模块` 语义，便于 grep）--------------------------

  static void t(String tag, String message) => instance._write(DLogLevel.trace, tag, message);
  static void d(String tag, String message) => instance._write(DLogLevel.debug, tag, message);
  static void i(String tag, String message) => instance._write(DLogLevel.info, tag, message);

  /// 告警。与 [e] 一样可携带异常上下文 —— 长期运行里“可恢复的异常”很常见
  /// （重试前先告警），那时仍需要栈信息，否则事后无法定位。
  static void w(String tag, String message, [Object? error, StackTrace? stack]) {
    instance._write(DLogLevel.warn, tag, _withCause(message, error, stack));
  }

  static void e(String tag, String message, [Object? error, StackTrace? stack]) {
    instance._write(DLogLevel.error, tag, _withCause(message, error, stack));
  }

  /// 把异常与调用栈接到消息后面（续行用 `↳` 标记，便于人眼与 grep 区分）。
  static String _withCause(String message, Object? error, StackTrace? stack) {
    if (error == null && stack == null) return message;
    final buffer = StringBuffer(message);
    if (error != null) buffer.write('\n    ↳ $error');
    if (stack != null) buffer.write('\n$stack');
    return buffer.toString();
  }

  /// 把一段多行文本（如引擎自身的启动日志）逐行并入。
  ///
  /// 按行内 spdlog 级别标签分流：形如 `[core] [error] …`。
  /// 修正前所有行都按 [level]（默认 info）写入 → 引擎真实报错在统计里
  /// 显示「ERROR 0 条」的假象。这里把 [error]/[critical]/[warn] 提级；
  /// **[debug]/[trace] 故意不降级** —— 取证全靠它们（iOS 前缀映射等），
  /// 若降级到 debug，release 构建（minLevel=info）会整段丢掉。
  static void block(String tag, String text, {DLogLevel level = DLogLevel.info}) {
    for (final line in const LineSplitter().convert(text)) {
      if (line.trim().isEmpty) continue;
      instance._write(_lineLevel(line, level), tag, line);
    }
  }

  static DLogLevel _lineLevel(String line, DLogLevel fallback) {
    if (line.contains('[critical]') || line.contains('[error]')) {
      return DLogLevel.error;
    }
    if (line.contains('[warn]') || line.contains('[warning]')) {
      return DLogLevel.warn;
    }
    return fallback;
  }

  // ---- 读取（面板 / 导出）-------------------------------------------------

  /// 最近的 [count] 行，供面板展示。
  static List<String> tail([int count = 200]) {
    final lines = instance._lines;
    if (lines.length <= count) return List<String>.unmodifiable(lines);
    return List<String>.unmodifiable(lines.sublist(lines.length - count));
  }

  /// 读整个文件（文件不存在时退回内存缓冲），供「复制完整日志」用。
  static Future<String> readAll() async {
    final self = instance;
    try {
      final file = File(self._filePath);
      if (self._filePath.isNotEmpty && file.existsSync()) {
        return await file.readAsString();
      }
    } catch (err) {
      self._write(DLogLevel.warn, 'log', '读取日志文件失败：$err');
    }
    return self._lines.join('\n');
  }

  static Future<void> clear() async {
    final self = instance;
    self._lines.clear();
    try {
      final file = File(self._filePath);
      if (self._filePath.isNotEmpty && file.existsSync()) {
        await file.writeAsString('');
      }
    } catch (_) {}
  }

  // ---- 内部实现 ----------------------------------------------------------

  void _write(DLogLevel level, String tag, String message) {
    if (level.index < _minLevel.index) return;

    final now = DateTime.now();
    final stamp = '${_two(now.hour)}:${_two(now.minute)}:${_two(now.second)}'
        '.${now.millisecond.toString().padLeft(3, '0')}';
    // 单行化：多行内容（如异常栈）改成竖线开头，避免破坏「一行一条」的结构
    final flat = message.replaceAll('\r\n', '\n').replaceAll('\n', '\n            | ');
    final line = '$stamp ${level.tag} [$tag] $flat';

    _lines.add(line);
    if (_lines.length > _memoryLines) {
      _lines.removeRange(0, _lines.length - _memoryLines);
    }

    // 同时给 flutter logs
    debugPrint(line);

    if (!_ready || _filePath.isEmpty) return;
    _ensureFile();
    try {
      final file = File(_filePath);
      if (file.lengthSync() > _maxBytes) _rotate(file);
      file.writeAsStringSync('$line\n', mode: FileMode.append, flush: false);
    } catch (err) {
      if (!_reportedWriteFailure) {
        _reportedWriteFailure = true;
        debugPrint('$line\n            | (写盘失败，后续只保留内存日志：$err)');
      }
    }
  }

  /// 写盘前的存在性检查：父目录被回收 / 文件被清掉都要能自愈。
  void _ensureFile() {
    if (_filePath.isEmpty) return;
    try {
      final file = File(_filePath);
      if (!file.existsSync()) {
        file.parent.createSync(recursive: true);
        file.writeAsStringSync('', flush: true);
      }
    } catch (_) {
      // 这里绝不能抛：初始化阶段失败也要让调用方继续跑
    }
  }

  void _rotate(File file) {
    try {
      final backup = File('$_filePath.1');
      if (backup.existsSync()) backup.deleteSync();
      file.renameSync(backup.path);
      File(_filePath).writeAsStringSync('', flush: true);
      _write(DLogLevel.info, 'log', '日志超过 ${_maxBytes ~/ 1024} KiB，已轮转到 $backup');
    } catch (_) {
      // 轮转失败就继续在同文件上追加，只是会更大一些
    }
  }

  static String _two(int value) => value.toString().padLeft(2, '0');
}
