// page_edit_screen.dart — 页面编辑屏 (对照 04_裁剪与页面编辑UI.md)
// 处理后预览 + 颜色模式(color/gray/BW) + 亮度/对比度 + 保存入档
// 纯字节屏: 主线程不持有任何 native 指针, 重跑全部走 Isolate
import 'dart:io';
import 'dart:typed_data';

import 'package:flutter/material.dart';
import 'package:scanner_core_engine/scanner_core_engine.dart';

import '../models/scan_document.dart';
import '../pipeline/process_job.dart';
import '../pipeline/scan_pipeline.dart';
import '../services/image_codec.dart';
import '../services/storage.dart';
import '../ui/sp_theme.dart';
import 'border_edit_screen.dart';
import 'draw_screen.dart';
import 'eraser_screen.dart';

class PageEditScreen extends StatefulWidget {
  const PageEditScreen({
    super.key,
    required this.processedJpeg,
    this.correctedJpg,
    this.bakedBytes,
    required this.originalPath,
    this.document,
    this.trace = const [],
    this.imageSize = Size.zero,
    this.nextAfterSave,
    this.initialConfig,
    this.quad,
    this.replacePage,
  });
  final Uint8List processedJpeg;
  final Uint8List? correctedJpg; // 矫正后图 (flounder前) — 快路径重跑输入
  final Uint8List? bakedBytes;   // 取向烘焙原图 — 全流水线兜底/页尺寸重跑
  final ScQuadNorm? quad;        // 边界角点 — 页尺寸/重裁需全流水线重跑
  final String originalPath;
  final ScanDocument? document; // 已有文档 → 追加页
  final List<String> trace;
  final Size imageSize; // 成品图像素尺寸 (存档用)

  /// 书模链式保存: 保存本页后不跳文档屏, 而是打开下一页的编辑屏
  /// (flattenEdges 双页流程: 左页保存 → 右页追加到同一文档)
  final Widget Function(ScanDocument doc)? nextAfterSave;

  /// 进入本屏时的处理配置 (与 processedJpeg 一致) — 模式条初始选中
  final ScanJobConfig? initialConfig;

  /// 重处理已有页: 保存时覆盖该页的文件与元数据, 不追加新页
  /// (DocumentEditingController handlePageMetadataUpdate 等效)
  final ScanPage? replacePage;

  @override
  State<PageEditScreen> createState() => _PageEditScreenState();
}

class _PageEditScreenState extends State<PageEditScreen> {
  Uint8List? _jpeg;
  Uint8List? _corrected;
  int _colorMode = 2; // 0 color 1 gray 2 BW — 原版工厂默认 B&W
  int _algo = 2;      // 1=photo 2=document
  double _brightness = 0, _contrast = 0;
  bool _planarize = true; // distortionCorrection (flounder) 开关
  bool _noiseCrop = true; // SPReprocessingInfo.shouldApplyNoiseCrop
  bool _shadowRemoval = true;
  bool _autoRotate = true;
  bool _fingerRemoval = false;
  int _pageSize = 0;      // 0自动 -1关 1..8手动页
  int _rotation = 0;      // 顺时针 90° 步数 (rotateImageClockwise)
  ScQuadNorm? _quad;      // 可旋转的角点副本
  bool _busy = false;

  // 原版色彩条 (allColorModes): [Color Doc(2,0), B&W(2,bw), Photo(photo,0),
  //   Gray Photo(photo,gray)] — 每项 = (algo, colorMode) 对
  static const _modes = [
    (algo: 2, cm: 0, label: '彩色'),
    (algo: 2, cm: 2, label: '黑白'),
    (algo: 2, cm: 1, label: '灰度'),
    (algo: 1, cm: 0, label: '照片'),
    (algo: 1, cm: 1, label: '灰度照片'),
  ];

  @override
  void initState() {
    super.initState();
    _jpeg = widget.processedJpeg;
    _corrected = widget.correctedJpg;
    _quad = widget.quad;
    final c = widget.initialConfig;
    if (c != null) {
      _algo = c.algo;
      _colorMode = c.colorMode;
      _brightness = c.brightness;
      _contrast = c.contrast;
      _planarize = c.planarize;
      _pageSize = c.pageSize;
      _noiseCrop = c.noiseCrop;
      _shadowRemoval = c.shadowRemoval;
      _autoRotate = c.autoRotate;
      _fingerRemoval = c.fingerRemoval;
    }
    // SPReprocessingInfo 恢复 — 覆盖编辑时沿用该页已存全部处理开关
    final rp = widget.replacePage;
    if (rp != null) {
      _algo = rp.algo;
      _colorMode = rp.colorMode;
      _brightness = rp.brightness;
      _contrast = rp.contrast;
      _rotation = (rp.rotation ~/ 90) % 4;
      _planarize = rp.planarize;
      _noiseCrop = rp.noiseCrop;
      _shadowRemoval = rp.shadowRemoval;
      _pageSize = rp.pageSize;
    }
  }

  ScanJobConfig get _cfg => ScanJobConfig()
    ..algo = _algo
    ..colorMode = _colorMode
    ..brightness = _brightness
    ..contrast = _contrast
    ..planarize = _planarize
    ..noiseCrop = _noiseCrop
    ..shadowRemoval = _shadowRemoval
    ..autoRotate = _autoRotate
    ..fingerRemoval = _fingerRemoval
    ..pageSize = _pageSize;

  // 重处理: 模式/参数切换 — corrected 走 (planarize+)增强+噪边快路径;
  // 页尺寸改动/无 corrected → 原图全流水线 (quad 复用不重检测)
  Future<void> _reprocess({bool full = false}) async {
    if (_busy) return;
    setState(() => _busy = true);
    try {
      ProcessJobResult r;
      final corr = _corrected;
      if (!full && corr != null) {
        r = await runReprocessJob(corr, _cfg);
      } else {
        final src = widget.bakedBytes ??
            await File(widget.originalPath).readAsBytes();
        r = await runPipelineJob(src, _cfg, _quad);
      }
      if (!mounted) return;
      setState(() {
        _jpeg = r.jpeg;
        // 全流水线重跑会产出新 corrected — 快路径输入同步刷新
        if (r.correctedJpg != null) _corrected = r.correctedJpg;
      });
    } finally {
      if (mounted) setState(() => _busy = false);
    }
  }

  Future<void> _save() async {
    if (_jpeg == null) return;
    setState(() => _busy = true);
    try {
      final storage = StorageService.instance;
      final doc = widget.document ?? await storage.createDocument();
      final rp = widget.replacePage;
      // SPReprocessingInfo.edges — 持久化角点供重处理免重检
      final edgeList = _quad?.points
          .expand((p) => [p.x, p.y]).toList();
      // 成品尺寸以实际 JPEG 为准 (重处理/旋转后 widget.imageSize 已过期)
      final js = jpegSize(_jpeg!);
      final realSize = js != null
          ? Size(js.$1.toDouble(), js.$2.toDouble())
          : widget.imageSize;
      if (rp != null) {
        // 覆盖已有页: 原位重写文件 + 刷新元数据 (文档页序不变)
        await File(rp.imagePath).writeAsBytes(_jpeg!);
        rp
          ..colorMode = _colorMode
          ..algo = _algo
          ..brightness = _brightness
          ..contrast = _contrast
          ..rotation = _rotation * 90
          ..edges = edgeList
          ..pageSize = _pageSize
          ..planarize = _planarize
          ..noiseCrop = _noiseCrop
          ..shadowRemoval = _shadowRemoval;
        if (realSize != Size.zero) {
          rp
            ..width = realSize.width.toInt()
            ..height = realSize.height.toInt();
        }
      } else {
        final pageId = storage.newId();
        final path = storage.pagePath(doc, pageId);
        await File(path).writeAsBytes(_jpeg!);
        doc.pages.add(ScanPage(
          id: pageId, imagePath: path,
          width: realSize.width.toInt(),
          height: realSize.height.toInt(),
          colorMode: _colorMode, algo: _algo,
          brightness: _brightness, contrast: _contrast,
          rotation: _rotation * 90,
        )
          ..originalPath = widget.originalPath
          ..edges = edgeList
          ..pageSize = _pageSize
          ..planarize = _planarize
          ..noiseCrop = _noiseCrop
          ..shadowRemoval = _shadowRemoval);
      }
      await doc.save();
      if (!mounted) return;
      final next = widget.nextAfterSave;
      if (next != null) {
        // 书模: 左页已存入 doc → 右页编辑屏 (document=doc 追加)
        Navigator.of(context).pushReplacement(
            MaterialPageRoute(builder: (_) => next(doc)));
      } else {
        // 批量连扫 (batchMode): 存页返回取景屏继续拍;
        // pop 携带 doc → 取景屏 Done 徽章计数/收口 (batchDoneButtonDidPress)
        Navigator.of(context).pop(doc);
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
        title: const Text('编辑页面'),
        actions: [
          // handleCropButtonTap → 带 SPReprocessingInfo.edges 回边界编辑重裁
          IconButton(
            onPressed: _busy
                ? null
                : () => Navigator.of(context).push(MaterialPageRoute(
                      builder: (_) => BorderEditScreen(
                        imagePath: widget.originalPath,
                        hintQuad: _quad,
                        algoMode: _algo,
                        colorMode: _colorMode,
                        document: widget.document,
                        replacePage: widget.replacePage,
                      ),
                    )),
            icon: const Icon(Icons.crop, size: 20),
            tooltip: '重新裁剪',
          ),
          // rotateImageClockwise: 角点右旋一格 → warp 输出转 90°CW, 全重跑
          IconButton(
            onPressed: (_busy || _quad == null) ? null : () {
              final p = _quad!.points;
              _quad = ScQuadNorm([p[3], p[0], p[1], p[2]],
                  confidence: _quad!.confidence);
              _rotation = (_rotation + 1) % 4;
              _reprocess(full: true);
            },
            icon: const Icon(Icons.rotate_90_degrees_ccw, size: 20),
            tooltip: '旋转 90°',
          ),
          // 擦除工具 (SPEraserViewController → InpaintingFilter)
          IconButton(
            onPressed: (_busy || _jpeg == null)
                ? null
                : () async {
                    final out = await Navigator.of(context).push<Uint8List>(
                        MaterialPageRoute(
                            builder: (_) => EraserScreen(jpeg: _jpeg!)));
                    if (out != null && mounted) {
                      setState(() => _jpeg = out);
                    }
                  },
            icon: const Icon(Icons.cleaning_services, size: 20),
            tooltip: '擦除',
          ),
          // 标注工具 (DrawAnnotationStepOperation)
          IconButton(
            onPressed: (_busy || _jpeg == null)
                ? null
                : () async {
                    final out = await Navigator.of(context).push<Uint8List>(
                        MaterialPageRoute(
                            builder: (_) => DrawScreen(jpeg: _jpeg!)));
                    if (out != null && mounted) {
                      setState(() => _jpeg = out);
                    }
                  },
            icon: const Icon(Icons.brush, size: 20),
            tooltip: '标注',
          ),
          Padding(
            padding: const EdgeInsets.only(right: 8),
            child: FilledButton(
              onPressed: _busy ? null : _save,
              style: FilledButton.styleFrom(
                backgroundColor: SP.accent,
                foregroundColor: Colors.white,
                padding: const EdgeInsets.symmetric(
                    horizontal: 20, vertical: 8),
                minimumSize: const Size(0, 34),
                shape: RoundedRectangleBorder(
                    borderRadius: BorderRadius.circular(17)),
              ),
              child: const Text('保存',
                  style: TextStyle(
                      fontSize: 14, fontWeight: FontWeight.w600)),
            ),
          ),
        ],
      ),
      body: Column(
        children: [
          Expanded(
            child: _jpeg == null
                ? const Center(child: CircularProgressIndicator())
                : InteractiveViewer(
                    maxScale: 5,
                    child: Image.memory(_jpeg!, fit: BoxFit.contain)),
          ),
          _controls(),
        ],
      ),
    );
  }

  Widget _controls() {
    // SPDocumentPageEditViewController.controlsContainerView — 深色控制台
    return Container(
      color: SP.dark1,
      padding: const EdgeInsets.symmetric(vertical: 8),
      child: Column(
        mainAxisSize: MainAxisSize.min,
        children: [
          // SPColorModeStripViewController — 模式横条 (iOS 深色分段)
          Center(
            child: SPSegmented<int>(
              items: [
                for (var i = 0; i < _modes.length; ++i) (i, _modes[i].label),
              ],
              selected: _modes.indexWhere(
                      (m) => m.algo == _algo && m.cm == _colorMode)
                  .clamp(0, _modes.length - 1),
              onChanged: (i) {
                final m = _modes[i];
                setState(() {
                  _algo = m.algo;
                  _colorMode = m.cm;
                });
                _reprocess();
              },
            ),
          ),
          const SizedBox(height: 4),
          _slider('亮度', _brightness, (v) => _brightness = v),
          _slider('对比', _contrast, (v) => _contrast = v),
          Row(children: [
            const SizedBox(width: 16),
            // didChangeDistortionCorrection → setFlounderEnabled
            const Text('矫正', style: TextStyle(fontSize: 12)),
            Switch(
              value: _planarize,
              onChanged: (v) {
                setState(() => _planarize = v);
                _reprocess();
              },
            ),
            const Spacer(),
            // pageSizeViewController → didChangePageSize → setSize
            const Text('页尺寸 ', style: TextStyle(fontSize: 12)),
            DropdownButton<int>(
              value: _pageSize,
              dropdownColor: SP.dark2,
              style: const TextStyle(fontSize: 12, color: Colors.white),
              underline: const SizedBox(),
              items: const [
                DropdownMenuItem(value: 0, child: Text('自动')),
                DropdownMenuItem(value: -1, child: Text('原始')),
                DropdownMenuItem(value: 1, child: Text('A4')),
                DropdownMenuItem(value: 2, child: Text('Letter')),
                DropdownMenuItem(value: 3, child: Text('Legal')),
                DropdownMenuItem(value: 4, child: Text('A3')),
                DropdownMenuItem(value: 5, child: Text('A5')),
                DropdownMenuItem(value: 6, child: Text('Ledger')),
                DropdownMenuItem(value: 7, child: Text('Tabloid')),
                DropdownMenuItem(value: 8, child: Text('名片')),
              ],
              onChanged: (v) {
                if (v == null) return;
                setState(() => _pageSize = v);
                _reprocess(full: true); // 页尺寸影响 warp → 全流水线重跑
              },
            ),
            const SizedBox(width: 16),
          ]),
          if (_busy) const LinearProgressIndicator(),
        ],
      ),
    );
  }

  Widget _slider(String label, double v, void Function(double) set) {
    return Row(children: [
      const SizedBox(width: 16),
      SizedBox(width: 40, child: Text(label, style: const TextStyle(fontSize: 12))),
      Expanded(
        child: Slider(
          value: v, min: -1, max: 1, divisions: 20,
          onChanged: (x) => setState(() => set(x)),
          onChangeEnd: (_) => _reprocess(),
        ),
      ),
    ]);
  }
}
