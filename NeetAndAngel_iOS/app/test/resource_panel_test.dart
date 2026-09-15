import 'dart:io';

import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:neet_and_angel/game_inventory.dart';
import 'package:neet_and_angel/main.dart';

/// `ResourcePanel` 的布局与文案测试。
///
/// 为什么要测这个面板：它被限制在固定高度里、而文案会随校验结果变长，
/// 一旦溢出在真机上就是黄黑条纹，但那只有在"迁移校验发现问题"这种
/// 不容易走到的分支里才出现。用 widget 测试把三种分支都渲染一遍最划算。
void main() {
  setUp(() {
    // 按本作真实场景设置：1280x720 横屏。
    final view = TestWidgetsFlutterBinding.instance.platformDispatcher.views.first;
    view.physicalSize = const Size(1280, 720);
    view.devicePixelRatio = 1.0;
  });

  tearDown(() {
    final view = TestWidgetsFlutterBinding.instance.platformDispatcher.views.first;
    view.resetPhysicalSize();
    view.resetDevicePixelRatio();
  });

  Widget wrap(Widget child) => MaterialApp(
        theme: ThemeData(useMaterial3: true, brightness: Brightness.dark),
        home: Scaffold(body: Stack(children: [child])),
      );

  ResourceUsage usage(int files, int bytes, {bool exists = true}) => ResourceUsage(
        label: '测试',
        directory: Directory('/x'),
        exists: exists,
        files: files,
        bytes: bytes,
      );

  Widget panel({
    GameInventory? inventory,
    TreeDiff? diff,
    bool needsProvisioning = false,
    bool resourcesDiffer = false,
    bool nativeVideoEnabled = false,
    ValueChanged<bool>? onToggleNativeVideo,
    bool measuring = false,
    String? logTail,
    String? appVersion,
    VoidCallback? onCopyLog,
    VoidCallback? onReturnToTitle,
    VoidCallback? onRecover,
    VoidCallback? onForceMigrate,
  }) =>
      wrap(
        ResourcePanel(
          inventory: inventory,
          measuring: measuring,
          migrationDiff: diff,
          needsProvisioning: needsProvisioning,
          resourcesDiffer: resourcesDiffer,
          nativeVideoEnabled: nativeVideoEnabled,
          onToggleNativeVideo: onToggleNativeVideo ?? (_) {},
          logTail: logTail,
          appVersion: appVersion,
          onRefresh: () async {},
          onReload: () {},
          onRecover: onRecover ?? () {},
          onCopyLog: onCopyLog ?? () {},
          onReturnToTitle: onReturnToTitle ?? () {},
          onForceMigrate: onForceMigrate ?? () {},
          onMigrate: () {},
          onClose: () {},
        ),
      );

  testWidgets('统计未完成时：显示占位而不崩、不溢出', (tester) async {
    await tester.pumpWidget(panel(measuring: true));

    expect(find.text('资源管理'), findsOneWidget);
    expect(find.text('统计中…'), findsOneWidget);
    expect(find.text('正在统计…'), findsOneWidget);
    expect(tester.takeException(), isNull);
  });

  testWidgets('两份共存：标出重复占用与可省空间', (tester) async {
    await tester.pumpWidget(panel(
      inventory: GameInventory(
        bundled: usage(6084, 3650000000),
        shared: usage(6084, 3650000000),
        saveBytes: 200000,
      ),
    ));

    expect(find.textContaining('去掉重复可省'), findsOneWidget);
    // 包内那一行应当被高亮（用颜色区分），至少两处都渲染出来了。
    expect(find.textContaining('覆盖安装后会消失'), findsOneWidget);
    expect(find.textContaining('跨更新保留'), findsOneWidget);
    expect(tester.takeException(), isNull);
  });

  testWidgets('只有 Documents（精简包场景）：不提示重复', (tester) async {
    await tester.pumpWidget(panel(
      inventory: GameInventory(
        bundled: usage(0, 0, exists: false),
        shared: usage(6084, 3650000000),
        saveBytes: null,
      ),
    ));

    expect(find.text('不存在'), findsOneWidget);
    expect(find.textContaining('去掉重复可省'), findsNothing);
    // 存档取不到时显示占位符而不是崩。
    expect(find.text('—'), findsOneWidget);
    expect(tester.takeException(), isNull);
  });

  testWidgets('需要迁移时：显示迁移按钮', (tester) async {
    await tester.pumpWidget(panel(
      inventory: GameInventory(
        bundled: usage(6084, 3650000000),
        shared: usage(0, 0),
        saveBytes: null,
      ),
      needsProvisioning: true,
    ));

    expect(find.text('迁移内置资源到 Documents'), findsOneWidget);
    expect(tester.takeException(), isNull);
  });

  testWidgets('校验通过：给出「现在可以换精简包」的明确指引', (tester) async {
    await tester.pumpWidget(panel(
      inventory: GameInventory(
        bundled: usage(6084, 3650000000),
        shared: usage(6084, 3650000000),
        saveBytes: null,
      ),
      diff: const TreeDiff(
        matchedFiles: 6084,
        matchedBytes: 3650000000,
        missingInTarget: <String>[],
        extraInTarget: <String>[],
        sizeMismatch: <String>[],
      ),
    ));

    expect(find.text('迁移校验：通过 ✅'), findsOneWidget);
    expect(find.textContaining('现在是安全的'), findsOneWidget);
    expect(find.textContaining('lite.ipa'), findsOneWidget);
    expect(tester.takeException(), isNull);
  });

  testWidgets('校验不通过：明确阻止换包并列出问题（这是最容易溢出的分支）', (tester) async {
    await tester.pumpWidget(panel(
      inventory: GameInventory(
        bundled: usage(6084, 3650000000),
        shared: usage(6080, 3600000000),
        saveBytes: null,
      ),
      diff: const TreeDiff(
        matchedFiles: 6080,
        matchedBytes: 3600000000,
        missingInTarget: <String>[
          'data/video/a.webm',
          'data/video/b.webm',
          'data/video/c.webm',
          'data/video/d.webm',
          'data/video/e.webm',
          'data/video/f.webm', // 第 6 个：应当被 take(5) 截掉
        ],
        extraInTarget: <String>['data/stray.txt'],
        sizeMismatch: <String>[
          'data/bgm/x.m4a（源 2048 / 目标 100 字节）',
          'data/bgm/y.m4a（源 2048 / 目标 100 字节）',
          'data/bgm/z.m4a（源 2048 / 目标 100 字节）',
        ],
      ),
    ));

    expect(find.text('迁移校验：发现问题 ❌'), findsOneWidget);
    expect(find.textContaining('先不要换成精简包'), findsOneWidget);
    // 只列前 5 条，避免列表过长把面板撑爆。
    expect(find.textContaining('data/video/f.webm'), findsNothing);
    expect(tester.takeException(), isNull);
  });

  testWidgets('有日志时：显示日志查看区（不必连电脑就能看）', (tester) async {
    await tester.pumpWidget(panel(
      inventory: GameInventory(
        bundled: usage(6084, 3650000000),
        shared: usage(6084, 3650000000),
        saveBytes: null,
      ),
      logTail: '10:00:01.000  资源解析结果: file\n'
          '10:00:02.000  本地服务已启动，端口 8123\n'
          '10:00:05.000  引擎状态(3s): {"tyrano":"object"}',
    ));

    expect(find.text('调试日志'), findsOneWidget);
    expect(find.textContaining('文件位置：'), findsOneWidget);
    // 日志内容本身也要渲染出来，否则这个区等于白加。
    expect(find.textContaining('引擎状态(3s)'), findsOneWidget);
    expect(tester.takeException(), isNull);
  });

  testWidgets('点「复制完整日志」会回调（一下点完直接粘贴，比手选实用）', (tester) async {
    var copied = 0;
    await tester.pumpWidget(panel(
      inventory: GameInventory(
        bundled: usage(6084, 3650000000),
        shared: usage(0, 0),
        saveBytes: null,
      ),
      logTail: '10:00:01.000  示例日志',
      onCopyLog: () => copied += 1,
    ));

    expect(find.text('复制完整日志'), findsOneWidget);
    // 面板内容会随功能增加而变长，这个按钮在底部——先滚动到它再点，
    // 否则 tap 会因为命中不到而静默失效（不报错、但回调不会触发）。
    await tester.ensureVisible(find.text('复制完整日志'));
    await tester.pumpAndSettle();
    await tester.tap(find.text('复制完整日志'));
    await tester.pumpAndSettle();

    expect(copied, 1);
    expect(tester.takeException(), isNull);
  });

  testWidgets('显示版本号（一眼看出装的是哪一版）', (tester) async {
    await tester.pumpWidget(panel(
      inventory: GameInventory(
        bundled: usage(6084, 3650000000),
        shared: usage(0, 0),
        saveBytes: null,
      ),
      appVersion: '1.0.1',
    ));

    expect(find.text('版本 1.0.1'), findsOneWidget);
    expect(tester.takeException(), isNull);
  });

  testWidgets('版本未知时不崩（通道不可用）', (tester) async {
    await tester.pumpWidget(panel(
      inventory: GameInventory(
        bundled: usage(6084, 3650000000),
        shared: usage(0, 0),
        saveBytes: null,
      ),
    ));

    expect(find.text('版本 未知'), findsOneWidget);
    expect(tester.takeException(), isNull);
  });

  testWidgets('点「返回标题」会先弹确认，确认后才回调', (tester) async {
    var returned = 0;
    await tester.pumpWidget(panel(
      inventory: GameInventory(
        bundled: usage(6084, 3650000000),
        shared: usage(0, 0),
        saveBytes: null,
      ),
      onReturnToTitle: () => returned += 1,
    ));

    await tester.tap(find.text('返回标题'));
    await tester.pumpAndSettle();
    // 未确认前不应触发跳转
    expect(returned, 0);
    expect(find.text('返回标题画面？'), findsOneWidget);

    await tester.tap(find.widgetWithText(FilledButton, '返回标题'));
    await tester.pumpAndSettle();
    expect(returned, 1);
    expect(tester.takeException(), isNull);
  });

  testWidgets('弹确认后选「取消」就不会返回标题', (tester) async {
    var returned = 0;
    await tester.pumpWidget(panel(
      inventory: GameInventory(
        bundled: usage(6084, 3650000000),
        shared: usage(0, 0),
        saveBytes: null,
      ),
      onReturnToTitle: () => returned += 1,
    ));

    await tester.tap(find.text('返回标题'));
    await tester.pumpAndSettle();
    await tester.tap(find.text('取消'));
    await tester.pumpAndSettle();

    expect(returned, 0);
    expect(tester.takeException(), isNull);
  });

  testWidgets('原生播放是实验特性：默认关闭，且能手动切换', (tester) async {
    final changes = <bool>[];
    await tester.pumpWidget(panel(
      inventory: GameInventory(
        bundled: usage(6084, 2857000000),
        shared: usage(6084, 2857000000),
        saveBytes: null,
      ),
      onToggleNativeVideo: changes.add,
    ));

    // 默认必须是关闭状态——它替换核心播放链路，不能默默生效
    final toggle = tester.widget<Switch>(find.byType(Switch));
    expect(toggle.value, isFalse);

    await tester.tap(find.byType(Switch));
    await tester.pumpAndSettle();
    expect(changes, [true]);
    expect(tester.takeException(), isNull);
  });

  testWidgets('资源不一致时：明确提示并提供覆盖迁移（否则 Documents 永远是旧的）', (tester) async {
    var forced = 0;
    await tester.pumpWidget(panel(
      inventory: GameInventory(
        bundled: usage(6084, 2857000000),
        shared: usage(6084, 3650000000),
        saveBytes: null,
      ),
      resourcesDiffer: true,
      onForceMigrate: () => forced += 1,
    ));

    expect(find.text('包内资源与 Documents 不一致'), findsOneWidget);
    await tester.tap(find.text('重新迁移（覆盖 Documents）'));
    await tester.pumpAndSettle();
    // 未确认前不应触发
    expect(forced, 0);
    expect(find.text('用包内资源覆盖 Documents？'), findsOneWidget);
    await tester.tap(find.widgetWithText(FilledButton, '覆盖'));
    await tester.pumpAndSettle();
    expect(forced, 1);
    expect(tester.takeException(), isNull);
  });

  testWidgets('资源一致时不显示覆盖提示', (tester) async {
    await tester.pumpWidget(panel(
      inventory: GameInventory(
        bundled: usage(6084, 2857000000),
        shared: usage(6084, 2857000000),
        saveBytes: null,
      ),
    ));

    expect(find.text('包内资源与 Documents 不一致'), findsNothing);
    expect(find.textContaining('重新迁移'), findsNothing);
    expect(tester.takeException(), isNull);
  });

  testWidgets('面板上有「画面变黑时点这里」的恢复按钮', (tester) async {
    var recovered = 0;
    await tester.pumpWidget(panel(
      inventory: GameInventory(
        bundled: usage(6084, 3650000000),
        shared: usage(0, 0),
        saveBytes: null,
      ),
      onRecover: () => recovered += 1,
    ));

    expect(find.textContaining('画面变黑时点这里'), findsOneWidget);
    await tester.tap(find.textContaining('画面变黑时点这里'));
    await tester.pumpAndSettle();
    expect(recovered, 1);
    expect(tester.takeException(), isNull);
  });

  testWidgets('无日志时：不显示日志查看区（不占位置）', (tester) async {
    await tester.pumpWidget(panel(
      inventory: GameInventory(
        bundled: usage(6084, 3650000000),
        shared: usage(0, 0),
        saveBytes: null,
      ),
    ));

    expect(find.text('调试日志'), findsNothing);
    expect(tester.takeException(), isNull);
  });
}
