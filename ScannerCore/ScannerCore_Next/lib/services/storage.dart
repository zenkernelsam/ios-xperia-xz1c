// storage.dart — 文档存储服务
import 'dart:io';
import 'package:path_provider/path_provider.dart';
import 'package:uuid/uuid.dart';

import '../models/scan_document.dart';

class StorageService {
  StorageService._();
  static final instance = StorageService._();
  final _uuid = const Uuid();

  Future<Directory> get _root async {
    final base = await getApplicationDocumentsDirectory();
    final dir = Directory('${base.path}/documents');
    await dir.create(recursive: true);
    return dir;
  }

  String newId() => _uuid.v4();

  /// 全部文档 (按创建时间倒序)
  Future<List<ScanDocument>> loadAll() async {
    final root = await _root;
    final docs = <ScanDocument>[];
    await for (final e in root.list()) {
      if (e is Directory) {
        final d = await ScanDocument.load(e.path);
        if (d != null) docs.add(d);
      }
    }
    docs.sort((a, b) => b.createdAt.compareTo(a.createdAt));
    return docs;
  }

  /// 新建文档目录
  Future<ScanDocument> createDocument({String? name}) async {
    final root = await _root;
    final id = newId();
    final dir = '${root.path}/$id';
    await Directory(dir).create(recursive: true);
    final doc = ScanDocument(
      id: id,
      name: name ?? 'Scan ${_ts(DateTime.now())}',
      dir: dir,
    );
    await doc.save();
    return doc;
  }

  Future<void> deleteDocument(ScanDocument doc) async {
    final d = Directory(doc.dir);
    if (await d.exists()) await d.delete(recursive: true);
  }

  /// 页图像文件路径
  String pagePath(ScanDocument doc, String pageId) =>
      '${doc.dir}/page_$pageId.jpg';

  String _ts(DateTime t) =>
      '${t.year}${t.month.toString().padLeft(2, '0')}${t.day.toString().padLeft(2, '0')}'
      '_${t.hour.toString().padLeft(2, '0')}${t.minute.toString().padLeft(2, '0')}';
}
