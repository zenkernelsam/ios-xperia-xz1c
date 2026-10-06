// image_codec.dart — 图像编解码桥 (image pkg / ui codec ↔ ScImage RGBA)
import 'dart:math' as math;
import 'dart:typed_data';
import 'dart:ui' as ui;
import 'package:image/image.dart' as img;
import 'package:scanner_core_engine/scanner_core_engine.dart';

/// 工作分辨率上限 — 仅用于检测/吸附/绘制类不进入成品画质的场景;
/// 成品流水线不帽 (原版 warp 源 = 原图全分辨率).
const int kMaxWorkDim = 2560;

/// 流水线源图分辨率上限 — 输出画布 detectedSize×3 长边 2530;
/// 帽 3400 保证 warp 包围盒 ≥ 输出尺寸 (全程降采样保锐度),
/// 同时把 enhance 等重量级步骤的像素量压到 ~50%.
const int kMaxProcDim = 3400;

/// 主 isolate 硬解码 → RGBA 字节 (解码期缩放, EXIF 自动转正).
/// 只能在引擎 isolate (主/根) 调用; ui 不可用/解码失败 → null, 调用方回退.
Future<({Uint8List rgba, int w, int h})?> decodeToRgbaMain(Uint8List bytes,
    {int? maxDim}) async {
  try {
    int? tw, th;
    if (maxDim != null) {
      final sz = jpegSize(bytes);
      if (sz != null && math.max(sz.$1, sz.$2) > maxDim) {
        final s = maxDim / math.max(sz.$1, sz.$2).toDouble();
        tw = (sz.$1 * s).round();
        th = (sz.$2 * s).round();
      }
    }
    final codec = await ui.instantiateImageCodec(bytes,
        targetWidth: tw, targetHeight: th);
    final frame = await codec.getNextFrame();
    final bd =
        await frame.image.toByteData(format: ui.ImageByteFormat.rawRgba);
    if (bd == null) return null;
    return (
      rgba: bd.buffer.asUint8List(),
      w: frame.image.width,
      h: frame.image.height
    );
  } catch (_) {
    return null;
  }
}

/// JPEG/PNG 文件字节 → ScImage (RGBA), 长边 ≤ maxDim.
/// 快路径: ui.instantiateImageCodec (平台硬解码 + 解码期缩放);
/// isolate 内 ui 不可用时回退 image pkg 全解 + 原生面积盒降采样.
Future<ScImage?> decodeToScImage(Uint8List bytes, ScannerCoreEngine engine,
    {int maxDim = kMaxWorkDim}) async {
  try {
    int? tw, th;
    final sz = jpegSize(bytes);
    if (sz != null && math.max(sz.$1, sz.$2) > maxDim) {
      final s = maxDim / math.max(sz.$1, sz.$2).toDouble();
      tw = (sz.$1 * s).round();
      th = (sz.$2 * s).round();
    }
    final codec = await ui.instantiateImageCodec(bytes,
        targetWidth: tw, targetHeight: th);
    final frame = await codec.getNextFrame();
    final bd = await frame.image
        .toByteData(format: ui.ImageByteFormat.rawRgba);
    if (bd != null) {
      return engine.createImage(bd.buffer.asUint8List(),
          frame.image.width, frame.image.height, ScFormat.rgba);
    }
  } catch (_) {
    // ui codec 不可用 (非引擎 isolate) → 走 image pkg
  }
  final decoded = img.decodeImage(bytes);
  if (decoded == null) return null;
  final rgba = decoded.convert(numChannels: 4);
  var sc = engine.createImage(
      Uint8List.fromList(rgba.getBytes(order: img.ChannelOrder.rgba)),
      rgba.width, rgba.height, ScFormat.rgba);
  final small = engine.resizeToMaxDim(sc, maxDim);
  if (small != null) {
    sc.free();
    sc = small;
  }
  return sc;
}

/// ScImage (RGBA) → JPEG 字节. quality 默认 92
Uint8List encodeJpeg(ScImage sc, {int quality = 92}) {
  final px = sc.copyPixels();
  final image = img.Image.fromBytes(
      width: sc.width, height: sc.height,
      bytes: px.buffer, numChannels: 4, order: img.ChannelOrder.rgba);
  return Uint8List.fromList(img.encodeJpg(image, quality: quality));
}

/// ScImage → PNG 字节 (无损, 调试用)
Uint8List encodePng(ScImage sc) {
  final px = sc.copyPixels();
  final image = img.Image.fromBytes(
      width: sc.width, height: sc.height,
      bytes: px.buffer, numChannels: 4, order: img.ChannelOrder.rgba);
  return Uint8List.fromList(img.encodePng(image));
}

/// JPEG SOF 段直接读 (w,h) — 免全解码; 非 JPEG/无 SOF → null
(int, int)? jpegSize(Uint8List b) {
  if (b.length < 4 || b[0] != 0xFF || b[1] != 0xD8) return null;
  var i = 2;
  while (i + 9 < b.length) {
    if (b[i] != 0xFF) { i++; continue; }
    final m = b[i + 1];
    if (m >= 0xC0 && m <= 0xCF && m != 0xC4 && m != 0xC8 && m != 0xCC) {
      return ((b[i + 7] << 8) | b[i + 8], (b[i + 5] << 8) | b[i + 6]);
    }
    if (m == 0xD8 || m == 0xD9 || m == 0x01 || (m >= 0xD0 && m <= 0xD7)) {
      i += 2;
    } else {
      final len = (b[i + 2] << 8) | b[i + 3];
      if (len < 2) return null;
      i += 2 + len;
    }
  }
  return null;
}

/// JPEG APP1 Exif 取向标签 (0x0112) → {1..8}; 无/非 JPEG → null.
/// 免全解码 — 用于跳过"为转正而全解+重编码"的往返.
int? jpegExifOrientation(Uint8List b) {
  if (b.length < 4 || b[0] != 0xFF || b[1] != 0xD8) return null;
  var i = 2;
  while (i + 4 < b.length) {
    if (b[i] != 0xFF) { i++; continue; }
    final m = b[i + 1];
    if (m == 0xD8 || m == 0x01 || (m >= 0xD0 && m <= 0xD7)) { i += 2; continue; }
    if (m == 0xDA) break; // SOS: 图像数据开始
    final len = (b[i + 2] << 8) | b[i + 3];
    if (len < 2) return null;
    if (m == 0xE1 && i + 14 < b.length &&
        b[i + 4] == 0x45 && b[i + 5] == 0x78 && b[i + 6] == 0x69 &&
        b[i + 7] == 0x66 && b[i + 8] == 0 && b[i + 9] == 0) {
      final p = i + 10; // TIFF 头起点
      final be = b[p] == 0x4D; // 'MM' 大端
      int u16(int o) => be ? (b[p + o] << 8) | b[p + o + 1]
                           : b[p + o] | (b[p + o + 1] << 8);
      int u32(int o) => be
          ? (b[p + o] << 24) | (b[p + o + 1] << 16) |
              (b[p + o + 2] << 8) | b[p + o + 3]
          : b[p + o] | (b[p + o + 1] << 8) |
              (b[p + o + 2] << 16) | (b[p + o + 3] << 24);
      if (u16(0) != 42) return null;
      final ifd0 = u32(4);
      if (p + ifd0 + 2 > b.length) return null;
      final cnt = u16(ifd0);
      for (var e = 0; e < cnt; e++) {
        final base = ifd0 + 2 + e * 12;
        if (p + base + 12 > b.length) break;
        if (u16(base) == 0x0112) return u16(base + 8);
      }
      return null;
    }
    i += 2 + len;
  }
  return null;
}
