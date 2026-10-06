import 'dart:async';
import 'dart:isolate';
import 'dart:typed_data';
import 'dart:ui' as ui;

import 'package:flutter/services.dart' show rootBundle;
import 'package:tflite_flutter/tflite_flutter.dart';

/// Detected quad in normalized [0,1] coordinates (TL,TR,BR,BL order).
typedef QuadPts = List<ui.Offset>;

/// NN-based document/book border detection.
///
/// Wraps the original ScannerPro CornerNet-style heatmap models
/// (converted from .mlmodelc espresso graphs to TFLite):
/// - border_detector.tflite: 192x192 RGB -> 192x192x4 corner heatmaps
///   channel order: [TL, TR, BR, BL]
/// - book_detector.tflite:   192x192 RGB -> 192x192x6 heatmaps
///   channel order: [outerTL, spineTop, outerTR, outerBR, spineBottom, outerBL]
/// - one_two_page.tflite:    224x224 RGB -> 1 logit (sigmoid>0.5 = 双页)
///
/// Runs in a persistent background isolate to keep the UI thread free.
class NnBorderDetector {
  NnBorderDetector._();
  static final NnBorderDetector instance = NnBorderDetector._();

  /// 主 isolate 端模型字节缓存 — 传给一次性 job isolate 做全分辨率检测
  static Uint8List? _borderBytes;
  static Future<Uint8List?> borderModelBytes() async {
    try {
      return _borderBytes ??=
          (await rootBundle.load('assets/models/border_detector.tflite'))
              .buffer
              .asUint8List();
    } catch (_) {
      return null;
    }
  }

  SendPort? _send;
  int _nextId = 0;
  final _pending = <int, Completer<List<List<double>>?>>{};
  Future<void>? _starting;

  Future<void> _ensureStarted() {
    if (_send != null) return Future.value();
    return _starting ??= _start().whenComplete(() => _starting = null);
  }

  Future<void> _start() async {
    final border =
        (await rootBundle.load('assets/models/border_detector.tflite'))
            .buffer
            .asUint8List();
    final book = (await rootBundle.load('assets/models/book_detector.tflite'))
        .buffer
        .asUint8List();
    final o2p = (await rootBundle.load('assets/models/one_two_page.tflite'))
        .buffer
        .asUint8List();
    final recv = ReceivePort();
    final ready = Completer<void>();
    recv.listen((msg) {
      if (msg is SendPort) {
        _send = msg;
        if (!ready.isCompleted) ready.complete();
      } else if (msg is _IsoResult) {
        _pending.remove(msg.id)?.complete(msg.heat);
      } else if (msg == 'exit') {
        _send = null;
        for (final c in _pending.values) {
          c.complete(null);
        }
        _pending.clear();
      }
    });
    await Isolate.spawn(
        _nnMain, _IsoInit(recv.sendPort, border, book, o2p));
    await ready.future.timeout(const Duration(seconds: 10));
  }

  /// Runs border detection on a 192x192 RGB float32 buffer ([0,1] range).
  /// Returns corner points in normalized coords + confidence, or null.
  Future<({QuadPts quad, double conf})?> detectDocument(Float32List rgb) async {
    final heat = await _run(0, rgb);
    if (heat == null || heat.length < 4) return null;
    final quad = <ui.Offset>[];
    var conf = 1.0;
    for (var c = 0; c < 4; c++) {
      final p = _peak(heat[c]);
      if (p == null) return null;
      quad.add(p.$1);
      if (p.$2 < conf) conf = p.$2;
    }
    return (quad: quad, conf: conf);
  }

  /// Runs book detection. Returns outer quad + left/right page quads.
  Future<({QuadPts outer, QuadPts left, QuadPts right, double conf})?>
      detectBook(Float32List rgb) async {
    final heat = await _run(1, rgb);
    if (heat == null || heat.length < 6) return null;
    final pk = List.generate(6, (c) => _peak(heat[c]));
    if (pk.any((p) => p == null)) return null;
    final conf = pk.map((p) => p!.$2).reduce((a, b) => a < b ? a : b);
    final tl = pk[0]!.$1, st = pk[1]!.$1, tr = pk[2]!.$1;
    final br = pk[3]!.$1, sb = pk[4]!.$1, bl = pk[5]!.$1;
    return (
      outer: [tl, tr, br, bl],
      left: [tl, st, sb, bl],
      right: [st, tr, br, sb],
      conf: conf,
    );
  }

  /// 单/双页分类 (原版 OneVsTwoPageClassifier — 224² → sigmoid 概率)。
  /// 返回 P(双页) ∈ [0,1], 失败 null。调用方负责帧间平滑 (原版 oneEuroFilter)。
  Future<double?> classifyOneVsTwo(Float32List rgb224) async {
    final heat = await _run(2, rgb224);
    if (heat == null || heat.isEmpty || heat[0].isEmpty) return null;
    return heat[0][0];
  }

  Future<List<List<double>>?> _run(int cmd, Float32List rgb) async {
    try {
      await _ensureStarted();
      final send = _send;
      if (send == null) return null;
      final id = _nextId++;
      final c = Completer<List<List<double>>?>();
      _pending[id] = c;
      send.send(_IsoReq(id, cmd, rgb));
      return await c.future
          .timeout(const Duration(milliseconds: 400), onTimeout: () => null);
    } catch (_) {
      return null;
    }
  }

  /// argmax + 3x3 parabolic subpixel refinement.
  /// Returns (normalized point, peak value).
  (ui.Offset, double)? _peak(List<double> m) {
    const w = 192, h = 192;
    if (m.length < w * h) return null;
    var bi = 0;
    var bv = -1.0;
    for (var i = 0; i < m.length; i++) {
      if (m[i] > bv) {
        bv = m[i];
        bi = i;
      }
    }
    if (bv <= 0.01) return null;
    final x = bi % w, y = bi ~/ w;
    double dx = 0, dy = 0;
    if (x > 0 && x < w - 1) {
      final l = m[bi - 1], r = m[bi + 1];
      final den = l - 2 * bv + r;
      if (den.abs() > 1e-6) dx = 0.5 * (l - r) / den;
    }
    if (y > 0 && y < h - 1) {
      final u = m[bi - w], dn = m[bi + w];
      final den = u - 2 * bv + dn;
      if (den.abs() > 1e-6) dy = 0.5 * (u - dn) / den;
    }
    return (ui.Offset((x + dx + 0.5) / w, (y + dy + 0.5) / h), bv);
  }
}

class _IsoInit {
  _IsoInit(this.replyTo, this.border, this.book, this.o2p);
  final SendPort replyTo;
  final Uint8List border;
  final Uint8List book;
  final Uint8List o2p;
}

class _IsoReq {
  _IsoReq(this.id, this.cmd, this.rgb);
  final int id;
  final int cmd;
  final Float32List rgb;
}

class _IsoResult {
  _IsoResult(this.id, this.heat);
  final int id;
  final List<List<double>>? heat;
}

/// Nearest-neighbor resize RGBA source to NxN RGB float32 [0,1].
Float32List rgbToN(Uint8List src, int sw, int sh, int n, {int stride = 4}) {
  final out = Float32List(n * n * 3);
  final fx = sw / n, fy = sh / n;
  var o = 0;
  for (var y = 0; y < n; y++) {
    final sy = (y * fy).toInt().clamp(0, sh - 1);
    for (var x = 0; x < n; x++) {
      final sx = (x * fx).toInt().clamp(0, sw - 1);
      final p = (sy * sw + sx) * stride;
      out[o++] = src[p] / 255.0;
      out[o++] = src[p + 1] / 255.0;
      out[o++] = src[p + 2] / 255.0;
    }
  }
  return out;
}

/// Nearest-neighbor resize RGBA source to 192x192 RGB float32 [0,1].
Float32List rgbTo192(Uint8List src, int sw, int sh, {int stride = 4}) {
  const n = 192;
  final out = Float32List(n * n * 3);
  final fx = sw / n, fy = sh / n;
  var o = 0;
  for (var y = 0; y < n; y++) {
    final sy = (y * fy).toInt().clamp(0, sh - 1);
    for (var x = 0; x < n; x++) {
      final sx = (x * fx).toInt().clamp(0, sw - 1);
      final p = (sy * sw + sx) * stride;
      out[o++] = src[p] / 255.0;
      out[o++] = src[p + 1] / 255.0;
      out[o++] = src[p + 2] / 255.0;
    }
  }
  return out;
}

void _nnMain(_IsoInit init) {
  final recv = ReceivePort();
  init.replyTo.send(recv.sendPort);
  Interpreter? doc, book, o2p;
  try {
    doc = Interpreter.fromBuffer(init.border,
        options: InterpreterOptions()..threads = 2);
    doc.allocateTensors();
  } catch (_) {
    doc = null;
  }
  try {
    book = Interpreter.fromBuffer(init.book,
        options: InterpreterOptions()..threads = 2);
    book.allocateTensors();
  } catch (_) {
    book = null;
  }
  try {
    o2p = Interpreter.fromBuffer(init.o2p,
        options: InterpreterOptions()..threads = 2);
    o2p.allocateTensors();
  } catch (_) {
    o2p = null;
  }

  recv.listen((msg) {
    if (msg is! _IsoReq) return;
    List<List<double>>? heat;
    try {
      if (msg.cmd == 2) {
        // one_two_page: 224² → [1,1] logit/prob
        if (o2p != null) {
          final input = msg.rgb.reshape([1, 224, 224, 3]);
          final ot = o2p.getOutputTensor(0);
          final n = ot.shape.fold<int>(1, (a, b) => a * b);
          final out = Float32List(n);
          o2p.run(input, out.reshape(ot.shape));
          // 图尾自带 Sigmoid (predictions/Sigmoid→Identity) — 输出即概率
          heat = [
            [out[0]]
          ];
        }
      } else {
        final it = msg.cmd == 0 ? doc : book;
        if (it != null) {
          final input = msg.rgb.reshape([1, 192, 192, 3]);
          final ot = it.getOutputTensor(0);
          final ch = ot.shape.length == 4 ? ot.shape[3] : 0;
          final out = List.filled(
              1, List.filled(192, List.filled(192, List.filled(ch, 0.0))));
          it.run(input, out);
          final flat = out[0] as List;
          heat = List.generate(ch, (c) {
            final m = List<double>.filled(192 * 192, 0);
            var k = 0;
            for (var y = 0; y < 192; y++) {
              for (var x = 0; x < 192; x++) {
                m[k++] = (flat[y][x] as List)[c] as double;
              }
            }
            return m;
          });
        }
      }
    } catch (_) {}
    init.replyTo.send(_IsoResult(msg.id, heat));
  });
}


