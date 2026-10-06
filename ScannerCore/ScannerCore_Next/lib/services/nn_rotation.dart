import 'dart:async';
import 'dart:isolate';
import 'dart:typed_data';

import 'package:flutter/services.dart' show rootBundle;
import 'package:tflite_flutter/tflite_flutter.dart';

/// NN page-rotation detection — original ScannerPro
/// `rotation_detector_v1_fp16` (454x454 BGR -> 4-class softmax) ported to TFLite.
///
/// Class semantics (verified empirically): class index = image's CCW rotation
/// in 90° steps (class i => content rotated i*90° CCW). The correction to apply
/// is therefore (4 - i) * 90 degrees CCW. Original app applies the top result
/// only when confidence >= 0.5, else passes through unchanged.
class NnRotationDetector {
  NnRotationDetector._();
  static final NnRotationDetector instance = NnRotationDetector._();

  SendPort? _send;
  int _nextId = 0;
  final _pending = <int, Completer<List<double>?>>{};
  Future<void>? _starting;

  Future<void> _ensureStarted() {
    if (_send != null) return Future.value();
    return _starting ??= _start().whenComplete(() => _starting = null);
  }

  Future<void> _start() async {
    final bytes = (await rootBundle.load('assets/models/rotation_detector.tflite'))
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

  /// Returns needed CCW correction in {0,90,180,270}, or null if unsure.
  /// [src] RGBA bytes, [stride] bytes-per-pixel (4 for RGBA).
  Future<int?> detectCcw(Uint8List src, int w, int h, {int stride = 4}) async {
    try {
      await _ensureStarted();
      if (_send == null) return null;
      final rgb = _to454(src, w, h, stride);
      final id = _nextId++;
      final c = Completer<List<double>?>();
      _pending[id] = c;
      _send!.send(_Req(id, rgb));
      final probs =
          await c.future.timeout(const Duration(seconds: 3), onTimeout: () => null);
      if (probs == null) return null;
      var bi = 0;
      for (var i = 1; i < probs.length; i++) {
        if (probs[i] > probs[bi]) bi = i;
      }
      if (probs[bi] < 0.5) return null; // 原版阈值 confidence<0.5 → 不旋
      return ((4 - bi) * 90) % 360;
    } catch (_) {
      return null;
    }
  }

  static Float32List _to454(Uint8List src, int w, int h, int stride) {
    const n = 454;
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
        final input = msg.rgb.reshape([1, 454, 454, 3]);
        final out = [List.filled(4, 0.0)];
        it.run(input, out);
        probs = List<double>.from(out[0]);
      } catch (_) {}
    }
    reply.send(_Res(msg.id, probs));
  });
}
