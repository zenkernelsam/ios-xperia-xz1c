// storage_pdf_test.dart — 持久化与导出链测试
// ScanDocument meta.json 磁盘往返 / SPShareCompressLevel 压缩档 / 损坏档容错
import 'dart:io';
import 'dart:typed_data';

import 'package:camera/camera.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:image/image.dart' as img;
import 'package:scanner_core_next/models/scan_document.dart';
import 'package:scanner_core_next/services/capture_prefs.dart';
import 'package:scanner_core_next/services/image_codec.dart';
import 'package:scanner_core_next/services/pdf_writer.dart';
import 'package:shared_preferences/shared_preferences.dart';

void main() {
  group('ScanDocument 磁盘往返 (meta.json)', () {
    test('save→load 全字段恢复 (含 SPReprocessingInfo 页参数)', () async {
      final dir = Directory.systemTemp.createTempSync('scn_doc_');
      try {
        final d = ScanDocument(id: 'd1', name: '测试文档', dir: dir.path);
        d.category = 'Receipt';
        final p = ScanPage(
          id: 'p0',
          imagePath: '${dir.path}/p0.jpg',
          width: 137, height: 91,
          colorMode: 2, algo: 2,
          brightness: 0.3, contrast: -0.2, rotation: 90,
        )
          ..originalPath = '${dir.path}/p0_orig.jpg'
          ..edges = const [0.1, 0.1, 0.9, 0.1, 0.9, 0.9, 0.1, 0.9]
          ..pageSize = 1
          ..planarize = false
          ..noiseCrop = false
          ..shadowRemoval = false;
        d.pages.add(p);
        await d.save();
        final back = await ScanDocument.load(dir.path);
        expect(back, isNotNull);
        expect(back!.id, 'd1');
        expect(back.name, '测试文档');
        expect(back.category, 'Receipt');
        expect(back.pages.length, 1);
        final q = back.pages.first;
        expect(q.id, 'p0');
        expect(q.imagePath, endsWith('p0.jpg'));
        expect(q.originalPath, endsWith('p0_orig.jpg'));
        expect(q.width, 137);
        expect(q.height, 91);
        expect(q.colorMode, 2);
        expect(q.algo, 2);
        expect(q.brightness, closeTo(0.3, 1e-9));
        expect(q.contrast, closeTo(-0.2, 1e-9));
        expect(q.rotation, 90);
        expect(q.edges, hasLength(8));
        expect(q.edges![4], closeTo(0.9, 1e-9));
        expect(q.pageSize, 1);
        expect(q.planarize, isFalse);
        expect(q.noiseCrop, isFalse);
        expect(q.shadowRemoval, isFalse);
      } finally {
        dir.deleteSync(recursive: true);
      }
    });

    test('旧档兼容: 无 edges/reprocessing 字段 → 默认值不崩', () async {
      final dir = Directory.systemTemp.createTempSync('scn_old_');
      try {
        await File('${dir.path}/meta.json').writeAsString(
          '{"id":"d2","name":"旧文档","createdAt":"2024-01-01T00:00:00.000",'
          '"pages":[{"id":"p9","imagePath":"/x/y.jpg","w":10,"h":10}]}');
        final back = await ScanDocument.load(dir.path);
        expect(back, isNotNull);
        expect(back!.pages.single.edges, isNull);
        expect(back.pages.single.planarize, isTrue);
        expect(back.pages.single.noiseCrop, isTrue);
        expect(back.pages.single.shadowRemoval, isTrue);
        expect(back.pages.single.pageSize, 0);
      } finally {
        dir.deleteSync(recursive: true);
      }
    });

    test('缺 meta.json → null; 损坏 JSON → null (不崩)', () async {
      final dir = Directory.systemTemp.createTempSync('scn_bad_');
      try {
        expect(await ScanDocument.load(dir.path), isNull);
        await File('${dir.path}/meta.json').writeAsString('{broken');
        expect(await ScanDocument.load(dir.path), isNull);
      } finally {
        dir.deleteSync(recursive: true);
      }
    });
  });

  group('PdfWriter 压缩档 (SPShareCompressLevel)', () {
    Future<(Directory, ScanDocument)> makeDoc(int w, int h) async {
      final dir = await Directory.systemTemp.createTemp('scn_pdf_');
      final im = img.Image(width: w, height: h);
      final jpeg = img.encodeJpg(im, quality: 85);
      final path = '${dir.path}/p0.jpg';
      await File(path).writeAsBytes(jpeg);
      final doc = ScanDocument(id: 'd', name: 'n', dir: dir.path);
      doc.pages.add(ScanPage(id: 'p0', imagePath: path, width: w, height: h));
      return (dir, doc);
    }

    int embeddedWidth(File pdf) {
      final bytes = pdf.readAsBytesSync();
      // MediaBox "/MediaBox [0 0 W H]" — 页宽即导出图像宽
      final s = String.fromCharCodes(bytes);
      final m = RegExp(r'/MediaBox \[0 0 (\d+) (\d+)\]').firstMatch(s);
      return int.parse(m!.group(1)!);
    }

    test('level0 缩到 ≤1280 / level1 ≤1920 / level2 原尺寸', () async {
      final (dir, doc) = await makeDoc(3000, 2000);
      try {
        for (final (level, expectMax) in [(0, 1280), (1, 1920), (2, 3000)]) {
          final out = File(
              '${dir.path}/out$level.pdf');
          await PdfWriter.exportDocument(doc, out, compression: level);
          expect(await out.exists(), isTrue);
          expect(embeddedWidth(out), lessThanOrEqualTo(expectMax));
        }
      } finally {
        dir.deleteSync(recursive: true);
      }
    });

    test('写出的 PDF 含有效内嵌 JPEG (SOF 可解析)', () async {
      final (dir, doc) = await makeDoc(640, 480);
      try {
        final out = File('${dir.path}/out.pdf');
        await PdfWriter.exportDocument(doc, out, compression: 2);
        final bytes = await out.readAsBytes();
        final soi = bytes.indexOf(0xD8);
        final eoi = bytes.lastIndexOf(0xD9);
        expect(soi, greaterThanOrEqualTo(0));
        final s = jpegSize(Uint8List.sublistView(bytes, soi - 1, eoi + 1));
        expect(s, isNotNull);
        expect(s!.$1, 640);
        expect(s.$2, 480);
      } finally {
        dir.deleteSync(recursive: true);
      }
    });
  });

  group('CapturePrefs 会话默认值 (原版 sessionDefaults)', () {
    test('空存储 → 工厂默认 (algo2/B&W/auto开)', () async {
      SharedPreferences.setMockInitialValues({});
      final p = await CapturePrefs.load();
      expect(p.algo, 2);
      expect(p.colorMode, 2);
      expect(p.flash, FlashMode.off);
      expect(p.grid, isFalse);
      expect(p.auto, isTrue);
    });

    test('已存值恢复', () async {
      SharedPreferences.setMockInitialValues({
        'cap.algo': 1, 'cap.colorMode': 0, 'cap.flash': 3,
        'cap.grid': true, 'cap.auto': false,
      });
      final p = await CapturePrefs.load();
      expect(p.algo, 1);
      expect(p.colorMode, 0);
      expect(p.flash, FlashMode.torch);
      expect(p.grid, isTrue);
      expect(p.auto, isFalse);
    });

    test('save→load 往返', () async {
      SharedPreferences.setMockInitialValues({});
      final p = CapturePrefs()
        ..algo = 1
        ..colorMode = 1
        ..flash = FlashMode.auto
        ..grid = true
        ..auto = false;
      p.save();
      // save() 是 fire-and-forget — 轮询存储直至可见
      final deadline = DateTime.now().add(const Duration(seconds: 3));
      CapturePrefs? back;
      while (DateTime.now().isBefore(deadline)) {
        back = await CapturePrefs.load();
        if (back.algo == 1) break;
        await Future<void>.delayed(const Duration(milliseconds: 10));
      }
      expect(back!.algo, 1);
      expect(back.colorMode, 1);
      expect(back.flash, FlashMode.auto);
      expect(back.grid, isTrue);
      expect(back.auto, isFalse);
    });
  });
}
