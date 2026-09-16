// WitchOnTheHolyNight iOS · 输入坐标换算单测
//
// 作者：Qoder（AI 协作），需求方：ciscohe
// 变更：初版 —— 把「点得到但位置偏 / 边缘点不到」这类问题挡在上真机之前。
//
// 为什么要专门测这一层
// ------------------
// 画面是 `FittedBox(BoxFit.contain)` 呈现的：等比缩放 + 居中 + 留黑边。
// 触控坐标必须做**完全相反**的换算才能落到引擎的逻辑坐标系里。这一层错了的两个
// 典型表现，在真机上几乎无法归因：
//   · 点偏：以为「引擎触控没响应」，其实是坐标算错；
//   · 边缘点不到：黑边区域被 clamp 到画面外，菜单按钮点不中。
//
// 运行：cd app && flutter test test/engine_mapping_test.dart

import 'dart:ui' show Offset, Size;

import 'package:flutter_test/flutter_test.dart';
import 'package:witchontheholynight/engine_controller.dart';

void main() {
  group('mapToEngineSpace 坐标换算', () {
    test('控件与画面同宽高比时是等比缩放', () {
      // 1920x1080 的画面放进「正好同比例」的控件：不留边，系数 = 0.5
      final mapped = mapToEngineSpace(
        local: const Offset(480, 270),
        widgetSize: const Size(960, 540),
        surfaceWidth: 1920,
        surfaceHeight: 1080,
      );
      expect(mapped.dx, closeTo(960, 0.001));
      expect(mapped.dy, closeTo(540, 0.001));
    });

    test('画面中心永远映射到画面中心（留边时也成立）', () {
      const widget = Size(1200, 800); // 比 16:9 更方 → 左右留黑边
      final mapped = mapToEngineSpace(
        local: Offset(widget.width / 2, widget.height / 2),
        widgetSize: widget,
        surfaceWidth: 1920,
        surfaceHeight: 1080,
      );
      expect(mapped.dx, closeTo(960, 0.001));
      expect(mapped.dy, closeTo(540, 0.001));
    });

    test('左右黑边上的点被 clamp 到画面左右边缘', () {
      const widget = Size(1200, 800);
      // 该控件下：uniform = min(1200/1920, 800/1080) = 0.625
      // 绘制宽 = 1200*? 实际 = 1920*0.625 = 1200 > widget 宽？不会：min 已保证不溢出
      // 竖向上 uniform 由高度决定：800/1080 = 0.7407 > 0.625，故宽度方向是限制项
      final left = mapToEngineSpace(
        local: const Offset(-50, 400),
        widgetSize: widget,
        surfaceWidth: 1920,
        surfaceHeight: 1080,
      );
      final right = mapToEngineSpace(
        local: const Offset(5000, 400),
        widgetSize: widget,
        surfaceWidth: 1920,
        surfaceHeight: 1080,
      );
      expect(left.dx, 0);
      expect(right.dx, 1920);
      // 纵向落在画面内，不应被 clamp 成边界
      expect(left.dy, greaterThan(0));
      expect(left.dy, lessThan(1080));
    });

    test('上下黑边（宽画面放进窄控件）同样 clamp 到上下边缘', () {
      const widget = Size(1600, 500); // 很宽 → 上下留黑边
      final top = mapToEngineSpace(
        local: const Offset(800, -20),
        widgetSize: widget,
        surfaceWidth: 1920,
        surfaceHeight: 1080,
      );
      final bottom = mapToEngineSpace(
        local: const Offset(800, 9999),
        widgetSize: widget,
        surfaceWidth: 1920,
        surfaceHeight: 1080,
      );
      expect(top.dy, 0);
      expect(bottom.dy, 1080);
      // 横向仍在画面内
      expect(top.dx, greaterThan(0));
      expect(top.dx, lessThan(1920));
    });

    test('非整数缩放下的四角能对上（不留边场景）', () {
      // 画面 1280x720 放进 1000x562.5 —— 同比例，四角应严格对应
      const widget = Size(1000, 562.5);
      final topLeft = mapToEngineSpace(
        local: Offset.zero,
        widgetSize: widget,
        surfaceWidth: 1280,
        surfaceHeight: 720,
      );
      final bottomRight = mapToEngineSpace(
        local: const Offset(1000, 562.5),
        widgetSize: widget,
        surfaceWidth: 1280,
        surfaceHeight: 720,
      );
      expect(topLeft.dx, closeTo(0, 0.001));
      expect(topLeft.dy, closeTo(0, 0.001));
      expect(bottomRight.dx, closeTo(1280, 0.001));
      expect(bottomRight.dy, closeTo(720, 0.001));
    });

    test('控件尺寸为 0 时原样返回（启动瞬间的退化情况，不能崩也不能瞎算）', () {
      const local = Offset(12, 34);
      final mapped = mapToEngineSpace(
        local: local,
        widgetSize: Size.zero,
        surfaceWidth: 1920,
        surfaceHeight: 1080,
      );
      expect(mapped, local);
    });

    test('结果始终落在画面范围内（对任意极端输入都不越界）', () {
      const widget = Size(640, 1136); // 竖屏比例（虽然我们锁横屏，但要稳）
      for (final local in const [
        Offset(-9999, -9999),
        Offset(9999, -9999),
        Offset(-9999, 9999),
        Offset(9999, 9999),
        Offset(320, 568),
      ]) {
        final mapped = mapToEngineSpace(
          local: local,
          widgetSize: widget,
          surfaceWidth: 1920,
          surfaceHeight: 1080,
        );
        expect(mapped.dx, inInclusiveRange(0, 1920));
        expect(mapped.dy, inInclusiveRange(0, 1080));
      }
    });
  });
}
