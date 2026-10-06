// scan_document.dart — 文档/页数据模型
import 'dart:convert';
import 'dart:io';

/// 单页: 持久化为 JPEG 文件 + 元数据
class ScanPage {
  ScanPage({
    required this.id,
    required this.imagePath,
    this.width = 0,
    this.height = 0,
    this.colorMode = 0,
    this.algo = 2,
    this.brightness = 0,
    this.contrast = 0,
    this.rotation = 0,
    DateTime? createdAt,
  }) : createdAt = createdAt ?? DateTime.now();

  final String id;
  String imagePath;      // 处理后 JPEG 绝对路径
  String? originalPath;  // 原图(重新处理用)
  int width, height;
  int colorMode;         // 0=color 1=gray 2=BW
  int algo;              // 1=photo 2=document
  double brightness, contrast;
  int rotation;          // 0/90/180/270
  // SPReprocessingInfo 等效持久化字段 — 重处理时恢复全参数
  List<double>? edges;   // 8 float 归一化四角 (原图空间)
  int pageSize = 0;      // -1关 0自动 1..8
  bool planarize = true;
  bool noiseCrop = true;
  bool shadowRemoval = true;
  DateTime createdAt;

  Map<String, dynamic> toJson() => {
        'id': id, 'imagePath': imagePath, 'originalPath': originalPath,
        'w': width, 'h': height, 'colorMode': colorMode, 'algo': algo,
        'brightness': brightness, 'contrast': contrast,
        'rotation': rotation, 'edges': edges, 'pageSize': pageSize,
        'planarize': planarize, 'noiseCrop': noiseCrop,
        'shadowRemoval': shadowRemoval,
        'createdAt': createdAt.toIso8601String(),
      };

  factory ScanPage.fromJson(Map<String, dynamic> j) => ScanPage(
        id: j['id'], imagePath: j['imagePath'],
        width: j['w'] ?? 0, height: j['h'] ?? 0,
        colorMode: j['colorMode'] ?? 0, algo: j['algo'] ?? 2,
        brightness: (j['brightness'] ?? 0).toDouble(),
        contrast: (j['contrast'] ?? 0).toDouble(),
        rotation: j['rotation'] ?? 0,
        createdAt: DateTime.tryParse(j['createdAt'] ?? '') ?? DateTime.now(),
      )
        ..originalPath = j['originalPath']
        ..edges = (j['edges'] as List?)
            ?.map((e) => (e as num).toDouble()).toList()
        ..pageSize = j['pageSize'] ?? 0
        ..planarize = j['planarize'] ?? true
        ..noiseCrop = j['noiseCrop'] ?? true
        ..shadowRemoval = j['shadowRemoval'] ?? true;
}

/// 文档 = 有序页集 (对应 SPDocument)
class ScanDocument {
  ScanDocument({
    required this.id,
    required this.name,
    required this.dir,
    List<ScanPage>? pages,
    DateTime? createdAt,
  })  : pages = pages ?? [],
        createdAt = createdAt ?? DateTime.now();

  final String id;
  String name;
  final String dir;      // 文档专属目录
  final List<ScanPage> pages;
  DateTime createdAt;
  String? category;      // doc_classifier_v5 自动分类 (News/Receipt/ID...)

  File get _metaFile => File('$dir/meta.json');

  Future<void> save() async {
    await Directory(dir).create(recursive: true);
    await _metaFile.writeAsString(jsonEncode(toJson()));
  }

  static Future<ScanDocument?> load(String dir) async {
    final f = File('$dir/meta.json');
    if (!await f.exists()) return null;
    try {
      final j = jsonDecode(await f.readAsString());
      return ScanDocument(
        id: j['id'], name: j['name'], dir: dir,
        pages: [for (final p in (j['pages'] as List? ?? [])) ScanPage.fromJson(p)],
        createdAt: DateTime.tryParse(j['createdAt'] ?? '') ?? DateTime.now(),
      )..category = j['category'];
    } catch (_) {
      return null;
    }
  }

  Map<String, dynamic> toJson() => {
        'id': id, 'name': name, 'createdAt': createdAt.toIso8601String(),
        'category': category,
        'pages': pages.map((p) => p.toJson()).toList(),
      };
}
