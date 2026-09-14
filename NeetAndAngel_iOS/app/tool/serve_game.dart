// 验收用：把**真实的 LocalServer** 拉起来服务解包后的 game/ 目录。
//
// 为什么需要这个入口
// ------------------
// 目标环境是 iOS 真机，本机无法运行 WKWebView。但引擎、资源、路径改写、
// MIME、Range 这一整套东西**可以在桌面浏览器里跑**，只要满足两个条件：
//   1. 浏览器 UA 伪装成 iOS Safari —— 这样 $.getBrowser() 返回 "safari"、
//      $.getOS() 返回 "ios"，引擎才会走上和 WKWebView 完全相同的分支，
//      包括把全部 .ogg 请求改写成 .m4a 那条关键逻辑；
//   2. 服务端必须是**我们自己的 LocalServer** 而不是随便一个静态服务器，
//      否则 MIME 与 Range 行为就不是线上那一份了。
//
// 因此本文件把 LocalServer 单独拉起来（不经过 Flutter），配合
// tools/browser_smoke.mjs 做端到端冒烟。
//
// 用法：
//   cd app && dart run tool/serve_game.dart ../game 8123
//   # 实际端口写入 /tmp/neetandangel_serve_port，便于脚本自动抓取
//   # （端口被占用时会退化，所以不能假设等于入参）
import 'dart:async';
import 'dart:io';

import 'package:neet_and_angel/local_server.dart';

Future<void> main(List<String> arguments) async {
  // 注意：game/ 与 app/ 同级，所以默认是 ../game 而非 ../../game。
  final rootPath = arguments.isNotEmpty ? arguments.first : '../game';
  final preferredPort = arguments.length > 1 ? int.parse(arguments[1]) : 8123;

  final root = Directory(rootPath);
  if (!await root.exists()) {
    stderr.writeln('[ERROR] 资源目录不存在：${root.absolute.path}');
    exit(1);
  }
  // 用与 App 相同的锚点判断，避免"目录在但内容不全"被当成可用。
  for (final anchor in const ['index.html', 'data/system/Config.tjs', 'data/scenario/first.ks']) {
    if (!await File('${root.path}/$anchor').exists()) {
      stderr.writeln('[WARN] 缺少锚点文件：$anchor');
    }
  }

  // 一定要把 logger 接上：否则本地验证时看不到服务端的 404、扩展名回退、
  // 视频请求与响应，而真机排查正是靠这几条。
  // 注意：**不要在这里调用 stdout.flush()**。flush 与后续 writeln 并发时
  // stdout 会报 “StreamSink is bound to a stream”，而这个异常是从请求处理
  // 流程里抛出去的，会把整个请求带崩（表现为空响应）。
  final server = LocalServer(
    root,
    logger: (message) => stdout.writeln('[serve] $message'),
  );
  final port = await server.start(preferredPort: preferredPort);
  stdout.writeln('SERVING http://127.0.0.1:$port');
  stdout.writeln('ROOT ${root.absolute.path}');
  stdout.writeln('PORT $port');
  stdout.writeln('FALLBACK_PORT ${server.usedFallbackPort}');
  await stdout.flush();

  // 供自动化脚本读取实际端口（端口被占用时会退化，不能假设等于入参）。
  File('/tmp/neetandangel_serve_port').writeAsStringSync('$port');
  File('/tmp/neetandangel_serve_root').writeAsStringSync(root.absolute.path);

  ProcessSignal.sigint.watch().listen((_) async {
    await server.stop();
    exit(0);
  });
  await Completer<void>().future;
}
