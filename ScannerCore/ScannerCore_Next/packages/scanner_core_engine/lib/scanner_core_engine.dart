// scanner_core_engine.dart — ScannerCore-Next 引擎公共 API
// 镜像原版流水线契约: 每步 read→validate→doProcessing→provideResult,
// 失败按原版规则回退 (见 pipeline.dart 编排层)
library scanner_core_engine;

import 'dart:ffi';
import 'dart:typed_data';

import 'package:ffi/ffi.dart';

import 'src/bindings.dart' as b;

export 'src/bindings.dart' show openEngine;

/// 像素格式
enum ScFormat { rgba(0), bgra(1), gray(2), rgb(3); const ScFormat(this.v); final int v; }

/// 归一化四角四边形 (对应 DocumentAreaQuad)
class ScQuadNorm {
  ScQuadNorm(this.points, {this.confidence = 0});
  /// TL, TR, BR, BL (顺时针, 0~1)
  final List<({double x, double y})> points;
  final double confidence;
  bool get isFullFrame =>
      confidence == 0 &&
      points[0].x == 0 && points[0].y == 0 &&
      points[2].x == 1 && points[2].y == 1;
}

/// RAII 包装的本地图像缓冲
class ScImage implements Finalizable {
  ScImage._(this._ptr, this._bindings);

  final Pointer<b.SCImage> _ptr;
  final b.ScBindings _bindings;
  bool _freed = false;

  int get width => _ptr.ref.width;
  int get height => _ptr.ref.height;
  int get format => _ptr.ref.format;
  int get rowBytes => _ptr.ref.rowBytes;
  Pointer<b.SCImage> get nativePtr => _ptr;

  /// 拷贝像素到 Dart 侧
  Uint8List copyPixels() {
    final len = _ptr.ref.rowBytes * _ptr.ref.height;
    return _ptr.ref.data.asTypedList(len).buffer.asUint8List().sublist(0, len);
  }

  void free() {
    if (_freed) return;
    _freed = true;
    _bindings.imageFree(_ptr);
  }
}

/// 引擎单例
class ScannerCoreEngine {
  ScannerCoreEngine._(this._b);
  final b.ScBindings _b;

  static ScannerCoreEngine? _inst;
  static ScannerCoreEngine get instance =>
      _inst ??= ScannerCoreEngine._(b.ScBindings(b.openEngine()));

  String get version {
    final p = calloc<Char>(64);
    try {
      _b.version(p, 64);
      return p.cast<Utf8>().toDartString();
    } finally {
      calloc.free(p);
    }
  }

  /// 从 RGBA/RGB/灰度字节创建本地图像 (拷贝)
  ScImage createImage(Uint8List pixels, int w, int h, ScFormat fmt,
      {int? rowBytes}) {
    final img = _b.imageCreate(w, h, fmt.v);
    if (img == nullptr) throw StateError('sc_image_create failed');
    final rb = rowBytes ?? _bytesPerPixel(fmt) * w;
    final bpp = _bytesPerPixel(fmt);
    if (rb == img.ref.rowBytes) {
      img.ref.data.asTypedList(img.ref.rowBytes * h).setAll(0, pixels);
    } else {
      for (var y = 0; y < h; y++) {
        img.ref.data
            .asTypedList(img.ref.rowBytes * h)
            .setRange(y * img.ref.rowBytes, y * img.ref.rowBytes + w * bpp,
                pixels, y * rb);
      }
    }
    return ScImage._(img, _b);
  }

  int _bytesPerPixel(ScFormat f) => f == ScFormat.gray ? 1 : (f == ScFormat.rgb ? 3 : 4);

  /// ① 文档边界检测 (Sobel+Hough, 256px 工作分辨率)
  ScQuadNorm detectQuad(ScImage img) => _toNorm(_b.detectQuad(img.nativePtr));

  /// ①b ROI 跟踪窗检测 (visibleEdges→regionOfInterest): hint 包围盒外扩
  /// 裁窗内检测, 跟丢自动回退整帧 — 逐帧检测应优先用此入口
  ScQuadNorm detectQuadRoi(ScImage img, ScQuadNorm hint) {
    final nq = _toNative(hint);
    try {
      return _toNorm(_b.detectQuadRoi(img.nativePtr, nq));
    } finally {
      calloc.free(nq);
    }
  }

  /// 拖拽角点后的边缘吸附 (hint)
  ScQuadNorm snapQuad(ScImage img, ScQuadNorm hint) {
    final nq = _toNative(hint);
    try {
      return _toNorm(_b.snapQuad(img.nativePtr, nq));
    } finally {
      calloc.free(nq);
    }
  }

  /// ② 透视矫正 (outW/outH=0 → 按边长自动推定)
  /// pageSize: -1=不吸附 0=自动页表吸附(原版默认) 1..8=手动选定页
  ///           (1=A4 2=Letter 3=Legal 4=A3 5=A5 6=Ledger 7=Tabloid 8=名片)
  ScImage quadWarp(ScImage img, ScQuadNorm quad,
      {int outW = 0, int outH = 0, int interp = 2, int pageSize = 0}) {
    final nq = _toNative(quad);
    final pageMode = pageSize < 0 ? 0 : (pageSize == 0 ? 1 : pageSize + 1);
    try {
      final p = _b.quadWarp(
          img.nativePtr, nq, outW, outH, interp, pageMode);
      if (p == nullptr) throw StateError('sc_quad_warp failed');
      return ScImage._(p, _b);
    } finally {
      calloc.free(nq);
    }
  }

  /// ③ 阴影去除 (YCbCr 亮度场, blend=0.9)
  ScImage shadowRemove(ScImage img, {int colorMode = 0}) =>
      _wrap(_b.shadowRemove(img.nativePtr, colorMode));

  /// ④ 增强. algo: 1=photo 2=document; colorMode: 0=color 1=gray 2=BW
  /// brightness/contrast: -0.5~0.5 (内部量化 0.1; Tilex 路径自动 ÷5)
  ScImage enhance(ScImage img,
          {int algo = 2, int colorMode = 0, double brightness = 0, double contrast = 0}) =>
      _wrap(_b.enhance(img.nativePtr, algo, colorMode, brightness, contrast));

  /// ⑤ 噪边裁剪 (150px 边带/50px 侧缩/0.005 差分/30px 上限)
  ScImage noiseCrop(ScImage img) => _wrap(_b.noiseCrop(img.nativePtr));

  /// ⑦ FillImageInSize — 白边 letterbox 到 arW:arH 画布 (保分辨率居中)
  ScImage fillCanvas(ScImage img, int arW, int arH) =>
      _wrap(_b.fillCanvas(img.nativePtr, arW, arH));

  /// FillImageInSize 真身: 固定像素画布 + aspect-fit 缩放 + 白边补齐.
  /// cw/ch = detectedSize(pt)×3 输出尺寸 (对应原版 screenScale≈3)
  ScImage fitCanvas(ScImage img, int cw, int ch) =>
      _wrap(_b.fitCanvas(img.nativePtr, cw, ch));

  /// 通用缩放: 降采样面积盒均值, 放大双线性 (行并行)
  /// 用途: 全分辨率原图进流水线前压到工作分辨率
  ScImage resize(ScImage img, int w, int h) =>
      _wrap(_b.resize(img.nativePtr, w, h));

  /// 限宽缩放: max(w,h) ≤ maxDim, 保持宽高比; 已 ≤maxDim 返回 null
  ScImage? resizeToMaxDim(ScImage img, int maxDim) {
    final m = img.width > img.height ? img.width : img.height;
    if (m <= maxDim) return null;
    final s = maxDim / m;
    return resize(
        img, (img.width * s).round(), (img.height * s).round());
  }

  /// 页面朝向检测 (rotation_detector_v1 近似): 返回需逆时针旋转角 {0,90,180,270}
  int detectRotation(ScImage img) => _b.detectRotation(img.nativePtr);

  /// 90° 步进旋转 (degCcw ∈ {0,90,180,270})
  ScImage rotate(ScImage img, int degCcw) =>
      _wrap(_b.rotate(img.nativePtr, degCcw));

  /// 擦除修复 (LaMa_Fourier 近似): mask=任意尺寸单通道掩码, 非0=待修复
  ScImage inpaint(ScImage img, Uint8List mask, int maskW, int maskH) {
    final pm = calloc<Uint8>(mask.length)..asTypedList(mask.length).setAll(0, mask);
    try {
      return _wrap(_b.inpaint(img.nativePtr, pm, maskW, maskH));
    } finally {
      calloc.free(pm);
    }
  }

  /// ⑥ Flounder 展平. 返回 null = 质量不足/无需形变 → 上层回退 quadwarp 图
  ScImage? planarize(ScImage img) {
    final out = calloc<Pointer<b.SCImage>>();
    try {
      final code = _b.planarize(img.nativePtr, out);
      if (code != 0 || out.value == nullptr) return null;
      return ScImage._(out.value, _b);
    } finally {
      calloc.free(out);
    }
  }

  ScImage clone(ScImage img) => _wrap(_b.imageClone(img.nativePtr));

  /// CameraX YUV_420_888 三平面 → RGBA (预览帧)
  ScImage yuv420ToRgba(
      Uint8List y, int yRowStride,
      Uint8List u, Uint8List v, int uvRowStride, int uvPixStride,
      int w, int h) {
    final py = calloc<Uint8>(y.length)..asTypedList(y.length).setAll(0, y);
    final pu = calloc<Uint8>(u.length)..asTypedList(u.length).setAll(0, u);
    final pv = calloc<Uint8>(v.length)..asTypedList(v.length).setAll(0, v);
    try {
      final p = _b.yuv420ToRgba(
          py, yRowStride, pu, pv, uvRowStride, uvPixStride, w, h);
      if (p == nullptr) throw StateError('sc_yuv420_to_rgba failed');
      return ScImage._(p, _b);
    } finally {
      calloc.free(py);
      calloc.free(pu);
      calloc.free(pv);
    }
  }

  ScImage _wrap(Pointer<b.SCImage> p) {
    if (p == nullptr) throw StateError('engine returned null');
    return ScImage._(p, _b);
  }

  ScQuadNorm _toNorm(b.SCQuad q) => ScQuadNorm(
        [for (var i = 0; i < 4; i++) (x: q.corners[i].x, y: q.corners[i].y)],
        confidence: q.confidence,
      );

  Pointer<b.SCQuad> _toNative(ScQuadNorm q) {
    final p = calloc<b.SCQuad>();
    for (var i = 0; i < 4; i++) {
      p.ref.corners[i].x = q.points[i].x;
      p.ref.corners[i].y = q.points[i].y;
    }
    p.ref.confidence = q.confidence;
    return p;
  }
}
