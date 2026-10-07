// document_list_screen.dart — 文档列表主屏 (对照 05_文档列表与预览UI.md)
import 'dart:io';

import 'package:flutter/material.dart';

import '../models/scan_document.dart';
import '../services/nn_doc_classifier.dart';
import '../services/storage.dart';
import '../ui/sp_theme.dart';
import 'capture_screen.dart';
import 'document_screen.dart';

class DocumentListScreen extends StatefulWidget {
  const DocumentListScreen({super.key});

  @override
  State<DocumentListScreen> createState() => _DocumentListScreenState();
}

class _DocumentListScreenState extends State<DocumentListScreen> {
  List<ScanDocument> _docs = [];
  bool _loading = true;

  @override
  void initState() {
    super.initState();
    _reload();
  }

  Future<void> _reload() async {
    final docs = await StorageService.instance.loadAll();
    if (mounted) setState(() { _docs = docs; _loading = false; });
    _classifyMissing(docs);
  }

  /// 原版 sendFirstPageToRemoteCategorizationWithDocument 等效 —
  /// 未分类文档后台跑 doc_classifier，结果持久化并刷新。
  Future<void> _classifyMissing(List<ScanDocument> docs) async {
    for (final d in docs) {
      if (d.category != null || d.pages.isEmpty) continue;
      final cat = await classifyDocument(d.pages.first.imagePath);
      if (cat == null || !mounted) return;
      d.category = cat;
      await d.save();
      if (mounted) setState(() {});
    }
  }

  Future<void> _delete(ScanDocument d) async {
    // 删除不可恢复 — 二次确认 (原版 DeleteDocumentAlert 等效)
    final ok = await showDialog<bool>(
      context: context,
      builder: (ctx) => AlertDialog(
        title: const Text('删除文档'),
        content: Text('确定删除「${d.name}」吗？${d.pages.length} 页将一并删除，无法恢复。'),
        actions: [
          TextButton(onPressed: () => Navigator.pop(ctx, false),
              child: const Text('取消')),
          TextButton(
            onPressed: () => Navigator.pop(ctx, true),
            child: const Text('删除', style: TextStyle(color: Colors.red)),
          ),
        ],
      ),
    );
    if (ok != true || !mounted) return;
    await StorageService.instance.deleteDocument(d);
    _reload();
  }

  Future<void> _rename(ScanDocument d) async {
    final ctrl = TextEditingController(text: d.name);
    final name = await showDialog<String>(
      context: context,
      builder: (ctx) => AlertDialog(
        title: const Text('重命名'),
        content: TextField(
          controller: ctrl, autofocus: true,
          decoration: const InputDecoration(hintText: '文档名称'),
          onSubmitted: (v) => Navigator.pop(ctx, v.trim()),
        ),
        actions: [
          TextButton(onPressed: () => Navigator.pop(ctx), child: const Text('取消')),
          TextButton(onPressed: () => Navigator.pop(ctx, ctrl.text.trim()),
              child: const Text('确定')),
        ],
      ),
    );
    if (name != null && name.isNotEmpty && name != d.name) {
      d.name = name;
      await d.save();
      _reload();
    }
  }

  // SPMergeDocumentsViewController — 页移入目标文档并删源
  Future<void> _merge(ScanDocument d) async {
    final targets = _docs.where((e) => e.id != d.id).toList();
    if (targets.isEmpty) return;
    final target = await showModalBottomSheet<ScanDocument>(
      context: context,
      builder: (ctx) => SafeArea(
        child: ListView(
          shrinkWrap: true,
          children: [
            const Padding(
              padding: EdgeInsets.all(16),
              child: Text('合并到…',
                  style: TextStyle(fontWeight: FontWeight.w600)),
            ),
            for (final t in targets)
              ListTile(
                title: Text(t.name, maxLines: 1,
                    overflow: TextOverflow.ellipsis),
                subtitle: Text('${t.pages.length} 页'),
                onTap: () => Navigator.pop(ctx, t),
              ),
          ],
        ),
      ),
    );
    if (target == null) return;
    final storage = StorageService.instance;
    for (final p in d.pages) {
      // 页文件复制进目标目录 (源目录整体删除前搬移)
      final src = File(p.imagePath);
      if (await src.exists()) {
        final dst = storage.pagePath(target, storage.newId());
        await src.copy(dst);
        p.imagePath = dst;
      }
      if (p.originalPath != null) {
        final osrc = File(p.originalPath!);
        if (await osrc.exists()) {
          final od = '${target.dir}/orig_${storage.newId()}.jpg';
          await osrc.copy(od);
          p.originalPath = od;
        } else {
          p.originalPath = null;
        }
      }
    }
    target.pages.addAll(d.pages);
    await target.save();
    await storage.deleteDocument(d);
    _reload();
  }

  void _showActions(ScanDocument d) {
    showModalBottomSheet(
      context: context,
      builder: (ctx) => SafeArea(
        child: Wrap(children: [
          ListTile(
            leading: const Icon(Icons.edit),
            title: const Text('重命名'),
            onTap: () { Navigator.pop(ctx); _rename(d); },
          ),
          ListTile(
            leading: const Icon(Icons.merge_type),
            title: const Text('合并到其它文档'),
            onTap: () { Navigator.pop(ctx); _merge(d); },
          ),
          ListTile(
            leading: const Icon(Icons.delete_outline, color: Colors.red),
            title: const Text('删除', style: TextStyle(color: Colors.red)),
            onTap: () { Navigator.pop(ctx); _delete(d); },
          ),
        ]),
      ),
    );
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(title: const Text('文档')),
      body: _loading
          ? const Center(child: CircularProgressIndicator())
          : _docs.isEmpty
              ? Center(
                  child: Column(mainAxisSize: MainAxisSize.min, children: [
                    Container(
                      width: 88, height: 88,
                      decoration: const BoxDecoration(
                          color: SP.fill, shape: BoxShape.circle),
                      child: const Icon(Icons.document_scanner_outlined,
                          size: 40, color: SP.inkSub),
                    ),
                    const SizedBox(height: 16),
                    const Text('还没有扫描文档',
                        style: TextStyle(
                            color: SP.ink,
                            fontSize: 16,
                            fontWeight: FontWeight.w600)),
                    const SizedBox(height: 6),
                    const Text('点右下角相机开始扫描',
                        style: TextStyle(color: SP.inkSub, fontSize: 13)),
                  ]),
                )
              : GridView.builder(
                  padding: const EdgeInsets.all(12),
                  gridDelegate: const SliverGridDelegateWithFixedCrossAxisCount(
                      crossAxisCount: 2, childAspectRatio: 0.72,
                      crossAxisSpacing: 12, mainAxisSpacing: 12),
                  itemCount: _docs.length,
                  itemBuilder: (context, i) => _DocCard(
                    doc: _docs[i],
                    onTap: () async {
                      await Navigator.of(context).push(MaterialPageRoute(
                          builder: (_) => DocumentScreen(document: _docs[i])));
                      _reload();
                    },
                    onLongPress: () => _showActions(_docs[i]),
                  ),
                ),
      floatingActionButton: FloatingActionButton(
        onPressed: () async {
          // batchDoneButton → 返回会话文档直进文档屏; 普通返回 → 仅刷新
          final res = await Navigator.of(context).push(
              MaterialPageRoute(builder: (_) => const CaptureScreen()));
          if (!mounted) return;
          _reload();
          if (res is ScanDocument) {
            if (!context.mounted) return;
            await Navigator.of(context).push(MaterialPageRoute(
                builder: (_) => DocumentScreen(document: res)));
            _reload();
          }
        },
        child: const Icon(Icons.camera_alt),
      ),
    );
  }
}

class _DocCard extends StatelessWidget {
  const _DocCard({required this.doc, required this.onTap, required this.onLongPress});
  final ScanDocument doc;
  final VoidCallback onTap, onLongPress;

  @override
  Widget build(BuildContext context) {
    final cover = doc.pages.isNotEmpty ? doc.pages.first.imagePath : null;
    // SPInboxCollectionViewCell — 白卡 r13 + 缩略图 + 标题/页数
    return Material(
      color: SP.surface,
      borderRadius: BorderRadius.circular(SP.cardRadius),
      clipBehavior: Clip.antiAlias,
      elevation: 0,
      child: Container(
        decoration: BoxDecoration(
          border: Border.all(color: SP.hairline, width: 0.5),
          borderRadius: BorderRadius.circular(SP.cardRadius),
        ),
        child: InkWell(
          onTap: onTap,
          onLongPress: onLongPress,
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.stretch,
            children: [
              Expanded(
                child: ClipRRect(
                  borderRadius: const BorderRadius.vertical(
                      top: Radius.circular(SP.cardRadius)),
                  child: cover != null && File(cover).existsSync()
                      ? Image.file(File(cover), fit: BoxFit.cover)
                      : Container(
                          color: SP.fill,
                          child: const Icon(Icons.description_outlined,
                              size: 44, color: SP.inkSub)),
                ),
              ),
              Padding(
                padding: const EdgeInsets.fromLTRB(10, 8, 10, 9),
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    Text(doc.name,
                        maxLines: 1, overflow: TextOverflow.ellipsis,
                        style: const TextStyle(
                            color: SP.ink,
                            fontSize: 14,
                            fontWeight: FontWeight.w600)),
                    const SizedBox(height: 2),
                    Row(children: [
                      Expanded(
                        child: Text('${doc.pages.length} 页',
                            style: const TextStyle(
                                fontSize: 12, color: SP.inkSub)),
                      ),
                      if (doc.category != null && doc.category != 'Unknown')
                        Container(
                          padding: const EdgeInsets.symmetric(
                              horizontal: 6, vertical: 2),
                          decoration: BoxDecoration(
                            color: SP.accent.withValues(alpha: 0.12),
                            borderRadius: BorderRadius.circular(8),
                          ),
                          child: Text(doc.category!,
                              style: const TextStyle(
                                  fontSize: 10,
                                  color: SP.accent,
                                  fontWeight: FontWeight.w600)),
                        ),
                    ]),
                  ],
                ),
              ),
            ],
          ),
        ),
      ),
    );
  }
}
