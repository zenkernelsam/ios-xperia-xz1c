// pipeline_smoke_test.dart — 移植链路冒烟测试
// 覆盖: NN热图亚像素峰值 / OneEuro四边形滤波 / 稳像门控 /
//       PDF结构 / ScanPage SPReprocessingInfo 序列化往返
import 'dart:io';
import 'dart:typed_data';

import 'package:flutter_test/flutter_test.dart';
import 'package:image/image.dart' as img;
import 'package:scanner_core_next/models/scan_document.dart';
import 'package:scanner_core_next/pipeline/nn_heatmap.dart';
import 'package:scanner_core_next/pipeline/one_euro.dart';
import 'package:scanner_core_next/pipeline/photo_stabilizer.dart';
import 'package:scanner_core_next/services/image_codec.dart';
import 'package:scanner_core_next/services/pdf_writer.dart';

void main() {
  group('nnHeatmapPeak (border_heatmap_detector_v2 后处理)', () {
    test('单峰 argmax → 归一化坐标', () {
      final m = List<double>.filled(192 * 192, 0);
      m[50 * 192 + 60] = 0.9; // peak at (60,50)
      final r = nnHeatmapPeak(m, 192, 192);
      expect(r, isNotNull);
      expect(r!.$1.dx, closeTo((60 + 0.5) / 192, 1e-6));
      expect(r.$1.dy, closeTo((50 + 0.5) / 192, 1e-6));
      expect(r.$2, 0.9);
    });

    test('3×3 抛物线亚像素 — 右偏邻居更强 → 峰右移', () {
      final m = List<double>.filled(192 * 192, 0);
      const i = 50 * 192 + 60;
      m[i] = 0.8;
      m[i + 1] = 0.6; // 右邻
      m[i - 1] = 0.3; // 左邻
      m[i + 192] = 0.3;
      m[i - 192] = 0.3;
      final r = nnHeatmapPeak(m, 192, 192)!;
      // dx = 0.5*(0.3-0.6)/(0.3-1.6+0.6)=0.5*(-0.3)/(-0.7)≈0.214 → 峰右移
      expect(r.$1.dx, greaterThan((60 + 0.5) / 192));
      expect(r.$1.dx, lessThan((61 + 0.5) / 192));
    });

    test('峰值过低 → null', () {
      final m = List<double>.filled(192 * 192, 0);
      m[100] = 0.005; // < 0.01 门限
      expect(nnHeatmapPeak(m, 192, 192), isNull);
    });

    test('边界峰不越界访问', () {
      final m = List<double>.filled(192 * 192, 0);
      m[0] = 0.9; // 左上角 — 无邻居细化
      final r = nnHeatmapPeak(m, 192, 192)!;
      expect(r.$1.dx, closeTo(0.5 / 192, 1e-6));
      expect(r.$1.dy, closeTo(0.5 / 192, 1e-6));
    });
  });

  group('OneEuroQuadFilter (QuadEdgesFeatureFunnel)', () {
    List<({double x, double y})> sq(double ox, double oy) => [
          (x: 0.1 + ox, y: 0.1 + oy),
          (x: 0.9 + ox, y: 0.1 + oy),
          (x: 0.9 + ox, y: 0.9 + oy),
          (x: 0.1 + ox, y: 0.9 + oy),
        ];

    test('首帧直通', () {
      final f = OneEuroQuadFilter();
      final out = f.filter(sq(0, 0));
      expect(out[0].x, closeTo(0.1, 1e-6));
    });

    test('小抖动被阻尼 (静止方框+噪声 → 位移被压低)', () async {
      final f = OneEuroQuadFilter();
      f.filter(sq(0, 0));
      await Future<void>.delayed(const Duration(milliseconds: 33));
      // 0.005 幅值抖动输入 — 输出应明显小于输入偏移 (低速→强平滑)
      final out = f.filter(sq(0.005, 0));
      expect((out[0].x - 0.1).abs(), lessThan(0.005));
    });

    test('大位移快速跟随 (beta 自适应截止, dx 估计经低通)', () async {
      final f = OneEuroQuadFilter();
      for (var i = 0; i < 10; i++) {
        f.filter(sq(0, 0));
        await Future<void>.delayed(const Duration(milliseconds: 5));
      }
      var prev = f.filter(sq(0.3, 0))[0].x; // 首跳: dx 经 dcutoff 低通→小步
      expect(prev, greaterThan(0.1)); // 至少向新位置走
      // 后续帧: edx 累积 → cutoff 升高 → 快速收敛到 0.4
      for (var i = 0; i < 15; i++) {
        await Future<void>.delayed(const Duration(milliseconds: 5));
        final cur = f.filter(sq(0.3, 0))[0].x;
        expect(cur, greaterThanOrEqualTo(prev - 1e-6));
        prev = cur;
      }
      // 收敛中 — 16帧后 >0.2; 且超越纯低通(mincutoff)轨迹 ~0.216 证明自适应加速
      expect(prev, greaterThan(0.23));
    });

    test('reset 后首帧直通', () {
      final f = OneEuroQuadFilter();
      f.filter(sq(0.2, 0.2));
      f.reset();
      final out = f.filter(sq(0, 0));
      expect(out[0].x, closeTo(0.1, 1e-6));
    });
  });

  group('PhotoStabilizer (SPPhotoStabilizationManager)', () {
    test('连续稳样本 ≥2 → onStable 触发', () {
      var fired = 0;
      final s = PhotoStabilizer(onStable: () => fired++);
      // 重力 9.81 方向 y−, 无抖动, 零角速度
      s.feedAccel(0, -9.81, 0);
      s.feedGyro(0, 0, 0);
      s.feedAccel(0, -9.81, 0);
      s.feedGyro(0, 0, 0);
      s.feedAccel(0, -9.81, 0);
      s.feedGyro(0, 0, 0);
      expect(fired, 1);
      expect(s.isStable, isTrue);
    });

    test('抖动/旋转样本 → 不触发', () {
      var fired = 0;
      final s = PhotoStabilizer(onStable: () => fired++);
      // 幅值大幅震荡 (>0.03 平均偏差)
      for (var i = 0; i < 6; i++) {
        s.feedAccel(0, i.isEven ? -9.81 : -8.0, 0);
        s.feedGyro(0.5, 0, 0); // 旋转率远超 0.01
      }
      expect(fired, 0);
      expect(s.isStable, isFalse);
    });

    test('deviceRotation 重力主轴映射', () {
      final s = PhotoStabilizer();
      s.feedAccel(0, -9.81, 0);
      expect(s.deviceRotation, 0);
      s.feedAccel(9.81, 0, 0);
      expect(s.deviceRotation, 90);
      s.feedAccel(0, 9.81, 0);
      expect(s.deviceRotation, 180);
      s.feedAccel(-9.81, 0, 0);
      expect(s.deviceRotation, 270);
    });
  });

  group('jpegSize (SOF 快读)', () {
    test('真实 JPEG → 正确 w/h', () {
      final im = img.Image(width: 137, height: 91);
      final jpg = Uint8List.fromList(img.encodeJpg(im, quality: 80));
      final s = jpegSize(jpg);
      expect(s, isNotNull);
      expect(s!.$1, 137);
      expect(s.$2, 91);
    });

    test('非 JPEG → null', () {
      expect(jpegSize(Uint8List.fromList([0, 1, 2, 3, 4])), isNull);
      expect(jpegSize(Uint8List(0)), isNull);
    });
  });

  group('PdfWriter (SPPDFGenerationService)', () {
    test('结构: 目录/页树/图像XObject/xref 齐全', () async {
      final jpeg = Uint8List.fromList([0xFF, 0xD8, 0xFF, 0xD9]); // 最小JPEG
      final out = File(
          '${Directory.systemTemp.path}/scn_smoke_${DateTime.now().millisecondsSinceEpoch}.pdf');
      await PdfWriter.writePdf(
          pages: [(jpeg: jpeg, width: 100, height: 141)], out: out);
      final bytes = await out.readAsBytes();
      final text = String.fromCharCodes(bytes);
      expect(text, startsWith('%PDF-1.4'));
      expect(text, contains('/Type /Catalog'));
      expect(text, contains('/Type /Pages'));
      expect(text, contains('/Subtype /Image'));
      expect(text, contains('/Filter /DCTDecode'));
      expect(text, contains('/MediaBox [0 0 100 141]'));
      expect(text, contains('xref'));
      expect(text, endsWith('%%EOF\n'));
      await out.delete();
    });

    test('多页 → Kids 数与 Page 对象数一致', () async {
      final jpeg = Uint8List.fromList([0xFF, 0xD8, 0xFF, 0xD9]);
      final out = File(
          '${Directory.systemTemp.path}/scn_smoke2_${DateTime.now().millisecondsSinceEpoch}.pdf');
      await PdfWriter.writePdf(
          pages: [
            for (var i = 0; i < 3; i++) (jpeg: jpeg, width: 100, height: 100)
          ],
          out: out);
      final text = String.fromCharCodes(await out.readAsBytes());
      expect(text, contains('/Count 3'));
      expect('/Type /Page '.allMatches(text).length, 3);
      await out.delete();
    });
  });

  group('ScanPage 持久化 (SPReprocessingInfo 语义)', () {
    test('edges/开关/pageSize 序列化往返', () {
      final p = ScanPage(
          id: 'p1',
          imagePath: '/tmp/a.jpg',
          width: 1000,
          height: 1414)
        ..originalPath = '/tmp/o.jpg'
        ..edges = [0.1, 0.1, 0.9, 0.1, 0.9, 0.9, 0.1, 0.9]
        ..pageSize = 1
        ..planarize = false
        ..noiseCrop = true
        ..shadowRemoval = false
        ..colorMode = 2
        ..algo = 2
        ..brightness = 0.3
        ..contrast = -0.2
        ..rotation = 90;
      final r = ScanPage.fromJson(p.toJson());
      expect(r.edges, p.edges);
      expect(r.pageSize, 1);
      expect(r.planarize, isFalse);
      expect(r.noiseCrop, isTrue);
      expect(r.shadowRemoval, isFalse);
      expect(r.colorMode, 2);
      expect(r.algo, 2);
      expect(r.brightness, 0.3);
      expect(r.contrast, -0.2);
      expect(r.rotation, 90);
    });

    test('缺字段旧档 → 默认值兼容', () {
      final r = ScanPage.fromJson(const {
        'id': 'old1',
        'imagePath': '/x.jpg',
        'originalPath': '/y.jpg',
        'w': 10,
        'h': 10,
      });
      expect(r.edges, isNull);
      expect(r.planarize, isTrue); // 默认开
      expect(r.rotation, 0);
    });
  });
}
