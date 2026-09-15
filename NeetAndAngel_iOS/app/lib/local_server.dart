import 'dart:async';
import 'dart:io';

// 刻意只依赖 meta 而不依赖 flutter/*：这样本文件是纯 Dart，
// 既能被 `dart run` 直接拉起来当真实服务器（见 tool/serve_game.dart，
// 用于配合浏览器做端到端验收），也能脱离 Flutter 环境跑测试。
import 'package:meta/meta.dart';

/// 为 WKWebView 提供游戏资源的本地 HTTP 服务。
///
/// 为什么非它不可（交接文档 §7.4）
/// -------------------------------
/// 1. TyranoScript 用 XHR 加载 `.ks` / CSV，并用 `$.getScript` 动态取脚本。
///    在 `file://` 下 WKWebView 的同源策略会把这些请求直接拦掉，游戏起不来。
/// 2. `<video>` 播放 `.webm` 需要 HTTP Range 才能边播边拖。缺了 Range，
///    表现是「黑屏/无声但浏览器控制台毫无报错」，极难排查。
///
/// 关于固定端口
/// ------------
/// localStorage 按 **origin** 隔离，而 origin 含端口号。所以端口一变，
/// `http://127.0.0.1:8123` 与 `http://127.0.0.1:xxxxx` 就是两个不同的站，
/// 玩家上次的存档会「凭空消失」。因此优先绑定固定端口 8123，
/// 只有被占用时才退化为随机端口，并把 [usedFallbackPort] 置为 true
/// 以便上层把风险显式暴露出来。
class LocalServer {
  LocalServer(this.root, {this.logger});

  /// 对外暴露的静态资源根目录（即解析出的 `game/`）。
  final Directory root;

  /// 可选的日志回调。
  ///
  /// 刻意注入而不是直接调 debugPrint：本文件是**纯 Dart**（不依赖 flutter），
  /// 这样才能被 `dart run` 独立拉起做端到端验收（见 tool/serve_game.dart）。
  final void Function(String message)? logger;

  /// 扩展名回退映射：请求的扩展名 -> 依次尝试的替代扩展名。
  ///
  /// 为什么需要它：瘦身时会把部分资源换成体积更小的同类格式
  /// （背景图 PNG→JPEG、视频 webm→MP4、音频 ogg→m4a），但剧本里有 229 处
  /// 图片路径是用 `[eval]` 动态拼接的，逐处改写引用风险太高。
  /// 改由服务端做一次「同基名、换扩展名」的回退，游戏数据就能保持原样。
  ///
  /// 它同时是一道保险：删掉 `.ogg` 之后，万一引擎在某个分支真的去请求
  /// `.ogg`，服务端会把同名的 `.m4a` 递过去，而不是报 404 变成没声音。
  ///
  /// 只在本表**明确列出**的媒体扩展名之间回退，不做任意猜测；
  /// 且每次回退都会记一条日志，避免把拼错的文件名也悄悄遮盖过去。
  static const Map<String, List<String>> extensionFallbacks = <String, List<String>>{
    '.png': <String>['.webp', '.jpg', '.jpeg'],
    '.jpg': <String>['.webp', '.jpeg', '.png'],
    '.jpeg': <String>['.webp', '.jpg', '.png'],
    '.webp': <String>['.png', '.jpg', '.jpeg'],
    '.ogg': <String>['.m4a', '.mp3'],
    '.m4a': <String>['.ogg', '.mp3'],
    '.mp3': <String>['.m4a', '.ogg'],
    '.webm': <String>['.mp4'],
    '.mp4': <String>['.webm'],
  };

  /// 给出某个请求路径应当依次尝试的候选路径（均以 `/` 开头，首项为精确命中）。
  @visibleForTesting
  static List<String> candidatePaths(String requestPath) {
    final candidates = <String>[requestPath];
    final dot = requestPath.lastIndexOf('.');
    if (dot <= 0) return candidates;
    final extension = requestPath.substring(dot).toLowerCase();
    final alternatives = extensionFallbacks[extension];
    if (alternatives == null) return candidates;
    final base = requestPath.substring(0, dot);
    for (final alternative in alternatives) {
      candidates.add('$base$alternative');
    }
    return candidates;
  }

  static const String _healthPath = '/__health';

  HttpServer? _server;
  int _port = 0;

  /// 是否因为首选端口被占用而退化为随机端口。
  ///
  /// 为 true 意味着本次运行的 origin 与上次不同，localStorage 存档不会沿用。
  bool usedFallbackPort = false;

  int get port => _port;

  bool get isRunning => _server != null;

  /// 绑定监听并开始接受请求，返回实际端口。
  ///
  /// [preferredPort] 优先使用；被占用时退化为系统分配端口（见类文档）。
  Future<int> start({int preferredPort = 8123}) async {
    final existing = _server;
    if (existing != null) return _port;

    try {
      _server = await HttpServer.bind(InternetAddress.loopbackIPv4, preferredPort);
    } on SocketException {
      // 首选端口被别的进程占用（例如上一次运行的实例还没退干净）。
      // 退化为随机端口，但要记录状态，避免「存档莫名消失」被误判成 bug。
      _server = await HttpServer.bind(InternetAddress.loopbackIPv4, 0);
      usedFallbackPort = true;
    }
    _port = _server!.port;
    _server!.listen((request) => unawaited(_handle(request)));
    return _port;
  }

  Future<void> stop() async {
    await _closeLocked();
  }

  /// 从后台回到前台时做一次监听健康检查。
  ///
  /// iOS（尤其 LiveContainer 容器内）会在 App 挂后台期间静默丢弃空闲的
  /// loopback 监听套接字，而 Dart 侧的 HttpServer 对象依然存活。此后所有
  /// 请求都会连不上，且不会抛异常，表现为「回到前台后游戏再也读不到资源」。
  /// 这里主动探活一次，坏了就**绑回原端口**重建，尽量保住 origin 不变。
  Future<void> onAppResumed() async {
    if (_server == null) return;
    if (await _probeHealth()) return;

    final previousPort = _port;
    await _closeLocked();
    try {
      _server = await HttpServer.bind(InternetAddress.loopbackIPv4, previousPort);
    } on SocketException {
      // 原端口已被抢占，只能退化为随机端口（存档 origin 会变）。
      _server = await HttpServer.bind(InternetAddress.loopbackIPv4, 0);
      usedFallbackPort = true;
    }
    _port = _server!.port;
    _server!.listen((request) => unawaited(_handle(request)));
  }

  Future<bool> _probeHealth() async {
    final client = HttpClient()..connectionTimeout = const Duration(seconds: 2);
    try {
      final request = await client.getUrl(
        Uri.parse('http://${InternetAddress.loopbackIPv4.address}:$_port$_healthPath'),
      );
      final response = await request.close().timeout(const Duration(seconds: 2));
      await response.drain<void>();
      return response.statusCode == HttpStatus.ok;
    } catch (_) {
      return false;
    } finally {
      client.close(force: true);
    }
  }

  Future<void> _closeLocked() async {
    final server = _server;
    _server = null;
    _port = 0;
    try {
      await server?.close(force: true);
    } catch (_) {
      // 关闭失败无补救手段，且此时监听对象已置空，忽略即可。
    }
  }

  Future<void> _handle(HttpRequest request) async {
    try {
      // 只服务静态读取，其它动词一律拒绝（LocalServer 不是通用服务端）。
      if (request.method != 'GET' && request.method != 'HEAD') {
        request.response.headers.set(HttpHeaders.allowHeader, 'GET, HEAD');
        await _fail(request, HttpStatus.methodNotAllowed);
        return;
      }

      final path = resolveRequestPath(request.uri.path);
      if (path == null) {
        await _fail(request, HttpStatus.forbidden);
        return;
      }
      // 内置探活端点：供 onAppResumed 判断监听是否还活着。
      if (path == _healthPath) {
        request.response.statusCode = HttpStatus.ok;
        request.response.headers.contentType = ContentType.text;
        request.response.write('ok');
        await request.response.close();
        return;
      }

      // 精确命中优先；否则按扩展名回退（见 extensionFallbacks）。
      // 服务的 MIME 由**实际命中的文件**决定，而不是请求里的扩展名，
      // 否则 .webm 请求拿到 mp4 文件却回 video/webm，Safari 会静默失败。
      File? target;
      String? matchedPath;
      final candidates = candidatePaths(path);
      for (final candidate in candidates) {
        final file = File(
          '${root.path}${Platform.pathSeparator}'
          '${candidate.substring(1).split('/').join(Platform.pathSeparator)}',
        );
        if (await file.exists() && !await FileSystemEntity.isDirectory(file.path)) {
          target = file;
          matchedPath = candidate;
          break;
        }
      }
      if (target == null) {
        // 404 一定要记：引擎拉不到某个资源时，往往就是它导致的黑屏/无声，
        // 而浏览器侧不一定报错。这是排查“资源路径不对”的第一手证据。
        await _fail(request, HttpStatus.notFound);
        return;
      }
      if (matchedPath != candidates.first) {
        _log('[LocalServer] 扩展名回退: ${candidates.first} -> $matchedPath');
      }
      // 视频请求要记：黑屏往往卡在某个视频上，而正常的 200/206 原来完全不进
      // 日志，出问题时根本看不到引擎在拉什么、有没有拉完。
      // 只记视频（体积大、最可能卡）；音频请求量大得多，靠 _fail 记异常就够。
      final isVideo = _isVideoPath(matchedPath);
      if (isVideo) {
        _log(
          '[LocalServer] 视频请求 ${request.method} $matchedPath'
          ' range=${request.headers.value(HttpHeaders.rangeHeader) ?? '(无)'}',
        );
      }
      await _serveFile(request, target, logCompletion: isVideo);
    } catch (error) {
      _log('[LocalServer] 处理 ${request.uri.path} 时异常: $error');
      await _fail(request, HttpStatus.internalServerError);
    }
  }

  /// 输出一条诊断日志。
  ///
  /// **日志绝不能影响服务本身**：它是外部注入的钩子，一旦抛异常会直接
  /// 把整个请求带崩——真机上表现为「资源请求被空回复」，而且极难定位
  /// （现场遇到过：logger 里并发调用 stdout.flush() 抛 Bad state，
  /// 结果所有请求都返回空响应）。所以这里一律吞掉异常。
  void _log(String message) {
    try {
      logger?.call(message);
    } catch (_) {
      // 忽略：诊断失败不该影响正常服务。
    }
  }

  /// 回错误响应，并把该错误记入日志。
  Future<void> _fail(HttpRequest request, int status) async {
    _log('[LocalServer] $status ${request.method} ${request.uri.path}');
    await _respond(request.response, status);
  }

  /// 把请求 URL 规整成以 `/` 开头的站内相对路径；越权路径返回 null。
  ///
  /// **这是纵深防御，不是唯一防线。** Dart 的 HttpServer/Uri 在更早阶段
  /// 就会归一化点段（连 `%2e%2e` 也会先解码再折叠），所以带 `..` 的请求
  /// 到达 `_handle` 时通常已经变成 `/etc/hosts`、最终落到 404。之所以仍然
  /// 自己判一道：一旦上游行为变化（中间加了代理、SDK 改了归一化范围），
  /// 不能因为「反正框架会拦」就让 `../` 逃出资源根目录。
  ///
  /// 之所以要**先整体 decode 再判段**：
  /// - 中文与空格文件名会以百分号编码进来（交接文档 §11），不 decode 就 404；
  /// - 更要紧的是 `%2e%2e` 这类**编码后的 `..`**，语法上不是点段，
  ///   单纯靠字符串前缀比较是拦不住的。
  @visibleForTesting
  static String? resolveRequestPath(String rawPath) {
    String path;
    try {
      path = Uri.decodeComponent(rawPath);
    } catch (_) {
      // 非法百分号转义（例如文件名里带裸 `%`）：无法映射到磁盘路径。
      // 按越权拒绝，而不是让异常冒泡成 500，避免把客户端错误算成服务端错误。
      return null;
    }
    if (!path.startsWith('/')) path = '/$path';
    if (path == '/') path = '/index.html';
    for (final segment in path.split('/')) {
      if (segment == '..') return null;
    }
    return path;
  }

  /// 发送文件内容，完整支持 Range 语义。
  ///
  /// 支持三种区间形式，缺任何一种都会让浏览器的分段请求失败：
  /// - `bytes=0-1023`  闭区间
  /// - `bytes=1024-`   开放区间（拖动进度条时最常用）
  /// - `bytes=-512`    后缀区间（取末尾 N 字节，seek 到尾部时用到）
  Future<void> _serveFile(
    HttpRequest request,
    File file, {
    bool logCompletion = false,
  }) async {
    final length = await file.length();

    // 校验器：用「大小 + 修改时间」做 ETag，配合 no-cache 让客户端
    // **重新验证**而不是**重新下载**。
    //
    // 为什么必须给：只发 no-cache 而不给任何校验器时，客户端没有依据判断
    // 缓存是否还有效，只能把整个文件重下一遍——对几 MB 的视频来说，
    // 这会让每次播放都重新拉全量，媒体加载器反复启停（现场观察到的
    // 「同一个视频第二次播就出问题」很可能与它有关）。给了 ETag 之后，
    // 没变就回 304、变了就回新内容，既正确又不浪费。
    final stat = await file.stat();
    final etag = '"${stat.size}-${stat.modified.millisecondsSinceEpoch}"';
    request.response.headers.set(HttpHeaders.etagHeader, etag);
    final requestedRange = request.headers.value(HttpHeaders.rangeHeader);
    final isWholeFileRequest = requestedRange == null || requestedRange.isEmpty;
    // 只对「整文件请求」回 304：媒体播放器大量使用 Range 请求，
    // 对 Range 请求回 304 有可能不被它的加载器接受。
    if (isWholeFileRequest &&
        request.headers.value(HttpHeaders.ifNoneMatchHeader) == etag) {
      request.response.statusCode = HttpStatus.notModified;
      await request.response.close();
      return;
    }
  
    var start = 0;
    var end = length == 0 ? -1 : length - 1;
    var partial = false;

    final rangeHeader = request.headers.value(HttpHeaders.rangeHeader);
    if (rangeHeader != null && rangeHeader.isNotEmpty) {
      final match = RegExp(r'^bytes=(\d*)-(\d*)$').firstMatch(rangeHeader.trim());
      if (match == null || length == 0) {
        await _rangeNotSatisfiable(request.response, length);
        return;
      }
      final rawStart = match.group(1)!;
      final rawEnd = match.group(2)!;
      if (rawStart.isEmpty) {
        final suffixLength = int.tryParse(rawEnd);
        if (suffixLength == null || suffixLength <= 0) {
          await _rangeNotSatisfiable(request.response, length);
          return;
        }
        start = (length - suffixLength).clamp(0, length);
      } else {
        final parsedStart = int.tryParse(rawStart);
        if (parsedStart == null || parsedStart >= length) {
          await _rangeNotSatisfiable(request.response, length);
          return;
        }
        start = parsedStart;
      }
      if (rawStart.isNotEmpty && rawEnd.isNotEmpty) {
        final parsedEnd = int.tryParse(rawEnd);
        if (parsedEnd == null || parsedEnd < start) {
          await _rangeNotSatisfiable(request.response, length);
          return;
        }
        end = parsedEnd.clamp(start, length - 1);
      }
      partial = true;
    }

    final response = request.response;
    response.statusCode = partial ? HttpStatus.partialContent : HttpStatus.ok;
    response.headers.contentType = _contentType(file.path);
    response.headers.set(HttpHeaders.acceptRangesHeader, 'bytes');
    // 资源是本地静态文件且不可变，但仍带上 no-cache 以免换资源后读到旧的。
    response.headers.set(HttpHeaders.cacheControlHeader, 'no-cache');
    response.headers.set(HttpHeaders.accessControlAllowOriginHeader, '*');

    final responseLength = end < start ? 0 : end - start + 1;
    response.contentLength = responseLength;
    if (partial) {
      response.headers.set(
        HttpHeaders.contentRangeHeader,
        'bytes $start-$end/$length',
      );
    }
    if (request.method == 'GET' && responseLength > 0) {
      await response.addStream(file.openRead(start, end + 1));
    }
    await response.close();
    if (logCompletion) {
      // 只记“已送出多少字节”：一次请求卡在半途时，看得见的是“请求了但没完成”。
      _log(
        '[LocalServer] 视频响应 ${response.statusCode} ${request.uri.path}'
        ' 已送出 $responseLength 字节',
      );
    }
  }

  /// 是否是需要单独记录的视频文件。
  /// 接受可空：调用点上的 matchedPath 类型上可空，直接判空比用 `!` 稳。
  static bool _isVideoPath(String? path) {
    if (path == null) return false;
    final lower = path.toLowerCase();
    return lower.endsWith('.webm') || lower.endsWith('.mp4') || lower.endsWith('.mov');
  }

  /// 按扩展名给出精确 MIME。
  ///
  /// `.webm` 必须是 `video/webm`：类型不对时 Safari 会静默失败
  /// （既不播也不报错），是交接文档 §11 列出的头号坑。
  static ContentType _contentType(String path) {
    final dot = path.lastIndexOf('.');
    final extension = dot < 0 ? '' : path.substring(dot + 1).toLowerCase();
    return switch (extension) {
      'html' || 'htm' => ContentType('text', 'html', charset: 'utf-8'),
      'js' || 'mjs' => ContentType('text', 'javascript', charset: 'utf-8'),
      'css' => ContentType('text', 'css', charset: 'utf-8'),
      'json' => ContentType('application', 'json', charset: 'utf-8'),
      'ks' || 'txt' || 'ini' || 'tjs' =>
        ContentType('text', 'plain', charset: 'utf-8'),
      'csv' => ContentType('text', 'csv', charset: 'utf-8'),
      'xml' => ContentType('text', 'xml', charset: 'utf-8'),
      'png' => ContentType('image', 'png'),
      'jpg' || 'jpeg' => ContentType('image', 'jpeg'),
      'gif' => ContentType('image', 'gif'),
      'webp' => ContentType('image', 'webp'),
      'svg' => ContentType('image', 'svg+xml', charset: 'utf-8'),
      'bmp' => ContentType('image', 'bmp'),
      'ico' => ContentType('image', 'x-icon'),
      'webm' => ContentType('video', 'webm'),
      'mp4' || 'm4v' => ContentType('video', 'mp4'),
      'm4a' => ContentType('audio', 'mp4'),
      'mp3' => ContentType('audio', 'mpeg'),
      'ogg' || 'oga' => ContentType('audio', 'ogg'),
      'wav' => ContentType('audio', 'wav'),
      'woff' => ContentType('font', 'woff'),
      'woff2' => ContentType('font', 'woff2'),
      'ttf' => ContentType('font', 'ttf'),
      'otf' => ContentType('font', 'otf'),
      _ => ContentType.binary,
    };
  }

  static Future<void> _respond(HttpResponse response, int status) async {
    response.statusCode = status;
    await response.close();
  }

  static Future<void> _rangeNotSatisfiable(HttpResponse response, int length) async {
    response.statusCode = HttpStatus.requestedRangeNotSatisfiable;
    // RFC 9110 要求 416 必须带 `bytes */length` 形式的 Content-Range。
    response.headers.set(HttpHeaders.contentRangeHeader, 'bytes */$length');
    await response.close();
  }
}
