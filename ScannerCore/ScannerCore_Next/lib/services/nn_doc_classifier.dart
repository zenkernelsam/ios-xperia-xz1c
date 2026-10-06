import 'dart:async';
import 'dart:io';
import 'dart:isolate';
import 'dart:typed_data';

import 'package:flutter/services.dart' show rootBundle;
import 'package:image/image.dart' as img;
import 'package:tflite_flutter/tflite_flutter.dart';

/// 对页图片文件跑文档分类，返回类别标签。
Future<String?> classifyDocument(String imagePath) async {
  try {
    final bytes = await File(imagePath).readAsBytes();
    final rgba = await Isolate.run(() {
      final im = img.decodeImage(bytes);
      if (im == null) return null;
      return (im.getBytes(order: img.ChannelOrder.rgba), im.width, im.height);
    });
    if (rgba == null) return null;
    final res = await NnDocClassifier.instance
        .classify(rgba.$1, rgba.$2, rgba.$3);
    return res?.$1;
  } catch (_) {
    return null;
  }
}

/// 原版 doc_classifier_v5_fp16 移植 — 512² RGB → 8 类文档分类。
/// 类别序 (CoreML classLabels, 训练目录字典序):
///   [News, Music, Receipt, Invoice, HandWritten, Form, Unknown, ID]
class NnDocClassifier {
  NnDocClassifier._();
  static final NnDocClassifier instance = NnDocClassifier._();

  static const labels = [
    'News', 'Music', 'Receipt', 'Invoice',
    'HandWritten', 'Form', 'Unknown', 'ID'
  ];

  SendPort? _send;
  int _nextId = 0;
  final _pending = <int, Completer<List<double>?>>{};
  Future<void>? _starting;

  Future<void> _ensureStarted() {
    if (_send != null) return Future.value();
    return _starting ??= _start().whenComplete(() => _starting = null);
  }

  Future<void> _start() async {
    final bytes = (await rootBundle.load('assets/models/doc_classifier.tflite'))
        .buffer
        .asUint8List();
    final recv = ReceivePort();
    final ready = Completer<void>();
    recv.listen((msg) {
      if (msg is SendPort) {
        _send = msg;
        if (!ready.isCompleted) ready.complete();
      } else if (msg is _Res) {
        _pending.remove(msg.id)?.complete(msg.probs);
      }
    });
    await Isolate.spawn(_main, (recv.sendPort, bytes));
    await ready.future.timeout(const Duration(seconds: 10));
  }

  /// Returns (label, confidence) or null.
  Future<(String, double)?> classify(Uint8List rgba, int w, int h,
      {int stride = 4}) async {
    try {
      await _ensureStarted();
      if (_send == null) return null;
      final input = _to512(rgba, w, h, stride);
      final id = _nextId++;
      final c = Completer<List<double>?>();
      _pending[id] = c;
      _send!.send(_Req(id, input));
      final probs =
          await c.future.timeout(const Duration(seconds: 5), onTimeout: () => null);
      if (probs == null || probs.isEmpty) return null;
      var bi = 0;
      for (var i = 1; i < probs.length; i++) {
        if (probs[i] > probs[bi]) bi = i;
      }
      final label = bi < labels.length ? labels[bi] : 'Unknown';
      return (label, probs[bi]);
    } catch (_) {
      return null;
    }
  }

  static Float32List _to512(Uint8List src, int w, int h, int stride) {
    const n = 512;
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

class _Req {
  _Req(this.id, this.rgb);
  final int id;
  final Float32List rgb;
}

class _Res {
  _Res(this.id, this.probs);
  final int id;
  final List<double>? probs;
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
    List<double>? probs;
    if (it != null) {
      try {
        final input = msg.rgb.reshape([1, 512, 512, 3]);
        final out = [List.filled(8, 0.0)];
        it.run(input, out);
        probs = List<double>.from(out[0]);
      } catch (_) {}
    }
    reply.send(_Res(msg.id, probs));
  });
}
