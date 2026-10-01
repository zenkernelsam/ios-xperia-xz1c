// WitchOnTheHolyNight iOS · 游戏资源定位与迁移
//
// 作者：Qoder（AI 协作），需求方：ciscohe
// 变更：初版 —— 支撑「全资源包 / 精简包」两种 IPA 形态。
//
// 为什么要两套路径、还要能迁移
// ---------------------------
// 本作资源约 **1.04 GiB**（8 个 .xp3 + patch.tjs + xp3filter.tjs + plugin/）。
// 如果每个调试包都把它打进去：
//   · 出包慢（每次都要拷贝并压缩 1 GB）；
//   · LiveContainer 导入慢；
//   · 而调试阶段我们改的是**代码与配置**，资源几乎不变。
//
// 所以沿用本仓库既有形态（见 NeetAndAngel_iOS）：
//   · `full` 包：资源随包（`Runner.app/game/`），导入即可玩；
//   · `lite` 包：不含资源，资源放 App 的 Documents —— **日常 debug 用这个**。
//
// 两个包是**同一个二进制、同一个 Bundle Identifier**，所以是同一个 App：
// 覆盖安装不会新建容器，Documents 里的资源与存档都留着。
//
// 关键推论（决定了迁移存在的意义）：
//   **覆盖安装会整体替换 App 包，包内那份 game/ 会随旧包一起消失。**
//   所以「full 包第一次启动」时要把包内资源拷进 Documents —— 这件事只能
//   在还装着 full 包的时候做，之后换成 lite 包才安全。

import 'dart:async';
import 'dart:io';

import 'debug_log.dart';

/// 资源所在位置。
enum GameRootKind {
  /// 随包内置（full IPA）：`Runner.app/game/`
  bundled,

  /// 放在 Documents（lite IPA 或迁移后）：`<Documents>/game/`
  documents,

  /// 没找到。
  none,
}

class GameRoot {
  GameRoot({
    required this.path,
    required this.kind,
    required this.searched,
    required this.missing,
    required this.archiveBytes,
  });

  /// 资源根目录；未找到时为 null。
  final String? path;
  final GameRootKind kind;

  /// 所有找过的候选路径（失败页要逐条列出来，否则真机上没法判断）。
  final List<String> searched;

  /// 缺失的关键文件。
  final List<String> missing;

  /// 已找到的 .xp3 总体积，用于在日志里确认资源是否完整。
  final int archiveBytes;

  bool get found => path != null;

  String describe() {
    final kindText = switch (kind) {
      GameRootKind.bundled => '包内资源',
      GameRootKind.documents => 'Documents 资源',
      GameRootKind.none => '未找到',
    };
    if (!found) return '$kindText（已找过 ${searched.length} 处）';
    return '$kindText ${path!} '
        '(${(archiveBytes / 1048576).toStringAsFixed(1)} MiB)';
  }
}

class GameRootResolver {
  GameRootResolver._();

  /// 工程目录（松散文件）里必须存在的东西。
  ///
  /// 重要（实测改过一次）：**不再在这里要求 data.xp3**！
  /// 引擎的 AutoMountXP3 只扫工程目录的**父目录**里的 *.xp3
  /// （core/base/impl/StorageImpl.cpp:1523-1545，且跳过与工程目录同名的归档），
  /// 也就是说归档与工程目录是**同级**关系。早期版本把 xp3 写在这里，
  /// 布局改对之后反而会误判成「资源不完整」。
  static const List<String> requiredFiles = <String>[
    'xp3filter.tjs',
  ];

  /// 其余归档：缺了游戏能起来但会缺内容，只告警不判失败。
  static const List<String> expectedArchives = <String>[
    '启动游戏.xp3',
    'image.xp3',
    'bg.xp3',
    'rule.xp3',
    'fg.xp3',
    'sound.xp3',
    'bgm.xp3',
  ];

  /// 依次尝试：包内 → Documents 的各种常见落点。
  ///
  /// 最后一项是游戏原始的文件夹名，方便「直接从电脑拷进来」的临时测试场景。
  static Future<GameRoot> resolve({
    required String bundlePath,
    required String documentsPath,
    String resourceFolderName = 'game',
    String appFolderName = 'WitchOnTheHolyNight',
    String originalFolderName = '【KRKR】【汉化高压】魔法使之夜',
  }) async {
    final separator = Platform.pathSeparator;
    // 包内布局两个平台不一样，但**都算「随包内置」**：
    //   iOS   ：Runner.app/game/                （build_ipa.sh 往这里放）
    //   macOS ：X.app/Contents/Resources/game/  （build_app.sh 往这里放）
    //
    // 最后一项是「Documents 的上一级」：没用包内资源时，很可能被你直接拖到了
    // 容器根（LiveContainer 下的 Documents 父目录就是容器根）。这里先用
    // `Directory(...).parent` 算出真实路径，而不是拼一个带 `..` 的字符串 ——
    // 否则失败页与日志里会打印 `/xx/Documents/../game` 这种不好对照的路径。
    final parentOfDocuments = Directory(documentsPath).parent.path;
    final candidates = <(String, GameRootKind)>[
      ('$bundlePath$separator$resourceFolderName', GameRootKind.bundled),
      ('$bundlePath${separator}Contents${separator}Resources$separator$resourceFolderName',
          GameRootKind.bundled),
      ('$documentsPath$separator$resourceFolderName', GameRootKind.documents),
      ('$documentsPath$separator$appFolderName', GameRootKind.documents),
      ('$documentsPath$separator$originalFolderName', GameRootKind.documents),
      ('$parentOfDocuments$separator$resourceFolderName', GameRootKind.documents),
    ];

    final searched = <String>[];
    final missingReport = <String>[];

    for (final (candidate, kind) in candidates) {
      searched.add(candidate);
      final dir = Directory(candidate);
      if (!dir.existsSync()) {
        missingReport.add('$candidate（目录不存在）');
        continue;
      }
      final missing = <String>[];
      for (final name in requiredFiles) {
        final file = File('$candidate$separator$name');
        if (!file.existsSync() || file.lengthSync() == 0) missing.add(name);
      }
      if (missing.isNotEmpty) {
        missingReport.add('$candidate（缺 ${missing.join(', ')}）');
        continue;
      }
      final parentPath = Directory(candidate).parent.path;
      final bytes = await _sumArchiveBytes(candidate) +
          await _sumArchiveBytes(parentPath);
      // 归档可能在工程目录本身（自然放法），也可能在它的父目录（引擎要求的布局）。
      // 两边都查，仅当两处都没有时才告警 —— 缺归档不判失败（见 prepareEngineRoot）。
      final absent = <String>[
        for (final name in expectedArchives)
          if (!File('$candidate$separator$name').existsSync() &&
              !File('$parentPath$separator$name').existsSync())
            name,
      ];
      // ★ [0024] 一个归档都没有的目录**永远起不来**（startup.tjs 在 xp3 里），
      // 不能算命中——否则「迁移到一半」的残缺目录会盖过包内完整资源，
      // 直接落失败页（0024 真机实证：迁移漏拷同级 xp3 后 0023 包变砖）。
      if (bytes == 0) {
        missingReport.add('$candidate（有工程文件但零归档，视为不完整）');
        DLog.w('root', '跳过不完整候选目录：$candidate（无任何 .xp3）');
        continue;
      }
      if (absent.isNotEmpty) {
        DLog.w('root', '资源目录 $candidate 及其同级都缺少预期归档：${absent.join(', ')}');
      }
      DLog.i('root', '命中资源目录(${kind.name}) $candidate');
      await _logFontReadiness(candidate);
      return GameRoot(
        path: candidate,
        kind: kind,
        searched: searched,
        missing: absent,
        archiveBytes: bytes,
      );
    }

    DLog.e('root', '未找到可用资源目录。候选与缺失情况：\n${missingReport.join('\n')}');
    return GameRoot(
      path: null,
      kind: GameRootKind.none,
      searched: searched,
      missing: missingReport,
      archiveBytes: 0,
    );
  }

  /// 中文字体就绪度检查。
  ///
  /// 为什么要专门查这个：本作**唯一一个足以让整个移植白忙一场**的坑就是
  /// 「能进游戏、有声音、但文字全是方框」。它由三件事共同决定：
  ///   1. 资源目录里得有我们放进去的 CJK 字体（引擎自带字体链没有本作可用的中文字体）；
  ///   2. 得有 `Kirikiroid2Preference.xml` 把 `default_font` 指向它
  ///      （引擎在 EngineLoop::StartupFrom 里会自动加载该文件）；
  ///   3. 字体文件本身要非空。
  /// 三条任意一条不满足都会表现成方框，所以这里逐条记日志，真机上能一眼定位。
  static Future<void> _logFontReadiness(String directory) async {
    final separator = Platform.pathSeparator;
    final font = File('$directory${separator}font${separator}DroidSansFallback.ttf');
    final pref = File('$directory${separator}Kirikiroid2Preference.xml');

    if (!font.existsSync()) {
      DLog.w('font', '未找到 CJK 字体（${font.path}）—— '
          '中文会显示为方框。请执行 tools/prepare_cjk_font.sh');
    } else if (font.lengthSync() == 0) {
      DLog.e('font', 'CJK 字体存在但为 0 字节（${font.path}），拷贝可能被中断');
    } else {
      DLog.i('font', 'CJK 字体就位：${(font.lengthSync() / 1048576).toStringAsFixed(1)} MiB');
    }

    if (!pref.existsSync()) {
      DLog.w('font', '未找到 ${pref.path} —— 引擎不会知道用哪个默认字体，'
          '同样会方框。请执行 tools/prepare_cjk_font.sh');
      return;
    }
    try {
      final text = await pref.readAsString();
      if (text.contains('default_font') && text.contains('DroidSansFallback')) {
        DLog.i('font', '字体偏好已生效：default_font → DroidSansFallback');
      } else {
        DLog.w('font', '字体偏好文件存在，但里面没有指向 DroidSansFallback 的 '
            'default_font 项：${pref.path}');
      }
    } catch (err) {
      DLog.w('font', '读取字体偏好文件失败：$err');
    }
  }

  /// 把「自然放法的资源目录」整理成引擎要求的布局，返回**应当交给引擎的路径**。
  ///
  /// 引擎的硬事实（实测确认，见 core/base/impl/StorageImpl.cpp:1523-1545）：
  /// AutoMountXP3 只扫**工程目录的父目录**里的 *.xp3，并跳过与工程目录同名的归档。
  /// 而自然放法是「一个文件夹装着所有 xp3 + 松散脚本」—— 那样一个 xp3 都不会被
  /// 挂载，表现为启动失败：Cannot find storage startup.tjs（它就在 data.xp3 里）。
  ///
  /// 做法：**不搬 1 GiB 文件**，而是在缓存目录里建一个符号链接布局：
  ///   `staging/project`      → 指向真正的工程目录（松散脚本/字体/偏好都在里面）
  ///   `staging/<name>.xp3`   → 指向各个归档
  /// 再把 `staging/project` 交给引擎，它的父目录扫描就能看到这些 xp3。
  ///
  /// 三种情形：
  ///   1) xp3 已在同级（随包 full 情形）→ 直接用原目录，零开销；
  ///   2) xp3 在工程目录里（用户放 Documents / 原始压缩包情形）→ 建垫片；
  ///   3) 两处都没 xp3 → 保持原目录返回并告警（让失败页去报原因）。
  ///
  /// 任何一步失败都**回退**成直接返回原目录：宁可保持原状，也要比“更坏”好。
  static Future<String> prepareEngineRoot({
    required String rootPath,
    required String stagingParent,
  }) async {
    final sep = Platform.pathSeparator;
    List<String> xp3In(String dir) {
      try {
        final d = Directory(dir);
        if (!d.existsSync()) return const <String>[];
        final list = d
            .listSync(followLinks: false)
            .whereType<File>()
            .map((f) => f.path)
            .where((p) => p.toLowerCase().endsWith('.xp3'))
            .toList();
        list.sort();
        return list;
      } catch (err) {
        DLog.w('root', '枚举归档失败（$dir）：$err');
        return const <String>[];
      }
    }

    final insideRoot = xp3In(rootPath);
    final inParent = xp3In(Directory(rootPath).parent.path);

    if (insideRoot.isEmpty && inParent.isNotEmpty) {
      DLog.i('root', '布局已符合引擎要求：xp3 在工程目录同级（${inParent.length} 个）');
      return rootPath;
    }
    if (insideRoot.isEmpty) {
      DLog.w('root', '工程目录本身与同级都没有 xp3 —— 引擎不会挂载任何归档（先看失败页）');
      return rootPath;
    }

    try {
      final staging = Directory('$stagingParent${sep}engine_layout');
      final stagingPath = staging.path;
      if (staging.existsSync()) staging.deleteSync(recursive: true);
      staging.createSync(recursive: true);
      final projectLink = Link('$stagingPath${sep}project');
      projectLink.createSync(rootPath, recursive: true);
      for (final xp3 in insideRoot) {
        final name = xp3.split(sep).last;
        Link('$stagingPath$sep$name').createSync(xp3, recursive: true);
      }
      final linkCount = insideRoot.length;
      DLog.i('root', '已为引擎建好符号链接布局：$staging.path '
          '（project → 工程目录，另有 $linkCount 个 xp3 链接）');
      return projectLink.path;
    } catch (err, stack) {
      DLog.w('root', '创建符号链接布局失败（$err）—— 回退为直接使用原目录', err, stack);
      return rootPath;
    }
  }

  static Future<int> _sumArchiveBytes(String directory) async {
    var total = 0;
    try {
      await for (final entity in Directory(directory).list(followLinks: false)) {
        if (entity is! File) continue;
        if (!entity.path.toLowerCase().endsWith('.xp3')) continue;
        total += await entity.length();
      }
    } catch (err) {
      DLog.w('root', '统计归档体积失败：$err');
    }
    return total;
  }
}

/// full 包 → Documents 的一次性迁移。
///
/// 设计要点（都是踩过或预判过的坑）：
///   · **可续跑**：只拷「缺失或体积不符」的文件，中断后重跑不会白干；
///   · **只增不删**：不动目标里已有的其它文件；
///   · **先落位后校验**：拷完逐个比体积，全一致才回报成功。
class GameMigrator {
  GameMigrator._();

  /// 是否值得迁移：包内找到了资源、且 Documents 里还没有。
  static bool shouldOffer(GameRoot root, String documentsPath) {
    return root.kind == GameRootKind.bundled;
  }

  static Future<bool> migrate({
    required String from,
    required String documentsPath,
    String resourceFolderName = 'game',
    void Function(String message, double progress)? onProgress,
  }) async {
    final separator = Platform.pathSeparator;
    final target = '$documentsPath$separator$resourceFolderName';
    DLog.i('migrate', '开始迁移资源：$from → $target');
    try {
      Directory(target).createSync(recursive: true);
      // (相对路径或文件名, 源绝对路径, 目标绝对路径)
      final jobs = <(String, File, File)>[];

      // ★ [0024] 关键修复：包内布局是「game/ 工程目录 + 同级散放 *.xp3」
      // （引擎 AutoMountXP3 只扫工程目录的**父目录**）。旧版只列 from/
      // 下的文件 → 49 个小文件拷完了、同级 8 个 xp3（~1GB）一个没动，
      // 迁移后缺归档 → 启动报 Cannot find storage startup.tjs。
      // 现在 xp3 走父目录 → documentsPath/ 同级落位。
      final fromParent = Directory(from).parent.path;
      await for (final entity in Directory(fromParent)
          .list(recursive: false, followLinks: false)) {
        if (entity is File &&
            entity.path.toLowerCase().endsWith('.xp3')) {
          final name = entity.path.substring(fromParent.length + 1);
          jobs.add((name, File(entity.path),
              File('$documentsPath$separator$name')));
        }
      }

      // 工程目录松散文件 → documentsPath/game/，排除对 iOS 无用的垃圾
      // （模拟器/ 里的安卓 apk 等；打包侧已同步排除，双保险）。
      final junkRe = RegExp(
          r'(^|[\\/])模拟器([\\/]|$)|(^|[\\/])(\.DS_Store|Thumbs\.db|desktop\.ini)$|\.(apk|exe)$',
          caseSensitive: false);
      await for (final entity in Directory(from).list(recursive: true, followLinks: false)) {
        if (entity is! File) continue;
        final relative = entity.path.substring(from.length + 1);
        if (junkRe.hasMatch(relative) || junkRe.hasMatch(entity.path)) {
          DLog.i('migrate', '跳过垃圾文件：$relative');
          continue;
        }
        jobs.add((relative, File(entity.path),
            File('$target$separator$relative')));
      }

      DLog.i('migrate', '待处理文件 ${jobs.length} 个');

      var copied = 0;
      var skipped = 0;
      var doneBytes = 0;
      final totalBytes =
          jobs.fold<int>(0, (sum, j) => sum + j.$2.lengthSync());

      for (final (relative, file, destination) in jobs) {
        final sourceSize = file.lengthSync();
        if (destination.existsSync() && destination.lengthSync() == sourceSize) {
          skipped++;
        } else {
          destination.parent.createSync(recursive: true);
          file.copySync(destination.path);
          copied++;
        }
        doneBytes += sourceSize;
        onProgress?.call(relative, totalBytes == 0 ? 1 : doneBytes / totalBytes);
      }

      // 先落位后校验：体积逐个对齐才算成功
      var mismatched = 0;
      for (final (relative, file, destination) in jobs) {
        if (!destination.existsSync() || destination.lengthSync() != file.lengthSync()) {
          mismatched++;
          DLog.e('migrate', '校验不符：$relative');
        }
      }
      DLog.i('migrate', '迁移结束：新拷 $copied，跳过 $skipped，校验不符 $mismatched');
      return mismatched == 0;
    } catch (err, stack) {
      DLog.e('migrate', '迁移失败（可重跑续传）', err, stack);
      return false;
    }
  }
}
