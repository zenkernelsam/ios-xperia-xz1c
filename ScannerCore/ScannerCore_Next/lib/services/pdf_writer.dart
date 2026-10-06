// pdf_writer.dart — 极简 PDF 写入器 (对应 analysis/06-压缩与导出.md)
// 每页嵌入一张 JPEG (DCTDecode), 页尺寸 = 图像像素 (1px=1pt 72dpi 基准缩放)
import 'dart:io';
import 'dart:math' as math;
import 'dart:typed_data';

import 'package:image/image.dart' as img_pkg;

import '../models/scan_document.dart';

class PdfWriter {
  /// JPEG 字节集 → PDF 文件. 返回字节数.
  static Future<int> writePdf({
    required List<({Uint8List jpeg, int width, int height})> pages,
    required File out,
  }) async {
    final buf = BytesBuilder();
    final offsets = <int>[];
    void w(String s) => buf.add(s.codeUnits);

    w('%PDF-1.4\n');
    int objId = 1;
    final pageIds = <int>[];
    final imgIds = <int>[];
    // 对象编号分配: 1=catalog 2=pages; 之后每页2个对象(page+xobject)
    int nextId = 3;
    for (var i = 0; i < pages.length; i++) {
      pageIds.add(nextId++);
      imgIds.add(nextId++);
    }

    // catalog
    offsets.add(buf.length);
    w('$objId 0 obj\n<< /Type /Catalog /Pages 2 0 R >>\nendobj\n');
    objId++;
    // pages tree
    offsets.add(buf.length);
    w('2 0 obj\n<< /Type /Pages /Count ${pages.length} /Kids [');
    for (final id in pageIds) {
      w('$id 0 R ');
    }
    w('] >>\nendobj\n');

    for (var i = 0; i < pages.length; i++) {
      final p = pages[i];
      // page 对象
      offsets.add(buf.length);
      w('${pageIds[i]} 0 obj\n<< /Type /Page /Parent 2 0 R '
          '/MediaBox [0 0 ${p.width} ${p.height}] '
          '/Resources << /XObject << /Im$i ${imgIds[i]} 0 R >> '
          '/ProcSet [/PDF /ImageC] >> '
          '/Contents << /Length ${'q ${p.width} 0 0 ${p.height} 0 0 cm /Im$i Do Q'.length} >>\n'
          'stream\n'
          'q ${p.width} 0 0 ${p.height} 0 0 cm /Im$i Do Q\n'
          'endstream\nendobj\n');
      // 图像对象
      offsets.add(buf.length);
      w('${imgIds[i]} 0 obj\n<< /Type /XObject /Subtype /Image '
          '/Width ${p.width} /Height ${p.height} '
          '/ColorSpace /DeviceRGB /BitsPerComponent 8 '
          '/Filter /DCTDecode /Length ${p.jpeg.length} >>\nstream\n');
      buf.add(p.jpeg);
      w('\nendstream\nendobj\n');
    }

    // xref + trailer
    final xrefPos = buf.length;
    final total = 2 + pages.length * 2;
    w('xref\n0 ${total + 1}\n');
    w('0000000000 65535 f \n');
    for (var i = 0; i < offsets.length; i++) {
      w('${offsets[i].toString().padLeft(10, '0')} 00000 n \n');
    }
    w('trailer\n<< /Size ${total + 1} /Root 1 0 R >>\n'
        'startxref\n$xrefPos\n%%EOF\n');

    await out.writeAsBytes(buf.toBytes());
    return buf.length;
  }

  /// 文档 → PDF (页图像直接以 JPEG 字节读入)
  /// compression: SPShareCompressLevel {0=小(q50+降采样) 1=中(q80+降采样) 2=最大(q70原图)}
  /// 对应 SPImageSizeUtility.compressImageAtPath: mode2→JPEG q0.7;
  /// mode0/1→缩放后 q0.5/q0.8
  static Future<File> exportDocument(ScanDocument doc, File out,
      {int compression = 2}) async {
    final pages = <({Uint8List jpeg, int width, int height})>[];
    for (final p in doc.pages) {
      final bytes = await File(p.imagePath).readAsBytes();
      if (compression == 2) {
        pages.add((jpeg: bytes, width: p.width, height: p.height));
        continue;
      }
      // level0/1: 降采样 + 重编码 (decode → scale → jpeg)
      final img = _decode(bytes);
      if (img == null) {
        pages.add((jpeg: bytes, width: p.width, height: p.height));
        continue;
      }
      final scaleCap = compression == 0 ? 1280 : 1920; // small/medium
      final scale =
          math.max(img.width, img.height) > scaleCap ? scaleCap / math.max(img.width, img.height) : 1.0;
      final resized = scale < 1.0
          ? img_pkg.copyResize(img,
              width: (img.width * scale).round(),
              height: (img.height * scale).round(),
              interpolation: img_pkg.Interpolation.cubic) // Lanczos 档近似
          : img;
      final jpeg = img_pkg.encodeJpg(resized,
          quality: compression == 0 ? 50 : 80);
      pages.add((
        jpeg: Uint8List.fromList(jpeg),
        width: resized.width,
        height: resized.height,
      ));
    }
    await writePdf(pages: pages, out: out);
    return out;
  }

  static img_pkg.Image? _decode(Uint8List bytes) =>
      img_pkg.decodeImage(bytes);
}
