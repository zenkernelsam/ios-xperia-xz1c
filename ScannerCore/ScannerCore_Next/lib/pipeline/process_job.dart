// process_job.dart — Isolate 隔离执行任务
// FFI 同步调用不能在 UI isolate 跑重活 (检测/矫正/增强/编码会卡死界面)
// 全部流水线下沉到一次性 Isolate: 解码→流水线→编码全在里面,
// 主线程只收发字节 (native 指针不出 isolate, 无跨 isolate 所有权问题)
// isolate 内 ScannerCoreEngine.instance 重新 dlopen 同一 .so → 同进程堆, 安全
//
// 画质架构 (原版 ip2quadWarpForImage 对齐):
//   warp 输出尺寸 = 文档在源图的包围盒像素 → 源图必须全分辨率,
//   之后 enhance/shadow 在文档原生分辨率上跑, 最后 fitCanvas 降到
//   detectedSize×3 (~1800×2530) — 全程只降不升, 文字才锐.
// 性能架构:
//   JPEG 解码统一在主 isolate 走 ui.instantiateImageCodec (硬解码+解码期缩放,
//   ~0.5s@16MP), RGBA 经 TransferableTypedData 零拷贝移交 worker isolate —
//   避开 image pkg 纯 Dart 解码 16MP 的 ~10s 黑洞.
//   worker 内 ui 不可用时回退 image pkg (bakeOrientation + 原生 resize 帽).
library;

import 'dart:isolate';
import 'dart:typed_data';

import 'package:image/image.dart' as img;
import 'package:scanner_core_engine/scanner_core_engine.dart';
import 'package:tflite_flutter/tflite_flutter.dart';

import '../services/image_codec.dart';
import 'nn_heatmap.dart';
import 'scan_pipeline.dart';

typedef OrientedPhoto = ({Uint8List jpeg, int width, int height});
typedef DecodedRgba = ({Uint8List rgba, int w, int h});

/// worker 兜底解码 (ui codec 在非引擎 isolate 不可用):
/// image pkg 全解 + bakeOrientation + 可选 maxDim 原生降采样.
DecodedRgba _decodeWorker(Uint8List bytes, int? maxDim) {
  final engine = ScannerCoreEngine.instance;
  var decoded = img.decodeImage(bytes);
  if (decoded == null) throw StateError('decode failed');
  decoded = img.bakeOrientation(decoded); // EXIF → 像素转正
  final rgba = decoded.convert(numChannels: 4);
  var sc = engine.createImage(
      Uint8List.fromList(rgba.getBytes(order: img.ChannelOrder.rgba)),
      rgba.width, rgba.height, ScFormat.rgba);
  if (maxDim != null) {
    final small = engine.resizeToMaxDim(sc, maxDim);
    if (small != null) { sc.free(); sc = small; }
  }
  final out = (rgba: sc.copyPixels(), w: sc.width, h: sc.height);
  sc.free();
  return out;
}

/// 统一解码入口: 主 isolate ui 硬解 (带 maxDim 解码期缩放) → worker 兜底.
/// 返回的 rgba 经 TransferableTypedData 移交 worker 时零拷贝.
Future<DecodedRgba> _decode(Uint8List bytes, int? maxDim) async {
  final d = await decodeToRgbaMain(bytes, maxDim: maxDim);
  if (d != null) return d;
  return Isolate.run(() => _decodeWorker(bytes, maxDim));
}

/// 解码+取向烘焙.
/// EXIF 存在 → 字节直通: 下游所有解码端 (ui codec / worker bakeOrientation)
/// 都按 EXIF 转正, 坐标系一致 — 零解码零重编码, 保留拍摄全分辨率.
/// EXIF 缺失且图像仍横置 → 按传感器朝向转正 (兜底, 全分辨率重编码).
Future<OrientedPhoto> runOrientJob(
    Uint8List srcBytes, int? sensorOrientation) async {
  final exif = jpegExifOrientation(srcBytes);
  if (exif != null && exif >= 1 && exif <= 8) {
    final sz = jpegSize(srcBytes);
    if (sz != null) {
      // EXIF 5..8 解码后横竖互换 → 报告显示尺寸
      final swap = exif >= 5;
      return (jpeg: srcBytes,
          width: swap ? sz.$2 : sz.$1, height: swap ? sz.$1 : sz.$2);
    }
  }
  final d = await _decode(srcBytes, kMaxProcDim);
  final td = TransferableTypedData.fromList([d.rgba]);
  final w = d.w, h = d.h, so = sensorOrientation ?? 0;
  return Isolate.run(() {
    final engine = ScannerCoreEngine.instance;
    var sc = engine.createImage(
        td.materialize().asUint8List(), w, h, ScFormat.rgba);
    var rot = 0;
    if (sc.width > sc.height && (so == 90 || so == 270)) rot = 360 - so;
    if (rot != 0) { final r = engine.rotate(sc, rot); sc.free(); sc = r; }
    final out =
        (jpeg: encodeJpeg(sc, quality: 95), width: sc.width, height: sc.height);
    sc.free();
    return out;
  });
}

typedef ProcessJobResult = ({
  Uint8List jpeg,           // 成品 JPEG (显示/保存用)
  Uint8List? correctedJpg,  // 矫正中间图 (模式切换快速重跑输入)
  List<String> trace,
});

/// 完整流水线: JPEG/PNG 字节 → 成品 + 矫正中间图
/// 源图帽 kMaxProcDim(3400): 原版 warp 输出 = 文档包围盒像素,
/// 3400 > 输出画布 2530 → 全程降采样保锐度, enhance 等步骤像素量减半.
Future<ProcessJobResult> runPipelineJob(
    Uint8List srcBytes, ScanJobConfig cfg, ScQuadNorm? hintQuad) async {
  final sw = Stopwatch()..start();
  final d = await _decode(srcBytes, kMaxProcDim);
  final decodeMs = sw.elapsedMilliseconds;
  final td = TransferableTypedData.fromList([d.rgba]);
  final w = d.w, h = d.h;
  return Isolate.run(() {
    final engine = ScannerCoreEngine.instance;
    final src = engine.createImage(
        td.materialize().asUint8List(), w, h, ScFormat.rgba);
    final pipe = ScanPipeline(engine);
    final sw2 = Stopwatch()..start();
    return pipe.process(src, hintQuad: hintQuad, config: cfg).then((r) {
      src.free();
      r.trace.insert(0, 'decode: ${decodeMs}ms (main-isolate hw)');
      final jpeg = encodeJpeg(r.image, quality: 94);
      r.trace.add('encodeOut: ${sw2.elapsedMilliseconds}ms total');
      r.image.free();
      Uint8List? corr;
      if (r.corrected != null) {
        corr = encodeJpeg(r.corrected!, quality: 95);
        r.corrected!.free();
      }
      r.trace.add('encodeAll: ${sw2.elapsedMilliseconds}ms total');
      return (jpeg: jpeg, correctedJpg: corr, trace: r.trace);
    });
  });
}

/// 快速重跑: 矫正中间图 → 增强+噪边 → 成品 (模式/参数切换)
/// corrected 已是文档原生分辨率 (~bbox 大小), 直接全解.
Future<ProcessJobResult> runReprocessJob(
    Uint8List correctedJpg, ScanJobConfig cfg) async {
  final d = await _decode(correctedJpg, null);
  final td = TransferableTypedData.fromList([d.rgba]);
  final w = d.w, h = d.h;
  return Isolate.run(() async {
    final engine = ScannerCoreEngine.instance;
    final src = engine.createImage(
        td.materialize().asUint8List(), w, h, ScFormat.rgba);
    final pipe = ScanPipeline(engine);
    final r = await pipe.reprocessFrom(src, cfg);
    final jpeg = encodeJpeg(r.image, quality: 94);
    r.image.free();
    return (jpeg: jpeg, correctedJpg: correctedJpg, trace: r.trace);
  });
}

/// 静图检测+吸附 (边界编辑屏初始化): 字节 → quad
/// 检测只需 ≤2048 (归一化坐标与分辨率无关) — 解码期缩放省时间.
/// nnBytes 非空 → 原版 NN 热图检测 (border_heatmap_detector_v2) 出角点,
/// 再走经典 snapQuad 径向精修 (原版 NN热图→边缘吸附 同构)
Future<ScQuadNorm?> runDetectJob(Uint8List srcBytes,
    {Uint8List? nnBytes}) async {
  final d = await _decode(srcBytes, 2048);
  final td = TransferableTypedData.fromList([d.rgba]);
  final w = d.w, h = d.h;
  return Isolate.run(() {
    final engine = ScannerCoreEngine.instance;
    final src = engine.createImage(
        td.materialize().asUint8List(), w, h, ScFormat.rgba);
    var q = _nnDetect(src, nnBytes) ?? engine.detectQuad(src);
    if (q.confidence > 0.28) q = engine.snapQuad(src, q);
    src.free();
    return q;
  });
}

/// border_heatmap_detector_v2 推理: 192² RGB → 4 角热图 → 归一化角点
ScQuadNorm? _nnDetect(ScImage src, Uint8List? modelBytes) {
  if (modelBytes == null) return null;
  try {
    final it = Interpreter.fromBuffer(modelBytes,
        options: InterpreterOptions()..threads = 4);
    try {
      const n = 192;
      final px = src.copyPixels(); // 含 rowBytes 填充
      final w = src.width, h = src.height, rb = src.rowBytes;
      // RGBA/RGB 自适应步长: rowBytes/width 推断每像素字节
      final bpp = rb ~/ w;
      final input = Float32List(n * n * 3);
      final fx = w / n, fy = h / n;
      var o = 0;
      for (var y = 0; y < n; y++) {
        final sy = (y * fy).toInt().clamp(0, h - 1);
        for (var x = 0; x < n; x++) {
          final sx = (x * fx).toInt().clamp(0, w - 1);
          final p = sy * rb + sx * bpp;
          input[o++] = px[p] / 255.0;
          input[o++] = px[p + 1] / 255.0;
          input[o++] = px[p + 2] / 255.0;
        }
      }
      final out = List.filled(
          1, List.filled(n, List.filled(n, List.filled(4, 0.0))));
      it.run(input.reshape([1, n, n, 3]), out);
      final flat = out[0];
      final pts = <({double x, double y})>[];
      var minConf = 1.0;
      for (var c = 0; c < 4; c++) {
        // 通道序 TL,TR,BR,BL (合成图验证)
        final m = List<double>.generate(n * n, (i) {
          final y = i ~/ n, x = i % n;
          return (flat[y][x] as List)[c] as double;
        });
        final pk = nnHeatmapPeak(m, n, n);
        if (pk == null) return null;
        pts.add((x: pk.$1.dx, y: pk.$1.dy));
        if (pk.$2 < minConf) minConf = pk.$2;
      }
      if (minConf < 0.2) return null;
      return ScQuadNorm(pts, confidence: minConf);
    } finally {
      it.close();
    }
  } catch (_) {
    return null;
  }
}

/// 已有 hint 时只做吸附 (≤2560 足够 — 吸附是局部边缘对齐)
Future<ScQuadNorm?> runSnapJob(Uint8List srcBytes, ScQuadNorm hint) async {
  final d = await _decode(srcBytes, 2560);
  final td = TransferableTypedData.fromList([d.rgba]);
  final w = d.w, h = d.h;
  return Isolate.run(() {
    final engine = ScannerCoreEngine.instance;
    final src = engine.createImage(
        td.materialize().asUint8List(), w, h, ScFormat.rgba);
    final q = engine.snapQuad(src, hint);
    src.free();
    return q;
  });
}

/// 擦除修复 (LaMa_Fourier 便携近似): JPEG + 掩码字节 → 修复后 JPEG
Future<Uint8List> runInpaintJob(
    Uint8List srcBytes, Uint8List mask, int maskW, int maskH) async {
  final d = await _decode(srcBytes, null);
  final td = TransferableTypedData.fromList([d.rgba]);
  final w = d.w, h = d.h;
  return Isolate.run(() {
    final engine = ScannerCoreEngine.instance;
    final src = engine.createImage(
        td.materialize().asUint8List(), w, h, ScFormat.rgba);
    final out = engine.inpaint(src, mask, maskW, maskH);
    final jpeg = encodeJpeg(out, quality: 95);
    out.free();
    src.free();
    return jpeg;
  });
}

/// 标注 (DrawAnnotationStepOperation): JPEG + 归一化笔画 → 绘后 JPEG
/// strokes: 每条 = [x0,y0, x1,y1, ...] 归一化坐标; color ARGB; widthPx 输出图宽占比
Future<Uint8List> runDrawJob(Uint8List srcBytes,
    List<List<double>> strokes, int color, double widthNorm) {
  return Isolate.run(() {
    final im0 = img.decodeImage(srcBytes);
    if (im0 == null) throw StateError('decode failed');
    var im = img.bakeOrientation(im0);
    final m = im.width > im.height ? im.width : im.height;
    if (m > kMaxWorkDim) {
      final s = kMaxWorkDim / m;
      im = img.copyResize(im,
          width: (im.width * s).round(), height: (im.height * s).round(),
          interpolation: img.Interpolation.average);
    }
    final c = img.ColorRgba8(
        (color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF, 0xFF);
    final wpx = (im.width * widthNorm).clamp(1.0, im.width.toDouble());
    for (final s in strokes) {
      for (int i = 0; i + 3 < s.length; i += 2) {
        img.drawLine(im,
            x1: (s[i] * im.width).round(), y1: (s[i + 1] * im.height).round(),
            x2: (s[i + 2] * im.width).round(), y2: (s[i + 3] * im.height).round(),
            color: c, thickness: wpx.round());
      }
    }
    return Uint8List.fromList(img.encodeJpg(im, quality: 95));
  });
}
