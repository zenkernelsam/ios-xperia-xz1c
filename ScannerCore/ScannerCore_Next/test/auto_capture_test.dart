// auto_capture_test.dart — 自动拍摄状态机 + 帧判定回归
// 覆盖: 无框/弱框/贴边/蝴蝶结/畸变/远近 → suggestion; 0.7s 倒计时启停语义
import 'package:flutter_test/flutter_test.dart';
import 'package:scanner_core_engine/scanner_core_engine.dart';
import 'package:scanner_core_next/pipeline/auto_capture.dart';

ScQuadNorm quad(List<(double, double)> pts, {double conf = 0.6}) =>
    ScQuadNorm([for (final p in pts) (x: p.$1, y: p.$2)], confidence: conf);

void main() {
  final an = CaptureFrameAnalyzer();

  group('CaptureFrameAnalyzer', () {
    test('无框 → none/invalid', () {
      final v = an.analyze(null);
      expect(v.edgesValid, isFalse);
      expect(v.suggestion, CaptureSuggestion.none);
    });

    test('正常大文档 → ok', () {
      final v = an.analyze(quad(
          [(0.15, 0.15), (0.85, 0.15), (0.85, 0.9), (0.15, 0.9)]));
      expect(v.edgesValid, isTrue);
      expect(v.suggestion, CaptureSuggestion.ok);
    });

    test('贴边文档 → frameDoc (不自动拍)', () {
      for (final pts in [
        [(0.0, 0.2), (0.8, 0.2), (0.8, 0.8), (0.0, 0.8)],   // 左贴边
        [(0.2, 0.2), (1.0, 0.2), (1.0, 0.8), (0.2, 0.8)],   // 右贴边
        [(0.2, 0.0), (0.8, 0.0), (0.8, 0.7), (0.2, 0.7)],   // 上贴边
        [(0.2, 0.3), (0.8, 0.3), (0.8, 1.0), (0.2, 1.0)],   // 下贴边
      ]) {
        expect(an.analyze(quad(pts)).suggestion, CaptureSuggestion.frameDoc,
            reason: pts.toString());
      }
    });

    test('蝴蝶结/自交 → invalid', () {
      final v = an.analyze(quad(
          [(0.2, 0.2), (0.2, 0.8), (0.8, 0.2), (0.8, 0.8)])); // 交叉序
      expect(v.edgesValid, isFalse);
    });

    test('太小 → moveCloser', () {
      final v = an.analyze(quad(
          [(0.4, 0.4), (0.6, 0.4), (0.6, 0.6), (0.4, 0.6)]));
      expect(v.suggestion, CaptureSuggestion.moveCloser);
    });

    test('过斜 → holdStraight', () {
      // 顶窄底宽的梯形: 底角 ~54° <55° 门限
      final v = an.analyze(quad(
          [(0.49, 0.25), (0.51, 0.25), (0.94, 0.85), (0.06, 0.85)]));
      expect(v.suggestion, CaptureSuggestion.holdStraight);
    });
  });

  group('AutoCaptureManager (SPAutoCaptureManager)', () {
    test('armed 前 possible=true 不启动倒计时', () async {
      var fired = 0;
      final m = AutoCaptureManager(onFire: () => fired++,
          onProgress: (_) {});
      m.start(initialDelay: 0.05); // 50ms 武装延迟
      m.updatePossibility(true);
      expect(m.counting, isFalse);
      await Future.delayed(const Duration(milliseconds: 80));
      m.updatePossibility(true);
      expect(m.counting, isTrue);
      m.stop();
    });

    test('持续 ok ≥0.7s → fire', () async {
      var fired = 0;
      double lastP = 0;
      final m = AutoCaptureManager(
          onFire: () => fired++, onProgress: (p) => lastP = p);
      m.start(initialDelay: 0);
      m.updatePossibility(true);
      await Future.delayed(const Duration(milliseconds: 850));
      expect(fired, 1);
      expect(lastP, 1.0);
    });

    test('中途丢框 → 立即复位不 fire', () async {
      var fired = 0;
      final m = AutoCaptureManager(onFire: () => fired++,
          onProgress: (_) {});
      m.start(initialDelay: 0);
      m.updatePossibility(true);
      await Future.delayed(const Duration(milliseconds: 350));
      m.updatePossibility(false); // 丢框
      await Future.delayed(const Duration(milliseconds: 500));
      expect(fired, 0);
      expect(m.counting, isFalse);
      // 重新 ok → 重新计时 (不是续跑)
      m.updatePossibility(true);
      await Future.delayed(const Duration(milliseconds: 800));
      expect(fired, 1);
      m.stop();
    });

    test('possible 抖动但未满 0.7s → 不 fire', () async {
      var fired = 0;
      final m = AutoCaptureManager(onFire: () => fired++,
          onProgress: (_) {});
      m.start(initialDelay: 0);
      for (var i = 0; i < 5; i++) {
        m.updatePossibility(true);
        await Future.delayed(const Duration(milliseconds: 120));
        m.updatePossibility(false);
        await Future.delayed(const Duration(milliseconds: 30));
      }
      expect(fired, 0);
      m.stop();
    });
  });
}
