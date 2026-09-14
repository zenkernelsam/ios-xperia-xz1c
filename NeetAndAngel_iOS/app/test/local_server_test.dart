import 'dart:io';

import 'package:flutter_test/flutter_test.dart';
import 'package:neet_and_angel/local_server.dart';

/// `LocalServer` 的集成测试：起真实 HTTP 监听，用真实 HTTP 客户端打请求。
///
/// 为什么值得单独测这一层：交接文档 §11 把「视频无声/黑屏但浏览器无报错」
/// 列在坑位表第一位，根因就是 Range 或 MIME 处理不对。这类问题在真机上
/// 只表现为「没反应」，靠肉眼极难定位，所以录成回归测试。
void main() {
  late Directory root;
  late LocalServer server;
  late int port;
  late List<String> logs;

  /// 1000 字节的确定性内容，方便逐字节断言区间是否正确。
  List<int> sampleBytes() => List<int>.generate(1000, (i) => i % 256);

  setUpAll(() async {
    root = Directory.systemTemp.createTempSync('neet_and_angel_test');
    // 造出引擎探测所需的锚点文件 + 一个用于测 Range 的「视频」。
    File('${root.path}/index.html').writeAsStringSync('<html>INDEX</html>');
    Directory('${root.path}/data/system').createSync(recursive: true);
    File('${root.path}/data/system/Config.tjs').writeAsStringSync(';configSave = webstorage');
    Directory('${root.path}/data/video').createSync(recursive: true);
    File('${root.path}/data/video/clip.webm').writeAsBytesSync(sampleBytes());

    // 用于验证「扩展名回退」：请求 .png 但磁盘上只有 .jpg，以此类推。
    Directory('${root.path}/data/image').createSync(recursive: true);
    File('${root.path}/data/image/photo.jpg')
        .writeAsBytesSync(const <int>[0xFF, 0xD8, 0xFF, 0xE0, 1, 2, 3]);
    Directory('${root.path}/data/sound').createSync(recursive: true);
    File('${root.path}/data/sound/voice.m4a')
        .writeAsBytesSync(const <int>[0x00, 0x00, 0x00, 0x1C, 0x66, 0x74, 0x79, 0x70]);
    File('${root.path}/data/video/movie.mp4')
        .writeAsBytesSync(const <int>[0x00, 0x00, 0x00, 0x1C, 0x66, 0x74, 0x79, 0x70]);

    logs = <String>[];
    server = LocalServer(root, logger: logs.add);
    // 用 0 号端口让系统分配，避免与开发机上其它进程抢 8123。
    port = await server.start(preferredPort: 0);
  });

  tearDownAll(() async {
    await server.stop();
    root.deleteSync(recursive: true);
  });

  Future<({int status, Map<String, String> headers, List<int> body})> send(
    String path, {
    String method = 'GET',
    String? range,
  }) async {
    final client = HttpClient();
    try {
      final request = await client.openUrl(
        method,
        Uri.parse('http://127.0.0.1:$port$path'),
      );
      if (range != null) request.headers.set(HttpHeaders.rangeHeader, range);
      final response = await request.close();
      final body = await response.fold<List<int>>(
        <int>[],
        (accumulator, chunk) => accumulator..addAll(chunk),
      );
      final headers = <String, String>{};
      response.headers.forEach((name, values) => headers[name.toLowerCase()] = values.join(','));
      return (status: response.statusCode, headers: headers, body: body);
    } finally {
      client.close(force: true);
    }
  }

  /// 用裸 socket 直接发送请求行，绕过 Dart 客户端的 URI 归一化。
  Future<int> rawStatus(int port, String rawPath) async {
    final socket = await Socket.connect(InternetAddress.loopbackIPv4, port);
    try {
      socket.write('GET $rawPath HTTP/1.1\r\nHost: 127.0.0.1\r\nConnection: close\r\n\r\n');
      await socket.flush();
      final bytes = await socket.fold<List<int>>(
        <int>[],
        (accumulator, chunk) => accumulator..addAll(chunk),
      );
      final statusLine = String.fromCharCodes(bytes).split('\r\n').first;
      return int.parse(statusLine.split(' ')[1]);
    } finally {
      socket.destroy();
    }
  }

  test('根路径默认返回 index.html', () async {
    final response = await send('/');
    expect(response.status, HttpStatus.ok);
    expect(String.fromCharCodes(response.body), contains('INDEX'));
  });

  test('.webm 必须报 video/webm', () async {
    // MIME 不精确时 Safari 会静默失败（不播也不报错），故锁死断言。
    final response = await send('/data/video/clip.webm');
    expect(response.status, HttpStatus.ok);
    expect(response.headers['content-type'], startsWith('video/webm'));
    expect(response.body.length, 1000);
  });

  test('.m4a 必须报 audio/mp4（引擎把 .ogg 改写成 .m4a 后靠它播）', () async {
    File('${root.path}/data/video/clip.m4a').writeAsBytesSync(const <int>[0, 1, 2, 3]);
    final response = await send('/data/video/clip.m4a');
    expect(response.status, HttpStatus.ok);
    expect(response.headers['content-type'], startsWith('audio/mp4'));
  });

  test('无条件 GET 带 Accept-Ranges 与完整 Content-Length', () async {
    final response = await send('/data/video/clip.webm');
    expect(response.headers['accept-ranges'], 'bytes');
    expect(response.headers['content-length'], '1000');
    expect(response.body, sampleBytes());
  });

  test('闭区间 Range 返回 206 与精确切片', () async {
    final response = await send('/data/video/clip.webm', range: 'bytes=10-19');
    expect(response.status, HttpStatus.partialContent);
    expect(response.headers['content-range'], 'bytes 10-19/1000');
    expect(response.headers['content-length'], '10');
    expect(response.body, sampleBytes().sublist(10, 20));
  });

  test('开放区间 Range（拖动进度条最常用）', () async {
    final response = await send('/data/video/clip.webm', range: 'bytes=990-');
    expect(response.status, HttpStatus.partialContent);
    expect(response.headers['content-range'], 'bytes 990-999/1000');
    expect(response.body, sampleBytes().sublist(990));
  });

  test('后缀区间 Range（seek 到尾部时用到）', () async {
    final response = await send('/data/video/clip.webm', range: 'bytes=-25');
    expect(response.status, HttpStatus.partialContent);
    expect(response.headers['content-range'], 'bytes 975-999/1000');
    expect(response.body, sampleBytes().sublist(975));
  });

  test('区间越界返回 416 且带 bytes */length', () async {
    final response = await send('/data/video/clip.webm', range: 'bytes=5000-6000');
    expect(response.status, HttpStatus.requestedRangeNotSatisfiable);
    expect(response.headers['content-range'], 'bytes */1000');
  });

  test('HEAD 返回头部但不带响应体', () async {
    final response = await send('/data/video/clip.webm', method: 'HEAD');
    expect(response.status, HttpStatus.ok);
    expect(response.headers['content-length'], '1000');
    expect(response.body, isEmpty);
  });

  test('路径规范化：拒绝 .. 与编码后的 ..，放行中文/空格文件名', () {
    // 直接测守卫本身。Dart 的 Uri 在 HTTP 层已经会归一化点段，所以
    // 下面这些输入在真实请求中往往到不了这里——正因如此才需要单测，
    // 否则守卫等于没人验证的“摆设代码”。
    expect(LocalServer.resolveRequestPath('/data/video/../../etc/hosts'), isNull);
    expect(LocalServer.resolveRequestPath('/%2e%2e/etc/hosts'), isNull);
    expect(
      LocalServer.resolveRequestPath('/data/video/%2e%2e/%2e%2e/etc/hosts'),
      isNull,
    );
    // 正常路径、默认首页、中文与空格文件名必须放行（交接文档 §11）。
    expect(LocalServer.resolveRequestPath('/'), '/index.html');
    expect(
      LocalServer.resolveRequestPath('/data/image/%E7%AB%8B%E7%B5%B5%20a.png'),
      '/data/image/立絵 a.png',
    );
    // 非法百分号转义不应变成 500（服务端错误），而是按越权拒绝。
    expect(LocalServer.resolveRequestPath('/bad%zz.png'), isNull);
  });

  test('目录穿越在 HTTP 层不会被放行', () async {
    // 这里断言的是**安全结果**而不是具体状态码：403（我们自己的守卫拦下）
    // 和 404（Uri 已归一化后指向不存在的文件）都算安全。
    // 一开始断言 403 连续挂两次，就是因为把实现细节当成了需求。
    final encoded = await send('/data/video/%2e%2e/%2e%2e/%2e%2e/%2e%2e/etc/hosts');
    expect(encoded.status, isNot(HttpStatus.ok));
    expect(encoded.status, anyOf(HttpStatus.forbidden, HttpStatus.notFound));
    expect(String.fromCharCodes(encoded.body), isNot(contains('localhost')));

    // 原样 `..`：Uri.parse 在客户端就会归一化掉，普通客户端发不出去，
    // 只能用裸 socket 真正把带 `..` 的请求行发出去。
    final raw = await rawStatus(port, '/data/video/../../../../etc/hosts');
    expect(raw, isNot(200));
    expect(raw, anyOf(403, 404));
  });

  test('不存在的文件返回 404', () async {
    final response = await send('/data/video/nope.webm');
    expect(response.status, HttpStatus.notFound);
  });

  test('非 GET/HEAD 动词返回 405', () async {
    final response = await send('/index.html', method: 'DELETE');
    expect(response.status, HttpStatus.methodNotAllowed);
    expect(response.headers['allow'], 'GET, HEAD');
  });

  test('探活端点可用，且 onAppResumed 后端口与可用性不变', () async {
    // 固定端口是存档不丢的前提；探活失败时重建也必须绑回原端口。
    final health = await send('/__health');
    expect(health.status, HttpStatus.ok);

    await server.onAppResumed();
    expect(server.port, port, reason: 'onAppResumed 不应改变端口，否则 localStorage origin 变化');

    final afterResume = await send('/index.html');
    expect(afterResume.status, HttpStatus.ok);
    expect(String.fromCharCodes(afterResume.body), contains('INDEX'));
  });

  group('扩展名回退（瘦身后游戏数据不用改引用）', () {
    test('candidatePaths：候选顺序与边界', () {
      expect(LocalServer.candidatePaths('/a/b.png'), <String>[
        '/a/b.png', '/a/b.webp', '/a/b.jpg', '/a/b.jpeg',
      ]);
      expect(LocalServer.candidatePaths('/a/b.ogg'), <String>[
        '/a/b.ogg', '/a/b.m4a', '/a/b.mp3',
      ]);
      // 未登记的扩展名不猜：只试精确命中。
      expect(LocalServer.candidatePaths('/data/system/Config.tjs'), <String>[
        '/data/system/Config.tjs',
      ]);
      // 没有扩展名的路径同样不猜。
      expect(LocalServer.candidatePaths('/some/dir.v2/file'), <String>[
        '/some/dir.v2/file',
      ]);
    });

    test('请求 .png 但只有 .jpg：能取到，且 MIME 用实际文件的 image/jpeg', () async {
      final response = await send('/data/image/photo.png');
      expect(response.status, HttpStatus.ok);
      // 关键：MIME 必须来自实际命中的文件。若按请求的扩展名回 image/png，
      // 解码器会因容器不符而失败（而这类失败往往连报错都没有）。
      expect(response.headers['content-type'], startsWith('image/jpeg'));
      expect(response.body, <int>[0xFF, 0xD8, 0xFF, 0xE0, 1, 2, 3]);
      expect(logs.any((line) => line.contains('扩展名回退')), isTrue);
    });

    test('删掉 .ogg 后即使被请求 .ogg，也能回退到 .m4a 并报 audio/mp4', () async {
      final response = await send('/data/sound/voice.ogg');
      expect(response.status, HttpStatus.ok);
      expect(response.headers['content-type'], startsWith('audio/mp4'));
    });

    test('请求 .webm 但只有 .mp4：回退并报 video/mp4', () async {
      final response = await send('/data/video/movie.webm');
      expect(response.status, HttpStatus.ok);
      expect(response.headers['content-type'], startsWith('video/mp4'));
    });

    test('精确命中优先于回退', () async {
      // clip.webm 真实存在，不应被当成 clip.mp4 的替代品。
      final response = await send('/data/video/clip.webm');
      expect(response.headers['content-type'], startsWith('video/webm'));
      expect(response.body, sampleBytes());
    });

    test('回退也找不到时仍返回 404', () async {
      final response = await send('/data/video/ghost.webm');
      expect(response.status, HttpStatus.notFound);
    });

    test('回退不影响目录穿越防护', () async {
      final raw = await rawStatus(port, '/data/video/../../../../etc/hosts.webm');
      expect(raw, anyOf(403, 404));
    });
  });
}
