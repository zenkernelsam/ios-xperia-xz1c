// document_screen.dart — 单文档预览/管理/导出 (对照 05/06 UI 文档)
import 'dart:io';

import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import 'package:google_mlkit_text_recognition/google_mlkit_text_recognition.dart';
import 'package:scanner_core_engine/scanner_core_engine.dart';
import 'package:share_plus/share_plus.dart';

import '../models/scan_document.dart';
import '../pipeline/scan_pipeline.dart';
import '../services/pdf_writer.dart';
import '../ui/sp_theme.dart';
import 'capture_screen.dart';
import 'page_edit_screen.dart';

class DocumentScreen extends StatefulWidget {
  const DocumentScreen({super.key, required this.document});
  final ScanDocument document;

  @override
  State<DocumentScreen> createState() => _DocumentScreenState();
}

class _DocumentScreenState extends State<DocumentScreen> {
  bool _exporting = false;

  Future<void> _exportPdf() async {
    // 原版 shareCompressionLevel {0,1,2} — 分享前选档
    final level = await showModalBottomSheet<int>(
      context: context,
      builder: (ctx) => SafeArea(
        child: Column(mainAxisSize: MainAxisSize.min, children: [
          for (final (lv, label) in [
            (0, '小文件 (缩小+JPEG50)'),
            (1, '中等 (缩小+JPEG80)'),
            (2, '最大质量 (原图)'),
          ])
            ListTile(
              title: Text(label),
              onTap: () => Navigator.pop(ctx, lv),
            ),
        ]),
      ),
    );
    if (level == null || !mounted) return;
    setState(() => _exporting = true);
    try {
      final out = File('${widget.document.dir}/${widget.document.name}.pdf');
      await PdfWriter.exportDocument(widget.document, out,
          compression: level);
      if (!mounted) return;
      await SharePlus.instance.share(
          ShareParams(files: [XFile(out.path)], text: widget.document.name));
    } finally {
      if (mounted) setState(() => _exporting = false);
    }
  }

  Future<void> _exportImages() async {
    final files = widget.document.pages.map((p) => XFile(p.imagePath)).toList();
    await SharePlus.instance
        .share(ShareParams(files: files, text: widget.document.name));
  }

  // documentPageWasMovedNotification — 页重排持久化
  Future<void> _movePage(int from, int to) async {
    if (from == to) return;
    final p = widget.document.pages.removeAt(from);
    widget.document.pages.insert(to > from ? to - 1 : to, p);
    await widget.document.save();
    if (mounted) setState(() {});
  }

  Future<void> _addPage() async {
    await Navigator.of(context).push(MaterialPageRoute(
        builder: (_) => CaptureScreen(document: widget.document)));
    final d = await ScanDocument.load(widget.document.dir);
    if (d != null && mounted) {
      setState(() {
        widget.document.pages
          ..clear()
          ..addAll(d.pages);
      });
    }
  }

  @override
  Widget build(BuildContext context) {
    final doc = widget.document;
    return Scaffold(
      appBar: AppBar(
        title: Text(doc.name),
        actions: [
          IconButton(icon: const Icon(Icons.add_a_photo), onPressed: _addPage),
          PopupMenuButton<String>(
            onSelected: (v) {
              if (v == 'pdf') _exportPdf();
              if (v == 'jpg') _exportImages();
            },
            itemBuilder: (_) => const [
              PopupMenuItem(value: 'pdf', child: Text('导出 PDF')),
              PopupMenuItem(value: 'jpg', child: Text('导出图片')),
            ],
          ),
        ],
      ),
      body: doc.pages.isEmpty
          ? const Center(child: Text('空文档'))
          : GridView.builder(
              padding: const EdgeInsets.all(8),
              gridDelegate: const SliverGridDelegateWithFixedCrossAxisCount(
                  crossAxisCount: 3, childAspectRatio: 0.7,
                  crossAxisSpacing: 8, mainAxisSpacing: 8),
              itemCount: doc.pages.length,
              itemBuilder: (context, i) {
                final p = doc.pages[i];
                // inboxViewDidMoveItemFromIndexPath — 长按拖拽重排页序
                // SPDocumentPreviewView 单元: 白底 r13 缩略图 + 页码角标
                Widget thumb({double opacity = 1}) => ClipRRect(
                      borderRadius: BorderRadius.circular(SP.cardRadius),
                      child: Container(
                        color: SP.surface,
                        padding: const EdgeInsets.all(6),
                        child: Opacity(
                          opacity: opacity,
                          child: Stack(fit: StackFit.expand, children: [
                            ClipRRect(
                              borderRadius: BorderRadius.circular(9),
                              child: Image.file(File(p.imagePath),
                                  fit: BoxFit.contain),
                            ),
                            Positioned(
                              right: 0, bottom: 0,
                              child: Container(
                                padding: const EdgeInsets.symmetric(
                                    horizontal: 6, vertical: 2),
                                decoration: BoxDecoration(
                                  color: SP.ink.withValues(alpha: 0.75),
                                  borderRadius: BorderRadius.circular(8),
                                ),
                                child: Text('${i + 1}',
                                    style: const TextStyle(
                                        color: Colors.white, fontSize: 11)),
                              ),
                            ),
                          ]),
                        ),
                      ),
                    );
                return DragTarget<int>(
                  onAcceptWithDetails: (d) => _movePage(d.data, i),
                  builder: (context, cand, rej) => LongPressDraggable<int>(
                    data: i,
                    feedback: SizedBox(width: 110, child: thumb(opacity: 0.85)),
                    childWhenDragging: thumb(opacity: 0.3),
                    child: GestureDetector(
                      onTap: () async {
                        await Navigator.of(context).push(MaterialPageRoute(
                            builder: (_) => _PageViewer(doc: doc, initial: i)));
                        if (mounted) setState(() {}); // 重处理/删除后刷新网格
                      },
                      child: thumb(),
                    ),
                  ),
                );
              },
            ),
      bottomNavigationBar: _exporting ? const LinearProgressIndicator() : null,
    );
  }
}

class _PageViewer extends StatefulWidget {
  const _PageViewer({required this.doc, required this.initial});
  final ScanDocument doc;
  final int initial;

  @override
  State<_PageViewer> createState() => _PageViewerState();
}

class _PageViewerState extends State<_PageViewer> {
  late final PageController _ctrl;
  late int _index = widget.initial;
  ScanDocument get doc => widget.doc;

  @override
  void initState() {
    super.initState();
    _ctrl = PageController(initialPage: widget.initial);
  }

  @override
  void dispose() {
    _ctrl.dispose();
    super.dispose();
  }

  // deletePagesAtIndexPathes:suggestRetake: — 查看器内删页 (空文档自动退出)
  Future<void> _deleteCurrent() async {
    final i = _index;
    final ok = await showDialog<bool>(
      context: context,
      builder: (ctx) => AlertDialog(
        title: Text('删除第 ${i + 1} 页?'),
        actions: [
          TextButton(onPressed: () => Navigator.pop(ctx, false),
              child: const Text('取消')),
          TextButton(onPressed: () => Navigator.pop(ctx, true),
              child: const Text('删除')),
        ],
      ),
    );
    if (ok != true || !mounted) return;
    final p = doc.pages.removeAt(i);
    try {
      await File(p.imagePath).delete();
    } catch (_) {}
    await doc.save();
    if (!mounted) return;
    if (doc.pages.isEmpty) {
      Navigator.of(context).pop();
    } else {
      setState(() {
        _index = i.clamp(0, doc.pages.length - 1);
        _ctrl.jumpToPage(_index);
      });
    }
  }

  /// imageInteractionPresentationDidProcessPage 等效 — 用保存的参数重处理该页
  Future<void> _reprocess() async {
    final p = doc.pages[_index];
    final src = (p.originalPath != null && File(p.originalPath!).existsSync())
        ? p.originalPath!
        : p.imagePath;
    final jpeg = await File(p.imagePath).readAsBytes();
    if (!mounted) return;
    // SPReprocessingInfo.edges 恢复 — 有存档角点则免重检直接复用
    ScQuadNorm? quad;
    final e = p.edges;
    if (e != null && e.length == 8) {
      quad = ScQuadNorm([
        for (int i = 0; i < 4; ++i) (x: e[i * 2], y: e[i * 2 + 1]),
      ], confidence: 1);
    }
    await Navigator.of(context).pushReplacement(MaterialPageRoute(
      builder: (_) => PageEditScreen(
        processedJpeg: jpeg,
        originalPath: src,
        document: doc,
        replacePage: p,
        quad: quad,
        imageSize: Size(p.width.toDouble(), p.height.toDouble()),
        initialConfig: ScanJobConfig()
          ..algo = p.algo
          ..colorMode = p.colorMode
          ..brightness = p.brightness
          ..contrast = p.contrast
          ..pageSize = p.pageSize
          ..planarize = p.planarize
          ..noiseCrop = p.noiseCrop
          ..shadowRemoval = p.shadowRemoval,
      ),
    ));
  }

  /// MLKVisionKitTextRecognizer 等效 — 当前页 OCR → 可选文本弹层
  Future<void> _ocrCurrent() async {
    final p = doc.pages[_index];
    showDialog(
      context: context,
      barrierDismissible: false,
      builder: (_) => const Center(child: CircularProgressIndicator()),
    );
    String text;
    final recognizer =
        TextRecognizer(script: TextRecognitionScript.chinese);
    try {
      final r = await recognizer.processImage(
          InputImage.fromFilePath(p.imagePath));
      text = r.text.trim();
    } catch (e) {
      text = '';
    } finally {
      recognizer.close();
    }
    if (!mounted) return;
    Navigator.of(context).pop(); // 关 loading
    await showModalBottomSheet(
      context: context,
      isScrollControlled: true,
      builder: (ctx) => DraggableScrollableSheet(
        initialChildSize: 0.55, expand: false,
        builder: (ctx, sc) => Column(children: [
          Padding(
            padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 8),
            child: Row(children: [
              const Expanded(
                  child: Text('识别文字',
                      style: TextStyle(fontWeight: FontWeight.w600))),
              IconButton(
                icon: const Icon(Icons.copy, size: 20),
                tooltip: '复制',
                onPressed: text.isEmpty
                    ? null
                    : () => Clipboard.setData(ClipboardData(text: text)),
              ),
            ]),
          ),
          Expanded(
            child: SingleChildScrollView(
              controller: sc,
              padding: const EdgeInsets.all(16),
              child: SelectableText(
                  text.isEmpty ? '(未识别到文字)' : text,
                  style: const TextStyle(fontSize: 15)),
            ),
          ),
        ]),
      ),
    );
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: SP.dark0,
      appBar: AppBar(
        backgroundColor: SP.dark0,
        title: Text(doc.name),
        actions: [
          IconButton(
            icon: const Icon(Icons.tune),
            tooltip: '重新处理',
            onPressed: _reprocess,
          ),
          // OCR (MLKVisionKitTextRecognizer 同款 MLKit 引擎)
          IconButton(
            icon: const Icon(Icons.text_fields),
            tooltip: '识别文字',
            onPressed: _ocrCurrent,
          ),
          // handleDeleteButtonTap — 查看器内删页 (二次确认)
          IconButton(
            icon: const Icon(Icons.delete_outline),
            tooltip: '删除页',
            onPressed: _deleteCurrent,
          ),
        ],
      ),
      body: PageView.builder(
        controller: _ctrl,
        onPageChanged: (i) => _index = i,
        itemCount: doc.pages.length,
        itemBuilder: (_, i) => InteractiveViewer(
          maxScale: 5,
          child: Image.file(File(doc.pages[i].imagePath), fit: BoxFit.contain),
        ),
      ),
    );
  }
}
