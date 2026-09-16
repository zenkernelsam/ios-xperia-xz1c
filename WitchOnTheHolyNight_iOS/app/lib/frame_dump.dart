// WitchOnTheHolyNight iOS · 把引擎帧导出成图片文件
//
// 作者：Qoder（AI 协作），需求方：ciscohe
// 变更：初版 —— 无人值守/真机排查用：在没有「屏幕录制」权限、或根本没有可见窗口
//       的场合（iOS 后台、LiveContainer 里），也能把「引擎到底画出了什么」落成文件。
//
// 为什么用 BMP 而不是 PNG：
//   导出发生在引擎的渲染线程上下文中，不想为编码引入新依赖（Flutter 侧没有内置 PNG 编码器）。
//   BMP 只需要一个 54 字节头 + 原始 BGR 数据，三十行就能写完、零依赖、绝不出错；
//   需要 PNG 时在电脑上用 sips 转一下即可：sips -s format png a.bmp --out a.png
//
// 坐标系：BMP 自下而上存储，所以写行时要倒序；另外 BMP 是 BGR 序（不是 RGB）。
import 'dart:io';
import 'dart:typed_data';

import 'debug_log.dart';

/// 把一帧 RGBA 数据写成 24 位 BMP 文件，返回文件路径（失败返回 null，绝不抛异常）。
///
/// [rgba] 必须是 `width * height * 4` 字节（引擎 CPU 回读的输出格式）。
/// [rowBytes] 允许带行填充（引擎当前恒为 width*4，但保留这个参数以防未来变化）。
String? dumpFrameBmp({
  required Uint8List rgba,
  required int width,
  required int height,
  required String directory,
  required int index,
  int? rowBytes,
}) {
  try {
    final stride = rowBytes ?? (width * 4);
    if (width <= 0 || height <= 0 || rgba.length < stride * height) {
      DLog.w('dump', '帧数据与尺寸不匹配（${rgba.length} vs ${stride}x$height），跳过导出');
      return null;
    }

    // BMP 行按 4 字节对齐
    final paddedWidth = ((width * 3) + 3) & ~3;
    final pixelBytes = paddedWidth * height;
    final fileSize = 54 + pixelBytes;
    final out = Uint8List(fileSize);
    final bd = ByteData.view(out.buffer);

    // --- 文件头（14 字节）---
    out[0] = 0x42; // 'B'
    out[1] = 0x4D; // 'M'
    bd.setUint32(2, fileSize, Endian.little);
    bd.setUint32(10, 54, Endian.little); // 像素数据偏移
    // --- 信息头（40 字节）---
    bd.setUint32(14, 40, Endian.little);
    bd.setInt32(18, width, Endian.little);
    bd.setInt32(22, height, Endian.little); // 正数 = 自下而上
    bd.setUint16(26, 1, Endian.little); // planes
    bd.setUint16(28, 24, Endian.little); // bpp
    bd.setUint32(34, pixelBytes, Endian.little);

    // --- 像素：RGBA → BGR，且行倒序 ---
    for (var y = 0; y < height; y++) {
      final srcRow = (height - 1 - y) * stride;
      final dstRow = 54 + y * paddedWidth;
      for (var x = 0; x < width; x++) {
        final s = srcRow + x * 4;
        final d = dstRow + x * 3;
        out[d] = rgba[s + 2]; // B
        out[d + 1] = rgba[s + 1]; // G
        out[d + 2] = rgba[s]; // R
      }
      // 行尾填充字节保持 0 即可
    }

    final dir = Directory(directory);
    if (!dir.existsSync()) dir.createSync(recursive: true);
    final name = 'frame_${index.toString().padLeft(4, '0')}.bmp';
    final path = '${dir.path}${Platform.pathSeparator}$name';
    File(path).writeAsBytesSync(out, flush: true);
    return path;
  } catch (err, stack) {
    // 导出只是排查辅助：任何失败都不该影响游戏运行
    DLog.w('dump', '导出帧失败（已忽略）：$err', err, stack);
    return null;
  }
}
