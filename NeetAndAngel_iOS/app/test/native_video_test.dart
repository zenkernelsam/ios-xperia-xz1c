import 'dart:io';

import 'package:flutter_test/flutter_test.dart';
import 'package:neet_and_angel/native_video.dart';

/// `NativeVideo.resolveMediaFile` 的单元测试。
///
/// 这段逻辑是整个原生播放能不能找到文件的关键：引擎传的 storage 永远是原始名
/// （`mov_xx.webm`），而磁盘上现在**统一是 `.mp4`**。解析错了就会全部落进
/// 「找不到文件」的兜底分支，表现为「视频直接跳过、剧情照走」——比黑屏更隐蔽。
void main() {
  late Directory root;

  setUp(() {
    root = Directory.systemTemp.createTempSync('na_native_video_');
  });

  tearDown(() {
    if (root.existsSync()) root.deleteSync(recursive: true);
  });

  File seed(String relative) {
    final file = File('${root.path}/$relative');
    file.parent.createSync(recursive: true);
    file.writeAsStringSync('x');
    return file;
  }

  test('存在同名文件时直接返回', () {
    final file = seed('data/video/mov_1_1.webm');
    expect(NativeVideo.resolveMediaFile(root, 'mov_1_1.webm')?.path, file.path);
  });

  test('请求 .webm 但只有 .mp4：换扩展名找到（真机的实际情况）', () {
    final file = seed('data/video/mov_1_1.mp4');
    expect(NativeVideo.resolveMediaFile(root, 'mov_1_1.webm')?.path, file.path);
  });

  test('请求 .mp4 但只有 .webm：反向也能找到', () {
    final file = seed('data/video/mov_1_1.webm');
    expect(NativeVideo.resolveMediaFile(root, 'mov_1_1.mp4')?.path, file.path);
  });

  test('两种扩展名都不存在：返回 null（交给调用方走兜底）', () {
    expect(NativeVideo.resolveMediaFile(root, 'mov_9_9.webm'), isNull);
  });

  test('storage 已带 data/ 前缀时不再重复拼接', () {
    final file = seed('data/video/mov_1_1.mp4');
    expect(
      NativeVideo.resolveMediaFile(root, 'data/video/mov_1_1.webm')?.path,
      file.path,
    );
  });

  test('没有扩展名时不会误配（不做花哨猜测）', () {
    seed('data/video/mov_1_1.mp4');
    expect(NativeVideo.resolveMediaFile(root, 'mov_1_1'), isNull);
  });

  test('同基名不同后缀的文件不会被牵连（不会跑到别的视频上）', () {
    final other = seed('data/video/mov_1_10.mp4');
    // 请求的是 mov_1_1.webm，磁盘上只有 mov_1_10.mp4 —— 不能匹配
    expect(NativeVideo.resolveMediaFile(root, 'mov_1_1.webm'), isNull);
    expect(other.existsSync(), isTrue);
  });
}
