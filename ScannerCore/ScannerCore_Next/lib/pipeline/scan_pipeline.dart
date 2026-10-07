// scan_pipeline.dart — Dart 编排层
// 镜像原版 StepOperation 契约 (analysis/01-编排与流水线架构.md):
//   readInputBlock → validateRequired → doProcessing → provideResult
// 数据总线键名与原版对齐: originalImage/edges/shadowFreeImage/
//   quadWrappedImage/flounderedImage/processedImage/croppedImage
import 'dart:math' as math;
import 'package:scanner_core_engine/scanner_core_engine.dart';
import '../services/nn_finger.dart';
import '../services/nn_rotation.dart';

/// 数据总线 (对应原版 keyed 对象传递)
class ScanContext {
  final Map<String, Object?> _data = {};
  bool cancelled = false;
  final List<String> trace = []; // 阶段执行轨迹(调试用)

  T? get<T>(String key) => _data[key] as T?;
  void put(String key, Object? value) => _data[key] = value;
  bool has(String key) => _data.containsKey(key);

  /// 释放中间产物: 除 [keep] 外所有 ScImage 值 (防 ~150MB/次 泄漏)
  void releaseIntermediates(Set<Object?> keep) {
    final freed = <Object?>{};
    _data.forEach((_, v) {
      if (v is ScImage && !keep.contains(v) && !freed.contains(v)) {
        freed.add(v);
        v.free();
      }
    });
  }
}

/// StepOperation 契约
abstract class ScanStep {
  String get name;
  String get outputKey;
  List<String> get requiredKeys;

  /// validateRequired: 缺输入则抛/跳过 (原版行为)
  bool validate(ScanContext ctx) =>
      requiredKeys.every(ctx.has);

  /// readInputBlock → doProcessing → provideResult
  Future<void> run(ScanContext ctx) async {
    if (ctx.cancelled) return;
    if (!validate(ctx)) {
      ctx.trace.add('$name: SKIP (missing input)');
      return;
    }
    final sw = Stopwatch()..start();
    try {
      await process(ctx);
      ctx.trace.add('$name: OK ${sw.elapsedMilliseconds}ms');
    } catch (e) {
      ctx.trace.add('$name: FAIL $e → fallback');
      await fallback(ctx, e);
    }
  }

  Future<void> process(ScanContext ctx);
  Future<void> fallback(ScanContext ctx, Object error) async {}
}

// ── 步骤实现 ─────────────────────────────────────────────

/// ① 边界检测: image → edges (未检出→全图四角, 引擎内建 fallback)
class DetectEdgesStep extends ScanStep {
  DetectEdgesStep(this.engine);
  final ScannerCoreEngine engine;
  @override String get name => 'detectEdges';
  @override String get outputKey => 'edges';
  @override List<String> get requiredKeys => ['originalImage'];

  @override
  Future<void> process(ScanContext ctx) async {
    final img = ctx.get<ScImage>('originalImage')!;
    // 已有 hint (相机预览检测) 则跳过
    if (ctx.has(outputKey)) return;
    ctx.put(outputKey, engine.detectQuad(img));
  }
}

/// ② 阴影去除: originalImage → shadowFreeImage (warp 前, 原版顺序)
class ShadowRemovalStep extends ScanStep {
  ShadowRemovalStep(this.engine);
  final ScannerCoreEngine engine;
  @override String get name => 'shadowRemoval';
  @override String get outputKey => 'shadowFreeImage';
  @override List<String> get requiredKeys => ['originalImage'];
  bool enabled = true;

  int colorMode = 0;
  int algo = 2;

  @override
  Future<void> process(ScanContext ctx) async {
    // 原版门控 (SPShadowRemovalStepOperation 0x1000FCB88):
    // algorithm==2 && (colorMode-1)<=1 → 仅灰(1)/黑(2) 执行; 彩色经
    // ColorDocumentFilter 内部 illumination_correction 处理
    if (!enabled || algo != 2 || colorMode == 0) {
      ctx.put(outputKey, ctx.get('originalImage'));
      return;
    }
    final img = ctx.get<ScImage>('originalImage')!;
    ctx.put(outputKey, engine.shadowRemove(img, colorMode: colorMode));
  }

  @override
  Future<void> fallback(ScanContext ctx, Object error) async =>
      ctx.put(outputKey, ctx.get('originalImage'));
}

/// ③ 透视矫正: shadowFreeImage + edges → quadWrappedImage
class QuadWarpStep extends ScanStep {
  QuadWarpStep(this.engine);
  final ScannerCoreEngine engine;
  int pageSize = 0; // 仅作记录 — 原版 warp 不吸附 AR (ip2quadWarpForImage:
  // CIPerspectiveCorrection + 包围盒缩放; 页 AR 由 FillInSize 纯 letterbox)
  @override String get name => 'quadWarp';
  @override String get outputKey => 'quadWrappedImage';
  @override List<String> get requiredKeys => ['edges'];

  @override
  Future<void> process(ScanContext ctx) async {
    final img = ctx.get<ScImage>('shadowFreeImage') ??
        ctx.get<ScImage>('originalImage')!;
    final quad = ctx.get<ScQuadNorm>('edges')!;
    ctx.put(outputKey,
        engine.quadWarp(img, quad, interp: 2, pageSize: -1));
  }

  @override
  Future<void> fallback(ScanContext ctx, Object error) async =>
      ctx.put(outputKey, ctx.get('originalImage')); // 原版: warp 失败回退原图
}

/// ④ Flounder 展平: quadWrappedImage → flounderedImage
/// null/低分 → 回退 quadWrappedImage (v1 规则 score<0.5 拒绝)
class PlanarizeStep extends ScanStep {
  PlanarizeStep(this.engine);
  final ScannerCoreEngine engine;
  @override String get name => 'flounder';
  @override String get outputKey => 'flounderedImage';
  @override List<String> get requiredKeys => ['quadWrappedImage'];
  bool enabled = true;

  @override
  Future<void> process(ScanContext ctx) async {
    final img = ctx.get<ScImage>('quadWrappedImage')!;
    if (!enabled) { ctx.put(outputKey, img); return; }
    ctx.put(outputKey, engine.planarize(img) ?? img);
  }

  @override
  Future<void> fallback(ScanContext ctx, Object error) async =>
      ctx.put(outputKey, ctx.get('quadWrappedImage'));
}

/// ④b 自动转正: flounderedImage → flounderedImage(旋转)
/// 原版 rotation_detector_v1_fp16 (TFLite 移植, 454², 阈值 conf≥0.5),
/// NN 不可用/低置信时退回原生启发式 (文字行投影+上下密度)
class AutoRotateStep extends ScanStep {
  AutoRotateStep(this.engine);
  final ScannerCoreEngine engine;
  bool enabled = true;
  @override String get name => 'autoRotate';
  @override String get outputKey => 'flounderedImage';
  @override List<String> get requiredKeys => ['flounderedImage'];

  @override
  Future<void> process(ScanContext ctx) async {
    final img = ctx.get<ScImage>('flounderedImage')!;
    if (!enabled) { ctx.put(outputKey, img); return; }
    int? deg;
    final px = img.copyPixels();
    if (px.length >= img.width * img.height * 4) {
      deg = await NnRotationDetector.instance
          .detectCcw(px, img.width, img.height);
    }
    final nnDeg = deg;
    deg ??= engine.detectRotation(img);
    // ±90 会翻转 AR — 启发式在真机横版图上误判代价高 (16:9→9:16),
    // 只信 NN (conf≥0.5); 启发式仅保留 180 (保 AR, 倒置修正安全).
    // NN 模型修复后此门自动放行 NN 的 ±90.
    if (nnDeg == null && (deg == 90 || deg == 270)) {
      ctx.trace.add('autoRotate heur±$deg → 0 (无 NN 证实, 防 AR 翻转)');
      deg = 0;
    }
    ctx.trace.add('autoRotate deg=$deg'); // 真机定位: 误判旋转一眼可查
    if (deg == 0) { ctx.put(outputKey, img); return; }
    ctx.put(outputKey, engine.rotate(img, deg));
  }

  @override
  Future<void> fallback(ScanContext ctx, Object error) async =>
      ctx.put(outputKey, ctx.get('flounderedImage'));
}

/// ⑤ 增强: flounderedImage → processedImage
class EnhanceStep extends ScanStep {
  EnhanceStep(this.engine,
      {this.algo = 2, this.colorMode = 0, this.brightness = 0, this.contrast = 0});
  final ScannerCoreEngine engine;
  final int algo;      // 1=photo 2=document
  final int colorMode; // 0=color 1=gray 2=BW
  final double brightness, contrast;
  @override String get name => 'enhance';
  @override String get outputKey => 'processedImage';
  @override List<String> get requiredKeys => ['flounderedImage'];

  @override
  Future<void> process(ScanContext ctx) async {
    final img = ctx.get<ScImage>('flounderedImage')!;
    ctx.put(outputKey, engine.enhance(img,
        algo: algo, colorMode: colorMode,
        brightness: brightness, contrast: contrast));
  }

  @override
  Future<void> fallback(ScanContext ctx, Object error) async =>
      ctx.put(outputKey, ctx.get('flounderedImage'));
}

/// ⑥ 噪边裁剪: processedImage → croppedImage
class NoiseCropStep extends ScanStep {
  NoiseCropStep(this.engine);
  final ScannerCoreEngine engine;
  @override String get name => 'noiseCrop';
  @override String get outputKey => 'croppedImage';
  @override List<String> get requiredKeys => ['processedImage'];
  bool enabled = true;

  @override
  Future<void> process(ScanContext ctx) async {
    if (!enabled) {
      ctx.put(outputKey, ctx.get('processedImage'));
      return;
    }
    final img = ctx.get<ScImage>('processedImage')!;
    ctx.put(outputKey, engine.noiseCrop(img));
  }

  @override
  Future<void> fallback(ScanContext ctx, Object error) async =>
      ctx.put(outputKey, ctx.get('processedImage'));
}

/// ⑧ FillImageInSize: noiseCroppedImage + detectedSize → resizedImage
/// 白边 letterbox 对齐页 AR — 原版输出收尾步 (shouldResizeImageToPageSize)
class FillInSizeStep extends ScanStep {
  FillInSizeStep(this.engine);
  final ScannerCoreEngine engine;
  int pageSize = 0; // -1关 0自动匹配 1..8手动页
  @override String get name => 'fillInSize';
  @override String get outputKey => 'resizedImage';
  @override List<String> get requiredKeys => [];

  // PageSizes.plist {w,h} — A4,Letter,Legal,A3,A5,Ledger,Tabloid,BizCard
  static const _pages = [
    (598.0, 843.0), (612.0, 792.0), (612.0, 1008.0), (843.0, 1188.0),
    (422.0, 598.0), (1224.0, 792.0), (793.0, 1224.0), (241.0, 156.0),
  ];

  @override
  Future<void> process(ScanContext ctx) async {
    final img = ctx.get<ScImage>('croppedImage') ??
        ctx.get<ScImage>('processedImage')!;
    if (pageSize < 0) { ctx.put(outputKey, img); return; }
    final ar = img.width / img.height;
    // detectedSize 决策 (pageSizeForDocumentSize: 0x100117838 反编译真值):
    //   Auto → 扫 PageSizes.plist, |pageAR/docAR−1|<0.06 (正/反向)
    //          命中 → 页 AR; 无匹配 → RDGetFittedSize 等比缩进
    //          {843,598}|{792,612} locale 框 → AR=文档AR → 直通
    //          (像素不变, detectedSize 只定 PDF 页尺寸)
    //   显式页 → 页 AR 强制归一 (单轴拉伸, 朝向换序)
    double pw, ph;
    if (pageSize == 0) {
      (double, double)? m;
      for (final p in _pages) {
        final par = p.$1 / p.$2;
        if ((par / ar - 1).abs() < 0.06 || (1 / par / ar - 1).abs() < 0.06) {
          m = p; break;
        }
      }
      if (m == null) {
        ctx.put(outputKey, img); // 无匹配 → 保文档 AR 直通 (16:9 不被压)
        return;
      }
      pw = m.$1; ph = m.$2;
    } else {
      final p = _pages[pageSize - 1];
      pw = p.$1; ph = p.$2;
    }
    // aspectImageForSize: 真值 (0x1000178E0 反编译):
    // 输出 AR 强制 = detectedSize AR, 单轴拉伸另一轴不变:
    //   竖页目标 → outH=imgH 不变, outW=round(pageAR×imgH)
    //   横页目标 → outW=imgW 不变, outH=round(imgW/pageAR)
    //   方形目标 → 取 min(W,H) 方形
    // drawInRect 全填充 — 无白边, 且把 warp 包围盒 AR 残差归一化到页 AR.
    // 像素量 = 图像原生密度 (原版不按 pt×3 砍分辨率, pt 仅定 AR/打印尺寸).
    final landscape = ar > 1;
    final pageAR = landscape ? ph / pw : pw / ph;
    int outW, outH;
    if ((ar / pageAR - 1).abs() < 1e-4) {
      ctx.put(outputKey, img); return; // AR 相等 → 原版直通
    }
    if (pageAR > 1.0001) {
      outW = img.width;                              // 横页: 保宽
      outH = (img.width / pageAR).round();
    } else if (pageAR < 0.9999) {
      outH = img.height;                             // 竖页: 保高
      outW = (pageAR * img.height).round();
    } else {
      final s = math.min(img.width, img.height);     // 方页: min 边方形
      outW = outH = s;
    }
    ctx.put(outputKey, engine.resize(img, outW, outH));
  }

  @override
  Future<void> fallback(ScanContext ctx, Object error) async => ctx.put(
      outputKey,
      ctx.get<ScImage>('croppedImage') ?? ctx.get<ScImage>('processedImage'));
}

/// ⑨ FingersRemoval: 手指分割 (unetBest) → 触边连通域 → inpaint
/// 原版 SPFingersRemovalStepOperation — 自动去除持页手指
class FingerRemovalStep extends ScanStep {
  FingerRemovalStep(this.engine);
  final ScannerCoreEngine engine;
  bool enabled = true;
  @override String get name => 'fingerRemoval';
  @override String get outputKey => 'cleanImage';
  @override List<String> get requiredKeys => [];

  @override
  Future<void> process(ScanContext ctx) async {
    final img = ctx.get<ScImage>('resizedImage') ??
        ctx.get<ScImage>('croppedImage') ??
        ctx.get<ScImage>('processedImage')!;
    if (!enabled) { ctx.put(outputKey, img); return; }
    final px = img.copyPixels();
    final stride = img.rowBytes ~/ img.width;
    final probs = await NnFingerSegmenter.instance
        .segment(px, img.width, img.height, stride: stride);
    if (probs == null) { ctx.put(outputKey, img); return; }
    final mask = fingerMaskFromProbs(probs);
    if (!mask.any((v) => v != 0)) { ctx.put(outputKey, img); return; }
    ctx.put(outputKey, engine.inpaint(img, mask, 256, 256));
  }

  @override
  Future<void> fallback(ScanContext ctx, Object error) async => ctx.put(
      outputKey,
      ctx.get<ScImage>('resizedImage') ??
          ctx.get<ScImage>('croppedImage') ??
          ctx.get<ScImage>('processedImage'));
}

// ── 编排器 ───────────────────────────────────────────────

/// 单页处理配置
/// 原版 sessionDefaults: algo=2(Document) colorMode=1(B&W) shadowRemoval=1
/// flounder=0 noiseCropAlgo=0 resizeToPageSize=1 detectEdges(legacy)=0
/// (原版枚举 colorMode: 0=color 1=B&W 2=gray — 本工程内部序 1/2 互换)
class ScanJobConfig {
  int algo = 2;          // 1=photo 2=document
  int colorMode = 2;     // 0=color 1=gray 2=BW — 默认 B&W 同原版工厂默认
  double brightness = 0; // -0.5..0.5
  double contrast = 0;
  bool shadowRemoval = true;
  bool planarize = true; // 原版 doFlounderProcess=0 — 保留功能默认开(展平必备)
  bool autoRotate = true; // rotation_detector_v1 近似 — 文字行结构自动转正
  bool noiseCrop = true; // 原版 noiseCropAlgo=0 — 保留默认开
  bool fingerRemoval = false; // SPFingersRemovalStepOperation — 用户开关默认关
  int pageSize = 0;      // -1关 0自动(原版默认) 1..8手动页
}

/// 处理结果: 最终图 + 矫正后中间图 (供模式切换时局部重跑)
typedef ScanResult = ({ScImage image, List<String> trace, ScImage? corrected});

/// 完整扫描流水线 (对应 SPEditingController 的 StepRule DAG)
class ScanPipeline {
  ScanPipeline(this.engine);
  final ScannerCoreEngine engine;

  /// 从原图跑一次完整流水线.
  /// [hintQuad] 可选预览检测 hint. corrected = flounderedImage (增强前)
  Future<ScanResult> process(
    ScImage original, {
    ScQuadNorm? hintQuad,
    ScanJobConfig? config,
  }) async {
    final cfg = config ?? ScanJobConfig();
    final ctx = ScanContext();
    ctx.put('originalImage', original);
    if (hintQuad != null) ctx.put('edges', hintQuad);

    final steps = <ScanStep>[
      DetectEdgesStep(engine),
      ShadowRemovalStep(engine)
        ..enabled = cfg.shadowRemoval
        ..colorMode = cfg.colorMode
        ..algo = cfg.algo,
      QuadWarpStep(engine)..pageSize = cfg.pageSize,
      PlanarizeStep(engine)..enabled = cfg.planarize,
      AutoRotateStep(engine)..enabled = cfg.autoRotate,
      EnhanceStep(engine,
          algo: cfg.algo, colorMode: cfg.colorMode,
          brightness: cfg.brightness, contrast: cfg.contrast),
      NoiseCropStep(engine)..enabled = cfg.noiseCrop,
      FillInSizeStep(engine)..pageSize = cfg.pageSize,
      FingerRemovalStep(engine)..enabled = cfg.fingerRemoval,
    ];
    for (final s in steps) {
      await s.run(ctx);
      if (ctx.cancelled) break;
    }
    var out = ctx.get<ScImage>('cleanImage') ??
        ctx.get<ScImage>('resizedImage') ??
        ctx.get<ScImage>('croppedImage') ??
        ctx.get<ScImage>('processedImage') ??
        ctx.get<ScImage>('quadWrappedImage') ??
        original;
    // corrected = quadWrappedImage (flounder 之前) —
    // 局部重跑可含 Planarize → 矫正开关(didChangeDistortionCorrection)可逆
    var corrected = ctx.get<ScImage>('quadWrappedImage');
    // corrected 若回退到 original 会随调用方 free — 克隆保活
    if (corrected == null || identical(corrected, original)) {
      corrected = engine.clone(original);
    }
    // out 可能别名 corrected/original (步骤链全回退) — 克隆防双重释放
    if (identical(out, corrected)) {
      out = engine.clone(corrected);
    } else if (identical(out, original)) {
      out = engine.clone(original);
    }
    // 中间图全部释放 (original 归调用方, out/corrected 归返回)
    ctx.releaseIntermediates({original, out, corrected});
    return (image: out, trace: ctx.trace, corrected: corrected);
  }

  /// 局部重跑: 矫正后图 → (可选展平) + 增强 + 噪边裁剪
  /// (模式/参数/矫正开关切换的快速路径 — 对照 SPEditingController 重跑规则)
  Future<ScanResult> reprocessFrom(ScImage corrected, ScanJobConfig cfg) async {
    final ctx = ScanContext();
    ctx.put('quadWrappedImage', corrected);
    final steps = <ScanStep>[
      PlanarizeStep(engine)..enabled = cfg.planarize,
      AutoRotateStep(engine)..enabled = cfg.autoRotate,
      EnhanceStep(engine,
          algo: cfg.algo, colorMode: cfg.colorMode,
          brightness: cfg.brightness, contrast: cfg.contrast),
      NoiseCropStep(engine)..enabled = cfg.noiseCrop,
      FillInSizeStep(engine)..pageSize = cfg.pageSize,
      FingerRemovalStep(engine)..enabled = cfg.fingerRemoval,
    ];
    for (final s in steps) {
      await s.run(ctx);
    }
    var out = ctx.get<ScImage>('cleanImage') ??
        ctx.get<ScImage>('resizedImage') ??
        ctx.get<ScImage>('croppedImage') ??
        ctx.get<ScImage>('processedImage') ??
        corrected;
    // out 可能别名 corrected (planarize 关 + enhance 回退) — 克隆防双重释放
    if (identical(out, corrected)) out = engine.clone(corrected);
    ctx.releaseIntermediates({corrected, out});
    return (image: out, trace: ctx.trace, corrected: corrected);
  }
}
