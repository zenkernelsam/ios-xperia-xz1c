// border_edit_screen.dart — 边界检测/编辑屏 (对照 03_边界编辑UI.md)
// 拍照图 + 自动检测四角 + 拖拽校正 → 跑流水线 → 页面编辑屏
// 全部重活 (解码/取向/检测/吸附/流水线) 走 Isolate — UI 只收发字节
import 'dart:io';
import 'dart:math' as math;
import 'dart:ui' as ui;

import 'package:flutter/foundation.dart';
import 'package:flutter/material.dart';
import 'package:scanner_core_engine/scanner_core_engine.dart';

import '../models/scan_document.dart';
import '../pipeline/process_job.dart';
import '../pipeline/scan_pipeline.dart';
import '../services/image_codec.dart';
import '../services/nn_detector.dart';
import '../ui/sp_theme.dart';
import 'page_edit_screen.dart';

class BorderEditScreen extends StatefulWidget {
  const BorderEditScreen({
    super.key,
    required this.imagePath,
    this.hintQuad,
    this.bookQuads,
    this.bookMode = false,
    this.algoMode = 2,
    this.colorMode = 2,
    this.sensorOrientation,
    this.document,
    this.replacePage,
  });
  final String imagePath;
  final ScQuadNorm? hintQuad;
  final List<ScQuadNorm>? bookQuads; // 书模预览已劈分的左右框 (flattenEdges)
  final bool bookMode;             // captureMode==1 → 一拍两页
  final int algoMode;              // 取景屏色彩条选定 (sessionDefaults)
  final int colorMode;
  final int? sensorOrientation;
  final ScanDocument? document; // 追加页模式
  final ScanPage? replacePage; // 页编辑重裁 → 覆盖保存回原页位

  @override
  State<BorderEditScreen> createState() => _BorderEditScreenState();
}

class _BorderEditScreenState extends State<BorderEditScreen> {
  ScQuadNorm? _quad;
  List<ScQuadNorm>? _quads; // 书模: [left, right]
  Size _imageSize = Size.zero;
  Uint8List? _baked; // 取向烘焙后 JPEG — 显示/检测/流水线共用同一取向
  ui.Image? _ui;         // 放大镜源图 (getFullsizeImage)
  bool _busy = true;
  String? _loadError; // _load 失败原因 — 显示在中央占位区, 杜绝"按钮无反应"静默态
  int _dragQuad = -1, _dragIdx = -1;
  Offset? _fingerPos;  // 拖拽中手指位置 (屏幕坐标)
  Offset? _dragNorm;   // 拖拽角点归一化坐标
  Size _box = Size.zero; // LayoutBuilder body 区 (手势坐标系基准)

  bool get _isBook => widget.bookMode || (widget.bookQuads?.length == 2);

  @override
  void initState() {
    super.initState();
    _load();
  }

  // 预览劈分丢失时几何中脊劈分 (用户在编辑屏可再拖八角精修)
  static List<ScQuadNorm> _midSplit(ScQuadNorm q) {
    final p = q.points;
    final tm = (x: (p[0].x + p[1].x) / 2, y: (p[0].y + p[1].y) / 2);
    final bm = (x: (p[3].x + p[2].x) / 2, y: (p[3].y + p[2].y) / 2);
    return [
      ScQuadNorm([p[0], tm, bm, p[3]], confidence: q.confidence),
      ScQuadNorm([tm, p[1], p[2], bm], confidence: q.confidence),
    ];
  }

  Future<void> _load() async {
    try {
      final raw = await File(widget.imagePath).readAsBytes();
      if (raw.isEmpty) throw StateError('photo file empty/missing');
      final o = await runOrientJob(raw, widget.sensorOrientation);
      _baked = o.jpeg;
      _imageSize = Size(o.width.toDouble(), o.height.toDouble());
      _ui = await _decodeCapped(o.jpeg); // 放大镜源图 (≤2048 足够)
      if (_isBook) {
        var halves = widget.bookQuads;
        if (halves != null && halves.length == 2) {
          // 预览劈分是全分辨率吸附 — 两半各自再 Hough 吸附
          halves = [
            await runSnapJob(o.jpeg, halves[0]) ?? halves[0],
            await runSnapJob(o.jpeg, halves[1]) ?? halves[1],
          ];
        } else {
          // 无预览框 → 全图检测外框再中脊劈分 (NN 热图 → snapQuad 精修)
          final outer =
              await runDetectJob(o.jpeg, nnBytes: await _nnBytes());
          halves = outer != null ? _midSplit(outer) : null;
        }
        _quads = halves ?? _midSplit(ScQuadNorm(const [
          (x: 0.04, y: 0.06), (x: 0.96, y: 0.06),
          (x: 0.96, y: 0.94), (x: 0.04, y: 0.94),
        ]));
      } else if (widget.hintQuad != null) {
        // 预览 hint 是低分辨率粗估 — 全分辨率 Hough 吸附精修
        _quad = await runSnapJob(o.jpeg, widget.hintQuad!) ?? widget.hintQuad;
      } else {
        // detect 内部已含 snap (detect→snap 链), NN 热图优先
        _quad = await runDetectJob(o.jpeg, nnBytes: await _nnBytes());
      }
      _quad ??= ScQuadNorm([
        (x: 0.05, y: 0.05), (x: 0.95, y: 0.05),
        (x: 0.95, y: 0.95), (x: 0.05, y: 0.95),
      ]);
    } catch (e, st) {
      debugPrint('[SCN] borderEdit load failed: $e\n$st');
      _loadError = e.toString();
    } finally {
      if (mounted) setState(() => _busy = false);
    }
  }

  static Future<Uint8List?> _nnBytes() =>
      NnBorderDetector.borderModelBytes();

  // 放大镜源图: 屏宽 ~1440 → 解码到 ≤2048 足够, 平台 codec 硬解码快
  static Future<ui.Image> _decodeCapped(Uint8List bytes, {int cap = 2048}) async {
    final sz = jpegSize(bytes);
    int? tw, th;
    if (sz != null && math.max(sz.$1, sz.$2) > cap) {
      final s = cap / math.max(sz.$1, sz.$2).toDouble();
      tw = (sz.$1 * s).round();
      th = (sz.$2 * s).round();
    }
    final codec = await ui.instantiateImageCodec(bytes,
        targetWidth: tw, targetHeight: th);
    return (await codec.getNextFrame()).image;
  }

  // selectAllButtonAction → resetCorners: insettedEdgesForSelectAll (±3%)
  void _selectAll() {
    const q = [
      (x: 0.03, y: 0.03), (x: 0.97, y: 0.03),
      (x: 0.97, y: 0.97), (x: 0.03, y: 0.97),
    ];
    setState(() {
      if (_isBook) {
        _quads = _midSplit(ScQuadNorm(q));
      } else {
        _quad = ScQuadNorm(q);
      }
    });
  }

  // findBordersButtonAction → resetCornersToDetectedBorders:
  // 全分辨率重检测 (+snap) 重置角点; 书模重检外框后中脊劈分
  Future<void> _redetect() async {
    if (_baked == null) return;
    setState(() => _busy = true);
    try {
      final outer = await runDetectJob(_baked!, nnBytes: await _nnBytes());
      if (!mounted) return;
      setState(() {
        if (_isBook) {
          _quads = outer != null ? _midSplit(outer) : _quads;
        } else if (outer != null) {
          _quad = outer;
        }
      });
      // 原版 resetCornersToDetectedBorders: 检测失败也应有可见反馈
      if (outer == null && mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
            const SnackBar(content: Text('未检测到文档边界 — 请手动拖拽四角'), duration: Duration(seconds: 2)));
      }
    } catch (e) {
      debugPrint('[SCN] redetect failed: $e');
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
            SnackBar(content: Text('检测失败: $e'), duration: const Duration(seconds: 2)));
      }
    } finally {
      if (mounted) setState(() => _busy = false);
    }
  }

  Future<void> _confirm() async {
    if (_baked == null) return;
    setState(() => _busy = true);
    try {
      final cfg = ScanJobConfig()
        ..shadowRemoval = true
        ..algo = widget.algoMode
        ..colorMode = widget.colorMode;
      if (_isBook && _quads != null && _quads!.length == 2) {
        // 书模: 左右页各跑全流水线 → 链式两个 PageEditScreen
        // 两页并行 isolate — 等待时间减半
        final rr = await Future.wait([
          runPipelineJob(_baked!, cfg, _quads![0]),
          runPipelineJob(_baked!, cfg, _quads![1]),
        ]);
        final r0 = rr[0], r1 = rr[1];
        if (kDebugMode) {
          debugPrint('[SCN] traceL: ${r0.trace.join(" | ")}');
          debugPrint('[SCN] traceR: ${r1.trace.join(" | ")}');
        }
        if (!mounted) return;
        Navigator.of(context).pushReplacement(MaterialPageRoute(
          builder: (_) => PageEditScreen(
            processedJpeg: r0.jpeg,
            correctedJpg: r0.correctedJpg,
            bakedBytes: _baked!,
            originalPath: widget.imagePath,
            document: widget.document,
            trace: r0.trace,
            initialConfig: cfg,
            quad: _quads![0],
            nextAfterSave: (doc) => PageEditScreen(
              processedJpeg: r1.jpeg,
              correctedJpg: r1.correctedJpg,
              bakedBytes: _baked!,
              originalPath: widget.imagePath,
              document: doc, // 左页文档 → 右页追加
              trace: r1.trace,
              initialConfig: cfg,
              quad: _quads![1],
            ),
          ),
        ));
        return;
      }
      if (_quad == null) return;
      final r = await runPipelineJob(_baked!, cfg, _quad);
      if (kDebugMode) debugPrint('[SCN] trace: ${r.trace.join(" | ")}');
      if (!mounted) return;
      Navigator.of(context).pushReplacement(MaterialPageRoute(
        builder: (_) => PageEditScreen(
          processedJpeg: r.jpeg,
          correctedJpg: r.correctedJpg,
          bakedBytes: _baked!,
          originalPath: widget.imagePath,
          document: widget.document,
          trace: r.trace,
          initialConfig: cfg,
          quad: _quad,
          replacePage: widget.replacePage,
        ),
      ));
    } catch (e, st) {
      debugPrint('[SCN] pipeline failed: $e\n$st');
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
            SnackBar(content: Text('处理失败: $e'), duration: const Duration(seconds: 3)));
      }
    } finally {
      if (mounted) setState(() => _busy = false);
    }
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: SP.dark0,
      appBar: AppBar(
        backgroundColor: SP.dark0,
        title: const Text('调整边界'),
        // retakeButton (icon-back): 返回重拍
        leading: IconButton(
            onPressed: () => Navigator.of(context).pop(),
            icon: const Icon(Icons.arrow_back_ios_new, size: 20)),
      ),
      // SPBordersDetectionView.toolbar — 底部深色工具条:
      // [retake] [findBorders/selectAll] ... [Next 蓝底主按钮]
      bottomNavigationBar: SafeArea(
        child: Container(
          margin: const EdgeInsets.fromLTRB(12, 0, 12, 8),
          padding: const EdgeInsets.symmetric(horizontal: 8, vertical: 8),
          decoration: BoxDecoration(
            color: SP.dark1,
            borderRadius: BorderRadius.circular(SP.cornerRadius),
          ),
          child: Row(children: [
            // retakeButton — 重拍
            IconButton(
              onPressed: () => Navigator.of(context).pop(),
              icon: const Icon(Icons.camera_alt_outlined,
                  color: Colors.white, size: 22),
              tooltip: '重拍',
            ),
            const SizedBox(width: 4),
            // findBorders / selectAll — 白描边次按钮
            TextButton.icon(
              onPressed: _busy ? null : _selectAll,
              icon: const Icon(Icons.select_all, size: 18),
              label: const Text('全选'),
              style: TextButton.styleFrom(foregroundColor: Colors.white),
            ),
            TextButton.icon(
              onPressed: _busy ? null : _redetect,
              icon: const Icon(Icons.crop_free, size: 18),
              label: const Text('检测'),
              style: TextButton.styleFrom(foregroundColor: Colors.white),
            ),
            const Spacer(),
            // saveButton "Next" — buttonBlueBackground 蓝底主按钮
            FilledButton(
              onPressed: _busy ? null : _confirm,
              style: FilledButton.styleFrom(
                backgroundColor: SP.accent,
                foregroundColor: Colors.white,
                padding:
                    const EdgeInsets.symmetric(horizontal: 28, vertical: 12),
                shape: RoundedRectangleBorder(
                    borderRadius: BorderRadius.circular(20)),
              ),
              child: const Text('继续',
                  style:
                      TextStyle(fontSize: 15, fontWeight: FontWeight.w600)),
            ),
          ]),
        ),
      ),
      body: _busy
          ? const Center(child: CircularProgressIndicator())
          : _baked == null
              ? Center(
                  child: Padding(
                  padding: const EdgeInsets.all(24),
                  child: Column(mainAxisSize: MainAxisSize.min, children: [
                    const Icon(Icons.error_outline,
                        color: Colors.white54, size: 48),
                    const SizedBox(height: 12),
                    Text(_loadError ?? '图片加载失败',
                        textAlign: TextAlign.center,
                        style: const TextStyle(
                            color: Colors.white70, fontSize: 13)),
                    const SizedBox(height: 16),
                    FilledButton(
                      onPressed: () {
                        setState(() {
                          _busy = true;
                          _loadError = null;
                        });
                        _load();
                      },
                      style: FilledButton.styleFrom(
                          backgroundColor: SP.accent),
                      child: const Text('重试'),
                    ),
                  ]),
                ))
              : LayoutBuilder(builder: (context, constraints) {
              final box = Size(constraints.maxWidth, constraints.maxHeight);
              _box = box;
              return Stack(
                fit: StackFit.expand,
                children: [
                  Center(
                    child: Image.memory(_baked!,
                        fit: BoxFit.contain,
                        width: box.width, height: box.height),
                  ),
                  if (_isBook ? (_quads?.isNotEmpty ?? false) : _quad != null)
                    Positioned.fill(
                      child: GestureDetector(
                        onPanStart: _onPanStart,
                        onPanUpdate: _onPanUpdate,
                        onPanEnd: (_) => setState(() {
                          _dragIdx = -1;
                          _dragQuad = -1;
                          _fingerPos = null;
                          _dragNorm = null;
                        }),
                        child: CustomPaint(
                          painter: _EditQuadPainter(
                              quads: _isBook ? (_quads ?? const []) : [_quad!],
                              dragQuad: _dragQuad,
                              dragIdx: _dragIdx,
                              imageSize: _imageSize),
                        ),
                      ),
                    ),
                  // 放大镜 (SPMagnifierViewDisplayHelper): 172pt 圆形视口
                  // 上/下两个固定位 — 手指在下半屏则置顶,反之置底(不挡手)
                  if (_dragIdx >= 0 && _fingerPos != null &&
                      _dragNorm != null && _ui != null)
                    Positioned(
                      left: (box.width - 172) / 2,
                      top: _fingerPos!.dy > box.height / 2
                          ? 16.0
                          : box.height - 172 - 16,
                      child: IgnorePointer(
                        child: CustomPaint(
                          size: const Size(172, 172),
                          painter: _MagnifierPainter(
                              image: _ui!,
                              center: _dragNorm!,
                              zoom: 4.0),
                        ),
                      ),
                    ),
                ],
              );
            }),
    );
  }

  // 屏幕坐标 → 归一化图像坐标 (BoxFit.contain 变换)
  Offset _toNorm(Offset p, Size box) {
    if (_imageSize.width == 0) return Offset.zero;
    final scale = (box.width / _imageSize.width)
        .clamp(0.0, box.height / _imageSize.height);
    final iw = _imageSize.width * scale, ih = _imageSize.height * scale;
    final ox = (box.width - iw) / 2, oy = (box.height - ih) / 2;
    return Offset(
        ((p.dx - ox) / iw).clamp(0.0, 1.0),
        ((p.dy - oy) / ih).clamp(0.0, 1.0));
  }

  // 归一化 → 屏幕坐标 (BoxFit.contain, _toNorm 逆变换)
  Offset _toScreen(Offset n) {
    final scale = (_box.width / _imageSize.width)
        .clamp(0.0, _box.height / _imageSize.height);
    final iw = _imageSize.width * scale, ih = _imageSize.height * scale;
    final ox = (_box.width - iw) / 2, oy = (_box.height - ih) / 2;
    return Offset(n.dx * iw + ox, n.dy * ih + oy);
  }

  void _onPanStart(DragStartDetails d) {
    final p = _toNorm(d.localPosition, _box);
    final quads = _isBook ? (_quads ?? const <ScQuadNorm>[])
                        : [_quad ?? ScQuadNorm(const [])];
    // SPIP2EdgesTouchPointFinder: tapZoneSize=44pt 屏幕空间;
    // borderPoint 枚举: 0..3=四角(TL,TR,BR,BL), 4..7=四边中点
    double best = 44; int qi = -1, idx = -1;
    for (var k = 0; k < quads.length; k++) {
      final c = quads[k].points;
      for (var i = 0; i < c.length; i++) {
        final dist = (_toScreen(Offset(c[i].x, c[i].y)) - d.localPosition)
            .distance;
        if (dist < best) { best = dist; qi = k; idx = i; }
      }
      for (var i = 0; i < c.length; i++) {
        final m = _toScreen(Offset(
            (c[i].x + c[(i + 1) % 4].x) / 2,
            (c[i].y + c[(i + 1) % 4].y) / 2));
        final dist = (m - d.localPosition).distance;
        if (dist < best) { best = dist; qi = k; idx = 4 + i; }
      }
    }
    setState(() {
      _dragQuad = qi;
      _dragIdx = idx;
      _fingerPos = idx >= 0 ? d.localPosition : null;
      _dragNorm = idx >= 0 ? p : null;
      _dragPrev = idx >= 0 ? p : null;
    });
  }

  // SPIP2EdgesTransformer.updatedForMoveMiddlePoint:
  // 边中点拖拽 = 整边垂直平移 — δ 沿允许轴向,两端点取"平移后边线与邻边交点"
  static List<({double x, double y})> _dragEdge(
      List<({double x, double y})> pts, int edge, Offset delta) {
    final a = pts[edge], b = pts[(edge + 1) % 4];
    final prev = pts[(edge + 3) % 4], next = pts[(edge + 2) % 4];
    // δ 钳制: 两端点保持 [0,1]
    double mn(double u, double v) => u < v ? u : v;
    double mx(double u, double v) => u > v ? u : v;
    final dx = delta.dx.clamp(-mn(a.x, b.x), 1 - mx(a.x, b.x));
    final dy = delta.dy.clamp(-mn(a.y, b.y), 1 - mx(a.y, b.y));
    // allowedMoveDirection: 中点 y 在全局 y 极值内部 → 竖直边(x 移),否则水平边(y 移)
    final ys = pts.map((e) => e.y);
    final midY = (a.y + b.y) / 2;
    final useX = midY > ys.reduce(mn) && midY < ys.reduce(mx);
    final d = useX ? Offset(dx, 0) : Offset(0, dy);
    // 交点重算: a' = 平移边 ∩ (prev→a), b' = 平移边 ∩ (b→next)
    ({double x, double y}) isect(
        ({double x, double y}) p1, ({double x, double y}) p2,
        ({double x, double y}) q1, ({double x, double y}) q2) {
      final ex = p2.x - p1.x, ey = p2.y - p1.y;
      final ax = q2.x - q1.x, ay = q2.y - q1.y;
      final det = ex * ay - ey * ax;
      if (det.abs() < 1e-6) return p1; // 平行 → 保持
      final s = ((q1.x - p1.x) * ay - (q1.y - p1.y) * ax) / det;
      return (x: (p1.x + s * ex).clamp(0.0, 1.0),
              y: (p1.y + s * ey).clamp(0.0, 1.0));
    }

    final a2 = (x: a.x + d.dx, y: a.y + d.dy);
    final b2 = (x: b.x + d.dx, y: b.y + d.dy);
    final out = List.of(pts);
    out[edge] = isect(a2, b2, prev, a);
    out[(edge + 1) % 4] = isect(a2, b2, b, next);
    return out;
  }

  // isConvexInBoundSize — 非凸/越界回退 (changeEdgesWithMoveInfo)
  static bool _convex(List<({double x, double y})> p) {
    if (p.length != 4) return false;
    double cross = 0;
    for (var i = 0; i < 4; i++) {
      final a = p[i], b = p[(i + 1) % 4], c = p[(i + 2) % 4];
      final cx = (b.x - a.x) * (c.y - b.y) - (b.y - a.y) * (c.x - b.x);
      if (cx.abs() < 1e-9) continue;
      if (cross != 0 && (cx > 0) != (cross > 0)) return false;
      cross = cx;
    }
    return p.every((e) =>
        e.x >= -0.001 && e.x <= 1.001 && e.y >= -0.001 && e.y <= 1.001);
  }

  Offset? _dragPrev;

  void _onPanUpdate(DragUpdateDetails d) {
    if (_dragIdx < 0 || _dragQuad < 0) return;
    final p = _toNorm(d.localPosition, _box);
    setState(() {
      _fingerPos = d.localPosition;
      _dragNorm = p;
      final delta = _dragPrev == null ? Offset.zero : p - _dragPrev!;
      _dragPrev = p;
      if (_isBook && _quads != null) {
        final qs = List.of(_quads!);
        var pts = List.of(qs[_dragQuad].points);
        if (_dragIdx < 4) {
          pts[_dragIdx] = (x: p.dx, y: p.dy);
        } else {
          pts = _dragEdge(pts, _dragIdx - 4, delta);
        }
        if (_convex(pts)) {
          qs[_dragQuad] =
              ScQuadNorm(pts, confidence: qs[_dragQuad].confidence);
          _quads = qs;
        }
      } else if (_quad != null) {
        var pts = List.of(_quad!.points);
        if (_dragIdx < 4) {
          pts[_dragIdx] = (x: p.dx, y: p.dy);
        } else {
          pts = _dragEdge(pts, _dragIdx - 4, delta);
        }
        if (_convex(pts)) {
          _quad = ScQuadNorm(pts, confidence: _quad!.confidence);
        }
      }
    });
  }
}

class _EditQuadPainter extends CustomPainter {
  _EditQuadPainter(
      {required this.quads,
      required this.dragQuad,
      required this.dragIdx,
      required this.imageSize});
  final List<ScQuadNorm> quads;
  final int dragQuad;
  final int dragIdx;
  final Size imageSize;

  @override
  void paint(Canvas canvas, Size size) {
    if (imageSize.width == 0) return;
    final scale = (size.width / imageSize.width)
        .clamp(0.0, size.height / imageSize.height);
    final iw = imageSize.width * scale, ih = imageSize.height * scale;
    final ox = (size.width - iw) / 2, oy = (size.height - ih) / 2;
    for (var k = 0; k < quads.length; k++) {
      final quad = quads[k];
      Offset sc(int i) =>
          Offset(quad.points[i].x * iw + ox, quad.points[i].y * ih + oy);
      final path = Path()..moveTo(sc(0).dx, sc(0).dy);
      for (var i = 1; i < 4; i++) { path.lineTo(sc(i).dx, sc(i).dy); }
      path.close();
      // SPBorderViewTheme crop: fill≈0.2, stroke=accent, borderWidth=2
      canvas.drawPath(path,
          Paint()
            ..color = SP.quadFillCrop
            ..style = PaintingStyle.fill);
      canvas.drawPath(
          path,
          Paint()
            ..color = SP.quadStroke
            ..style = PaintingStyle.stroke
            ..strokeWidth = 2);
      // SPBorderPointView: fill=sp_BlueColor 纯色无描边 (CAShapeLayer lineWidth=0)
      // type0 角点 = cornerPointSize 20×20 圆; type1 中点 = middlePointSize 38×10 胶囊(沿边向)
      final handlePaint = Paint()..color = SP.handleDot;
      for (var i = 0; i < 4; i++) {
        final sel = k == dragQuad && i == dragIdx;
        if (sel) {
          canvas.drawCircle(sc(i), 13,
              Paint()..color = Colors.white.withValues(alpha: 0.9));
        }
        canvas.drawCircle(sc(i), 10, handlePaint);
      }
      // 边中点手柄 — 38×10 胶囊 (拖整边垂直平移)
      for (var i = 0; i < 4; i++) {
        final a = sc(i), b = sc((i + 1) % 4);
        final m = Offset((a.dx + b.dx) / 2, (a.dy + b.dy) / 2);
        final sel = k == dragQuad && dragIdx == 4 + i;
        final ang = math.atan2(b.dy - a.dy, b.dx - a.dx);
        canvas.save();
        canvas.translate(m.dx, m.dy);
        canvas.rotate(ang);
        if (sel) {
          canvas.drawRRect(
              RRect.fromRectAndRadius(
                  const Rect.fromLTWH(-22, -8, 44, 16),
                  const Radius.circular(8)),
              Paint()..color = Colors.white.withValues(alpha: 0.9));
        }
        canvas.drawRRect(
            RRect.fromRectAndRadius(const Rect.fromLTWH(-19, -5, 38, 10),
                const Radius.circular(5)),
            handlePaint);
        canvas.restore();
      }
    }
  }

  @override
  bool shouldRepaint(_EditQuadPainter old) =>
      old.quads != quads || old.dragIdx != dragIdx || old.dragQuad != dragQuad;
}

/// 拖角放大镜 (SPImageCropViewController.imageForDrawingInMagnifyer…)
/// 圆形视口: 以拖拽角点为中心 zoom× 放大, 十字线标出精确落点
class _MagnifierPainter extends CustomPainter {
  _MagnifierPainter(
      {required this.image, required this.center, required this.zoom});
  final ui.Image image;
  final Offset center; // 角点归一化坐标
  final double zoom;

  @override
  void paint(Canvas canvas, Size size) {
    final r = size.width / 2;
    final c = Offset(r, size.height / 2);
    canvas.save();
    canvas.clipPath(
        Path()..addOval(Rect.fromCircle(center: c, radius: r - 2)));
    // 源区: 角点为中心, 边长 = 图像短边 / zoom
    final iw = image.width.toDouble(), ih = image.height.toDouble();
    final src = Rect.fromCenter(
        center: Offset(center.dx * iw, center.dy * ih),
        width: iw / zoom, height: ih / zoom);
    canvas.drawImageRect(
        image, src, Rect.fromCircle(center: c, radius: r),
        Paint()..filterQuality = FilterQuality.high);
    // 十字线 (原角点位置)
    final ch = (center.dx * iw - src.left) / src.width * size.width;
    final cv = (center.dy * ih - src.top) / src.height * size.height;
    final cross = Paint()
      ..color = Colors.redAccent
      ..strokeWidth = 1.5;
    canvas.drawLine(Offset(ch - 12, cv), Offset(ch + 12, cv), cross);
    canvas.drawLine(Offset(ch, cv - 12), Offset(ch, cv + 12), cross);
    canvas.restore();
    canvas.drawCircle(
        c,
        r - 1,
        Paint()
          ..color = Colors.white
          ..style = PaintingStyle.stroke
          ..strokeWidth = 2);
  }

  @override
  bool shouldRepaint(_MagnifierPainter old) => old.center != center;
}
