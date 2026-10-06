import 'dart:async';
import 'dart:isolate';
import 'dart:typed_data';

import 'package:flutter/services.dart' show rootBundle;
import 'package:tflite_flutter/tflite_flutter.dart';

/// 原版 unetBest.mlmodelc 移植 — 256² RGB → 256² 手指掩膜 (sigmoid 0..1)。
/// 用途: 自动检测持页手指并交给 inpaint 去除 (FingersRemovalStepOperation)。
class NnFingerSegmenter {
  NnFingerSegmenter._();
  static final NnFingerSegmenter instance = NnFingerSegmenter._();

  SendPort? _send;
  int _nextId = 0;
  final _pending = <int, Completer<Float32List?>>{};
  Future<void>? _starting;

  Future<void> _ensureStarted() {
    if (_send != null) return Future.value();
    return _starting ??= _start().whenComplete(() => _starting = null);
  }

  Future<void> _start() async {
    final bytes = (await rootBundle.load('assets/models/finger_unet.tflite'))
        .buffer
        .asUint8List();
    final recv = ReceivePort();
    final ready = Completer<void>();
    recv.listen((msg) {
      if (msg is SendPort) {
        _send = msg;
        if (!ready.isCompleted) ready.complete();
      } else if (msg is _Res) {
        _pending.remove(msg.id)?.complete(msg.mask);
      }
    });
    await Isolate.spawn(_main, (recv.sendPort, bytes));
    await ready.future.timeout(const Duration(seconds: 10));
  }

  /// 返回 256×256 概率掩膜; 失败 null。
  Future<Float32List?> segment(Uint8List rgba, int w, int h,
      {int stride = 4}) async {
    try {
      await _ensureStarted();
      if (_send == null) return null;
      final input = _to256(rgba, w, h, stride);
      final id = _nextId++;
      final c = Completer<Float32List?>();
      _pending[id] = c;
      _send!.send(_Req(id, input));
      return await c.future
          .timeout(const Duration(seconds: 5), onTimeout: () => null);
    } catch (_) {
      return null;
    }
  }

  static Float32List _to256(Uint8List src, int w, int h, int stride) {
    const n = 256;
    final out = Float32List(n * n * 3);
    final fx = w / n, fy = h / n;
    var o = 0;
    for (var y = 0; y < n; y++) {
      final sy = (y * fy).toInt().clamp(0, h - 1);
      for (var x = 0; x < n; x++) {
        final sx = (x * fx).toInt().clamp(0, w - 1);
        final p = (sy * w + sx) * stride;
        out[o++] = src[p] / 255.0;
        out[o++] = src[p + 1] / 255.0;
        out[o++] = src[p + 2] / 255.0;
      }
    }
    return out;
  }
}

/// 从 256² 概率掩膜生成 inpaint 掩膜 (512² 约定):
/// 只保留与图边界连通的 >thr 区域 (手指从边缘伸入), 并做 3px 膨胀。
Uint8List fingerMaskFromProbs(Float32List probs,
    {double thr = 0.5, int n = 256}) {
  final out = Uint8List(n * n);
  for (var i = 0; i < out.length; i++) {
    if (probs[i] > thr) out[i] = 255;
  }
  // 连通域标记, 仅保留触边组件
  final label = Int32List(n * n)..fillRange(0, n * n, -1);
  var nComp = 0;
  final q = Int32List(n * n);
  for (var s = 0; s < n * n; s++) {
    if (out[s] == 0 || label[s] >= 0) continue;
    var head = 0, tail = 0;
    q[tail++] = s;
    label[s] = nComp;
    while (head < tail) {
      final p = q[head++];
      final x = p % n, y = p ~/ n;
      if (x > 0 && out[p - 1] != 0 && label[p - 1] < 0) {
        label[p - 1] = nComp; q[tail++] = p - 1;
      }
      if (x < n - 1 && out[p + 1] != 0 && label[p + 1] < 0) {
        label[p + 1] = nComp; q[tail++] = p + 1;
      }
      if (y > 0 && out[p - n] != 0 && label[p - n] < 0) {
        label[p - n] = nComp; q[tail++] = p - n;
      }
      if (y < n - 1 && out[p + n] != 0 && label[p + n] < 0) {
        label[p + n] = nComp; q[tail++] = p + n;
      }
    }
    nComp++;
  }
  // 组件是否触边
  final touch = List<bool>.filled(nComp, false);
  for (var y = 0; y < n; y++) {
    for (final x in [0, n - 1]) {
      final l = label[y * n + x];
      if (l >= 0) touch[l] = true;
    }
  }
  for (var x = 0; x < n; x++) {
    for (final y in [0, n - 1]) {
      final l = label[y * n + x];
      if (l >= 0) touch[l] = true;
    }
  }
  final kept = Uint8List(n * n);
  var cnt = 0;
  for (var i = 0; i < n * n; i++) {
    if (out[i] != 0 && label[i] >= 0 && touch[label[i]]) {
      kept[i] = 255;
      cnt++;
    }
  }
  if (cnt == 0) return kept;
  // 3px 膨胀 (吃掉模型低估的指缘)
  final dil = Uint8List.fromList(kept);
  for (var y = 1; y < n - 1; y++) {
    for (var x = 1; x < n - 1; x++) {
      if (kept[y * n + x] != 0) {
        for (var dy = -3; dy <= 3; dy++) {
          for (var dx = -3; dx <= 3; dx++) {
            dil[(y + dy) * n + x + dx] = 255;
          }
        }
      }
    }
  }
  return dil;
}

class _Req {
  _Req(this.id, this.rgb);
  final int id;
  final Float32List rgb;
}

class _Res {
  _Res(this.id, this.mask);
  final int id;
  final Float32List? mask;
}

void _main((SendPort, Uint8List) args) {
  final (reply, bytes) = args;
  final recv = ReceivePort();
  reply.send(recv.sendPort);
  Interpreter? it;
  try {
    it = Interpreter.fromBuffer(bytes, options: InterpreterOptions()..threads = 4);
    it.allocateTensors();
  } catch (_) {
    it = null;
  }
  recv.listen((msg) {
    if (msg is! _Req) return;
    Float32List? mask;
    if (it != null) {
      try {
        final input = msg.rgb.reshape([1, 256, 256, 3]);
        final buf = Float32List(256 * 256);
        it.run(input, buf.reshape([1, 256, 256, 1]));
        mask = buf;
      } catch (_) {}
    }
    reply.send(_Res(msg.id, mask));
  });
}
